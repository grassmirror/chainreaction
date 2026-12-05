# Changelog

All notable changes to **Chain Reaction** live here. Newest first.

Format loosely follows [Keep a Changelog](https://keepachangelog.com/).  
When we ship something, append under **Unreleased** (or cut a dated section).

---

## Unreleased

### Added
- **Palette packs** — sound/FX/master skins that keep the graph; **Palette** menu with Basic Channel Fog, K Wata Lab, Low End Activist, Paperclip Minimiser, Topdown Dialectic, Dry Booth
- **Mixer** view — per-module strips with level fader, live peak meters, pan, mute/solo, and 3-band EQ (L/M/H, ±12 dB)
- **STING** module — dub-techno chord/sting voice (stacked partials, closing filter hang); factory preset **Sting Fog**
- **Dub character** on the global delay bus — wow, smear, darker repeats, wider ping-pong, more delay→reverb spill
- **Sample waveform editor** — visual waveform with drag start/end, fade-in/out, reverse; trim params saved in patches
- **Tone shape pad** for synth modules — XY Tone×Color, scroll for Snap, live voice sketch
- **Neural** playback mode — sparse rhythmic net with activation, refractory, inhibition, density cap, metric bias, Hebbian weights; Neural view + graph glow/weight viz
- **Sequencer** mode — Opal-style 16-step lanes with velocity, chance, locks, per-lane length
- **LFOs + Mod Matrix** — four LFOs, bipolar mappings into module/wire/global params
- **BLIP** voice — K Wata–style short technical plings (chirped FM)
- **TEXTURE** voice — organic dusty wash (short sustain, per-hit morph)
- Factory preset expansion toward Dub Techno Drift universe (**Rim Delay Room**, **Warehouse Fog**, **Basic Channel Pulse**, etc.); Drift as default startup preset
- Randomize menu with selectable groups (pattern, sound, envelope, FX, feel, rolls, machine, master, LFOs, mod routes)
- **More palette packs** — Shed Floor, Rhythm & Sound, Pole Click, Regis Pressure — plus **Randomize palette**
- **Right-click the graph** to add a module (or delete the one under the cursor)
- **Hear** toggle in the inspector — pulses the selected module while you sculpt it
- **Texture cloud** — Grain, Spray, and Freeze on the Texture module (chopped grains, pitch scatter, held recirculation)
- **Tape grit** on the Master tab — wow, soft saturation, dropouts, and azimuth; a little is on by default in Drift space

### Changed
- Master/machine defaults lean warmer and more Drift-like (delay/reverb/glue, lower chaos/damage)
- Texture voice softened and shortened; richer per-hit variation
- Neural engine rewritten so wired pulses actually fire (not kick-only activation glow)
- Smaller header type so Play, Lock, Randomize, Palette, Save, Load, preset, and add sit on one row

### Fixed
- **BPM slider** in Standalone actually drives reaction timing (host playhead no longer overrides with a fixed tempo)

### Docs
- `docs/PALETTE-ROADMAP.md` — Peak Oil / Basic Channel palette build plan

### Planned
- **Bass sound design** — keep simple dubby sine as baseline; add wobbles, OTT-style upward compression, dedicated LFO, and bass-input randomize that cycles through varied bass flavors (sub / pressure / dirty / filtered)
- **Mixer tab toggles** — click Mixer again to leave it; switching back to Reaction should not change the mix that was playing
- **Neural bottom panel fit** — the neural sliders run outside their card and sit too close to the edge; keep them inside with proper padding

---

## 0.1.0 — earlier foundation

### Core
- Probabilistic **reaction graph**: drum modules, weighted wires (chance + delay in 16ths), seed pulses
- Playback: rolls / burst / stutter / speed-up / slow-down, chaos, damage, pattern lock
- Occasional chaos FX: dropout, tape stop, reverb throw, half-time
- Host tempo sync + MIDI drum out (GM map, ch. 10)
- Save/load `.crpatch` + factory presets
- JUCE 8 **VST3 / AU / Standalone**; macOS build/install scripts

### Sound & design (pre-Mixer era)
- Synth drum kinds (kick, snare, hats, clap, tom, rim, perc, crash, sub, ghost snare, sample)
- Per-module Tone / Snap / Color
- Per-module envelope (AHDSR + curve + pitch env) with live preview
- Per-module insert FX: filter, drive, crush, pan, delay/reverb sends
- Global delay, reverb, master filter, glue, output, limiter
- Feel: ghosts, flams, pitch/velocity/chance drift
- Parameter locks on steps and wires
- Swing (16ths or 8ths)
- Sample module + drop-to-replace on any module (start + reverse)
- Modern inspector UI (JetBrains Mono), labeled controls

### Presets & polish
- Early factory set including **Dub Techno Drift**
- Layout/UX polish, Mac Studio / Ableton build docs (`docs/MAC.md`)

---

## How to update this file

1. Under **Unreleased → Added / Changed / Fixed**, add a bullet when something lands.
2. When you tag a release, rename **Unreleased** to a version + date and start a fresh Unreleased section.
3. Prefer “why it matters” over file lists — e.g. “STING module for Basic Channel–style hangs” not “added DrumKind::chord”.
