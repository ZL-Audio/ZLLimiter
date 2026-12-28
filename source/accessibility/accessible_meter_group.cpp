// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#if defined(ZL_ACCESSIBILITY) && ZL_ACCESSIBILITY

#include "accessible_meter_group.hpp"

#include <cmath>

#include "../panel/curve_panel/mag_analyzer_panel/value_panel/value_display_panel.hpp"

namespace zlaccessibility {
    AccessibleMeterGroup::AccessibleMeterGroup(zlpanel::ValueDisplayPanel& panel) :
        AccessibleGroup("Meters"), panel_(panel),
        meters_{
            Meter(*this, kTruePeak, "Maximum True Peak"),
            Meter(*this, kCorrelation, "Stereo Correlation"),
            Meter(*this, kMomentary, "Momentary Loudness"),
            Meter(*this, kShortTerm, "Short-Term Loudness"),
            Meter(*this, kLoudnessRange, "Loudness Range"),
            Meter(*this, kIntegrated, "Integrated Loudness")
        } {
        for (auto& meter : meters_) {
            addAndMakeVisible(meter);
        }
    }

    void AccessibleMeterGroup::setStereo(const bool stereo) {
        if (!stereo && meters_[kCorrelation].hasKeyboardFocus(false)) {
            meters_[kTruePeak].grabKeyboardFocus();
        }
        meters_[kCorrelation].setVisible(stereo);
    }

    void AccessibleMeterGroup::readAll() {
        const auto snapshot = panel_.getMeterSnapshot();
        juce::StringArray readings;
        for (const auto& meter : meters_) {
            if (meter.isVisible()) {
                readings.add(meter.getReading(snapshot));
            }
        }
        announce(*this, readings.joinIntoString(". "));
    }

    /**
     * read on demand so analyzer updates do not continuously interrupt speech
     */
    class AccessibleMeterGroup::Meter::ValueInterface final : public juce::AccessibilityTextValueInterface {
    public:
        explicit ValueInterface(const Meter& meter) : meter_(meter) {
        }

        bool isReadOnly() const override { return true; }

        juce::String getCurrentValueAsString() const override {
            return meter_.formatValue(meter_.group_.panel_.getMeterSnapshot());
        }

        void setValueAsString(const juce::String&) override {}

    private:
        const Meter& meter_;
    };

    AccessibleMeterGroup::Meter::Meter(AccessibleMeterGroup& group, const MeterIndex index, const juce::String& title) :
        group_(group), index_(index) {
        setTitle(title);
        setWantsKeyboardFocus(true);
        setInterceptsMouseClicks(false, false);
        setHelpText(juce::String("Enter reads this meter. Shift+Enter reads all meters. Delete or Backspace resets ")
                    + (index_ >= kMomentary ? "all loudness measurements." : "this meter."));
    }

    std::unique_ptr<juce::AccessibilityHandler> AccessibleMeterGroup::Meter::createAccessibilityHandler() {
        return std::make_unique<juce::AccessibilityHandler>(
            *this, juce::AccessibilityRole::staticText,
            juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this]() { read(); }),
            juce::AccessibilityHandler::Interfaces{std::make_unique<ValueInterface>(*this)});
    }

    juce::String AccessibleMeterGroup::Meter::formatValue(const zlpanel::MeterSnapshot& snapshot) const {
        const auto number = [](const float value, const juce::String& unit = {}) -> juce::String {
            if (!std::isfinite(value)) {
                return "Not available yet";
            }
            return juce::String(zlpanel::ValueDisplayPanel::formatValue(value)) + unit;
        };
        const auto pair = [&](const float current, const float summary, const juce::String& label,
                              const juce::String& unit = {}) {
            auto text = number(current, unit);
            if (std::isfinite(summary)) {
                text += ", " + label + " " + number(summary, unit);
            }
            return text;
        };

        switch (index_) {
        case kTruePeak:
            return number(snapshot.true_peak, " dBTP");
        case kCorrelation:
            return pair(snapshot.correlation, snapshot.average_correlation, "average");
        case kMomentary:
            return pair(snapshot.momentary, snapshot.max_momentary, "maximum", " LUFS");
        case kShortTerm:
            return pair(snapshot.short_term, snapshot.max_short_term, "maximum", " LUFS");
        case kLoudnessRange:
            return number(snapshot.loudness_range, " LU")
                + (snapshot.is_lra_provisional && std::isfinite(snapshot.loudness_range) ? ", provisional" : "");
        case kIntegrated:
            return number(snapshot.integrated, " LUFS");
        case kNumMeters:
            break;
        }
        jassertfalse;
        return {};
    }

    juce::String AccessibleMeterGroup::Meter::getReading(const zlpanel::MeterSnapshot& snapshot) const {
        return getTitle() + ", " + formatValue(snapshot);
    }

    void AccessibleMeterGroup::Meter::read() {
        if (isShowing()) {
            announce(*this, getReading(group_.panel_.getMeterSnapshot()));
        }
    }

    void AccessibleMeterGroup::Meter::requestReset() {
        if (index_ == kTruePeak) {
            group_.panel_.requestPeakReset();
            announce(*this, "True peak reset");
        } else if (index_ == kCorrelation) {
            group_.panel_.requestCorrelationReset();
            announce(*this, "Correlation reset");
        } else {
            group_.panel_.requestLoudnessReset();
            announce(*this, "All loudness measurements reset");
        }
    }

    bool AccessibleMeterGroup::Meter::keyPressed(const juce::KeyPress& key) {
        const auto mods = key.getModifiers();
        if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) {
            return false;
        }
        if (key.isKeyCode(juce::KeyPress::returnKey)) {
            if (mods.isShiftDown()) {
                group_.readAll();
            } else {
                read();
            }
            return true;
        }
        if (!mods.isShiftDown()
            && (key.isKeyCode(juce::KeyPress::backspaceKey) || key.isKeyCode(juce::KeyPress::deleteKey))) {
            requestReset();
            return true;
        }
        return false;
    }
}

#endif
