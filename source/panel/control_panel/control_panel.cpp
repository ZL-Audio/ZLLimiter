// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#include "control_panel.hpp"

#include "../helper/panel_constants.hpp"

namespace zlpanel {
    ControlPanel::ControlPanel(PluginProcessor& p, zlgui::UIState& base,
                               const multilingual::TooltipHelper& tooltip_helper) :
        p_ref_(p), base_(base), background_(base, .5f), label_laf_(base.gui),
        top_labels_{
            juce::Label{"", "Main"},
            juce::Label{"", "Support"},
            juce::Label{"", "Stereo"},
        },
        labels_{
            juce::Label{"", "Lookahead"},
            juce::Label{"", "Recovery"},
            juce::Label{"", "Attack"},
            juce::Label{"", "Release"},
            juce::Label{"", "Delta"}
        },
        sliders_{
            Rotary("", base.gui,
                   tooltip_helper.getToolTipText(multilingual::kLookahead), 1.25f),
            Rotary("", base.gui,
                   tooltip_helper.getToolTipText(multilingual::kRecovery), 1.25f),
            Rotary("", base.gui,
                   tooltip_helper.getToolTipText(multilingual::kAttack), 1.25f),
            Rotary("", base.gui,
                   tooltip_helper.getToolTipText(multilingual::kRelease), 1.25f),
            Rotary("", base.gui,
                   tooltip_helper.getToolTipText(multilingual::kStereoDelta), 1.25f)
        } {
        background_.setBufferedToImage(true);
        addAndMakeVisible(background_);

        label_laf_.setFontScale(1.5f);
        label_laf_.setMaximumNumberOfLines(2);
        const std::array ids{zlp::PLookahead::kID, zlp::PRecovery::kID, zlp::PAttack::kID,
                             zlp::PRelease::kID, zlp::PChannelDelta::kID};

        for (auto& label : top_labels_) {
            label.setLookAndFeel(&label_laf_);
            label.setJustificationType(juce::Justification::centred);
            label.setBorderSize(juce::BorderSize<int>{0});
            label.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(label);
        }
        for (auto& label : labels_) {
            label.setLookAndFeel(&label_laf_);
            label.setJustificationType(juce::Justification::centred);
            label.setBorderSize(juce::BorderSize<int>{0});
            label.setInterceptsMouseClicks(false, false);
            addAndMakeVisible(label);
        }

        for (size_t i = 0; i < sliders_.size(); ++i) {
            sliders_[i].setComponentID(ids[i]);
            attachments_[i] = std::make_unique<zlgui::attachment::SliderAttachment<true>>(
                sliders_[i].getSlider1(), p.parameters_, ids[i], updater_);
            addAndMakeVisible(sliders_[i]);
        }

        setInterceptsMouseClicks(false, true);
        lookAndFeelChanged();
        repaintCallBackSlow();
    }

    void ControlPanel::lookAndFeelChanged() {
        using Kilo = zlgui::ValueToText::KiloMode;
        auto& [lookahead, recovery, attack, release, delta] = sliders_;

        if (base_.gui.getValueStyle() == zlgui::ValueStyle::kNormal) {
            lookahead.setValueToText({Kilo::kNone, {2, 2, 0, 0, 0, 0}});
            recovery.setValueToText({Kilo::kNone, {2, 2, 1, 0, 0, 0}});
            attack.setValueToText({Kilo::k10K, {2, 2, 1, 0, 0, 0}});
            release.setValueToText({Kilo::k10K, {2, 2, 1, 0, 0, 0}});
            delta.setValueToText({Kilo::kNone, {2, 2, 0, 0, 0, 0}});
        } else {
            lookahead.setValueToText({Kilo::kNone, {1, 1, 0, 0, 0, 0}});
            recovery.setValueToText({Kilo::kNone, {1, 1, 0, 0, 0, 0}});
            attack.setValueToText({Kilo::k10K, {1, 1, 0, 0, 0, 0}});
            release.setValueToText({Kilo::k10K, {1, 1, 0, 0, 0, 0}});
            delta.setValueToText({Kilo::kNone, {1, 1, 0, 0, 0, 0}});
        }

        for (auto& slider : sliders_) {
            slider.visibilityChanged();
        }
    }

    int ControlPanel::getIdealWidth() const {
        const auto font_size = base_.gui.getFontSize();
        const auto padding = getPaddingSize(font_size);
        const auto slider_width = getSliderWidth(font_size);

        return 5 * slider_width + 12 * padding;
    }

    int ControlPanel::getIdealHeight() const {
        return getControlPanelHeight(base_.gui.getFontSize());
    }

    void ControlPanel::resized() {
        const auto font_size = base_.gui.getFontSize();
        const auto padding = getPaddingSize(font_size);
        auto bound = getLocalBounds();
        background_.setBounds(bound);
        bound.reduce(2 * padding, padding);

        const auto width = getSliderWidth(font_size);
        {
            auto top_label_bound = bound.removeFromTop(getButtonSize(font_size));
            top_labels_[0].setBounds(top_label_bound.removeFromLeft(2 * width + padding));
            top_label_bound.removeFromLeft(3 * padding);
            top_labels_[1].setBounds(top_label_bound.removeFromLeft(2 * width + padding));
            top_label_bound.removeFromLeft(3 * padding);
            top_labels_[2].setBounds(top_label_bound.removeFromLeft(width));
        }
        auto label_bound = bound.removeFromTop(getButtonSize(font_size));
        for (size_t i = 0; i < sliders_.size(); ++i) {
            const auto cell = bound.removeFromLeft(width);
            labels_[i].setBounds(label_bound.removeFromLeft(width));
            sliders_[i].setBounds(cell);
            sliders_[i].setMouseDragSensitivity(getSliderDraggingDistance(font_size));
            const auto l_padding = (i == 1 || i == 3) ? 3 * padding : padding;
            bound.removeFromLeft(l_padding);
            label_bound.removeFromLeft(l_padding);
        }
    }

    void ControlPanel::repaintCallBackSlow() {
        const auto stereo = !p_ref_.isMainInputMono();
        auto& channel_delta = sliders_.back();
        if (channel_delta.isEnabled() != stereo) {
            channel_delta.setEnabled(stereo);
            channel_delta.setEditable(stereo);
            labels_.back().setAlpha(stereo ? 1.f : .5f);
            top_labels_.back().setAlpha(stereo ? 1.f : .5f);
        }
        updater_.updateComponents();
    }
}
