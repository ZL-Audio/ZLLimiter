// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <atomic>
#include <optional>

#include <juce_audio_processors/juce_audio_processors.h>

#include "zlp/zlp.hpp"
#include "state/state.hpp"
#include "chore/thread/notifier.hpp"

class PluginProcessor final : public juce::AudioProcessor {
public:
    zlstate::DummyProcessor dummy_processor_;
    juce::AudioProcessorValueTreeState parameters_;
    juce::AudioProcessorValueTreeState parameters_NA_;

    PluginProcessor();

    ~PluginProcessor() override;

    void prepareToPlay(double sample_rate, int samples_per_block) override;

    void releaseResources() override;

    void reset() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processorLayoutsChanged() override;

    [[nodiscard]] bool isMainInputMono() const {
        return channel_layout_.load(std::memory_order::relaxed) == kMain1;
    }

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;

    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;

    bool producesMidi() const override;

    bool isMidiEffect() const override;

    double getTailLengthSeconds() const override;

    int getNumPrograms() override;

    int getCurrentProgram() override;

    void setCurrentProgram(int index) override;

    const juce::String getProgramName(int index) override;

    void changeProgramName(int index, const juce::String& new_name) override;

    void getStateInformation(juce::MemoryBlock& dest_data) override;

    void setStateInformation(const void* data, int size_in_bytes) override;

    bool supportsDoublePrecisionProcessing() const override { return false; }

    zlp::Controller& getController() {
        return controller_;
    }

    double getAtomicSampleRate() const {
        return sample_rate_.load(std::memory_order::relaxed);
    }

    zlchore::thread::Notifier& getValueResetNotifier() {
        return value_reset_requested_;
    }

    bool isValueMeasurementActive() const {
        return value_measurement_active_.load(std::memory_order::acquire);
    }

private:
    static constexpr size_t kMaxChunkSize = 1024;

    zlp::Controller controller_;
    zlp::LimiterAttach limiter_attach_;

    std::atomic<double> sample_rate_{48000.0};
    std::atomic<bool> has_processed_{false};

    enum ChannelLayout {
        kMain1, kMain2, kInvalid
    };

    std::atomic<ChannelLayout> channel_layout_{kMain2};

    bool update_channel_layout_per_call_{false};

    zlchore::thread::Notifier value_reset_requested_;
    std::atomic<bool> value_measurement_active_{true};
    bool value_free_running_{true};
    std::optional<int64_t> expected_playhead_sample_;

    void updateValueTransport(int num_samples);

    void processBlockInternal(juce::AudioBuffer<float>& buffer, bool bypass);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};
