// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#include "controller.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace zlp {
    Controller::Controller(juce::AudioProcessor& processor) :
        p_ref_(processor) {
    }

    Controller::~Controller() {
        cancelPendingUpdate();
    }

    void Controller::setAnalyzerEnabled(const bool enabled) {
        // keep the first enable under prepare_mutex_ so a concurrent prepare() sees the request.
        std::unique_lock lock{prepare_mutex_, std::defer_lock};
        if (enabled && !analyzer_initialized_.load(std::memory_order_acquire)) {
            lock.lock();
            if (isPrepared() && !analyzer_initialized_.load(std::memory_order_relaxed)) {
                prepareAnalyzerLocked();
            }
        }
        if (analyzer_enabled_.exchange(enabled, std::memory_order_acq_rel) != enabled) {
            analyzer_generation_.fetch_add(1, std::memory_order_release);
        }
    }

    void Controller::prepareAnalyzerLocked() {
        mag_analyzer_sender_.prepare(sample_rate_, maximum_block_size_, {2, 2, 2, 2}, 0.5);
        for (size_t stream = 0; stream < kAnalyzerStreamNum; ++stream) {
            mag_analyzer_sender_.setON(stream, true);
        }
        // hiding and reopening reuse the FIFOs without waiting for a copy.
        analyzer_initialized_.store(true, std::memory_order_release);
    }

    void Controller::setOversamplingIndex(const int index) {
        const auto slot = static_cast<size_t>(std::clamp(index, 0, static_cast<int>(kOversamplingModeCount - 1)));
        oversampling_index_parameter_.store(slot, std::memory_order::seq_cst);
        if (isPrepared() && ready_limiters_[slot].load(std::memory_order::seq_cst) == nullptr) {
            triggerAsyncUpdate();
        }
        to_update_.signal();
    }

    size_t Controller::getLatencySamples(const Limiter& limiter) {
        return std::visit([](const auto& engine) { return engine.getLatencySamples(); }, limiter);
    }

    bool Controller::updateLatency(const Limiter& limiter) {
        const auto samples = static_cast<int>(getLatencySamples(limiter));
        return latency_samples_.exchange(samples, std::memory_order::acq_rel) != samples;
    }

    void Controller::publishLatency() {
        using State = LatencyPublishState;
        // only the caller that sees idle publishes
        if (latency_publish_state_.exchange(State::kPending, std::memory_order::acq_rel) != State::kIdle) {
            return;
        }
        // include all pending requests before reading the latency
        latency_publish_state_.exchange(State::kPublishing, std::memory_order::acq_rel);
        const auto target = latency_samples_.load(std::memory_order::acquire);
        if (p_ref_.getLatencySamples() != target) {
            p_ref_.setLatencySamples(target);
        }
        // defer requests made during the host callback until it returns
        if (latency_publish_state_.exchange(State::kIdle, std::memory_order::acq_rel) == State::kPending) {
            triggerAsyncUpdate();
        }
    }

    void Controller::prepareLatencyForStoppedRestore() {
        {
            std::scoped_lock lock{prepare_mutex_};
            if (!isPrepared()) {
                return;
            }
            // report latency before the first block
            updateLatency(prepareRequestedLimiterLocked());
            to_update_.signal();
        }
        publishLatency();
    }

    void Controller::prepare(const double sample_rate, const size_t maximum_block_size) {
        {
            std::scoped_lock lock{prepare_mutex_};
            prepared_.store(false, std::memory_order::seq_cst);
            cancelPendingUpdate();
            const auto channels = p_ref_.getMainBusNumInputChannels();
            if (!std::isfinite(sample_rate) || sample_rate <= 0.0 || maximum_block_size == 0
                || channels < 1 || channels > 2) {
                latency_samples_.store(0, std::memory_order::release);
            } else {
                prepareProcessing(sample_rate, maximum_block_size, static_cast<size_t>(channels));
                prepared_.store(true, std::memory_order::seq_cst);
                const auto slot = oversampling_index_parameter_.load(std::memory_order::seq_cst);
                if (ready_limiters_[slot].load(std::memory_order::seq_cst) == nullptr) {
                    triggerAsyncUpdate();
                }
            }
        }
        publishLatency();
    }

    void Controller::prepareProcessing(const double sample_rate, const size_t maximum_block_size,
                                       const size_t maximum_channels) {
        active_limiter_ = nullptr;
        if (std::not_equal_to<double>{}(sample_rate_, sample_rate) || maximum_block_size_ != maximum_block_size
            || maximum_channels_ != maximum_channels) {
            for (auto& ready : ready_limiters_) {
                ready.store(nullptr, std::memory_order::seq_cst);
            }
            for (auto& owned : owned_limiters_) {
                owned.reset();
            }
            sample_rate_ = sample_rate;
            maximum_block_size_ = maximum_block_size;
            maximum_channels_ = maximum_channels;
        }
        auto& initial_limiter = prepareRequestedLimiterLocked();
        limiter_chunk_pointers_.resize(maximum_channels);
        input_gain_.prepare(sample_rate, maximum_block_size, 0.25);
        output_gain_.prepare(sample_rate, maximum_block_size, 0.25);
        dither_.prepare(sample_rate, maximum_channels);
        dither_envelope_.resize(maximum_block_size);

        dry_buffers_.resize(maximum_channels);
        dry_pointers_.resize(maximum_channels);
        gained_buffers_.resize(maximum_channels);
        gained_pointers_.resize(maximum_channels);
        limited_buffers_.resize(maximum_channels);
        limited_pointers_.resize(maximum_channels);
        for (size_t channel = 0; channel < maximum_channels; ++channel) {
            dry_buffers_[channel].resize(maximum_block_size);
            dry_pointers_[channel] = dry_buffers_[channel].data();
            gained_buffers_[channel].resize(maximum_block_size);
            gained_pointers_[channel] = gained_buffers_[channel].data();
            limited_buffers_[channel].resize(maximum_block_size);
            limited_pointers_[channel] = limited_buffers_[channel].data();
        }
        minimum_latency_ = std::visit([](const auto& limiter) { return limiter.getBaseLatencySamples(); },
                                      initial_limiter);
        using MaximumOversampler = zldsp::oversample::OverSampler<float, kOversamplingModeCount - 1>;
        const auto maximum_latency = minimum_latency_ + MaximumOversampler::getDefaultLatency();
        const auto maximum_delay_seconds = static_cast<float>(
            static_cast<double>(maximum_latency) / std::max(sample_rate, 1.0));
        dry_delay_.prepare(sample_rate, maximum_block_size, maximum_channels, maximum_delay_seconds);
        gained_delay_.prepare(sample_rate, maximum_block_size, maximum_channels, maximum_delay_seconds);
        gained_delay_needs_reset_ = true;
        gained_delay_needs_warmup_ = false;
        gained_delay_fill_remaining_ = 0;
        analyzer_num_channels_.store(maximum_channels, std::memory_order_release);
        if (analyzer_initialized_.load(std::memory_order_relaxed)
            || analyzer_enabled_.load(std::memory_order_acquire)) {
            prepareAnalyzerLocked();
        }
        analyzer_generation_.fetch_add(1, std::memory_order_release);

        signalParameterUpdates();
        prepareBuffer(initial_limiter);
    }

    void Controller::reset() {
        if (isPrepared()) {
            resetProcessing();
        }
    }

    void Controller::resetProcessing() {
        std::visit([](auto& limiter) { limiter.reset(); }, *active_limiter_);
        input_gain_.reset();
        output_gain_.reset();

        const auto latency = getLatencySamples(*active_limiter_);
        dry_delay_.setDelayInSamples(static_cast<int>(latency));
        dry_delay_.reset();
        gained_delay_.setDelayInSamples(static_cast<int>(latency));
        gained_delay_.reset();
        gained_delay_needs_reset_ = false;
        gained_delay_needs_warmup_ = false;
        gained_delay_fill_remaining_ = 0;

        dither_.reset();
        // symmetric FIR ringing spans both sides of the oversampling latency
        const auto maximum_delay = latency + (latency - minimum_latency_);
        dither_gate_.prepare(sample_rate_, minimum_latency_, maximum_delay);

        analyzer_generation_.fetch_add(1, std::memory_order_release);
    }

    void Controller::prepareBuffer(Limiter& next_limiter) {
        const auto update_input_gain = to_update_input_gain_.check();
        const auto update_link = to_update_input_output_link_.check();
        if (update_input_gain || update_link) {
            const auto input_db = input_gain_db_.load(std::memory_order_relaxed);
            if (update_input_gain) {
                input_gain_.setGainDecibels(input_db);
            }
            const auto linked = input_output_link_.load(std::memory_order_relaxed);
            const auto output_db = linked ? std::min(0.0f, -input_db) : 0.0f;
            output_gain_.setGainDecibels(output_db);
        }

        if (to_update_output_mode_.check()) {
            bypass_enabled_ = bypass_parameter_.load(std::memory_order_relaxed);
            delta_enabled_ = delta_parameter_.load(std::memory_order_relaxed);
        }

        const auto update_all_parameters = &next_limiter != active_limiter_;
        std::visit([&](auto& limiter) {
            // consume pending flags even when a newly selected limiter needs every parameter
            if (to_update_output_ceiling_.check() || update_all_parameters) {
                limiter.setOutputCeilingDecibels(output_ceiling_db_.load(std::memory_order_relaxed));
            }
            if (to_update_true_peak_.check() || update_all_parameters) {
                limiter.setTruePeakEnabled(true_peak_enabled_.load(std::memory_order_relaxed));
            }
            if (to_update_lookahead_.check() || update_all_parameters) {
                limiter.setLookaheadMilliseconds(lookahead_ms_.load(std::memory_order_relaxed));
            }
            if (to_update_attack_.check() || update_all_parameters) {
                limiter.setAttackMilliseconds(attack_ms_.load(std::memory_order_relaxed));
            }
            if (to_update_release_.check() || update_all_parameters) {
                limiter.setReleaseMilliseconds(release_ms_.load(std::memory_order_relaxed));
            }
            if (to_update_channel_delta_.check() || update_all_parameters) {
                limiter.setChannelDeltaDecibels(channel_delta_db_.load(std::memory_order_relaxed));
            }
            if (to_update_recovery_.check() || update_all_parameters) {
                limiter.setRecoveryMilliseconds(recovery_ms_.load(std::memory_order_relaxed));
            }
        }, next_limiter);

        // apply parameters before resetting the selected limiter so recovery starts at its new targets
        if (update_all_parameters) {
            active_limiter_ = &next_limiter;
            resetProcessing();
        }
        if (updateLatency(*active_limiter_) && isPrepared()) {
            triggerAsyncUpdate();
        }

        if (to_update_dither_.check()) {
            const auto mode = static_cast<zldsp::dither::Mode>(std::clamp(
                dither_mode_index_.load(std::memory_order_relaxed),
                0, static_cast<int>(zldsp::dither::Mode::kATHA)));
            const auto bit_depth = static_cast<zldsp::dither::BitDepth>(std::clamp(
                dither_bit_depth_index_.load(std::memory_order_relaxed),
                0, static_cast<int>(zldsp::dither::BitDepth::k24)));
            const auto changed = dither_.getMode() != mode || dither_.getBitDepth() != bit_depth;
            dither_.setMode(mode);
            dither_.setBitDepth(bit_depth);
            if (changed) {
                dither_gate_.reset();
            }
        }
    }

    void Controller::process(std::span<float*> buffer, const size_t num_samples, const bool host_bypassed) {
        if (!isPrepared() || buffer.size() != dry_pointers_.size()) {
            return;
        }
        if (to_update_.check()) {
            const auto slot = oversampling_index_parameter_.load(std::memory_order_relaxed);
            auto* next_limiter = ready_limiters_[slot].load(std::memory_order_acquire);
            if (next_limiter == nullptr) {
                triggerAsyncUpdate();
                next_limiter = active_limiter_;
            }
            prepareBuffer(*next_limiter);
        }
        const auto dither_on = dither_.getEffectiveMode() != zldsp::dither::Mode::kOff;
        const auto dry_buffer = std::span<float*>{dry_pointers_.data(), buffer.size()};
        dry_delay_.process(buffer, dry_buffer, num_samples);
        input_gain_.process(buffer, num_samples);

        if (dither_on) {
            // preserve per-frame activity before in-place limiting overwrites the input
            for (size_t index = 0; index < num_samples; ++index) {
                dither_envelope_[index] = std::any_of(
                    buffer.begin(), buffer.end(), [index](const float* samples) {
                    return samples[index] != 0.0f;
                }) ? 1.0 : 0.0;
            }
        }

        auto gained_buffer = std::span<float*>{gained_pointers_.data(), buffer.size()};
        bool gained_delay_ready = false;
        const auto analyzer_on = analyzer_enabled_.load(std::memory_order_acquire);
        const auto needs_gained_delay = analyzer_on || delta_enabled_;
        if (needs_gained_delay) {
            if (gained_delay_needs_reset_) {
                const auto latency = getLatencySamples(*active_limiter_);
                gained_delay_.setDelayInSamples(static_cast<int>(latency));
                gained_delay_.reset();
                gained_delay_fill_remaining_ = gained_delay_needs_warmup_ ? latency : 0;
                gained_delay_needs_reset_ = false;
                gained_delay_needs_warmup_ = false;
            }
            gained_delay_.process(buffer, gained_buffer, num_samples);
            gained_delay_ready = gained_delay_fill_remaining_ == 0;
            gained_delay_fill_remaining_ -= std::min(gained_delay_fill_remaining_, num_samples);
        } else {
            gained_delay_needs_reset_ = true;
            gained_delay_needs_warmup_ = true;
        }

        processActiveLimiter(buffer, num_samples);
        if (analyzer_on || delta_enabled_) {
            for (size_t channel = 0; channel < buffer.size(); ++channel) {
                zldsp::vector::copy(limited_pointers_[channel], buffer[channel], num_samples);
            }
        }
        output_gain_.process(buffer, num_samples);

        if (dither_on) {
            for (size_t index = 0; index < num_samples; ++index) {
                const auto output_active = std::any_of(buffer.begin(), buffer.end(), [index](const float* samples) {
                    return samples[index] != 0.0f;
                });
                dither_envelope_[index] = dither_gate_.processSample(dither_envelope_[index] != 0.0, output_active);
            }
            dither_.process(buffer, std::span<const double>{dither_envelope_.data(), num_samples});
        }

        if (gained_delay_ready && analyzer_on) {
            if (static_cast<size_t>(mag_analyzer_sender_.getAbstractFIFO().getNumFree()) >= num_samples) {
                const auto right = std::min(size_t(1), buffer.size() - 1);
                std::array<float*, 2> pre{dry_buffer[0], dry_buffer[right]};
                std::array<float*, 2> gained{gained_buffer[0], gained_buffer[right]};
                std::array<float*, 2> limited{limited_pointers_[0], limited_pointers_[right]};
                std::array<float*, 2> post{buffer[0], buffer[right]};
                mag_analyzer_sender_.process({pre, gained, limited, post}, num_samples);
            } else {
                analyzer_generation_.fetch_add(1, std::memory_order_release);
            }
        }
        if (host_bypassed || bypass_enabled_) {
            for (size_t channel = 0; channel < buffer.size(); ++channel) {
                zldsp::vector::copy(buffer[channel], dry_buffer[channel], num_samples);
            }
        } else if (delta_enabled_ && gained_delay_ready) {
            for (size_t channel = 0; channel < buffer.size(); ++channel) {
                zldsp::vector::sub(buffer[channel], gained_buffer[channel], limited_pointers_[channel], num_samples);
            }
        }
    }

    void Controller::signalParameterUpdates() {
        to_update_input_gain_.signal();
        to_update_input_output_link_.signal();
        to_update_output_ceiling_.signal();
        to_update_output_mode_.signal();
        to_update_true_peak_.signal();
        to_update_lookahead_.signal();
        to_update_attack_.signal();
        to_update_release_.signal();
        to_update_channel_delta_.signal();
        to_update_recovery_.signal();
        to_update_dither_.signal();
        to_update_.signal();
    }

    Controller::Limiter& Controller::prepareRequestedLimiterLocked() {
        const auto slot = oversampling_index_parameter_.load(std::memory_order::seq_cst);
        auto& owned = owned_limiters_[slot];
        if (owned != nullptr) {
            return *owned;
        }

        auto limiter = [slot]<size_t... Indices>(std::index_sequence<Indices...>) {
            using Factory = std::unique_ptr<Limiter> (*)();
            static constexpr std::array<Factory, sizeof...(Indices)> factories{
                [] { return std::make_unique<Limiter>(std::in_place_index<Indices>); }...
            };
            return factories[slot]();
        }(std::make_index_sequence<kOversamplingModeCount>{});
        std::visit([&]<typename LimiterType>(LimiterType& engine) {
            constexpr auto limiter_block_size = kMaximumOversampledBlockSize / LimiterType::kProcessingFactor;
            engine.prepare(sample_rate_, std::min(maximum_block_size_, limiter_block_size), maximum_channels_);
        }, *limiter);

        owned = std::move(limiter);
        ready_limiters_[slot].store(owned.get(), std::memory_order::seq_cst);
        to_update_.signal();
        return *owned;
    }

    void Controller::processActiveLimiter(std::span<float*> buffer, const size_t num_samples) {
        std::visit([&]<typename LimiterType>(LimiterType& limiter) {
            constexpr auto limiter_block_size = kMaximumOversampledBlockSize / LimiterType::kProcessingFactor;
            if (num_samples <= limiter_block_size) {
                limiter.process(buffer, num_samples);
                return;
            }
            const auto chunk = std::span<float*>{limiter_chunk_pointers_.data(), buffer.size()};
            for (size_t offset = 0; offset < num_samples; offset += limiter_block_size) {
                for (size_t channel = 0; channel < buffer.size(); ++channel) {
                    chunk[channel] = buffer[channel] + offset;
                }
                limiter.process(chunk, std::min(limiter_block_size, num_samples - offset));
            }
        }, *active_limiter_);
    }

    void Controller::handleAsyncUpdate() {
        {
            std::scoped_lock lock{prepare_mutex_};
            if (isPrepared()) {
                prepareRequestedLimiterLocked();
            }
        }
        publishLatency();
    }
}
