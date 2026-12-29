#  Copyright (C) 2026 - zsliu98
#  This file is part of ZLLimiter
#
#  ZLLimiter is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
#
#  ZLLimiter is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
#
#  You should have received a copy of the GNU Affero General Public License along with ZLLimiter. If not, see <https://www.gnu.org/licenses/>.

"""Design float32 halfband FIRs for 2x oversampling with NumPy and SciPy.

Use --check to verify halfband_coeffs.hpp, --write to regenerate its tables
and --plot to inspect the responses. Width is relative to the high sample rate.
"""

import argparse
from pathlib import Path

import numpy as np
from numpy.polynomial import Chebyshev
from scipy import optimize, signal

# Full transition width in cycles per sample at the higher of the two rates.
# The legacy 112_06_100 ID rounds 5.5% to 6%.
FILTERS = ((128, 0.05), (112, 0.055), (96, 0.07), (80, 0.08), (64, 0.10), (32, 0.22))
LIMIT = 1e-5  # 100 dB rejection and at most 10 ppm passband error


def quantize_float32(taps, basis, ripple):
    """Keep the DC sum exact and minimize extra ripple on the float32 grid."""
    nearest = taps.astype(np.float32)
    step = np.abs(np.spacing(nearest)).astype(np.float64)
    # Search within half a float32 epsilon of each rounded tap. Use integer
    # steps and express errors in parts per billion for the linear solver.
    radius = np.floor(0.5 * np.finfo(np.float32).eps / step)
    residual = (0.5 - basis @ nearest) * 1e9
    change = basis * (step * 1e9)
    # At each extremum bound both signs of the error by ripple + extra.
    # The first row is DC, where no error is allowed.
    slack = np.ones(2 * len(basis))
    slack[::len(basis)] = 0
    matrix = np.column_stack((np.vstack((change, -change)), -slack))
    upper = np.r_[residual, -residual] + slack * (ripple * 1e9)
    objective = np.r_[np.zeros(len(taps)), 1.0]
    result = optimize.milp(
        objective, integrality=np.r_[np.ones(len(taps)), 0],
        bounds=optimize.Bounds(np.r_[-radius, 0], np.r_[radius, np.inf]),
        constraints=optimize.LinearConstraint(matrix, -np.inf, upper),
    )
    if not result.success:
        raise RuntimeError(result.message)
    quantized = nearest + np.rint(result.x[:-1]) * step
    if not np.array_equal(quantized, quantized.astype(np.float32)) or quantized.sum() != 0.25:
        raise ValueError("Expected exactly representable taps summing to 1/4")
    return quantized


