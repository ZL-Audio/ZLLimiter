// Copyright (C) 2026 - zsliu98
// This file is part of ZLLimiter
//
// ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "../../vector/vector.hpp"
#include "true_peak_coefficients.hpp"

namespace zldsp::limiter {
    namespace hn = hwy::HWY_NAMESPACE;

    /**
     * 16x windowed-sinc peak estimation
     * @tparam FloatType
     */
    template <typename FloatType>
    class TruePeakEstimator {
    public:
        static constexpr size_t kNumPhases = true_peak_coefficients::kNumPhases;
        static constexpr size_t kTapsPerPhase = true_peak_coefficients::kTapsPerPhase;
        static constexpr size_t kHistorySamples = kTapsPerPhase - 1;

        void prepare(const size_t maximum_channels, const size_t maximum_block_size) {
            histories_.resize(maximum_channels);
            for (auto& history : histories_) {
                history.resize(kHistorySamples + maximum_block_size);
            }
            reset();
        }

        void reset() {
            for (auto& history : histories_) {
                std::fill(history.begin(), history.end(), FloatType(0));
            }
        }

        FloatType processSample(const size_t channel, const FloatType sample) {
            auto& history = histories_[channel];
            history[kHistorySamples] = sample;
            const auto peak = evaluateSample(history.data(), sample);
            std::memmove(history.data(), history.data() + 1, kHistorySamples * sizeof(FloatType));
            return peak;
        }

        void updateHistoryOnly(const size_t channel, const FloatType* HWY_RESTRICT input,
                               const size_t num_samples) {
            if (num_samples == 0) {
                return;
            }
            auto& history = histories_[channel];
            if (num_samples >= kHistorySamples) {
                vector::copy(history.data(), input + num_samples - kHistorySamples, kHistorySamples);
            } else {
                std::memmove(history.data(), history.data() + num_samples,
                             (kHistorySamples - num_samples) * sizeof(FloatType));
                vector::copy(history.data() + (kHistorySamples - num_samples), input, num_samples);
            }
        }

        [[nodiscard]] bool isBelowCeiling(const size_t channel, const FloatType* input,
                                          const size_t num_samples, const FloatType ceiling) const {
            if (num_samples == 0) {
                return true;
            }
            const auto* history = histories_[channel].data();
            const auto history_peak = maxMagnitude(history, kHistorySamples);
            const auto input_peak = maxMagnitude(input, num_samples);
            if (!(history_peak < ceiling && input_peak < ceiling)) {
                return false;
            }
            const auto peak = std::max(history_peak, input_peak);
            if (kMagnitudeFactor * peak < ceiling) {
                return true;
            }
            const auto base = kPeakFactor * peak;
            if (base >= ceiling) {
                return false;
            }

            auto curvature = std::max(maxCurvature(history, kHistorySamples), maxCurvature(input, num_samples));
            // include the second differences across the block boundary
            const auto last = history[kHistorySamples - 1];
            const auto step = last - input[0];
            curvature = std::max(curvature, std::abs((history[kHistorySamples - 2] - last) - step));
            if (num_samples > 1) {
                curvature = std::max(curvature, std::abs(step - (input[0] - input[1])));
            }
            return base + kCurvatureFactor * curvature < ceiling;
        }

        void processBlock(const size_t channel, const FloatType* HWY_RESTRICT input,
                          FloatType* HWY_RESTRICT output, const size_t num_samples) {
            if (num_samples == 0) {
                return;
            }
            static constexpr hn::ScalableTag<FloatType> d;
            static constexpr size_t lanes = hn::MaxLanes(d);
            auto& history = histories_[channel];
            vector::copy(history.data() + kHistorySamples, input, num_samples);

            size_t i = 0;
            for (; i + lanes <= num_samples; i += lanes) {
                auto peak = hn::Abs(hn::LoadU(d, input + i));
                if constexpr (kPairsPerPass == 8) {
                    peak = processPass8(d, history.data() + i, peak);
                } else if constexpr (kPairsPerPass == 4) {
                    peak = processPass4<0>(d, history.data() + i, peak);
                    peak = processPass4<1>(d, history.data() + i, peak);
                } else {
                    peak = processPass2<0>(d, history.data() + i, peak);
                    peak = processPass2<1>(d, history.data() + i, peak);
                    peak = processPass2<2>(d, history.data() + i, peak);
                    peak = processPass2<3>(d, history.data() + i, peak);
                }
                hn::StoreU(peak, d, output + i);
            }
            for (; i < num_samples; ++i) {
                output[i] = evaluateSample(history.data() + i, input[i]);
            }
            std::memmove(history.data(), history.data() + num_samples, kHistorySamples * sizeof(FloatType));
        }

