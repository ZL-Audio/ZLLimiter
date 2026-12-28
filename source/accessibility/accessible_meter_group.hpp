// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <array>

#include "accessible_widgets.hpp"

namespace zlpanel {
    struct MeterSnapshot;
    class ValueDisplayPanel;
}

namespace zlaccessibility {
    /**
     * expose the published meter readings in tab order and announce them on request
     */
    class AccessibleMeterGroup final : public AccessibleGroup {
    public:
        /**
         * @param panel the source of meter readings and destination for reset requests
         */
        explicit AccessibleMeterGroup(zlpanel::ValueDisplayPanel& panel);

        /**
         * move focus to true peak before hiding a focused correlation meter
         * @param stereo true to include correlation in the group
         */
        void setStereo(bool stereo);

    private:
        enum MeterIndex : size_t {
            kTruePeak, kCorrelation, kMomentary, kShortTerm, kLoudnessRange, kIntegrated, kNumMeters
        };

        /**
         * provide one focusable, read-only measurement with a press action to repeat it
         */
        class Meter final : public juce::Component {
        public:
            /**
             * @param group the owning group
             * @param index the measurement and reset behavior for this control
             * @param title the name announced before the reading
             */
            Meter(AccessibleMeterGroup& group, MeterIndex index, const juce::String& title);

            /**
             * @param snapshot the readings to use for this announcement
             * @return the meter name followed by its formatted value
             */
            juce::String getReading(const zlpanel::MeterSnapshot& snapshot) const;

            /**
             * read one meter with Enter, all with Shift+Enter, or reset with Delete or Backspace
             * @param key the key press delivered to the meter
             * @return true if the meter handled the key
             */
            bool keyPressed(const juce::KeyPress& key) override;

            /**
             * @return a read-only text handler that speaks the current reading on press
             */
            std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

        private:
            class ValueInterface;
            AccessibleMeterGroup& group_;
            const MeterIndex index_;

            /**
             * @param snapshot the readings published by the analyzer
             * @return the value with units and any available summary or provisional status
             */
            juce::String formatValue(const zlpanel::MeterSnapshot& snapshot) const;

            /**
             * announce the latest reading only while this meter is showing
             */
            void read();

            /**
             * request and announce a reset of peak, correlation or all four loudness measurements
             */
            void requestReset();
        };

        zlpanel::ValueDisplayPanel& panel_;
        std::array<Meter, kNumMeters> meters_;

        /**
         * announce the visible meters in tab order using one snapshot
         */
        void readAll();
    };
}