def design(order, width):
    """Remez exchange on the independent odd taps, with unity gain at DC."""
    if order < 8 or order % 4 or not 0 < width < 0.5:
        raise ValueError("Expected order 4m >= 8 and 0 < width < 0.5")

    # A(w) = 1/2 + 2 sum c[k] cos((2k+1)w), so A(pi-w) = 1-A(w).
    # Minimizing the peak passband error also minimizes the peak stopband gain.
    pairs = order // 4
    odd = np.arange(1, 2 * pairs, 2)
    edge = np.pi * (0.5 - width)
    # Start at Chebyshev nodes in cos(2w), including both endpoints.
    peaks = np.arcsin(np.sin(edge) * np.sin(np.linspace(0, np.pi / 2, pairs + 1)))
    peaks[-1] = edge
    signs = (-1.0) ** np.arange(pairs + 1)
    signs[0] = 0  # Pin DC, then alternate equal errors at the other extrema.

    for _ in range(20):
        basis = 2 * np.cos(np.outer(peaks, odd))
        solution = np.linalg.solve(np.column_stack((basis, signs)), np.full(pairs + 1, 0.5))
        # Find interior extrema in x = cos(w), using T_n(x) = cos(nw).
        series = np.zeros(2 * pairs)
        series[odd] = solution[:-1]
        roots = Chebyshev(series).deriv().roots()
        interior = np.arccos(roots[pairs - 1:][::-1])  # positive half of the paired roots
        if np.max(np.abs(interior - peaks[1:-1])) < 1e-10:
            break
        peaks[1:-1] = interior
    else:
        raise RuntimeError(f"Exchange did not converge for order {order}, width {width}")

    taps = quantize_float32(solution[:-1], basis, abs(solution[-1]))
    # Measure the float32 taps in float64 so FFT rounding does not mask ripple.
    coeff = np.zeros(order + 1, dtype=np.float64)
    coeff[order // 2] = 0.5
    coeff[1::2] = np.r_[taps[::-1], taps]
    return coeff


def verify(coeff, width):
    # Check between the exchange points as well. The FFT grid includes DC,
    # Nyquist and both band edges for every entry in FILTERS.
    freq, response = signal.freqz(coeff, worN=500001, fs=1.0, include_nyquist=True)
    gain = np.abs(response)
    last = round((0.5 - width) * (len(freq) - 1))
    passband = gain[:last + 1]
    stopband = gain[-last - 1:]
    error = np.max(np.abs(passband - 1))
    leakage = np.max(stopband)
    if not (error <= LIMIT and leakage <= LIMIT and coeff.sum() == 1):
        raise ValueError(f"Filter out of spec for order {len(coeff) - 1}")
    # Include the stopband edge as well as the interior sidelobe peaks.
    peaks, _ = signal.find_peaks(stopband)
    spread = np.ptp(20 * np.log10(stopband[np.r_[0, peaks]]))
    last_pass = np.flatnonzero(np.abs(gain - 1) > LIMIT)[0] - 1
    first_stop = np.flatnonzero(gain > LIMIT)[-1] + 1
    print(f"{len(coeff) - 1:5}   {width:.4f}   {error * 1e6:8.3f} ppm   "
          f"{np.ptp(passband) * 1e6:8.3f} ppm   {20 * np.log10(leakage):8.3f} dB   "
          f"{spread:7.3f} dB    {freq[first_stop] - freq[last_pass]:.5f}")
    return freq, gain


def report_cascade(filters):
    """Measure the default round trip, including images folded back by decimation."""
    print("\nRound trip through 90% of base-rate Nyquist")
    print("Factor   Delay       Peak error     P-P ripple")
    kernel = np.ones(1)
    for stage, order in enumerate((128, 32, 32, 32, 32), start=1):
        factor = 2 ** stage
        kernel = signal.upfirdn(filters[order], kernel, up=2)
        delay, remainder = divmod(len(kernel) - 1, factor)
        if remainder:
            raise ValueError(f"Fractional round-trip delay at {factor}x")
        # Both directions use the same FIR. Interpolation supplies the factor in gain.
        impulse = factor * signal.upfirdn(kernel, kernel, down=factor)
        freq, response = signal.freqz(impulse, worN=100001, fs=1.0, include_nyquist=True)
        error = (np.abs(response[freq <= 0.45]) - 1) * 1e6
        print(f"{factor:5}x   {delay:3} samples   {np.max(np.abs(error)):6.3f} ppm   {np.ptp(error):6.3f} ppm")


def render(filters):
    lines = []
    for order, width in FILTERS:
        name = f"kCoeff_{order}_{width * 100:02.0f}_100"
        lines.append("    template <typename FloatType>")
        lines.append(f"    static constexpr auto {name} = makeHalfband<FloatType>({{")
        taps = filters[order][1:order // 2:2]
        for i in range(0, len(taps), 4):
            lines.append("        " + ", ".join(f"{c:.9g}f" for c in taps[i:i + 4]) + ",")
        lines += ["    });", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true", help="replace the coefficient tables in the C++ header")
    mode.add_argument("--check", action="store_true", help="check the C++ tables against the design")
    parser.add_argument("--plot", action="store_true", help="plot frequency responses (requires matplotlib)")
    args = parser.parse_args()

    filters = {order: design(order, width) for order, width in FILTERS}
    if args.plot:
        import matplotlib.pyplot as plt
        _, (pb, sb) = plt.subplots(2, 1, figsize=(9, 7), layout="constrained")

    print("Order   Width     Peak error     P-P ripple     Peak stop    Peak spread   Width at 10 ppm")
    for order, width in FILTERS:
        freq, gain = verify(filters[order], width)
        if args.plot:
            pb.plot(freq[::10], (gain[::10] - 1) * 1e6, label=str(order))
            sb.plot(freq[::10], 20 * np.log10(np.maximum(gain[::10], 1e-9)), label=str(order))
    report_cascade(filters)

    if args.write or args.check:
        path = Path(__file__).with_name("halfband_coeffs.hpp")
        text = path.read_text()
        start = text.index("\n", text.index("scipy_coeff_calculation.py --write")) + 1
        end = text.rindex("    template <typename FloatType>", start, text.index("getCoeffByID"))
        expected = text[:start] + render(filters) + "\n" + text[end:]
        if args.write:
            path.write_text(expected)
        elif expected != text:
            raise SystemExit("Halfband coefficients differ. Regenerate with --write.")

    if args.plot:
        pb.set(xlim=(0, 0.25), ylim=(-12, 12), ylabel="Passband error (ppm)")
        sb.set(xlim=(0.25, 0.5), ylim=(-145, 0), ylabel="Gain (dB)", xlabel="Cycles per high-rate sample")
        for ax in (pb, sb):
            ax.grid()
            ax.legend(title="Order", ncol=3)
        plt.show()


if __name__ == "__main__":
    main()
