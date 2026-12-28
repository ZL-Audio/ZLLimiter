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
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include <juce_audio_processors/juce_audio_processors.h>

#include "../juce_helper/parameter.hpp"

namespace zlstate {
    using zljuce::ChoiceParameters;
    using zljuce::FloatParameters;
    using zljuce::kVersionHint;

    inline static constexpr size_t kBandNUM = 8;

    // non-automatable parameters
    template <class T>
    using NABoolParameters = zljuce::BoolParameters<T, false>;

    template <class T>
    using NAChoiceParameters = ChoiceParameters<T, false>;

    class PAnalyzerMagType : public NAChoiceParameters<PAnalyzerMagType> {
    public:
        static constexpr auto kID = "analyzer_mag_type";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Peak", "True Peak"
        };
        static constexpr int kDefaultI = 0;
    };

    class PAnalyzerMoveType : public NAChoiceParameters<PAnalyzerMoveType> {
    public:
        static constexpr auto kID = "analyzer_move_type";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Sync", "Slow", "Roll"
        };
        static constexpr int kDefaultI = 1;
    };

    class PAnalyzerMinDB : public NAChoiceParameters<PAnalyzerMinDB> {
    public:
        static constexpr auto kID = "analyzer_min_db";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "-6", "-12", "-24", "-36", "-54"
        };
        static constexpr std::array kDBs = {-6.f, -12.f, -24.f, -36.f, -54.f};
        static constexpr int kDefaultI = 3;

        static constexpr float getDBFromIndex(const float x) {
            return kDBs[static_cast<size_t>(std::round(x))];
        }
    };

    class PAnalyzerTimeLength : public NAChoiceParameters<PAnalyzerTimeLength> {
    public:
        static constexpr auto kID = "analyzer_time_length";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "6 s", "9 s", "12 s", "18 s"
        };
        static constexpr std::array kLength = {6.f, 9.f, 12.f, 18.f};
        static constexpr int kDefaultI = 1;
    };

    class PPreCurveDisplay : public NABoolParameters<PPreCurveDisplay> {
    public:
        static constexpr auto kID = "pre_curve_display";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PPostCurveDisplay : public NABoolParameters<PPostCurveDisplay> {
    public:
        static constexpr auto kID = "post_curve_display";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PDeltaCurveDisplay : public NABoolParameters<PDeltaCurveDisplay> {
    public:
        static constexpr auto kID = "delta_curve_display";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PMeterDisplayON : public NABoolParameters<PMeterDisplayON> {
    public:
        static constexpr auto kID = "meter_display_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueDisplayON : public NABoolParameters<PValueDisplayON> {
    public:
        static constexpr auto kID = "value_display_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueTruePeakON : public NABoolParameters<PValueTruePeakON> {
    public:
        static constexpr auto kID = "value_true_peak_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueLUFSSON : public NABoolParameters<PValueLUFSSON> {
    public:
        static constexpr auto kID = "value_lufs_s_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueLUFSION : public NABoolParameters<PValueLUFSION> {
    public:
        static constexpr auto kID = "value_lufs_i_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueLRAON : public NABoolParameters<PValueLRAON> {
    public:
        static constexpr auto kID = "value_lra_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueLUFSMON : public NABoolParameters<PValueLUFSMON> {
    public:
        static constexpr auto kID = "value_lufs_m_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueStereoCorrON : public NABoolParameters<PValueStereoCorrON> {
    public:
        static constexpr auto kID = "value_stereo_corr_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    class PValueHistogramON : public NABoolParameters<PValueHistogramON> {
    public:
        static constexpr auto kID = "value_histogram_on";
        static constexpr auto kName = "";
        static constexpr auto kDefaultV = true;
    };

    inline juce::AudioProcessorValueTreeState::ParameterLayout getNAParameterLayout() {
        return zljuce::makeGlobalLayout<
            PAnalyzerMagType, PAnalyzerMoveType, PAnalyzerMinDB, PAnalyzerTimeLength,
            PPreCurveDisplay, PPostCurveDisplay, PDeltaCurveDisplay,
            PMeterDisplayON, PValueDisplayON,
            PValueTruePeakON, PValueStereoCorrON, PValueLUFSMON,
            PValueLUFSSON, PValueLRAON, PValueLUFSION, PValueHistogramON>();
    }

    // editor preferences
    class PWindowW : public FloatParameters<PWindowW> {
    public:
        static constexpr auto kID = "window_w";
        static constexpr auto kName = "";
        inline static constexpr float kMinV = 345.f;
        inline static constexpr float kMaxV = 6000.f;
        inline static constexpr float kDefaultV = 600.f;
        inline static const auto kRange = juce::NormalisableRange<float>(kMinV, kMaxV, 1.f);
    };

    class PWindowH : public FloatParameters<PWindowH> {
    public:
        static constexpr auto kID = "window_h";
        static constexpr auto kName = "";
        inline static constexpr float kMinV = 345.f;
        inline static constexpr float kMaxV = 6000.f;
        inline static constexpr float kDefaultV = 371.f;
        inline static const auto kRange = juce::NormalisableRange<float>(kMinV, kMaxV, 1.f);
    };

    class PUIStyle : public ChoiceParameters<PUIStyle> {
    public:
        static constexpr auto kID = "ui_scale";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Soft", "Flat"
        };
        static constexpr int kDefaultI = 1;
    };

    class PValueStyle : public ChoiceParameters<PValueStyle> {
    public:
        static constexpr auto kID = "value_style";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Normal", "Compact"
        };
        static constexpr int kDefaultI = 1;
    };

    class PWindowSizeFix : public ChoiceParameters<PWindowSizeFix> {
    public:
        static constexpr auto kID = "window_size_fix";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Off", "On"
        };
        static constexpr int kDefaultI = 0;
    };

    class PFontMode : public ChoiceParameters<PFontMode> {
    public:
        static constexpr auto kID = "font_mode";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Scale", "Static"
        };
        static constexpr int kDefaultI = 0;
    };

    class PFontScale : public FloatParameters<PFontScale> {
    public:
        static constexpr auto kID = "font_scale";
        static constexpr auto kName = "";
        static constexpr auto kMaxV = .9f;
        inline static const auto kRange = juce::NormalisableRange<float>(.5f, kMaxV, .01f);
        static constexpr auto kDefaultV = .9f;
    };

    class PStaticFontSize : public FloatParameters<PStaticFontSize> {
    public:
        static constexpr auto kID = "static_font_size";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(.1f, 600.f, .01f);
        static constexpr auto kDefaultV = .9f;
    };

    class PWheelSensitivity : public FloatParameters<PWheelSensitivity> {
    public:
        static constexpr auto kID = "wheel_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = 1.f;
    };

    class PWheelFineSensitivity : public FloatParameters<PWheelFineSensitivity> {
    public:
        static constexpr auto kID = "wheel_fine_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = .12f;
    };

    class PWheelShiftReverse : public ChoiceParameters<PWheelShiftReverse> {
    public:
        static constexpr auto kID = "wheel_shift_reverse";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "No Change", "Reverse"
        };
        static constexpr int kDefaultI = 0;
    };

    class PSliderSensitivity : public FloatParameters<PSliderSensitivity> {
    public:
        static constexpr auto kID = "slider_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = 1.f;
    };

    class PSliderFineSensitivity : public FloatParameters<PSliderFineSensitivity> {
    public:
        static constexpr auto kID = "slider_fine_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = .25f;
    };

    class PDraggerSensitivity : public FloatParameters<PDraggerSensitivity> {
    public:
        static constexpr auto kID = "dragger_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = 1.f;
    };

    class PDraggerFineSensitivity : public FloatParameters<PDraggerFineSensitivity> {
    public:
        static constexpr auto kID = "dragger_fine_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = .25f;
    };

    class PWheelComboboxSensitivity : public FloatParameters<PWheelComboboxSensitivity> {
    public:
        static constexpr auto kID = "wheel_combobox_sensitivity";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.01f, 1.f, 0.01f);
        static constexpr auto kDefaultV = .5f;
    };

    class PRotaryStyle : public ChoiceParameters<PRotaryStyle> {
    public:
        static constexpr auto kID = "rotary_style";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Circular", "Horizontal", "Vertical", "Horiz + Vert"
        };
        static constexpr int kDefaultI = 3;
        inline static std::array<juce::Slider::SliderStyle, 4> styles{
            juce::Slider::Rotary,
            juce::Slider::RotaryHorizontalDrag,
            juce::Slider::RotaryVerticalDrag,
            juce::Slider::RotaryHorizontalVerticalDrag
        };
    };

    class PSliderDoubleClickFunc : public ChoiceParameters<PSliderDoubleClickFunc> {
    public:
        static constexpr auto kID = "slider_double_click_func";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Return Default", "Open Editor"
        };
        static constexpr int kDefaultI = 1;
    };

    class PMouseOption {
    public:
        inline static const auto kChoices = juce::StringArray{
            "Left Click", "Right Click", "Left Double Click", "Right Double Click"
        };
    };

    class PKeyOption {
    public:
        inline static const auto kChoices = juce::StringArray{
#if JUCE_MAC
            "None", "Command", "Shift", "Option"
#else
            "None", "Ctrl", "Shift", "Alt"
#endif
        };
    };

    class PTargetRefreshSpeed : public ChoiceParameters<PTargetRefreshSpeed> {
    public:
        static constexpr auto kID = "target_refresh_speed_id";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "120 Hz", "90 Hz", "60 Hz", "30 Hz", "15 Hz"
        };
        static constexpr std::array<double, 5> kRates{120.0, 90.0, 60.0, 30.0, 15.0};
