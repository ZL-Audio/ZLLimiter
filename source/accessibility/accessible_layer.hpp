// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <memory>
#include <vector>

#include "../gui/attachment/component_updater.hpp"
#include "accessible_meter_group.hpp"
#include "accessible_slider.hpp"
#include "accessible_widgets.hpp"

class PluginProcessor;

namespace zlaccessibility {
    /**
     * suppress painting of the keyboard controls over the main panel
     */
    class NoPaintLookAndFeel final : public juce::LookAndFeel_V4 {
    public:
        NoPaintLookAndFeel() {
            setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
            setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        }

        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override {
        }

        void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                              juce::Slider::SliderStyle, juce::Slider&) override {
        }

        void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override {
        }

        void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override {
        }

        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override {
        }

        void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override {
        }

        void drawLabel(juce::Graphics&, juce::Label&) override {
        }

        void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool,
                           bool) override {
        }
    };

    /**
     * expose the editor controls to the keyboard and screen readers
     * while the main panel handles painting and mouse input
     */
    class AccessibleLayer final : public AccessibleGroup,
                                  private juce::FocusChangeListener {
    public:
        /**
         * connect the control groups to the editor and processor
         * @param p the processor that owns the parameters
         * @param overlay_host the sibling component for focus feedback and text entry
         * @param panel the source of published meter readings and reset requests
         */
        AccessibleLayer(PluginProcessor& p, AccessibleOverlayHost& overlay_host, zlpanel::ValueDisplayPanel& panel);

        ~AccessibleLayer() override;

        /**
         * refresh control values, stereo availability and the focus banner on the message thread
         */
        void syncFromState();

        /**
         * enter the layer from the editor or host with Tab or Shift+Tab
         * @param move_to_first true for the first control, false for the last
         * @return true if the layer requested keyboard focus for that control
         */
        bool focusBoundaryControl(bool move_to_first);

    private:
        PluginProcessor& p_ref_;
        AccessibleOverlayHost& overlay_host_;

        NoPaintLookAndFeel no_paint_laf_;
        zlgui::attachment::ComponentUpdater updater_;

        AccessibleGroup main_group_{"Main Controls"};
        AccessibleGroup output_group_{"Output and Monitoring"};
        AccessibleMeterGroup meter_group_;

        AccessibleSlider input_gain_slider_{"Input Gain", zlpanel::value_format::kInputGain, UnitKind::kDecibels};
        AccessibleComboBox link_box_;
        AccessibleSlider lookahead_slider_{"Main Lookahead", zlpanel::value_format::kLookahead, UnitKind::kMilliseconds};
        AccessibleSlider recovery_slider_{"Main Recovery", zlpanel::value_format::kRecovery, UnitKind::kMilliseconds};
        AccessibleSlider attack_slider_{"Support Attack", zlpanel::value_format::kAttack, UnitKind::kMilliseconds};
        AccessibleSlider release_slider_{"Support Release", zlpanel::value_format::kRelease, UnitKind::kMilliseconds};
        AccessibleSlider stereo_delta_slider_{"Stereo Delta", zlpanel::value_format::kStereoDelta, UnitKind::kDecibels};

        AccessibleSlider ceiling_slider_{"Output Ceiling", zlpanel::value_format::kOutputCeiling, UnitKind::kDecibels};
        AccessibleComboBox oversampling_box_;
        AccessibleComboBox dither_mode_box_;
        AccessibleComboBox dither_bit_depth_box_;
        AccessibleToggleButton true_peak_button_;
        AccessibleToggleButton delta_button_;
        AccessibleToggleButton bypass_button_;

        // destroy attachments before their controls
        std::vector<std::unique_ptr<zlgui::attachment::ComponentAttachment>> attachments_;

        /**
         * display the focused control and its current value
         * @param focused the keyboard focus owner, or nullptr to clear the banner
         */
        void updateFocusBanner(juce::Component* focused);

        void globalFocusChanged(juce::Component* focused_component) override;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AccessibleLayer)
    };
}
