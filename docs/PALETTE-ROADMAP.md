# Refractor — Sonic Palette Roadmap

Inspired by Peak Oil / adjacent: K Wata, Low End Activist, Paperclip Minimiser, Basic Channel, Topdown Dialectic.

## Build order

1. **Chord/sting module + dub-character delay bus** — biggest jump toward Basic Channel / Topdown ← *done*
2. **Palette packs** (sound/FX only) for Peak Oil families ← *done*
3. **Texture → granular cloud** + **tape grit** ← *done*
4. **Layer slots** on modules (synth + sample / blip + texture) ← *done*

## Also shipped

- **Mixer view** — per-module level, pan, mute/solo, live meters, 3-band EQ; click Mixer again to leave without changing playback mode
- **Palette** button — Basic Channel Fog, K Wata Lab, Low End Activist, Paperclip Minimiser, Topdown Dialectic, Dry Booth, Shed Floor, Rhythm & Sound, Pole Click, Regis Pressure; **Randomize palette**
- **Right-click** the graph to add a module; **Hear** pulses the selected sound while sculpting
- **Layer** tab — optional second synth voice (level, pitch, decay)
- Neural bottom panel keeps sliders inside the card

## Full idea list

### Sound engines
- Chord / sting module — filtered minor stabs, hanging fifths; chord type, filter sweep, delay send
- **Bass sculpt** — dubby sine baseline; wobbles, OTT, bass LFO, Dice bass flavors ← *shipped*
- Tape grit — wow, soft saturation, dropouts, azimuth (Master → Tape grit) ← *shipped*
- Granular texture — grain, spray, freeze on the Texture module ← *shipped*
- Sub / pressure voice — long mono tails, duck against kick
- Click family expansion — needle, polymer, metal tick (K Wata lane)

### Space as palette
- Send buses with character — Dub delay, Hall fog, short booth room
- Wire-as-send — spill into delay, open filter, swell reverb
- Feedback graph — clamped rim→perc→rim smear beds

### Time & feel
- Broken meters & tuplets — 7/8, 5/16, per-lane swing
- Ghost density as instrument
- Half-time / double-time scenes without BPM change

### Synthesis controls
- Per-kind macro pages (Kick thump/click/body, Blip chirp/metal/decay, etc.)
- Filter envelopes & one-shot morphs
- Layer slots — 2-voice stack per module ← *shipped*

### Generative palettes
- Sound DNA randomize within a family (muted, delayed, low chaos) ← *shipped*
- Palette presets — tones/FX/master only, no graph ← *shipped*
- More packs + **randomize palette** (pick a random skin, keep graph) ← *shipped*
- Hebbian on tone — neural drifts color/cutoff over a take ← *shipped*
- More palette packs
- Palette morph matrix — XY pad crossfading 2–4 palettes live

### Sample world
- One-shot starter libraries (clicks, vinyl dust, room tones)
- Resample / freeze — bounce a bar into a new Sample node
- Zoomable sample editor — mouse trim, fades, slice markers → new Sample modules

### Look & feel
- Minimal dark hardware UI — monochrome, monospace letter-spaced type, roomy rounded cards, hairline grids
- Pill sliders with dot detents, round knob, and fill from the zero line (bipolar for EQ / pan / pitch)
- Curve displays with draggable nodes — EQ / filter response, envelope shape
- Shared component kit across graph, sequencer, neural, mixer, mod matrix
- Help panel on hover — explains what each control / module does
- Right-click menu opens at the cursor on the graph ← *shipped*
- Mixer strips: big mute/solo buttons under the fader, larger pan / EQ controls ← *shipped*

### Space
- Stereo width per module + master

### Patterns
- ~~Sequencer "Randomize pattern" only — steps change, sound stays~~ — shipped (Roll / Roll lane)
- ~~Musical pattern library + generator (Patternarium-style): genre families, role-aware parts, small mutations, favourites~~ — shipped

### Control
- Type-in BPM, whole numbers only ← *shipped*
- Spacebar starts / stops playback ← *shipped*
- MIDI mapping tab — MIDI learn any per-module / global parameter to a CC (Korg nanoKONTROL), with range, invert, toggle/trigger buttons; saved with the patch
