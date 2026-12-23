// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../../state/ui_state.hpp"

#include "../../../gui/button/click_button/click_button.hpp"
#include "logo_panel.hpp"
#include "top_control_panel.hpp"
#include "../../common/setting_label.hpp"
#include "../../helper/paint_left_shadow.hpp"

namespace zlpanel {
    class TopPanel final : public juce::Component {
    public:
        explicit TopPanel(PluginProcessor& p, zlgui::UIState& base,
                          const multilingual::TooltipHelper& tooltip_helper);

        void paint(juce::Graphics& g) override;

        void resized() override;

        int getIdealHeight() const;

        void repaintCallBackSlow();

        const DitherSettingLabel& getDitherSettingLabel() const {
            return top_control_panel_.getDitherSettingLabel();
        }

    private:
        zlgui::UIState& base_;
        LogoPanel logo_panel_;
        zlgui::button::ClickButton preset_button_;
        SettingLabel analyzer_label_;
        TopControlPanel top_control_panel_;
    };
}
