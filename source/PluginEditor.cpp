// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#include "PluginEditor.hpp"
#include "gui/resize_corner/resize_corner.hpp"
#include "panel/helper/panel_constants.hpp"

PluginEditor::PluginEditor(PluginProcessor& p) :
    AudioProcessorEditor(&p),
    p_ref_(p),
    state_(dummy_processor_, nullptr,
           juce::Identifier(zlstate::schema::kUISettings),
           zlstate::getStateParameterLayout()),
    property_(state_),
    base_(state_),
    main_panel_(p, base_)
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    , accessible_overlay_host_(base_.gui, zlpanel::getTopPanelHeight),
    accessible_layer_(p, accessible_overlay_host_, main_panel_.getValueDisplayPanel())
#endif
{
    // set font
#if defined(JUCE_WINDOWS)
    base_.gui.font_ = juce::Typeface::createSystemTypefaceFor(
        BinaryData::InterSubsetMediumNoHinting_ttf, BinaryData::InterSubsetMediumNoHinting_ttfSize);
#else
    base_.gui.font_ = juce::Typeface::createSystemTypefaceFor(
        BinaryData::InterSubsetMedium_ttf, BinaryData::InterSubsetMedium_ttfSize);
#endif
    juce::LookAndFeel::getDefaultLookAndFeel().setDefaultSansSerifTypeface(base_.gui.font_);

#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    // expose each control only once through the accessibility layer
    addAndMakeVisible(accessible_layer_);
    main_panel_.setAccessible(false);
    main_panel_.setWantsKeyboardFocus(false);
    main_panel_.setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    addAndMakeVisible(main_panel_);
    addAndMakeVisible(accessible_overlay_host_);
#else
    addAndMakeVisible(main_panel_);
#endif
    main_panel_.addMouseListener(this, true);

    // set size & size listener
    setResizeLimits(static_cast<int>(zlstate::PWindowW::kMinV),
                    static_cast<int>(zlstate::PWindowH::kMinV),
                    static_cast<int>(zlstate::PWindowW::kMaxV),
                    static_cast<int>(zlstate::PWindowH::kMaxV));
    setResizable(true, p.wrapperType != PluginProcessor::wrapperType_AudioUnitv3);

    this->resizableCorner = std::make_unique<zlgui::ResizeCorner>(base_.gui, this, getConstrainer(),
                                                                  zlgui::ResizeCorner::kScaleWithWidth, 0.025f);
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    this->resizableCorner->setAccessible(false);
#endif
    addChildComponent(this->resizableCorner.get());
    this->resizableCorner->setAlwaysOnTop(true);
    this->resizableCorner->resized();

    last_ui_width_.referTo(state_.getParameterAsValue(zlstate::PWindowW::kID));
    last_ui_height_.referTo(state_.getParameterAsValue(zlstate::PWindowH::kID));
    setSize(last_ui_width_.getValue(), last_ui_height_.getValue());

    startTimer(kVisibilityTimer, 500);
    updateIsShowing();

    base_.setPanelProperty(zlgui::kUISettingChanged, true);
    base_.getPanelValueTree().addListener(this);
}

PluginEditor::~PluginEditor() {
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    if (host_focus_wrapper_ != nullptr) {
        host_focus_wrapper_->removeKeyListener(this);
        host_focus_wrapper_ = nullptr;
    }
#endif
    main_panel_.removeMouseListener(this);
    base_.getPanelValueTree().removeListener(this);
    flushPendingPropertySave();
    vblank_.reset();
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    stopTimer(kAccessibilitySyncTimer);
#endif
    stopTimer(kVisibilityTimer);
    p_ref_.getController().setAnalyzerEnabled(false);
}

void PluginEditor::paint(juce::Graphics& g) {
    juce::ignoreUnused(g);
}

void PluginEditor::resized() {
    main_panel_.setBounds(getLocalBounds());
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    accessible_layer_.setBounds(getLocalBounds());
    accessible_overlay_host_.setBounds(getLocalBounds());
#endif
    if (!base_.getWindowSizeFix()) {
        const auto width = getWidth();
        const auto height = getHeight();
        const auto size_changed = width != static_cast<int>(last_ui_width_.getValue()) ||
            height != static_cast<int>(last_ui_height_.getValue());
        last_ui_width_ = width;
        last_ui_height_ = height;
        triggerAsyncUpdate();
        if (size_changed) {
            schedulePropertySave();
        }
    }
}

void PluginEditor::visibilityChanged() {
    updateIsShowing();
}

void PluginEditor::parentHierarchyChanged() {
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    updateHostFocusWrapper();
#endif
    updateIsShowing();
}

