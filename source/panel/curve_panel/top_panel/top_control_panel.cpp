// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#include "top_control_panel.hpp"
#include "BinaryData.h"

namespace zlpanel {
    TopControlPanel::TopControlPanel(PluginProcessor& p, zlgui::UIState& base,
                                     const multilingual::TooltipHelper& tooltip_helper) :
        base_(base), label_laf_(base.gui),
        ceiling_label_("Ceiling", "Ceiling"),
        oversample_label_("Oversample", "Oversample"),
        ceiling_slider_("", base.gui,
                        tooltip_helper.getToolTipText(multilingual::kCeiling)),
        ceiling_attachment_(ceiling_slider_.getSlider(), p.parameters_, zlp::POutputCeiling::kID, updater_),
        oversample_box_(zlp::POversampling::kChoices, base.gui,
                        tooltip_helper.getToolTipText(multilingual::kOversampling)),
        oversample_attachment_(oversample_box_.getBox(), p.parameters_, zlp::POversampling::kID, updater_),
        true_peak_button_(base.gui,
                          juce::Drawable::createFromImageData(BinaryData::dline_tp_svg, BinaryData::dline_tp_svgSize),
                          true, tooltip_helper.getToolTipText(multilingual::kTruePeak)),
        true_peak_attachment_(true_peak_button_.getButton(), p.parameters_, zlp::PTruePeak::kID, updater_),
        delta_button_(base.gui,
                      juce::Drawable::createFromImageData(BinaryData::delta_svg, BinaryData::delta_svgSize),
                      true, tooltip_helper.getToolTipText(multilingual::kDelta)),
        delta_attachment_(delta_button_.getButton(), p.parameters_, zlp::PDelta::kID, updater_),
        bypass_button_(base.gui,
                       juce::Drawable::createFromImageData(BinaryData::bypass_svg, BinaryData::bypass_svgSize),
                       true, tooltip_helper.getToolTipText(multilingual::kBypass)),
        bypass_attachment_(bypass_button_.getButton(), p.parameters_, zlp::PBypass::kID, updater_),
        dither_setting_label_(p, base, tooltip_helper.getToolTipText(multilingual::kDitherOpen)) {
        label_laf_.setFontScale(1.5f);
        for (auto* label : {&ceiling_label_, &oversample_label_}) {
            label->setLookAndFeel(&label_laf_);
            label->setJustificationType(juce::Justification::centredRight);
            addAndMakeVisible(label);
        }
        for (auto* slider : {&ceiling_slider_}) {
            slider->setFontScale(1.5f);
            slider->setJustification(juce::Justification::centred);
            slider->getSlider().setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider->getSlider().setSliderSnapsToMousePosition(false);
            addAndMakeVisible(slider);
        }
        ceiling_slider_.setComponentID(zlp::POutputCeiling::kID);
        ceiling_slider_.setValueToText(zlgui::ValueToText{zlgui::ValueToText::KiloMode::k10K, {2, 2, 1, 0, 1, 0}});

        oversample_box_.getLAF().setAlignment(zlgui::combobox::Alignment::kRight);
        oversample_box_.setScrollEnabled(true);
        oversample_box_.getLAF().setFontScale(1.5f);
        addAndMakeVisible(oversample_box_);

        true_peak_button_.setImageAlpha(.5f, .75f, 1.f, 1.f);
        delta_button_.setImageAlpha(.5f, .75f, 1.f, 1.f);
        bypass_button_.setImageAlpha(1.f, 1.f, .5f, .75f);
        for (auto* button : {&true_peak_button_, &delta_button_, &bypass_button_}) {
            button->getButton().setClickingTogglesState(true);
            addAndMakeVisible(button);
        }

        addAndMakeVisible(dither_setting_label_);

        updater_.updateComponents();
    }

    void TopControlPanel::resized() {
        auto bound = getLocalBounds();
        const auto font_size = base_.gui.getFontSize();
        const auto padding = getPaddingSize(font_size);
        const auto button_width = getButtonSize(font_size);
        const auto label_width = juce::roundToInt(font_size * kSliderWidthScale * 1.25f);
        const auto value_width = juce::roundToInt(font_size * kSmallSliderWidthScale * .75f);

        bypass_button_.setBounds(bound.removeFromRight(button_width));
        bound.removeFromRight(padding);

        delta_button_.setBounds(bound.removeFromRight(button_width));
        delta_button_.getButton().setEdgeIndent(juce::roundToInt(font_size * .225f));
        bound.removeFromRight(padding);

        true_peak_button_.setBounds(bound.removeFromRight(button_width));
        bound.removeFromRight(padding);

        dither_setting_label_.setBounds(bound.removeFromRight(3 * button_width));
        bound.removeFromRight(padding);

        oversample_box_.setBounds(bound.removeFromRight(value_width - padding));
        bound.removeFromRight(padding);
        oversample_label_.setBounds(bound.removeFromRight(label_width));
        bound.removeFromRight(padding);

        ceiling_slider_.setBounds(bound.removeFromRight(value_width));
        bound.removeFromRight(padding);
        ceiling_label_.setBounds(bound.removeFromRight(getSliderWidth(font_size)));

        for (auto* slider : {&ceiling_slider_}) {
            slider->setMouseDragSensitivity(getSliderDraggingDistance(font_size));
        }
    }

    void TopControlPanel::repaintCallBackSlow() {
        dither_setting_label_.repaintCallBackSlow();
        updater_.updateComponents();
    }

    void TopControlPanel::lookAndFeelChanged() {
        using Kilo = zlgui::ValueToText::KiloMode;
        if (base_.gui.getValueStyle() == zlgui::ValueStyle::kNormal) {
            ceiling_slider_.setValueToText({Kilo::kNone, {2, 2, 0, 0, 0, 0}});
        } else {
            ceiling_slider_.setValueToText({Kilo::kNone, {1, 1, 0, 0, 0, 0}});
        }
        ceiling_slider_.visibilityChanged();
    }
}
