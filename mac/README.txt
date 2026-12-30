RMA PAN-WR88 1.1 - Free channel strip (AU and VST3, macOS) - BETA

REQUIREMENTS
macOS 10.13 or later. One download for both kinds of Mac: Apple silicon
(M series) and Intel.

INSTALL
The plug-in is not notarized by Apple, because that needs a paid developer
account. macOS blocks the installer the first time, and you allow it once:

1. Close your DAW, unzip this file and double-click "RMA PAN-WR88 Installer.pkg".
   When the warning appears, close it. Do not move the file to the Trash.
2. Open System Settings > Privacy & Security, scroll down to the message about
   RMA PAN-WR88 and click Open Anyway.
3. Follow the installer. You can choose AU, VST3 or both.
4. Open your DAW and re-scan your plug-ins. Restart the Mac if the AU does not
   show up in Logic Pro or GarageBand.

MANUAL INSTALL (if the installer does not work for you)
1. Copy the plug-ins from the "Manual install" folder:
   RMA PAN-WR88.component  to  /Library/Audio/Plug-Ins/Components
   RMA PAN-WR88.vst3       to  /Library/Audio/Plug-Ins/VST3
2. Open Terminal and paste these lines, for the files you copied. They remove
   the download block from this plug-in only:

   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/RMA PAN-WR88.component"
   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/RMA PAN-WR88.vst3"

UNINSTALL
Delete the two files from the folders above. Your own presets are in
~/Library/Application Support/RMA/PAN-WR88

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
Audio Units, Logic Pro, GarageBand and macOS are trademarks of Apple Inc.
