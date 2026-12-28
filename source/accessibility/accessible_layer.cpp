// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY

#include "accessible_layer.hpp"

#include <utility>

#include "../PluginProcessor.hpp"
#include "../gui/attachment/button_attachment.hpp"
#include "../gui/attachment/combobox_attachment.hpp"
#include "../gui/attachment/slider_attachment.hpp"
#include "accessible_overlay_host.hpp"
#include "accessible_value.hpp"

namespace zlaccessibility {
#if JUCE_WINDOWS
    namespace {
        /**
         * @return true if the editor or its text overlay owns keyboard focus
         */
        bool hasEditorFocus(const AccessibleLayer& layer) {
            const auto* editor = layer.getParentComponent();
            return layer.isShowing() && editor != nullptr && editor->hasKeyboardFocus(true);
        }
    }
#endif

    void announce(juce::Component& source, const juce::String& message,
                  const juce::AccessibilityHandler::AnnouncementPriority priority, std::function<bool()> is_current) {
        // use the layer in case the source disappears before delivery
        auto* layer = dynamic_cast<AccessibleLayer*>(&source);
        if (layer == nullptr) {
            layer = source.findParentComponentOfClass<AccessibleLayer>();
        }
        if (layer == nullptr) {
            return;
        }

        const auto deliver = [message, priority, check = std::move(is_current)](AccessibleLayer& target) {
            if (check && !check()) {
                return;
            }
            if (auto* handler = target.getAccessibilityHandler()) {
                handler->announce(message, priority);
            }
        };
#if JUCE_WINDOWS
        if (hasEditorFocus(*layer)) {
            juce::MessageManager::callAsync([safe = juce::Component::SafePointer<AccessibleLayer>(layer), deliver]() {
                if (safe != nullptr && hasEditorFocus(*safe)) {
                    deliver(*safe);
                }
            });
        }
#else
        deliver(*layer);
#endif
    }

    AccessibleLayer::AccessibleLayer(PluginProcessor& p, AccessibleOverlayHost& overlay_host,
                                     zlpanel::ValueDisplayPanel& panel)
        : AccessibleGroup("ZL Limiter"),
          p_ref_(p),
          overlay_host_(overlay_host),
          meter_group_(panel) {
        setLookAndFeel(&no_paint_laf_);

        const auto add_slider = [&](AccessibleGroup& group, AccessibleSlider& slider, const char* id) {
            slider.setOverlayHost(&overlay_host_);
            group.addAndMakeVisible(slider);
            attachments_.push_back(std::make_unique<zlgui::attachment::SliderAttachment<true>>(
                slider, p.parameters_, id, updater_));
        };
        const auto add_box = [&](AccessibleGroup& group, AccessibleComboBox& box, const juce::String& title,
                                 const char* id, const juce::StringArray& choices) {
            setupComboBox(box, title, choices, group);
            attachments_.push_back(std::make_unique<zlgui::attachment::ComboBoxAttachment<true>>(
                box, p.parameters_, id, updater_));
        };
        const auto add_toggle = [&](AccessibleToggleButton& button, const juce::String& title, const char* id) {
            setupToggle(button, title, output_group_);
            attachments_.push_back(std::make_unique<zlgui::attachment::ButtonAttachment<true>>(
                button, p.parameters_, id, updater_));
        };

        add_slider(main_group_, input_gain_slider_, zlp::PInputGain::kID);
        add_box(main_group_, link_box_, "Input/Output Link", zlp::PInputOutputLink::kID,
                zlp::PInputOutputLink::kChoices);
        add_slider(main_group_, lookahead_slider_, zlp::PLookahead::kID);
        add_slider(main_group_, recovery_slider_, zlp::PRecovery::kID);
        add_slider(main_group_, attack_slider_, zlp::PAttack::kID);
        add_slider(main_group_, release_slider_, zlp::PRelease::kID);
        add_slider(main_group_, stereo_delta_slider_, zlp::PChannelDelta::kID);
        addAndMakeVisible(main_group_);

        add_slider(output_group_, ceiling_slider_, zlp::POutputCeiling::kID);
        add_box(output_group_, oversampling_box_, "Oversampling", zlp::POversampling::kID, zlp::POversampling::kChoices);
        add_box(output_group_, dither_mode_box_, "Dither Mode", zlp::PDitherMode::kID, zlp::PDitherMode::kChoices);
        add_box(output_group_, dither_bit_depth_box_, "Dither Bit Depth", zlp::PDitherBitDepth::kID,
                zlp::PDitherBitDepth::kChoices);
        add_toggle(true_peak_button_, "True Peak Limiting", zlp::PTruePeak::kID);
        add_toggle(delta_button_, "Delta Audition", zlp::PDelta::kID);
        add_toggle(bypass_button_, "Plugin Bypass", zlp::PBypass::kID);
        addAndMakeVisible(output_group_);
        addAndMakeVisible(meter_group_);

        juce::Desktop::getInstance().addFocusChangeListener(this);
        syncFromState();
    }

    AccessibleLayer::~AccessibleLayer() {
        juce::Desktop::getInstance().removeFocusChangeListener(this);
        overlay_host_.setFocusBannerText({});
        setLookAndFeel(nullptr);
    }

    void AccessibleLayer::syncFromState() {
        updater_.updateComponents();

        const auto stereo = !p_ref_.isMainInputMono();
        if (stereo_delta_slider_.isVisible() != stereo) {
            if (!stereo && stereo_delta_slider_.hasKeyboardFocus(false)) {
                release_slider_.grabKeyboardFocus();
            }
            stereo_delta_slider_.setVisible(stereo);
            meter_group_.setStereo(stereo);
            if (auto* handler = getAccessibilityHandler()) {
                handler->notifyAccessibilityEvent(juce::AccessibilityEvent::structureChanged);
            }
        }
        updateFocusBanner(juce::Component::getCurrentlyFocusedComponent());
    }

    bool AccessibleLayer::focusBoundaryControl(const bool move_to_first) {
        if (!isShowing()) {
            return false;
        }
        if (auto traverser = createKeyboardFocusTraverser()) {
            const auto components = traverser->getAllComponents(this);
            if (!components.empty()) {
                auto* target = move_to_first ? components.front() : components.back();
                if (target != nullptr && target->isShowing() && target->isEnabled()) {
                    target->grabKeyboardFocus();
                    return true;
                }
            }
        }
        return false;
    }

    void AccessibleLayer::updateFocusBanner(juce::Component* focused) {
        if (focused == nullptr || !isParentOf(focused)) {
            overlay_host_.setFocusBannerText({});
            return;
        }

        const auto context = focused->getParentComponent()->getTitle();
        juce::String control_text = focused->getTitle();
        if (auto* slider = dynamic_cast<AccessibleSlider*>(focused)) {
            control_text += ": " + slider->getFormattedValue();
        } else if (auto* box = dynamic_cast<AccessibleComboBox*>(focused)) {
            control_text += ": " + box->getText();
        } else if (auto* toggle = dynamic_cast<juce::ToggleButton*>(focused)) {
            control_text += toggle->getToggleState() ? ": On" : ": Off";
        }

        if (focused->getParentComponent() == &meter_group_) {
            if (auto* handler = focused->getAccessibilityHandler()) {
                if (auto* value = handler->getValueInterface()) {
                    control_text += ": " + value->getCurrentValueAsString();
                }
            }
        }
        overlay_host_.setFocusBannerText(context.isNotEmpty() ? (context + " - " + control_text) : control_text);
    }

    void AccessibleLayer::globalFocusChanged(juce::Component* focused_component) {
        updateFocusBanner(focused_component);
    }
}

#endif
