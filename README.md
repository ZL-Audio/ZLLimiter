<p align="center">
  <img src="docs/zlaudio.svg" width="7.5%" hspace="6.068%"/>
  <img src="docs/logo.svg" width="7.5%" hspace="6.068%"/>
</p>

# ZL Limiter
![pluginval](<https://github.com/ZL-Audio/ZLLimiter/actions/workflows/cmake_full_test.yml/badge.svg?branch=main>)
[![License](https://img.shields.io/badge/License-AGPLv3-blue.svg)](https://opensource.org/license/agpl-v3)
[![Downloads](https://img.shields.io/github/downloads/ZL-Audio/ZLLimiter/total)](https://somsubhra.github.io/github-release-stats/?username=ZL-Audio&repository=ZLLimiter&page=1&per_page=30)

ZL Limiter is a limiter plugin (work in progress).

<img src="https://drive.google.com/uc?export=view&id=1l4KmagJSuvgLAs1-O4I6pWfEkQosuQ6V" style="width:750px; max-width: 100%; height: auto" />

## Build from Source

### Install Dependencies

Please make sure `Clang` (`AppleClang 16+` or `LLVM/Clang 17+`), `cmake 3.25+`, `ninja` are installed and configured on your OS.

On Linux, you can install the remaining dependencies with the following command:

```console
sudo apt-get update && sudo apt install libasound2-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libfreetype-dev libfontconfig1-dev libxi-dev
```

### Clone and Build

Once you have set up the environment, you can clone the ZL Limiter code, populate all submodules, then configure & build the code. Please set:

- the variable `ZL_JUCE_FORMATS` as a list of plugin formats that you want, e.g., `"VST3;LV2"`
- the variable `ZL_HWY_STATIC_TARGET` as the SIMD target
  - If you are on x86-64 and your CPU supports SSE2, set `ZL_HWY_STATIC_TARGET=SSE2`.
  - If you are on x86-64 and your CPU supports SSE2/SSE4, set `ZL_HWY_STATIC_TARGET=SSE4`.
  - If you are on x86-64 and your CPU supports SSE2/SSE4/AVX2, set `ZL_HWY_STATIC_TARGET=AVX2`.
  - If you are on arm64, set `ZL_HWY_STATIC_TARGET=NEON`.
- the variable `ZL_ACCESSIBILITY` as whether accessibility support is on
  - The plugins only support accessibility (keyboard and screen reader) on macOS and Windows
  - If you want accessibility support, set `ZL_ACCESSIBILITY=ON`
  - If you don't want accessibility support, set `ZL_ACCESSIBILITY=OFF`
- If there are multiple compilers on your OS, you may need to pass extra flags to maker sure that cmake uses `LLVM/Clang`.
  - On Linux, you may pass `-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++`.
  - On Windows, you may pass `-DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl`.

```console
git clone https://github.com/ZL-Audio/ZLLimiter
cd ZLLimiter
git submodule update --init --recursive
cmake -B Builds -G Ninja -DCMAKE_BUILD_TYPE=Release -DZL_JUCE_FORMATS="VST3;LV2" -DZL_HWY_STATIC_TARGET="NEON" .
cmake --build Builds --config Release
```

After building, the plugins should have been copied to the corresponding folders. If you want to disable the copy process, you can pass `-DZL_JUCE_COPY_PLUGIN=FALSE`, find the binary folders under `Builds/ZLLimiter_artefacts/Release` and copy them manually.

## AI Transparency

LLMs assist across various stages of this project's development. All code, documentation, and design choices are either authored or reviewed by the maintainer, who takes full responsibility for the quality, safety, and licensing of the final output.

## License

ZL Limiter is licensed under AGPLv3, as found in the [LICENSE.md](LICENSE.md) file. However, the [logo of ZL Audio](assets/zlaudio.svg) and the [logo of ZL Limiter](assets/logo.svg) are not covered by this license.

Copyright (c) 2023-2026 [zsliu98](https://github.com/zsliu98)

JUCE framework from [JUCE](https://github.com/juce-framework/JUCE) ([license](licenses/JUCE_LICENSE.md)).

JUCE template from [pamplejuce](https://github.com/sudara/pamplejuce) ([license](licenses/pamplejuce_LICENSE.txt)).

[ZLGUI](https://github.com/ZL-Audio/ZLGUI) by ZL Audio ([license](https://github.com/ZL-Audio/ZLGUI/blob/main/LICENSE.md)).

[Highway](https://github.com/google/highway) by [Google](https://github.com/google) ([license](licenses/highway_LICENSE.md)).

[Material Symbols](https://github.com/google/material-design-icons) by [Google](https://github.com/google) ([license](licenses/material-design-icons_LICENSE.txt)).

[inter](https://github.com/rsms/inter) by [The Inter Project Authors](https://github.com/rsms/inter) ([license](licenses/inter_OFL.md)).

[xoshiro256**](https://prng.di.unimi.it/xoshiro256starstar.c) by David Blackman and Sebastiano Vigna, with [SplitMix](https://prng.di.unimi.it/splitmix.c) seeding by Sebastiano Vigna ([license](licenses/xoshiro256starstar_LICENSE.txt)).

ATH A noise-shaping reference from [SSRC](https://github.com/shibatch/SSRC) by Naoki Shibata ([license](licenses/SSRC_LICENSE.txt)).

## References

Darabundit, Champ C., and Jonathan S. Abel. [*Conformal Maps for the Discretization of Analog Filters Near the Nyquist Limit.*](https://www.dafx.de/paper-archive/2021/proceedings/papers/DAFx20in21_paper_15.pdf). DAFx. (2021).

Yuriy Ivantsov. *On the Ideal Bilinear and Biquadratic Digital Filter*. (2025).