void PluginEditor::minimisationStateChanged(bool) {
    updateIsShowing();
}

#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
std::unique_ptr<juce::AccessibilityHandler> PluginEditor::createAccessibilityHandler() {
    if (getParentComponent() == nullptr || isFocusContainer()) {
        return juce::AudioProcessorEditor::createAccessibilityHandler();
    }
    return createIgnoredAccessibilityHandler(*this);
}

bool PluginEditor::keyPressed(const juce::KeyPress& key) {
    return handleEntryTabKey(key);
}

bool PluginEditor::keyPressed(const juce::KeyPress& key, juce::Component*) {
    return handleEntryTabKey(key);
}

bool PluginEditor::handleEntryTabKey(const juce::KeyPress& key) {
    if (!key.isKeyCode(juce::KeyPress::tabKey)
        || key.getModifiers().isCommandDown()
        || key.getModifiers().isCtrlDown()
        || key.getModifiers().isAltDown()) {
        return false;
    }
    const auto* focused = juce::Component::getCurrentlyFocusedComponent();
    if (focused != nullptr
        && focused != this
        && focused != host_focus_wrapper_.getComponent()
        && focused != &main_panel_
        && !main_panel_.isParentOf(focused)) {
        return false;
    }
    return accessible_layer_.focusBoundaryControl(!key.getModifiers().isShiftDown());
}

void PluginEditor::updateHostFocusWrapper() {
    auto* top = getTopLevelComponent();
    if (top == this) {
        top = nullptr;
    }
    if (host_focus_wrapper_.getComponent() == top) {
        return;
    }
    if (host_focus_wrapper_ != nullptr) {
        host_focus_wrapper_->removeKeyListener(this);
    }
    host_focus_wrapper_ = top;
    if (host_focus_wrapper_ != nullptr) {
        host_focus_wrapper_->addKeyListener(this);
    }
}
#endif

void PluginEditor::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property) {
    if (base_.isPanelIdentifier(zlgui::kUISettingChanged, property)) {
        triggerAsyncUpdate();
        schedulePropertySave();
    }
}

void PluginEditor::handleAsyncUpdate() {
    main_panel_.resized();
    sendLookAndFeelChange();
}

void PluginEditor::timerCallback(const int timer_id) {
    if (timer_id == kVisibilityTimer) {
        updateIsShowing();
    } else if (timer_id == kPropertySaveTimer) {
        flushPendingPropertySave();
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
    } else if (timer_id == kAccessibilitySyncTimer) {
        accessible_layer_.syncFromState();
#endif
    }
}

void PluginEditor::schedulePropertySave() {
    startTimer(kPropertySaveTimer, kPropertySaveDelayMS);
}

void PluginEditor::flushPendingPropertySave() {
    if (isTimerRunning(kPropertySaveTimer)) {
        stopTimer(kPropertySaveTimer);
        property_.saveAPVTS(state_);
    }
}

void PluginEditor::updateIsShowing() {
    if (isShowing() != base_.getIsEditorShowing()) {
        base_.setIsEditorShowing(isShowing());
        p_ref_.getController().setAnalyzerEnabled(base_.getIsEditorShowing());
        if (base_.getIsEditorShowing()) {
            vblank_ = std::make_unique<juce::VBlankAttachment>(
                &main_panel_, [this](const double x) {
                    main_panel_.repaintCallBack(x);
                });
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
            accessible_layer_.syncFromState();
            startTimer(kAccessibilitySyncTimer, kAccessibilitySyncIntervalMS);
#endif
        } else {
#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY
            stopTimer(kAccessibilitySyncTimer);
#endif
            vblank_.reset();
        }
    }
}

int PluginEditor::getControlParameterIndex(Component& c) {
    const auto id = c.getComponentID();
    if (id.isEmpty()) {
        return -1;
    }
    if (const auto para = p_ref_.parameters_.getParameter(id); para == nullptr) {
        return -1;
    } else {
        return para->getParameterIndex();
    }
}

void PluginEditor::mouseDown(const juce::MouseEvent& event) {
    if (event.mods.isRightButtonDown() && event.getNumberOfClicks() == 1) {
        if (event.originalComponent != nullptr) {
            if (const auto id = event.originalComponent->getComponentID(); !id.isEmpty()) {
                if (const auto para = p_ref_.parameters_.getParameter(id); para != nullptr) {
                    if (const auto* context = getHostContext(); context != nullptr) {
                        if (const auto menu = context->getContextMenuForParameter(para)) {
                            menu->showNativeMenu(juce::Component::getMouseXYRelative());
                        }
                    }
                }
            }
        }
    }
}
