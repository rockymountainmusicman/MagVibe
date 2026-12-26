# MagiVibe
(MagVibe until version 1.4. The plugin files on Windows and the Mac keep that name, so older sessions still find it.)

Circuit model of an optical vibrato and tremolo pedal, VST3 + Standalone (Windows).
An LED-driven photoresistor lights up quickly and fades slowly. The Mode menu chooses what it does to the signal:
- **Tremolo**: the photoresistor sits in a voltage divider with C2 (solved per sample), so it modulates level and low end.
- **Vibrato**: the photoresistor and C2 form a phase shifter, so it bends the pitch and leaves the level steady.
- **Full Pedal**: a whole hand-built pedal. A MOSFET booster (the Boost knob) feeds the vibrato, and a JFET stage follows it.
  Boost at 0 % is the pedal as built, with a fixed 5k resistor in the booster. Turning Boost up changes the tone, not the volume. Level (VOL) is the pedal's volume knob, ahead of the JFET stage: clean at normal volume, warmer as it goes up. Cells is the number of light sensors: 1 is the pedal as built, up to 4 bend the pitch further, as in a Uni-Vibe.

The Output menu chooses Mono or Stereo. **Mono** treats each channel the same, as the pedal does. **Stereo** keeps the pedal in
the centre and adds a copy shifted up a few cents on the left and one shifted down on the right (TheMitch's micro pitch voices).
Micro Pitch sets the shift, Time how late the copies are, and Width how loud the copies are. Stereo needs a stereo track, or a mono track with a stereo output.

Controls: Mode, Output, Micro Pitch, Time and Width (Stereo only), Boost and Cells (Full Pedal only), Speed (RATE on the panel), Depth, Bulb Lag, Osc Shape, Drive (Q1 clipping), Dry/Wet, Level (VOL on the panel). Settings saved before 1.1 open in Tremolo.
Licence note: JUCE is AGPLv3/commercial - see juce.com/juce-8-licence.

## Presets and window
The panel is hammered gunmetal, after Magi-Vibe 001, the hand-built pedal; the name on it follows the brush strokes on the pedal. A preset menu loads factory settings; presets never change the output level. The window is resizable. Mono, stereo and mono-in/stereo-out are supported.

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **MagiVibe-Windows** (from *Build*): run `MagiVibe-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`, the app to
  `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **MagiVibe-Mac** (from *Build Mac*): open `MagiVibe-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand), and the app in *Applications / Umberfield Audio* with a Desktop shortcut if you want one. It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **MagiVibe-Linux** (from *Build*): unpack `MagiVibe-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`, the app to
  the applications menu, with a Desktop shortcut if you want one.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).
