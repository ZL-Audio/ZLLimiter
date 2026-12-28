// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../state/ui_state.hpp"

#include "mag_analyzer_panel/peak_panel/peak_panel.hpp"
#include "mag_analyzer_panel/meter_panel/meter_panel.hpp"
#include "mag_analyzer_panel/value_panel/value_panel.hpp"
#include "analyzer_setting_panel/analyzer_setting_panel.hpp"
#include "dither_setting_panel/dither_setting_panel.hpp"
#include "value_setting_panel/value_setting_panel.hpp"
#include "top_panel/top_panel.hpp"
#include "gain_panel/gain_panel.hpp"

#include "../multilingual/tooltip_helper.hpp"

namespace zlpanel {
    class CurvePanel final : public juce::Component, private juce::Thread {
    public:
        CurvePanel(PluginProcessor& p, zlgui::UIState& base,
                   const multilingual::TooltipHelper& tooltip_helper);

        ~CurvePanel() override;

        void paint(juce::Graphics& g) override;

        void paintOverChildren(juce::Graphics& g) override;

        void resized() override;

        void repaintCallBack(double time_stamp, double actual_refresh_rate);

        void repaintCallBackSlow();

        /**
         * @return the meter panel shared by the visual display and accessible controls
         */
        ValueDisplayPanel& getValueDisplayPanel() {
            return value_panel_.getDisplayPanel();
        }

    private:
        PluginProcessor& p_ref_;
        zlgui::UIState& base_;
        std::atomic<float>& min_db_ref_;
        std::atomic<float>& is_meter_on_ref_;
        std::atomic<float>& is_value_on_ref_;
        bool is_meter_on_{true};
        bool is_value_on_{false};

        TopPanel top_panel_;
        PeakPanel peak_panel_;
        MeterPanel meter_panel_;
        ValuePanel value_panel_;
        GainPanel gain_panel_;
        AnalyzerSettingPanel analyzer_setting_panel_;
        DitherSettingPanel dither_setting_panel_;
        ValueSettingPanel value_setting_panel_;
        zldsp::analyzer::FIFOTransferBuffer<zlp::Controller::kAnalyzerStreamNum> transfer_buffer_;
        size_t peak_consumer_, meter_consumer_, value_consumer_;
        uint64_t generation_{std::numeric_limits<uint64_t>::max()};
        std::atomic<double> next_stamp_{kUnsetHistoryTimeStamp};
        std::atomic<double> actual_refresh_rate_{1.0};

        void run() override;

        void mouseDown(const juce::MouseEvent& event) override;

        void updateBounds();
    };
}
