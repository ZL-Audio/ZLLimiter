// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.


#include "gain_footer_panel.hpp"

#include "../../helper/panel_constants.hpp"
#include "../../helper/paint_left_shadow.hpp"
#include "../../helper/combobox_helper.hpp"

namespace zlpanel {
    GainFooterPanel::GainFooterPanel(PluginProcessor& p, zlgui::UIState& base,
                                     const multilingual::TooltipHelper& tooltip_helper) :
        base_(base), updater_(),
        link_box_(zlp::PInputOutputLink::kChoices, base.gui,
                  tooltip_helper.getToolTipText(multilingual::kInOutLinkType)),
        link_attach_(link_box_.getBox(), p.parameters_, zlp::PInputOutputLink::kID, updater_),
        input_slider_("", base.gui,
                      tooltip_helper.getToolTipText(multilingual::kInputGain)),
        input_attach_(input_slider_.getSlider(), p.parameters_, zlp::PInputGain::kID, updater_) {
        const auto box_alignment = combobox_helper::getAlignment(base_.gui.getComboboxAlignment());
        link_box_.getLAF().setItemAlignment(box_alignment);
        addAndMakeVisible(link_box_);
        input_slider_.setComponentID(zlp::PInputGain::kID);
        input_slider_.setValueToText(zlgui::ValueToText{zlgui::ValueToText::KiloMode::k10K, {2, 2, 1, 0, 1, 0}});
        input_slider_.getSlider().setDraggingEnabled(false);
        addAndMakeVisible(input_slider_);
        updater_.updateComponents();
    }

    void GainFooterPanel::paint(juce::Graphics& g) {
        const auto bound = getLocalBounds().toFloat();
        paintLeftShadow(g, bound, base_.gui.getBackgroundColour());
    }

    int GainFooterPanel::getIdealHeight() const {
        const auto font_size = base_.gui.getFontSize();
        const auto button_height = getButtonSize(font_size);
        const auto padding = getPaddingSize(font_size);
        return 2 * button_height + padding;
    }

    void GainFooterPanel::resized() {
        const auto font_size = base_.gui.getFontSize();
        const auto button_height = getButtonSize(font_size);
        const auto padding = getPaddingSize(font_size);

        auto bound = getLocalBounds();
        bound.removeFromLeft(padding);
        bound.removeFromRight(padding);
        link_box_.setBounds(bound.removeFromTop(button_height));
        input_slider_.setBounds(bound.removeFromBottom(button_height));
    }

    void GainFooterPanel::repaintCallBackSlow() {
        updater_.updateComponents();
    }

    void GainFooterPanel::lookAndFeelChanged() {
        using Kilo = zlgui::ValueToText::KiloMode;
        if (base_.gui.getValueStyle() == zlgui::ValueStyle::kNormal) {
            input_slider_.setValueToText({Kilo::kNone, {2, 2, 0, 0, 0, 0}});
        } else {
            input_slider_.setValueToText({Kilo::kNone, {1, 1, 0, 0, 0, 0}});
        }
        input_slider_.visibilityChanged();
    }
}
