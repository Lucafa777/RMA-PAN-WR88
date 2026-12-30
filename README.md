# RMA PAN-WR88

Free channel strip: VST3 (Windows, macOS, Linux), AU (macOS) and LV2 (Linux). Beta.

![The panel](docs/panel.png)

**Signal path:** phase > preamp (Gain, Line/Pad/Mic, Bias) > 3-band equalizer > 80 Hz low cut > volume > pan.

- The equalizer follows the published curves of a Japanese recording console of the 1980s.
- **Line, Pad and Mic** set how hard the preamp works, for any instrument: clean, warmer, driven.
- **Bias** shapes the distortion, from thin and grainy to thick with even harmonics.
- **Oversampling** Off, 2x, 4x or 8x. Off has no latency.
- Double-click a control to reset it, right-click it to type a value.

## Build

You need CMake 3.22 and a C++17 compiler (Visual Studio Build Tools, Xcode or GCC). JUCE 8 is downloaded by the first command.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Windows, `atualizar.bat` does all of this and installs the plugin.

Each push builds and tests the three systems under **Actions**. A tag such as `v1.0.0` also collects the downloads in a draft release.

## Good to know

- `Source/dsp/ChannelStrip.cpp` is the sound, `Source/Presets.cpp` the presets, `art/` the 3D scene of the panel.
- Never rename the parameter IDs in `Source/Parameters.h`: saved projects depend on them.
- Made with [JUCE](https://juce.com), under its own licence terms. The typeface is Barlow, under the SIL Open Font License.
- Independent project, not affiliated with any hardware manufacturer.
