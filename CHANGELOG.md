# Changelog

All notable changes to **Refractor** (formerly Chain Reaction) live here. Newest first.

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
- **Layer slots** — optional second synth voice on any module (level, pitch, decay); fires with every hit
- **Mixer tab** — click Mixer again (or the previous play view) to leave without changing playback mode
- **Neural bottom panel** — taller card and padded slider rows so controls stay inside the frame
- **Bass sculpt** on Sub — dubby sine baseline plus Sine, Wobble, LFO rate/shape, **FM ratio/index/decay**, OTT, Grit, Filter; **Dice bass** cycles Dubby sine / Pressure / Dirty / Filtered / Wobble / Growl / FM punch
- **Sound DNA** (Randomize → Sound DNA) — mutates tone, envelope, filter and sends around the current sound, biased toward a family: Nudge, Muted, Delayed, Low chaos, Technical; all modules or the selected one only
- **Tone drift** (Neural) — Hebbian on tone: each fire pulls a module's color and cutoff toward the module that triggered it, with slow pull-back home; Reset memory restores the original tone
- **Spacebar play/stop** in Standalone (in a host, Space stays with the host transport)
- **BPM entry** — the BPM value is always shown; click it to type a tempo; BPM is whole numbers only
- **Pattern generator** (Sequencer toolbar, inspired by Isotonik's Patternarium) — rolls steps only (on/off, velocity, chance); sound, envelope, FX, feel, machine and master are untouched
  - Style picker: Any, four-on-the-floor, techno, house, dub techno, broken beat, breaks, dnb, dembow, half-time, minimal, electro
  - Role-aware library: kick, bass, snare/clap, ghost, hats, open hat, perc and texture get parts that fit together (backbeats, offbeat hats, kick anchors)
  - **Roll pattern** rewrites every lane, **Roll lane** only the selected module; **Variation** sets how far the roll strays from the template (shifts, drops, ghosts, pickups, humanize) while kick and backbeat anchors stay put
  - **Vary** mutates the current pattern a little so it stays recognisable
  - **Like** saves the current pattern as a favourite (`~/Documents/Refractor/Pattern Favourites.xml`); **Favourites** menu recalls it to all lanes or one lane, or deletes it; favourites also seed some future rolls of the same style
  - The main Randomize → pattern in Sequencer mode now uses the musical generator instead of pure chance

### Changed
- **Mixer strips** — big MUTE and SOLO buttons at the bottom of each strip; larger pan and EQ knobs with LOW / MID / HIGH / PAN labels under the fader; wider strips
- **Right-click menu** on the graph opens at the cursor (the new module still lands where you clicked)
- **Product name** is now **Refractor** (VST3 / AU / Standalone, UI brand, user preset folder)
- Master/machine defaults lean warmer and more Drift-like (delay/reverb/glue, lower chaos/damage)
- Texture voice softened and shortened; richer per-hit variation
- Neural engine rewritten so wired pulses actually fire (not kick-only activation glow)
- Smaller header type so Play, Lock, Randomize, Palette, Save, Load, preset, and add sit on one row
- **New look: minimal dark hardware UI** — monochrome palette (near-black, charcoal cards, white for active), letter-spaced monospace captions, roomy rounded cards, dot grids instead of line grids
  - Pill sliders with dot detents, a round white knob, and a fill drawn from zero (bipolar for pan, pitch, EQ); values show only on hover/drag — double-click the value to type one
  - Vertical pill faders and minimal ring knobs in the Mixer; pill buttons and dropdowns with a chevron; Play is the one solid button
  - Graph modules are quiet cards with a muted per-type colour dot — the only colour in the UI; activity and neural glow use that tint
  - Sequencer, mod matrix, lock editor, tone pad, envelope and sample views share the same kit

### Fixed
- **Randomize no longer sounds high, chirpy and tinny** — rolls lean dark/warm: pitch mostly down, lower snap/color, pitch sweeps keep each drum's direction and stay gentle, module filters favour lowpass (highpass only as a mild low-cut on hats/cymbals, no random bandpass), less crush/resonance, master filter mostly warm lowpass
- **Seq presets in Neural / Reaction** — the Seq Four Floor / Broken Seven / Hat Rain presets no longer pile every module on top of each other with no wires: they now have a layout and wiring, stacked modules are spread into a ring automatically, and a patch with no wires gets a starter loop (kick feeds the rest) when you switch to Neural or Reaction
- **BPM slider** in Standalone actually drives reaction timing (host playhead no longer overrides with a fixed tempo)

### Docs
- `docs/PALETTE-ROADMAP.md` — Peak Oil / Basic Channel palette build plan

### Planned
- **UI refresh, part 2** — smooth curve displays with draggable nodes (EQ / filter response in the Mixer and module FX, envelope shape in the Envelope tab); simpler header with a plain `+` for add module
- **Help panel on hover** — hovering any control, tab, or module shows what it does in a small info panel (name, what it affects, typical range), so you can learn the instrument without leaving the canvas
- **Stereo width** — per-module width control (mono → wide) in the Mixer and module FX, plus a master width
- **More palettes** — expand beyond the current 10 packs (e.g. more dub/techno, ambient, electro, breaks and industrial skins)
- **Palette morph matrix** — a new view where 2–4 palettes sit at the corners of an XY pad; drag a puck to crossfade every module's tone, envelope, filter and sends plus the master between them, live while playing; puck position saves with the patch and is MIDI-mappable / LFO-able
- **Sample zoom, trim and slice** — zoom into the sample waveform (scroll / pinch, drag to pan) and set start/end and fades precisely with the mouse; click to add slice markers and send slices to new Sample modules or step locks
- **MIDI mapping** — a MIDI Map tab for hardware like the Korg nanoKONTROL
  - Assign any CC (knob, fader, button) to any parameter on any module, plus global and master controls
  - MIDI learn: click a parameter, move a control, done; a mapping list shows CC → module · parameter with min/max range and invert
  - Buttons can toggle (mute, solo, lock, play) or trigger (randomize, Sound DNA, palette)
  - Mappings save with the patch; works in Standalone (MIDI input device picker) and as a plugin (host MIDI)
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
