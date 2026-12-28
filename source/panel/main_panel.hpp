// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../state/ui_state.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include "../PluginProcessor.hpp"
#include "../gui/tooltip/tooltip_look_and_feel.hpp"
#include "../gui/tooltip/tooltip_window.hpp"
#include "helper/refresh_handler.hpp"
#include "multilingual/tooltip_helper.hpp"
#include "curve_panel/curve_panel.hpp"
#include "control_panel/control_panel.hpp"
#include "preset_browser/preset_browser.hpp"
#include "ui_setting_panel/ui_setting_panel.hpp"

namespace zlpanel {
    class MainPanel final : public juce::Component,
                            private juce::ValueTree::Listener {
    public:
        explicit MainPanel(PluginProcessor& processor, zlgui::UIState& base);

        ~MainPanel() override;

        void resized() override;

        void repaintCallBack(double time_stamp);

        ControlPanel& getControlPanel() {
            return control_panel_;
        }

        /**
         * @return the meter panel shared by the visual display and accessible controls
         */
        ValueDisplayPanel& getValueDisplayPanel() {
            return curve_panel_.getValueDisplayPanel();
        }

    private:
        zlgui::UIState& base_;
        multilingual::TooltipHelper tooltip_helper_;

        CurvePanel curve_panel_;
        ControlPanel control_panel_;
        PresetBrowser preset_browser_;
        UISettingPanel ui_setting_panel_;

        juce::Component tooltip_target_;
        zlgui::tooltip::TooltipLookAndFeel tooltip_laf_;
        zlgui::tooltip::TooltipWindow tooltip_window_;

        RefreshHandler refresh_handler_;
        double previous_time_stamp_{-1.0};

        void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property) override;
    };
}
