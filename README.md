# Sidekick By Eremyx  (VST3 sidechain volume shaper)

## Easiest way to get the .vst3 (no programming tools needed) - GitHub Actions
1. Create a free GitHub account and a new empty repository.
2. Upload ALL files from this folder (keep the folder structure, including `.github/workflows/build.yml`).
3. Open the repository's **Actions** tab. The "Build Sidekick" job runs automatically (about 10-15 min).
4. Open the finished run and download **Sidekick-VST3-windows-latest** (or macos).
5. Unzip. Copy the folder `Sidekick By Eremyx.vst3` to `C:\Program Files\Common Files\VST3\` (Windows)
   or `/Library/Audio/Plug-Ins/VST3/` (macOS).
6. In Ableton Live: Preferences > Plug-ins > rescan. Find it under Plug-ins > VST3 > Eremyx.

## Build locally on Windows
Install Visual Studio 2022 (Desktop development with C++) and CMake, then in this folder:
    cmake -B build -G "Visual Studio 17 2022"
    cmake --build build --config Release
Result: build\Sidekick_artefacts\Release\VST3\Sidekick By Eremyx.vst3

## Using it
* Mode "Internal": ducks in time with the host tempo (Rate = length of one curve cycle).
* Mode "Sidechain": in Live, load Sidekick on the bass/pad track, then in the plugin's title bar
  choose "Audio From" = your kick track (the sidechain section). Duck starts when the kick passes Threshold.
* Mode "MIDI": any MIDI note-on triggers the curve (for hosts that send MIDI to effects).
* Draw the curve with the mouse. Double-click / right-click resets to the selected preset.
* BASS ALIGN: splits at Crossover, ducks the bass band with Low Mix, offsets its curve with Align (ms),
  ZERO-X commits bass gain changes only at zero-crossings (no clicks/distortion), POL flips low-band polarity.

Licence note: JUCE is AGPLv3 / commercial. Personal use is fine; if you distribute the plugin, comply with the
AGPL (publish source) or buy a JUCE licence.
