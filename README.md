# Chain Reaction

A **VST3 + Standalone** probabilistic drum machine inspired by the public description of [CRD Machine](https://kentaosborn.gumroad.com/l/crd-machine): boxes are drums, wires carry pulses with odds, and the groove rebuilds itself without falling apart.

Built with [JUCE 8](https://juce.com) so it runs as:

- **Standalone** app (no DAW required)
- **VST3** instrument inside Ableton Live (and other VST3 hosts)

This is an original implementation of that *chain-reaction* idea — not a binary reverse-engineer of the commercial plug-in.

## Features

- Node graph: drag drum boxes, Shift-drag to wire them
- Weighted wire probability + delay (in 16th notes)
- Seed pulses so the chain keeps running
- Per-box roll / burst / stutter / speed-up / slow-down chance
- Chaos, damage (saturation), swing
- Occasional dropouts, tape stops, reverb throws, half-time
- Pattern lock (captures a cycle and repeats it)
- Host tempo sync + MIDI drum output (GM map, channel 10)
- Three factory presets (Breakcore / IDM / Half-Time)

## Build (macOS / Windows / Linux)

Ableton runs on **macOS or Windows**. Build the plug-in on the same OS you use for Live.

### Requirements

- CMake 3.22+
- C++17 compiler (Xcode on Mac, MSVC on Windows, GCC/Clang on Linux)
- JUCE 8.0.6 (cloned into `libs/JUCE`, or auto-fetched by CMake)

```bash
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git libs/JUCE
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

Artefacts land under:

```
build/ChainReaction_artefacts/Release/
  Standalone/Chain Reaction(.app / .exe)
  VST3/Chain Reaction.vst3
  AU/Chain Reaction.component          # macOS only
```

## Install in Ableton Live

### macOS

1. Copy `Chain Reaction.vst3` into:
   - `~/Library/Audio/Plug-Ins/VST3/`  
     or `/Library/Audio/Plug-Ins/VST3/`
2. Restart Live (or **Preferences → Plug-Ins → Rescan**)
3. Find **Chain Reaction** under Instruments / Plug-Ins
4. Drop it on a MIDI track
5. Press Live’s transport — the machine follows project tempo

### Windows

1. Copy the `.vst3` folder into:
   - `C:\Program Files\Common Files\VST3\`
2. Rescan plug-ins in Ableton
3. Load on a MIDI track as an instrument

### Standalone

Run the Standalone binary and hit **PLAY**. Use the same patch graph and controls.

## Using the patcher

| Action | How |
|--------|-----|
| Move a drum | Drag the box |
| Connect drums | Shift-drag from one box to another |
| Add a drum | Double-click the canvas, or pick a kind from **+ ADD** |
| Delete | Select box/wire → **DELETE** or Backspace |
| Inspect | Click a box or wire — edit roll, seed, chance, delay, etc. |
| Presets | Dropdown in the header |
| Lock pattern | **LOCK** captures the evolving pattern and loops it |

**Seed**: set a box’s Seed to `16` (every bar) so the chain restarts if it dies. Factory presets already seed the kick.

## Note on platforms

This repo is developed and verified on Linux in CI/cloud. Ableton itself runs on macOS/Windows — build the VST3 on the machine where you run Live (or cross-compile with the appropriate toolchain). Same source builds Standalone + VST3 on all three desktop platforms via JUCE.
