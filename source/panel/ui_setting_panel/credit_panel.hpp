// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../state/ui_state.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace zlpanel {
    class CreditPanel final : public juce::Component {
    public:
        explicit CreditPanel(zlgui::UIState& base);

        void paint(juce::Graphics& g) override;

        int getIdealHeight() const;

    private:
        zlgui::UIState& base_;

        static constexpr auto kText =
            "ZL Limiter is Free and Open-source. ZL Limiter is licensed under AGPLv3, "
            "except for the logo of ZL Audio and the logo of ZL Limiter. "
            "You can obtain the corresponding source code at https://github.com/ZL-Audio/ZLLimiter "
            "or https://gitee.com/ZL-Audio/ZLLimiter.\n\n"
            "Copyright (c) 2023-2026 [zsliu98](https://github.com/zsliu98)\n\n"
            "JUCE framework from [JUCE](https://github.com/juce-framework/JUCE)\n\n"
            "JUCE template from [pamplejuce](https://github.com/sudara/pamplejuce)\n\n"
            "[ZLGUI](https://github.com/ZL-Audio/ZLGUI) by ZL Audio (Apache-2.0)\n\n"
            "[Highway](https://github.com/google/highway) by [Google](https://github.com/google)\n\n"
            "[Material Symbols](https://github.com/google/material-design-icons) by [Google](https://github.com/google)\n\n"
            "[inter](https://github.com/rsms/inter) by [The Inter Project Authors](https://github.com/rsms/inter)\n\n"
            "xoshiro256** by David Blackman and Sebastiano Vigna; "
            "SplitMix by Sebastiano Vigna (https://prng.di.unimi.it/).\n\n"
            "ATH A noise-shaping reference from [SSRC](https://github.com/shibatch/SSRC) "
            "by Naoki Shibata.\n\n"
            "Darabundit, Champ C., and Jonathan S. Abel. Conformal Maps for the Discretization of Analog Filters Near the Nyquist Limit. DAFx. (2021).\n\n"
            "Yuriy Ivantsov. On the ideal bilinear and biquadratic digital filter. (2025).";

        [[nodiscard]] juce::TextLayout getTipTextLayout(const juce::String& text,
                                                        const float w, const float h) const {
            juce::AttributedString s;
            s.setJustification(juce::Justification::topLeft);
            s.append(text, juce::FontOptions(base_.gui.getFontSize() * 1.5f), base_.gui.getTextColour());
            juce::TextLayout tl;
            tl.createLayout(s, w, h);
            return tl;
        }
    };
}
