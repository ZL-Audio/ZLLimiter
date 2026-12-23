// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <span>
#include <tuple>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "../chore/thread/notifier.hpp"
#include "../dsp/analyzer/analyzer_base/analyzer_sender_base.hpp"
#include "../dsp/delay/integer_delay.hpp"
#include "../dsp/dither/dither.hpp"
#include "../dsp/dither/silence_gate.hpp"
#include "../dsp/gain/gain.hpp"
#include "../dsp/limiter/limiter.hpp"
#include "../dsp/vector/vector.hpp"
#include "zlp_definitions.hpp"

namespace zlp {
    class Controller final : private juce::AsyncUpdater {
    public:
        static constexpr size_t kAnalyzerPreStream = 0;
        static constexpr size_t kAnalyzerGainedPreStream = 1;
        static constexpr size_t kAnalyzerLimiterPostStream = 2;
        static constexpr size_t kAnalyzerPostStream = 3;
        static constexpr size_t kAnalyzerStreamNum = 4;

        explicit Controller(juce::AudioProcessor& processor);

        ~Controller() override;

        void prepare(double sample_rate, size_t max_num_samples);

        [[nodiscard]] bool isPrepared() const noexcept {
            return prepared_.load(std::memory_order::seq_cst);
        }

        void prepareLatencyForStoppedRestore();

        void reset();

        void process(std::span<float*> buffer, size_t num_samples, bool host_bypassed);

        auto& getMagAnalyzerSender() { return mag_analyzer_sender_; }

        void setAnalyzerEnabled(const bool enabled) {
            if (analyzer_enabled_.exchange(enabled, std::memory_order_acq_rel) != enabled) {
                analyzer_generation_.fetch_add(1, std::memory_order_release);
            }
        }

        [[nodiscard]] uint64_t getAnalyzerGeneration() const {
            return analyzer_generation_.load(std::memory_order_acquire);
        }

        [[nodiscard]] size_t getAnalyzerNumChannels() const {
            return analyzer_num_channels_.load(std::memory_order_acquire);
        }

        void setInputGain(const float db) {
            input_gain_db_.store(db, std::memory_order_relaxed);
            to_update_input_gain_.signal();
            to_update_.signal();
        }

        void setInputOutputLink(const bool enabled) {
            input_output_link_.store(enabled, std::memory_order_relaxed);
            to_update_input_output_link_.signal();
            to_update_.signal();
        }

        void setOutputCeiling(const float db) {
            output_ceiling_db_.store(db, std::memory_order_relaxed);
            to_update_output_ceiling_.signal();
            to_update_.signal();
        }

        void setBypassEnabled(const bool enabled) {
            bypass_parameter_.store(enabled, std::memory_order_relaxed);
            to_update_output_mode_.signal();
            to_update_.signal();
        }

        void setDeltaEnabled(const bool enabled) {
            delta_parameter_.store(enabled, std::memory_order_relaxed);
            to_update_output_mode_.signal();
            to_update_.signal();
        }

        void setTruePeakEnabled(const bool enabled) {
            true_peak_enabled_.store(enabled, std::memory_order_relaxed);
            to_update_true_peak_.signal();
            to_update_.signal();
        }

        void setOversamplingIndex(const int index) {
            oversampling_index_parameter_.store(index, std::memory_order_relaxed);
            to_update_oversampling_.signal();
            to_update_.signal();
        }

        void setLookahead(const float milliseconds) {
            lookahead_ms_.store(milliseconds, std::memory_order_relaxed);
            to_update_lookahead_.signal();
            to_update_.signal();
        }

        void setAttack(const float milliseconds) {
            attack_ms_.store(milliseconds, std::memory_order_relaxed);
            to_update_attack_.signal();
            to_update_.signal();
        }

        void setRelease(const float milliseconds) {
            release_ms_.store(milliseconds, std::memory_order_relaxed);
            to_update_release_.signal();
            to_update_.signal();
        }

        void setChannelDelta(const float db) {
            channel_delta_db_.store(db, std::memory_order_relaxed);
            to_update_channel_delta_.signal();
            to_update_.signal();
        }

        void setRecoveryMilliseconds(const float milliseconds) {
            recovery_ms_.store(milliseconds, std::memory_order_relaxed);
            to_update_recovery_.signal();
            to_update_.signal();
        }

        void setDitherModeIndex(const int index) {
            dither_mode_index_.store(index, std::memory_order_relaxed);
            to_update_dither_.signal();
            to_update_.signal();
        }

        void setDitherBitDepthIndex(const int index) {
            dither_bit_depth_index_.store(index, std::memory_order_relaxed);
            to_update_dither_.signal();
            to_update_.signal();
        }

    private:
        juce::AudioProcessor& p_ref_;
        zldsp::analyzer::AnalyzerSenderBase<float, kAnalyzerStreamNum> mag_analyzer_sender_;
        std::atomic<bool> analyzer_enabled_{false};
        std::atomic<uint64_t> analyzer_generation_{0};
        std::atomic<size_t> analyzer_num_channels_{0};

