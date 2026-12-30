RMA PAN-WR88 1.1 - Free channel strip (VST3 and LV2, Linux x86_64) - BETA

REQUIREMENTS
A 64-bit Intel or AMD processor and glibc 2.35 or later (Ubuntu 22.04,
Debian 12, Fedora 36 or newer).

INSTALL
Close your DAW, unpack this file and copy the format that you use:

   mkdir -p ~/.vst3 ~/.lv2
   cp -r "RMA PAN-WR88.vst3" ~/.vst3/
   cp -r "RMA PAN-WR88.lv2" ~/.lv2/

Then re-scan your plug-ins.

UNINSTALL
Delete the same folders. Your own presets are in ~/.config/RMA/PAN-WR88

CONTROLS
Volume       Final level, after the EQ
Pan          Balance between left and right
Gain         Level into the preamp. The higher, the more it distorts
Peak         Lights when the preamp has 6 dB of headroom left
Line/Pad/Mic How hard the preamp works: clean, warmer, driven. One at a time,
             for any instrument
Bias         Cold: thin, grainy, breaking up as notes fade. Hot: thick, round,
             full of even harmonics. The centre is the console
Equalizer    High 4, 8 or 12 kHz, Mid 400 Hz to 6.3 kHz, Low 60, 120 or 240 Hz,
             12 dB up or down
80 Hz        Low cut, 18 dB per octave
Phase        Inverts the polarity
Oversampling Off, 2x, 4x or 8x: cleaner distortion, more CPU. Off has no
             latency. Projects at 88.2 kHz or more use as much as is useful

Double-click a control to reset it. Right-click it to type a value. The display
shows the value of the control under the mouse. Click the display for presets.

NOTES
- Beta. Provided as is, without warranty. You use it at your own risk.
- The equalizer follows the published curves of a Japanese recording console of
  the 1980s. The code and the panel are original. Independent project, not
  affiliated with any hardware manufacturer.

VST is a registered trademark of Steinberg Media Technologies GmbH.
