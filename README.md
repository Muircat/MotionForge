# MotionForge

A multiband, wave-driven multi-effect plugin (VST3 / AU / Standalone), built with JUCE.
You draw a wave and it drives an effect, in time with the host. Ten effect modules can be
stacked in any order, and each one can split the signal into three bands with a separate wave per band.

![UI](docs/screenshot.png)

## Install (Windows)

1. Open the repository's **Releases** page and download `MotionForge-Setup.exe`.
2. Double-click it and click through the setup. It installs `MotionForge.vst3` into `C:\Program Files\Common Files\VST3`.
3. Open your DAW and rescan plugins.

Windows may show "Windows protected your PC", because the installer isn't code-signed. Click **More info**, then **Run anyway**.
To uninstall, use Windows **Settings > Apps**.

## Modules ("shapers")

| Module  | What the wave controls | Module controls |
|---------|------------------------|-----------------|
| Volume  | gain (pumping, gating, ducking) | Depth |
| Filter  | cutoff (exponential between Low and High) | Type: LP12/LP24/HP12/HP24/Band/Notch/Peak, Low, High, Reso |
| Pan     | pan position | Depth |
| Width   | stereo width (mid/side) | Min, Max (0–200 %) |
| Time    | time offset (tape stop, half-time, stutter) | Range in ms or tempo-synced (1/32 to 1 bar) |
| Noise   | noise level | Level, Color (dark/bright), Follow (ducks to the input), Stereo |
| Crush   | bit depth + sample-rate reduction | Bits, Downsample, Treble Tame (smooths harshness as the crush gets stronger) |
| Drive   | drive amount | Type: Soft/Hard/Fold/Tube/Rectify, Drive, Tone, Output |
| Liquid  | sweep centre | Type: Flanger/Chorus/Phaser, Centre Lo/Hi, Feedback |
| Reverb  | reverb send | Size, Damping, Width, Level |

## Shared controls on every module

- **Rate Mode**: Sync (follows the host tempo, 8 bars to 1/32 including dotted and triplet values), Hz (free-running), MIDI Trig (a note-on restarts the wave), Audio Trig (a transient restarts the wave).
- **Source**: LFO Wave, or Envelope. In Envelope mode the wave becomes a transfer curve: x is the input level (-48 to 0 dB) and y is the modulation amount. Attack, Release and Env Gain set how it responds.
- **Phase** (offset), **Smooth** (click-free modulation), **Mix**.
- **Multiband**: 1 band or 3 bands (Linkwitz-Riley crossovers, with adjustable Lo/Hi). Each band has its own wave and its own Amount.

## Global controls

Input and output gain, global Mix, Trigger Threshold, Detector (main input or **sidechain** bus), and Trigger mode (Loop or One-shot).

## Wave editor

- Click to add a point and drag to move it. Double-click or right-click a point to delete it.
- Drag the small ring in the middle of a segment to curve it. Right-click the ring to straighten it again.
- Grid (2 to 32 divisions) with snapping. Hold Shift to place points freely.
- Load shape: Sine, Triangle, Saws, Square, Pump, Pump Hard, Gates, Trance Gate, Stairs, Tape Stop, Half-Time, Bounce, Random…
- Invert, Mirror, Copy/Paste (also between modules), and "To all bands".
- The background shows the audio before (grey) and after (colour) the module, folded onto one wave cycle, with a live playhead.

## Signal chain

The left rack holds the power switches and lets you reorder modules with the arrows. Audio runs from top to bottom.
Module order and every wave are saved with the plugin state.

## Factory presets

Init, Pump 1/4, Multiband Pump, Half-Time, Tape Stop (1 Bar), Filter Wobble 1/8, Stereo Swirl, Lo-Fi Gate,
Reverb Swells, Kick Ducker (Sidechain), Noise Riser, Flanger Sweep, Drive Swells, Envelope Filter.
They also show up as programs in your DAW.

## Building

Requirements: CMake 3.22+, a C++17 compiler (Xcode on macOS, Visual Studio 2022 on Windows). JUCE 8 is downloaded automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

On macOS, add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` for a universal build.

The output goes to `build/MotionForge_artefacts/Release/` (VST3, AU on macOS, and Standalone). Copy the plugin to:

- macOS: `~/Library/Audio/Plug-Ins/VST3/` and `~/Library/Audio/Plug-Ins/Components/`
- Windows: `C:\Program Files\Common Files\VST3\`

If the AU doesn't appear on macOS, run `killall -9 AudioComponentRegistrar` and rescan.

**Without installing anything:** push this folder to a GitHub repository. The included workflow
(`.github/workflows/build.yml`) builds macOS (universal), Windows and Linux binaries, which you can download from the run's **Artifacts**.

### Sidechain

Enable the plugin's sidechain input in your DAW, route a kick into it, set **Detector = Sidechain**, and set a module's Rate Mode to **Audio Trig** (see the "Kick Ducker" preset).

### Tests

```bash
cmake -B build -DMOTIONFORGE_BUILD_TESTS=ON && cmake --build build --target RenderTest
./build/RenderTest_artefacts/Release/RenderTest /tmp
```

The test renders every preset plus a stress setting (all modules on, 3 bands, random waves, all rate modes, with MIDI).
It checks the output for NaN and Inf values and for level blow-ups, round-trips the plugin state, and saves UI snapshots.

## Code layout

- `Source/Params.h` – parameter layout, module definitions, sync rates
- `Source/ShapeCurve.h` – breakpoint wave (points + tension), lock-free lookup table, shape library
- `Source/ShaperDsp.h` – the ten effect DSP modules
- `Source/PluginProcessor.*` – LFO/trigger/envelope engine, multiband split, chain, state, presets
- `Source/PluginEditor.*` – wave editor, module rack, control panels, look and feel

## License note

JUCE is dual-licensed: AGPLv3, or a commercial JUCE license. If you distribute closed-source binaries, you need a JUCE license.
