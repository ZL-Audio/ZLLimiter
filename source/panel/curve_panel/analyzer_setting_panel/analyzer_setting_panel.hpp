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

#include "../../../PluginProcessor.hpp"
#include "../../../gui/attachment/button_attachment.hpp"
#include "../../../gui/attachment/combobox_attachment.hpp"
#include "../../../gui/attachment/component_updater.hpp"
#include "../../../gui/button/click_button/click_button.hpp"
#include "../../../gui/button/click_text_button/click_text_button.hpp"
#include "../../../gui/combobox/compact_combobox/compact_combobox.hpp"
#include "../../common/panel_background.hpp"
#include "../../multilingual/tooltip_helper.hpp"

namespace zlpanel {
    class AnalyzerSettingPanel final : public juce::Component, private juce::ValueTree::Listener {
    public:
        AnalyzerSettingPanel(PluginProcessor& p, zlgui::UIState& base,
                             const multilingual::TooltipHelper& tooltip_helper);

        ~AnalyzerSettingPanel() override;

        void resized() override;

        int getIdealWidth() const;

        int getIdealHeight() const;

        void repaintCallBackSlow();

    private:
        zlgui::UIState& base_;
        zlgui::attachment::ComponentUpdater updater_;
        PanelBackground background_;
        std::array<zlgui::combobox::CompactCombobox, 4> boxes_;
        std::array<std::unique_ptr<zlgui::attachment::ComboBoxAttachment<true>>, 4> box_attachments_;

        std::array<zlgui::button::ClickTextButton, 3> click_buttons_;
        std::array<std::unique_ptr<zlgui::attachment::ButtonAttachment<true>>, 3> click_button_attachments_;

        std::array<zlgui::button::ClickButton, 2> buttons_;
        std::array<std::unique_ptr<zlgui::attachment::ButtonAttachment<true>>, 2> button_attachments_;


        void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property) override;
    };
}