        using Limiter1x = zldsp::limiter::Limiter<float, 0>;
        using Limiter2x = zldsp::limiter::Limiter<float, 1>;
        using Limiter4x = zldsp::limiter::Limiter<float, 2>;
        using Limiter8x = zldsp::limiter::Limiter<float, 3>;
        using Limiter16x = zldsp::limiter::Limiter<float, 4>;
        using Limiter32x = zldsp::limiter::Limiter<float, 5>;
        using LimiterTuple = std::tuple<Limiter1x, Limiter2x, Limiter4x, Limiter8x, Limiter16x, Limiter32x>;
        static constexpr size_t kOversamplingModeCount = std::tuple_size_v<LimiterTuple>;
        static constexpr size_t kMaximumOversampledBlockSize = 512;

        LimiterTuple limiters_{};
        std::array<size_t, kOversamplingModeCount> limiter_latencies_{};
        std::vector<float*> limiter_chunk_pointers_{};
        zldsp::gain::Gain<float> input_gain_{};
        zldsp::gain::Gain<float> output_gain_{};
        zldsp::dither::Dither<float> dither_{};
        zldsp::dither::SilenceGate dither_gate_{};
        std::vector<double> dither_envelope_{};
        zldsp::delay::IntegerDelay<float> dry_delay_{};
        std::vector<zldsp::vector::aligned_vector<float>> dry_buffers_{};
        std::vector<float*> dry_pointers_{};
        zldsp::delay::IntegerDelay<float> gained_delay_{};
        std::vector<zldsp::vector::aligned_vector<float>> gained_buffers_{};
        std::vector<float*> gained_pointers_{};
        std::vector<zldsp::vector::aligned_vector<float>> limited_buffers_{};
        std::vector<float*> limited_pointers_{};
        bool gained_delay_needs_reset_{true};
        bool gained_delay_needs_warmup_{false};
        size_t gained_delay_fill_remaining_{0};

        zlchore::thread::Notifier to_update_{true};
        zlchore::thread::Notifier to_update_input_gain_{true};
        zlchore::thread::Notifier to_update_input_output_link_{true};
        zlchore::thread::Notifier to_update_output_ceiling_{true};
        zlchore::thread::Notifier to_update_output_mode_{true};
        zlchore::thread::Notifier to_update_true_peak_{true};
        zlchore::thread::Notifier to_update_oversampling_{true};
        zlchore::thread::Notifier to_update_lookahead_{true};
        zlchore::thread::Notifier to_update_attack_{true};
        zlchore::thread::Notifier to_update_release_{true};
        zlchore::thread::Notifier to_update_channel_delta_{true};
        zlchore::thread::Notifier to_update_recovery_{true};
        zlchore::thread::Notifier to_update_dither_{true};

        std::atomic<float> input_gain_db_{PInputGain::kDefaultV};
        std::atomic<bool> input_output_link_{PInputOutputLink::kDefaultI > 0};
        std::atomic<float> output_ceiling_db_{POutputCeiling::kDefaultV};
        std::atomic<bool> bypass_parameter_{PBypass::kDefaultV};
        std::atomic<bool> delta_parameter_{PDelta::kDefaultV};
        std::atomic<bool> true_peak_enabled_{PTruePeak::kDefaultV};
        std::atomic<int> oversampling_index_parameter_{POversampling::kDefaultI};
        std::atomic<float> lookahead_ms_{PLookahead::kDefaultV};
        std::atomic<float> attack_ms_{PAttack::kDefaultV};
        std::atomic<float> release_ms_{PRelease::kDefaultV};
        std::atomic<float> channel_delta_db_{PChannelDelta::kDefaultV};
        std::atomic<float> recovery_ms_{PRecovery::kDefaultV};
        std::atomic<int> dither_mode_index_{PDitherMode::kDefaultI};
        std::atomic<int> dither_bit_depth_index_{PDitherBitDepth::kDefaultI};

        double sample_rate_{48000.0};
        std::atomic<bool> prepared_{false};
        std::mutex prepare_mutex_{};
        bool bypass_enabled_{PBypass::kDefaultV};
        bool delta_enabled_{PDelta::kDefaultV};
        size_t oversampling_index_{kOversamplingModeCount};
        enum class LatencyPublishState { kIdle, kPublishing, kPending };
        std::atomic<LatencyPublishState> latency_publish_state_{LatencyPublishState::kIdle};
        std::atomic<int> latency_samples_{0};

        void prepareProcessing(double sample_rate, size_t maximum_block_size, size_t maximum_channels);

        void resetProcessing();

        void signalParameterUpdates();

        void prepareBuffer();

        void prepareLimiters(double sample_rate, size_t maximum_block_size, size_t maximum_channels);

        [[nodiscard]] size_t getRequestedOversamplingIndex() const;

        void resetActiveLimiter();

        void processActiveLimiter(std::span<float*> buffer, size_t num_samples);

        bool updateLatency(size_t oversampling_index);

        void publishLatency();

        void handleAsyncUpdate() override;
    };
}