    private:
        static constexpr size_t kNumPairs = kNumPhases / 2;
        static constexpr size_t kHalfTaps = kTapsPerPhase / 2;
        static_assert(kNumPhases % 4 == 0 && kTapsPerPhase >= 4 && kTapsPerPhase % 2 == 0);
        static_assert([] {
            for (size_t phase = 0; phase < kNumPairs; ++phase) {
                for (size_t tap = 0; tap < kTapsPerPhase; ++tap) {
                    if (std::bit_cast<uint64_t>(true_peak_coefficients::kTable[phase][tap]) !=
                        std::bit_cast<uint64_t>(
                            true_peak_coefficients::kTable[kNumPhases - 1 - phase][kHistorySamples - tap])) {
                        return false;
                    }
                }
            }
            return true;
        }(), "Paired FIR evaluation requires exactly reversed phase coefficients");

        struct PairedCoefficients {
            std::array<FloatType, kHalfTaps> even{};
            std::array<FloatType, kHalfTaps> odd{};
        };

        inline static constexpr auto kPairedCoefficients = [] {
            std::array<PairedCoefficients, kNumPairs> result{};
            for (size_t pair = 0; pair < kNumPairs; ++pair) {
                for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                    const auto left = true_peak_coefficients::kTable[pair][tap];
                    const auto right = true_peak_coefficients::kTable[pair][kHistorySamples - tap];
                    result[pair].even[tap] = static_cast<FloatType>((left + right) * 0.5);
                    result[pair].odd[tap] = static_cast<FloatType>((left - right) * 0.5);
                }
            }
            return result;
        }();

        static constexpr FloatType kMagnitudeFactor{FloatType(2.81)};
        static constexpr FloatType kPeakFactor{FloatType(1.001)};
        static constexpr FloatType kCurvatureFactor{FloatType(0.55)};

        // each pair represents one phase and its reversal, which have the same bounds
        static_assert([] {
            constexpr auto abs = [](const double x) { return x < 0.0 ? -x : x; };
            constexpr size_t centre = kHalfTaps - 1;
            constexpr double margin = 1.0005;
            for (const auto& pair : kPairedCoefficients) {
                std::array<double, kTapsPerPhase> taps{};
                for (size_t i = 0; i < kHalfTaps; ++i) {
                    const auto even = static_cast<double>(pair.even[i]);
                    const auto odd = static_cast<double>(pair.odd[i]);
                    taps[i] = even + odd;
                    taps[kHistorySamples - i] = even - odd;
                }

                // match the FIR response to a constant and a ramp with the two centre taps
                double magnitude = 0.0, sum = 0.0, right = 0.0;
                for (size_t i = 0; i < kTapsPerPhase; ++i) {
                    magnitude += abs(taps[i]);
                    sum += taps[i];
                    right += (static_cast<double>(i) - static_cast<double>(centre)) * taps[i];
                }
                const auto left = sum - right;
                taps[centre] -= left;
                taps[centre + 1] -= right;

                // two cumulative sums give the residual coefficients for the second differences
                double first = 0.0, second = 0.0, curvature = 0.0;
                for (const auto tap : taps) {
                    first += tap;
                    second += first;
                    curvature += abs(second);
                }
                if (!(magnitude * margin < kMagnitudeFactor && (abs(left) + abs(right)) * margin < kPeakFactor &&
                      curvature * margin < kCurvatureFactor)) {
                    return false;
                }
            }
            return true;
        }(), "True peak bounds must cover every phase with room for rounding");

        static FloatType maxMagnitude(const FloatType* input, const size_t num_samples) {
            static constexpr hn::ScalableTag<FloatType> d;
            static constexpr hn::RebindToUnsigned<decltype(d)> du;
            static constexpr size_t lanes = hn::MaxLanes(d);
            // unsigned magnitude bits order NaNs above infinity so the bound fails on any invalid sample
            auto maximum = hn::Zero(du);
            size_t i = 0;
            for (; i + lanes <= num_samples; i += lanes) {
                maximum = hn::Max(maximum, hn::BitCast(du, hn::Abs(hn::LoadU(d, input + i))));
            }
            auto bits = hn::ReduceMax(du, maximum);
            for (; i < num_samples; ++i) {
                bits = std::max(bits, std::bit_cast<decltype(bits)>(std::abs(input[i])));
            }
            return std::bit_cast<FloatType>(bits);
        }

