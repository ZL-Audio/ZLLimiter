// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../gui/interface_definitions.hpp"
#include "../../gui/slider/value_to_text/value_to_text.hpp"

namespace zlpanel::value_format {
    using zlgui::ValueToText;
    using Kilo = ValueToText::KiloMode;

    /**
     * normal and compact numeric formats with an optional visual suffix
     */
    struct ValueFormat {
        ValueToText normal, compact;
        const char* suffix = nullptr;

        /** @return the numeric formatter for the selected style */
        [[nodiscard]] const ValueToText& get(const zlgui::ValueStyle style) const noexcept {
            return style == zlgui::ValueStyle::kNormal ? normal : compact;
        }

        /** apply the selected style and refresh the slider's cached text */
        template <typename Slider>
        void applyTo(Slider& slider, const zlgui::ValueStyle style) const {
            if (suffix != nullptr) {
                slider.value_formatter_ = [format = get(style), unit = suffix](const double value) {
                    return format(value) + unit;
                };
            } else {
                slider.value_formatter_ = nullptr;
                slider.setValueToText(get(style));
            }
            slider.visibilityChanged();
        }
    };

    // decimals for values below 10, 100, 1k, 10k, 100k and above
    inline const ValueToText kNormal{Kilo::kNone, {2, 2, 0, 0, 0, 0}};
    inline const ValueToText kNormalTime{Kilo::kNone, {2, 2, 1, 0, 0, 0}};
    inline const ValueToText kNormalLongTime{Kilo::k10K, {2, 2, 1, 0, 0, 0}};
    inline const ValueToText kCompact{Kilo::kNone, {1, 1, 0, 0, 0, 0}};
    inline const ValueToText kCompactLongTime{Kilo::k10K, {1, 1, 0, 0, 0, 0}};

    // main
    inline const ValueFormat kInputGain{kNormal, kNormal};
    inline const ValueFormat kLookahead{kNormal, kNormal};
    inline const ValueFormat kRecovery{kNormalTime, kCompact};
    inline const ValueFormat kAttack{kNormalLongTime, kCompactLongTime};
    inline const ValueFormat kRelease{kNormalLongTime, kCompactLongTime};
    inline const ValueFormat kStereoDelta{kNormal, kCompact};

    // output
    inline const ValueFormat kOutputCeiling{kNormal, kNormal};
}
