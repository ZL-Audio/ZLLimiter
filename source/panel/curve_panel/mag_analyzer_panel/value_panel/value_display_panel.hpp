// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../../../state/ui_state.hpp"

#include <array>
#include <atomic>
#include <limits>
#include <cstdio>
#include <string>

#include "../../../../PluginProcessor.hpp"
#include "../../../../chore/thread/notifier.hpp"
#include "../../../../chore/thread/tri_buffer.hpp"
#include "../../../../dsp/analyzer/analyzer_base/fifo_transfer_buffer.hpp"
#include "../../../../dsp/analyzer/mag_analyzer/magnitude_receiver.hpp"
#include "../../../../dsp/analyzer/value_analyzer/loudness_receiver.hpp"
#include "../../../../dsp/analyzer/value_analyzer/stereo_statistics_receiver.hpp"
#include "../../../helper/atomic_bound.hpp"
#include "../../../multilingual/tooltip_helper.hpp"
#include "../../mag_db_range.hpp"

namespace zlpanel {
    /**
     * published measurements for display and speech, with NaN for unavailable values
     * @note peak uses dBTP, loudness uses LUFS and loudness range uses LU
     */
    struct MeterSnapshot {
        float true_peak, correlation, average_correlation;
        float momentary, max_momentary, short_term, max_short_term;
        float loudness_range, integrated;
        bool is_lra_provisional;
    };

    class ValueDisplayPanel final : public juce::Component {
    public:
        explicit ValueDisplayPanel(PluginProcessor& p, zlgui::UIState& base,
                                   const multilingual::TooltipHelper& tooltip_helper);

        void prepare(double sample_rate, size_t num_channels);

        void reset();

        void run(zldsp::analyzer::FIFOTransferBuffer<zlp::Controller::kAnalyzerStreamNum>& transfer_buffer,
                 size_t consumer_id, const MagDBRange& db_range, bool measure_values = true);

        void paint(juce::Graphics& g) override;

        void resized() override;

        void repaintCallBackSlow(const std::array<bool, 6>& value_on, bool to_repaint);

        /**
         * @return the latest published values, including readings hidden in the numeric display
         * @note fields are read independently and can come from adjacent analyzer updates
         */
        [[nodiscard]] MeterSnapshot getMeterSnapshot() const;

        /**
         * @param value a finite meter reading
         * @return the display text without units, at the precision used for speech
         */
        static std::string formatValue(float value);

        /**
         * ask the analyzer to clear the held maximum true peak
         */
        void requestPeakReset() { peak_reset_requested_.signal(); }

        /**
         * ask the analyzer to reset both instantaneous and average correlation
         */
        void requestCorrelationReset() { correlation_reset_requested_.signal(); }

        /**
         * ask the analyzer to clear all loudness readings, maxima and histogram history
         */
        void requestLoudnessReset() { loudness_reset_requested_.signal(); }

    private:
        enum ValueIdx : size_t {
            kTruePeak, kCorrelation, kMomentary, kShortTerm, kLoudnessRange, kIntegrated,
            kAverageCorrelation, kMaxMomentary, kMaxShortTerm, kNumValues
        };

        static constexpr float kUnavailable = std::numeric_limits<float>::quiet_NaN();
        static constexpr size_t kHistogramBins = 108;

        zlgui::UIState& base_;
        std::atomic<float>& histogram_on_ref_;
        zldsp::analyzer::MagnitudeReceiver magnitude_receiver_;
        zldsp::analyzer::LoudnessReceiver loudness_receiver_;
        zldsp::analyzer::StereoStatisticsReceiver stereo_statistics_receiver_;
        float peak_hold_db_{-240.f};
        float max_short_term_{kUnavailable}, max_momentary_{kUnavailable};
        double weighted_correlation_sum_{0.0}, correlation_weight_sum_{0.0};
        zlchore::thread::Notifier peak_reset_requested_, correlation_reset_requested_, loudness_reset_requested_;

        std::array<std::atomic<float>, kNumValues> values_{};
        std::atomic<bool> is_lra_provisional_{true};

        std::array<double, kHistogramBins> histogram_{};
        double histogram_max_{0.0};
        MagDBRange histogram_db_range_{0.f, 0.f};
        AtomicBound<float> pending_histogram_bound_;
        juce::Rectangle<float> histogram_bound_;
        zlchore::thread::TriBuffer<juce::Path> histogram_path_;
        bool histogram_dirty_{true};

        int callback_counts_{0};

        std::array<bool, 6> value_on_{true, true, true, true, true, true};
        bool histogram_on_{zlstate::PValueHistogramON::kDefaultV};

        void addToHistogram(float momentary);

        void updateHistogramPath();

        void resetPeak();

        void resetCorrelation();

        void resetLoudness();

        /**
         * apply pending reset requests on the analyzer thread
         */
        void checkResetRequests();

        class ValueLabel final : public juce::Component,
                                 public juce::SettableTooltipClient {
        public:
            explicit ValueLabel(zlchore::thread::Notifier& reset_requested, const juce::String tooltip = "") :
                reset_requested_(reset_requested) {
                SettableTooltipClient::setTooltip(tooltip);
            }

        private:
            zlchore::thread::Notifier& reset_requested_;

            void mouseDoubleClick(const juce::MouseEvent&) override {
                reset_requested_.signal();
            }
        };

        std::array<ValueLabel, 6> value_labels_;
    };
}