        static FloatType maxCurvature(const FloatType* input, const size_t num_samples) {
            static constexpr hn::ScalableTag<FloatType> d;
            static constexpr size_t lanes = hn::MaxLanes(d);
            auto maximum = hn::Zero(d);
            size_t i = 0;
            for (; i + lanes + 2 <= num_samples; i += lanes) {
                const auto a = hn::LoadU(d, input + i);
                const auto b = hn::LoadU(d, input + i + 1);
                const auto c = hn::LoadU(d, input + i + 2);
                maximum = hn::Max(maximum, hn::Abs(hn::Sub(hn::Sub(a, b), hn::Sub(b, c))));
            }
            auto result = hn::ReduceMax(d, maximum);
            for (; i + 2 < num_samples; ++i) {
                const auto second = (input[i] - input[i + 1]) - (input[i + 1] - input[i + 2]);
                result = std::max(result, std::abs(second));
            }
            return result;
        }

#if defined(HWY_REGISTERS) && (HWY_REGISTERS >= 32)
        static constexpr size_t kPairsPerPass = 8;
#elif defined(HWY_REGISTERS) && (HWY_REGISTERS >= 16) && (HWY_ARCH_X86_64 || !HWY_ARCH_X86)
        static constexpr size_t kPairsPerPass = 4;
#else
        static constexpr size_t kPairsPerPass = 2;
#endif
        static_assert(kNumPairs % kPairsPerPass == 0);

        using TapCoefficients = std::array<FloatType, 2 * kPairsPerPass>;
        using PassCoefficients = std::array<TapCoefficients, kHalfTaps>;

