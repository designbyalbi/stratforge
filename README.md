# StratForge – Electric Guitar VST3 for FL Studio

A playable electric-guitar instrument (MIDI in, stereo audio out) with a full amp chain.

## Getting the plugin (pick ONE)

### A) No installs: let GitHub build it for you (easiest)
1. Create a free account on github.com and make a new **empty repository**.
2. Upload everything in this folder (drag & drop works; keep the `.github` folder).
3. Open the **Actions** tab -> wait ~10 minutes for "Build StratForge VST3" to turn green.
4. Open the finished run -> download the artifact `StratForge-VST3-windows-latest` and unzip it.
   You get a folder called `StratForge.vst3`.

### B) Build locally on Windows
Install: Visual Studio 2022 (workload "Desktop development with C++") and CMake, then in this folder:
```
cmake -B build
cmake --build build --config Release
```
Result: `build\StratForge_artefacts\Release\VST3\StratForge.vst3`
(A `Standalone\StratForge.exe` is built too, handy for testing without FL Studio.)

## Installing in FL Studio
1. Copy the `StratForge.vst3` folder to `C:\Program Files\Common Files\VST3\`
2. FL Studio -> Options -> Manage plugins -> **Find installed plugins** (Verify plugins).
3. Add it: Channels -> **+** -> More plugins -> search "StratForge", then play it from the Piano roll.

## Controls
- **String / Pickup**: Sustain, Brightness (string damping), Pick Hardness, Pick Position,
  Pickup Position (bridge = thin/bright, neck = round), Palm Mute, Release, Pitch-bend range.
  Mod wheel adds extra palm mute. Sustain pedal works. 8-note polyphony (chords OK).
- **Distortion**: Gain (0-50 dB), Type (Overdrive / Tube / Distortion / Metal / Fuzz), Asymmetry,
  Tight (low-cut before the distortion), Tone, Level. Runs 4x oversampled to avoid aliasing.
- **EQ / Cabinet**: Bass, Mid (+ Mid Freq), Treble, Presence, plus cab sim (Off / 1x12 / 2x12 / 4x12).
- **Chorus / Delay (ping-pong) / Reverb**, and Master volume.
- 9 factory presets (Clean Sparkle, Classic Rock, Blues Lead, Metal, Palm-Muted Chug, Fuzz Face, Ambient...).
- All knobs can be automated in FL Studio. Double-click a knob to reset it.

## Tips
- Chords sound best with a slight strum: nudge the notes a few ticks apart in the Piano roll.
- Low notes (E2 and below) + Metal type: raise **Tight** to ~250 Hz for a clean chug.
- Use velocity: harder velocity = brighter, louder pick attack.

## Tweaking the code
Parameters: `Source/Params.h`. Sound engine: `Source/GuitarVoice.h` (string) and
`Source/PluginProcessor.cpp` (distortion, EQ, cab, FX, presets).
