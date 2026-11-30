# Chain Reaction

A **VST3 + AU + Standalone** probabilistic drum machine inspired by the public description of [CRD Machine](https://kentaosborn.gumroad.com/l/crd-machine): boxes are drums, wires carry pulses with odds, and the groove rebuilds itself without falling apart.

Built with [JUCE 8](https://juce.com) so it runs as:

- **Standalone** app (no DAW required)
- **VST3** instrument inside Ableton Live (and other VST3 hosts)
- **AU** (`.component`) on macOS — also loadable in Ableton

This is an original implementation of that *chain-reaction* idea — not a binary reverse-engineer of the commercial plug-in.

What’s shipped over time: **[CHANGELOG.md](CHANGELOG.md)**. Palette ideas: **[docs/PALETTE-ROADMAP.md](docs/PALETTE-ROADMAP.md)**.

## Features

- Node graph: drag drum boxes, Shift-drag to wire them
- Weighted wire probability + delay (in 16th notes) — edit **Connection %** in the inspector
- **Sample module**: drop a WAV/AIFF/FLAC/OGG on empty canvas to create one (or add SAMPLE and drop/load a file); sample start + reverse
- Drop audio onto any existing module to replace its synth voice with the sample
- Per-module **envelope**: Attack, Hold, Decay, Sustain, Gate, Release, Curve, plus a pitch envelope — with a live preview
- Per-module **FX**: filter (LP / HP / BP, cutoff, resonance), drive, bitcrush, pan, delay send, reverb send
- **Global FX**: tempo-synced ping-pong delay, reverb, master LP/HP filter sweep, drive, glue compressor, output level, safety limiter
- **Sub** (deep sine with a pitch drop and click) and **Ghost Snare** (soft, brushy) modules
- **Feel** per module: ghost-note chance and level, flam chance and gap, and slow **drift** of pitch, velocity and outgoing connection odds
- **Parameter locks**: give any of the 16 steps of a module its own delay send, reverb send, cutoff, pitch, decay or level; lock the same values on a connection so every hit that travels through it is treated differently (an orange `L` marks locked modules and connections)
- **Swing** from 50 % (straight) to 75 %, on 16ths or 8ths; the tempo never drifts
- UI set in [JetBrains Mono](https://www.jetbrains.com/lp/mono/) (embedded; SIL OFL in `Resources/Fonts/OFL.txt`)
- Drum timbre: Tone / Snap / Color
- Randomize pattern (wire odds, delays, light tone/envelope variation)
- Save / load user presets (`.crpatch`) plus factory presets
- Seed pulses so the chain keeps running
- Per-box roll / burst / stutter / speed-up / slow-down chance
- Chaos, damage (saturation)
- Occasional dropouts, tape stops, reverb throws, half-time
- Pattern lock (captures a cycle and repeats it)
- Host tempo sync + MIDI drum output (GM map, channel 10)

## Build on macOS (Ableton) — same as Grass Lab

Ableton Live on Mac needs a **native macOS** build on Kirk’s Mac Studio (next to Grass Lab at `~/Vibes/grass-lab`). Full copy-paste playbook: **[docs/MAC.md](docs/MAC.md)**.

```bash
mkdir -p ~/Vibes && cd ~/Vibes
git clone --recurse-submodules \
  https://origin.cursor.com/git/kirk-johnson/tmp-cf09ddda9be01248.git \
  chain-reaction
cd ~/Vibes/chain-reaction
./scripts/build-macos.sh
```

Or the Grass Lab–style cmake targets:

```bash
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ChainReaction_Standalone --parallel
cmake --build build --target ChainReaction_VST3 --parallel
```

`build-macos.sh` fetches JUCE 8.0.6 if needed, builds universal VST3/AU/Standalone, and installs to:

- `~/Library/Audio/Plug-Ins/VST3/Chain Reaction.vst3`
- `~/Library/Audio/Plug-Ins/Components/Chain Reaction.component`
- `~/Applications/Chain Reaction.app`

Requirements: **Xcode** or **CLT** (`xcode-select --install`), **CMake** (`brew install cmake`).

```bash
ARCHS=arm64 ./scripts/build-macos.sh          # Apple Silicon only (faster)
SKIP_INSTALL=1 ./scripts/build-macos.sh       # build only
```

### Load in Ableton Live

1. Quit Live if open, then reopen (or **Preferences → Plug-Ins → Rescan**)
2. **Instruments → Plug-Ins → Chain Reaction** (VST3) or **AU Instruments**
3. Drop onto a **MIDI** track; press transport — follows project tempo

Cursor agents that should build on the Mac must run in a chat attached to the **Mac Studio My Machines worker** — a Linux cloud chat cannot drive that machine.

## Manual build (macOS / Windows / Linux)

```bash
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git libs/JUCE
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
# macOS universal (optional if using CMakeLists defaults on Apple):
# cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j
```

Artefacts land under:

```
build/ChainReaction_artefacts/Release/
  Standalone/Chain Reaction(.app / .exe)
  VST3/Chain Reaction.vst3
  AU/Chain Reaction.component          # macOS only
```

### Windows install

1. Copy the `.vst3` folder into `C:\Program Files\Common Files\VST3\`
2. Rescan plug-ins in Ableton
3. Load on a MIDI track as an instrument

### Standalone

Run the Standalone binary and hit **PLAY**. Use the same patch graph and controls.

## Using the patcher

| Action | How |
|--------|-----|
| Move a drum | Drag the box |
| Connect drums | Shift-drag from one box to another |
| Add a drum | Double-click the canvas, or pick a kind from **+ Add module** |
| New Sample module | Drop a WAV/AIFF/FLAC/OGG on empty canvas, or **+ Add module → SAMPLE** then drop / **Load sample...** |
| Sample on a drum | Drop an audio file onto an existing module |
| Delete | Select box/wire → **Delete** or Backspace |
| Inspect | Click a module: **Sound**, **Env**, **FX**, **Feel** and **Locks** tabs. Click a wire: connection %, delay and its locks |
| Lock a step | Module → **Locks**, click a step 1–16, tick the values to override (e.g. Delay send) |
| Swing | **Swing** and **Swing on** (16ths / 8ths) in the Machine section |
| Global FX | Bottom panel tabs: **Chaos FX**, **Delay**, **Reverb**, **Master** |
| Randomize | **Randomize** reshuffles wire odds / delays / light tone |
| Save / Load | **Save** / **Load** user presets (Documents/Chain Reaction) |
| Factory presets | Dropdown in the header |
| Lock pattern | **Lock** captures the evolving pattern and loops it (ghosts, flams and connection locks included) |

Module badges: **G** ghost notes, **F** flams, **~** drift, **L** step locks.

**Slow-Mo Space** preset: slow-motion trap drums in a dub space. A sparse kick and sub, a late snare that sometimes flams, ghost snares, trap hats that roll now and then (with a delay throw locked on step 15), and a crushed knock. The SNARE → KNOCK connection locks big delay and reverb sends for a dub throw.

**Seed**: set a module’s Seed every to `16` (every bar) so the chain restarts if it dies. Factory presets already seed the kick.

**Connection %**: click a wire (or the % chip on it), then drag **Connection %** in the inspector.

## Offline render test

Renders every preset (plus a sample module with all FX engaged) and checks for silence, clipping and NaNs. It also checks that swing keeps tempo and lands at 75/25, that ghost notes are softer, and that locks, ghosts and flams survive save/load:

```bash
cmake -B build -DCHAIN_REACTION_TESTS=ON
cmake --build build --target ChainReactionRenderTest
./build/ChainReactionRenderTest_artefacts/Release/ChainReactionRenderTest /tmp/cr-render
```

## Note on platforms

Linux builds (VST3 + Standalone) are verified in cloud/CI. Ableton itself runs on **macOS or Windows** — use `./scripts/build-macos.sh` on the Mac where you run Live. Same source builds Standalone + VST3 (+ AU on Apple) via JUCE.