        alignas(64) inline static constexpr auto kPassCoefficients = [] {
            std::array<PassCoefficients, kNumPairs / kPairsPerPass> result{};
            for (size_t pair = 0; pair < kNumPairs; ++pair) {
                auto& pass = result[pair / kPairsPerPass];
                const auto column = 2 * (pair % kPairsPerPass);
                for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                    pass[tap][column] = kPairedCoefficients[pair].even[tap];
                    pass[tap][column + 1] = kPairedCoefficients[pair].odd[tap];
                }
            }
            return result;
        }();

        template <size_t Pair, typename D, typename Vec>
        HWY_INLINE static void accumulatePair(const D d, const TapCoefficients& row, const Vec sum,
                                              const Vec difference, Vec& even, Vec& odd) {
            static_assert(Pair < kPairsPerPass);
            constexpr size_t column = 2 * Pair;
#if HWY_TARGET_IS_NEON
            constexpr size_t lanes = hn::MaxLanes(D{});
            constexpr size_t lane = column % lanes;
            const auto packed = hn::LoadDup128(d, row.data() + (column - lane));
            even = hn::MulAdd(sum, hn::Broadcast<lane>(packed), even);
            odd = hn::MulAdd(difference, hn::Broadcast<lane + 1>(packed), odd);
#else
            even = hn::MulAdd(sum, hn::Set(d, row[column]), even);
            odd = hn::MulAdd(difference, hn::Set(d, row[column + 1]), odd);
#endif
        }

        template <typename D, typename Vec>
        HWY_INLINE static Vec processPass8(const D d, const FloatType* HWY_RESTRICT history, Vec peak) {
            auto e0 = hn::Zero(d), o0 = hn::Zero(d);
            auto e1 = hn::Zero(d), o1 = hn::Zero(d);
            auto e2 = hn::Zero(d), o2 = hn::Zero(d);
            auto e3 = hn::Zero(d), o3 = hn::Zero(d);
            auto e4 = hn::Zero(d), o4 = hn::Zero(d);
            auto e5 = hn::Zero(d), o5 = hn::Zero(d);
            auto e6 = hn::Zero(d), o6 = hn::Zero(d);
            auto e7 = hn::Zero(d), o7 = hn::Zero(d);

            for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                const auto left = hn::LoadU(d, history + tap);
                const auto right = hn::LoadU(d, history + kHistorySamples - tap);
                const auto sum = hn::Add(left, right);
                const auto difference = hn::Sub(left, right);

                const auto& row = kPassCoefficients[0][tap];
                accumulatePair<0>(d, row, sum, difference, e0, o0);
                accumulatePair<1>(d, row, sum, difference, e1, o1);
                accumulatePair<2>(d, row, sum, difference, e2, o2);
                accumulatePair<3>(d, row, sum, difference, e3, o3);
                accumulatePair<4>(d, row, sum, difference, e4, o4);
                accumulatePair<5>(d, row, sum, difference, e5, o5);
                accumulatePair<6>(d, row, sum, difference, e6, o6);
                accumulatePair<7>(d, row, sum, difference, e7, o7);
            }

            const auto p01 = hn::Max(hn::Add(hn::Abs(e0), hn::Abs(o0)),
                                     hn::Add(hn::Abs(e1), hn::Abs(o1)));
            const auto p23 = hn::Max(hn::Add(hn::Abs(e2), hn::Abs(o2)),
                                     hn::Add(hn::Abs(e3), hn::Abs(o3)));
            const auto p45 = hn::Max(hn::Add(hn::Abs(e4), hn::Abs(o4)),
                                     hn::Add(hn::Abs(e5), hn::Abs(o5)));
            const auto p67 = hn::Max(hn::Add(hn::Abs(e6), hn::Abs(o6)),
                                     hn::Add(hn::Abs(e7), hn::Abs(o7)));

            return hn::Max(peak, hn::Max(hn::Max(p01, p23), hn::Max(p45, p67)));
        }

        template <size_t Pass, typename D, typename Vec>
        HWY_INLINE static Vec processPass4(const D d, const FloatType* HWY_RESTRICT history, Vec peak) {
            auto e0 = hn::Zero(d), o0 = hn::Zero(d);
            auto e1 = hn::Zero(d), o1 = hn::Zero(d);
            auto e2 = hn::Zero(d), o2 = hn::Zero(d);
            auto e3 = hn::Zero(d), o3 = hn::Zero(d);

            for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                const auto left = hn::LoadU(d, history + tap);
                const auto right = hn::LoadU(d, history + kHistorySamples - tap);
                const auto sum = hn::Add(left, right);
                const auto difference = hn::Sub(left, right);

                const auto& row = kPassCoefficients[Pass][tap];
                accumulatePair<0>(d, row, sum, difference, e0, o0);
                accumulatePair<1>(d, row, sum, difference, e1, o1);
                accumulatePair<2>(d, row, sum, difference, e2, o2);
                accumulatePair<3>(d, row, sum, difference, e3, o3);
            }

            const auto p01 = hn::Max(hn::Add(hn::Abs(e0), hn::Abs(o0)),
                                     hn::Add(hn::Abs(e1), hn::Abs(o1)));
            const auto p23 = hn::Max(hn::Add(hn::Abs(e2), hn::Abs(o2)),
                                     hn::Add(hn::Abs(e3), hn::Abs(o3)));

            return hn::Max(peak, hn::Max(p01, p23));
        }

        template <size_t Pass, typename D, typename Vec>
        HWY_INLINE static Vec processPass2(const D d, const FloatType* HWY_RESTRICT history, Vec peak) {
            auto e0 = hn::Zero(d), o0 = hn::Zero(d);
            auto e1 = hn::Zero(d), o1 = hn::Zero(d);

            for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                const auto left = hn::LoadU(d, history + tap);
                const auto right = hn::LoadU(d, history + kHistorySamples - tap);
                const auto sum = hn::Add(left, right);
                const auto difference = hn::Sub(left, right);

                const auto& row = kPassCoefficients[Pass][tap];
                accumulatePair<0>(d, row, sum, difference, e0, o0);
                accumulatePair<1>(d, row, sum, difference, e1, o1);
            }

            const auto p01 = hn::Max(hn::Add(hn::Abs(e0), hn::Abs(o0)),
                                     hn::Add(hn::Abs(e1), hn::Abs(o1)));

            return hn::Max(peak, p01);
        }

        static FloatType evaluateSample(const FloatType* history, const FloatType sample) {
            std::array<FloatType, kHalfTaps> sums{}, differences{};
            for (size_t tap = 0; tap < kHalfTaps; ++tap) {
                sums[tap] = history[tap] + history[kHistorySamples - tap];
                differences[tap] = history[tap] - history[kHistorySamples - tap];
            }
            auto peak = std::abs(sample);
            for (const auto& pair : kPairedCoefficients) {
                const auto even = vector::dot_product(sums.data(), pair.even.data(), kHalfTaps);
                const auto odd = vector::dot_product(differences.data(), pair.odd.data(), kHalfTaps);
                peak = std::max(peak, std::abs(even) + std::abs(odd));
            }
            return peak;
        }

        std::vector<vector::aligned_vector<FloatType>> histories_{};
    };
}