#if JUCE_LINUX
        static constexpr int kDefaultI = 3;
#else
        static constexpr int kDefaultI = 2;
#endif
    };

    class PComboboxAlignment : public ChoiceParameters<PComboboxAlignment> {
    public:
        static constexpr auto kID = "combobox_alignment";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{"Left", "Center", "Right"};

        enum { kLeft, kCenter, kRight };

        static constexpr int kDefaultI = kCenter;
    };

    class PMagCurveThickness : public FloatParameters<PMagCurveThickness> {
    public:
        static constexpr auto kID = "mag_curve_thickness";
        static constexpr auto kName = "";
        inline static const auto kRange = juce::NormalisableRange<float>(0.f, 4.f, .01f);
        static constexpr auto kDefaultV = 1.f;
    };

    class PTooltipLang : public ChoiceParameters<PTooltipLang> {
    public:
        static constexpr auto kID = "tool_tip_lang";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Off",
            "System",
            "English",
            juce::String(juce::CharPointer_UTF8("简体中文")),
            juce::String(juce::CharPointer_UTF8("繁體中文")),
            juce::String(juce::CharPointer_UTF8("Italiano")),
            juce::String(juce::CharPointer_UTF8("日本語")),
            juce::String(juce::CharPointer_UTF8("Deutsch")),
            juce::String(juce::CharPointer_UTF8("Español"))
        };
        static constexpr int kDefaultI = 1;
    };

    class PColourMapIdx : public ChoiceParameters<PColourMapIdx> {
    public:
        static constexpr auto kID = "colour_map_idx";
        static constexpr auto kName = "";
        inline static const auto kChoices = juce::StringArray{
            "Default Light", "Default Dark",
            "Seaborn Normal Light", "Seaborn Normal Dark",
            "Seaborn Bright Light", "Seaborn Bright Dark"
        };

        enum ColourMapName {
            kDefaultLight,
            kDefaultDark,
            kSeabornNormalLight,
            kSeabornNormalDark,
            kSeabornBrightLight,
            kSeabornBrightDark,
            kColourMapNum
        };

        static constexpr int kDefaultI = 0;
    };

    class PColourMap1Idx : public ChoiceParameters<PColourMap1Idx> {
    public:
        static constexpr auto kID = "colour_map_1_idx";
        static constexpr auto kName = "";
        inline static const auto kChoices = PColourMapIdx::kChoices;
        static constexpr int kDefaultI = 1;
    };

    class PColourMap2Idx : public ChoiceParameters<PColourMap2Idx> {
    public:
        static constexpr auto kID = "colour_map_2_idx";
        static constexpr auto kName = "";
        inline static const auto kChoices = PColourMapIdx::kChoices;
        static constexpr int kDefaultI = 5;
    };

    inline constexpr std::array<std::string_view, 8> kColourNames{
        "text", "background",
        "shadow", "glow",
        "pre", "post", "reduction", "grid"
    };

    struct ColourDefaultSetting {
        int r, g, b;
        bool has_opacity;
        float opacity;
    };

    inline constexpr std::array<ColourDefaultSetting, 8> kColourDefaults{
        ColourDefaultSetting{255 - 8, 255 - 9, 255 - 11, true, 1.f},
        ColourDefaultSetting{(255 - 214) / 2, (255 - 223) / 2, (255 - 236) / 2, true, 1.f},
        ColourDefaultSetting{0, 0, 0, true, 1.f},
        ColourDefaultSetting{70, 66, 62, true, 1.f},
        ColourDefaultSetting{255 - 8, 255 - 9, 255 - 11, true, .25f},
        ColourDefaultSetting{205, 205, 205, true, 1.f},
        ColourDefaultSetting{255, 0, 0, true, 1.f},
        ColourDefaultSetting{255 - 8, 255 - 9, 255 - 11, true, .1f}
    };

    namespace detail {
        template <size_t Index>
        inline void addOneColour(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
            using zljuce::globalParameter;
            constexpr auto defaults = kColourDefaults[Index];
            const auto id = [](const char* suffix) {
                return juce::ParameterID(std::string(kColourNames[Index]) + suffix, kVersionHint);
            };
            static const juce::AudioParameterInt red{id("_r"), "", 0, 255, defaults.r};
            static const juce::AudioParameterInt green{id("_g"), "", 0, 255, defaults.g};
            static const juce::AudioParameterInt blue{id("_b"), "", 0, 255, defaults.b};
            layout.add(globalParameter(red), globalParameter(green), globalParameter(blue));

            if constexpr (defaults.has_opacity) {
                static const juce::AudioParameterFloat opacity{
                    id("_o"), "", juce::NormalisableRange<float>(0.f, 1.f, .01f), defaults.opacity
                };
                layout.add(globalParameter(opacity));
            }
        }
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout getStateParameterLayout() {
        auto layout = zljuce::makeGlobalLayout<
            PWindowW, PWindowH, PUIStyle, PValueStyle, PWindowSizeFix,
            PFontMode, PFontScale, PStaticFontSize,
            PWheelSensitivity, PWheelFineSensitivity, PWheelShiftReverse,
            PSliderSensitivity, PSliderFineSensitivity,
            PDraggerSensitivity, PDraggerFineSensitivity, PWheelComboboxSensitivity,
            PRotaryStyle, PSliderDoubleClickFunc, PTargetRefreshSpeed,
            PComboboxAlignment, PMagCurveThickness, PTooltipLang>();

        [&layout]<size_t... Indices>(std::index_sequence<Indices...>) {
            (detail::addOneColour<Indices>(layout), ...);
        }(std::make_index_sequence<kColourNames.size()>{});

        layout.add(zljuce::globalParameter<PColourMap1Idx>(),
                   zljuce::globalParameter<PColourMap2Idx>());
        return layout;
    }
}
