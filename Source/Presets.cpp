#include "Presets.h"

namespace
{
DrumNode node (const char* id, DrumKind kind, float x, float y, int seedEvery = 0,
               float rollChance = 0.15f, RollMode roll = RollMode::burst)
{
    DrumNode n;
    n.id = id;
    n.label = drumKindName (kind);
    n.kind = kind;
    n.x = x;
    n.y = y;
    n.seedEvery = seedEvery;
    n.rollChance = rollChance;
    n.rollMode = roll;
    n.gain = 0.9f;
    n.env = defaultEnvelopeFor (kind);
    return n;
}

Wire wire (const char* id, const char* from, const char* to, float chance, int delay = 1)
{
    Wire w;
    w.id = id;
    w.from = from;
    w.to = to;
    w.chance = chance;
    w.delay = delay;
    return w;
}

void setStep (DrumNode& n, int step, float vel, float chance = 1.0f)
{
    if (! juce::isPositiveAndBelow (step, lockSteps))
        return;
    n.seqSteps[(size_t) step].velocity = vel;
    n.seqSteps[(size_t) step].chance = chance;
}

/** Shared “Dub Techno Drift” room: warm delay, long damp reverb, gentle glue. */
void applyDriftSpace (Patch& p, float bpm, float chaos = 0.08f, float swing = 0.12f)
{
    p.settings.bpm = bpm;
    p.settings.chaos = chaos;
    p.settings.damage = juce::jmin (p.settings.damage, 0.1f);
    p.settings.swing = swing;
    p.settings.fx = { 0.02f, 0.0f, 0.2f, 0.0f };
    p.settings.master.delayDivision = 2;
    p.settings.master.delayFeedback = 0.62f;
    p.settings.master.delayTone = 0.35f;
    p.settings.master.delayDub = 0.7f;
    p.settings.master.delayMix = 0.85f;
    p.settings.master.reverbSize = 0.85f;
    p.settings.master.reverbDamping = 0.6f;
    p.settings.master.reverbMix = 0.9f;
    p.settings.master.filter = -0.08f;
    p.settings.master.glue = 0.35f;
    p.settings.master.output = 0.62f;
    p.settings.master.tape = 0.18f;
}

Patch breakcoreStarter()
{
    Patch p;
    p.name = "Breakcore Starter";
    p.nodes = {
        node ("kick", DrumKind::kick, 120, 220, 16, 0.08f, RollMode::none),
        node ("snare", DrumKind::snare, 340, 160, 0, 0.22f, RollMode::stutter),
        node ("hat", DrumKind::hat, 340, 300, 0, 0.35f, RollMode::roll),
        node ("clap", DrumKind::clap, 560, 220, 0, 0.18f, RollMode::burst),
        node ("perc", DrumKind::perc, 560, 360, 0, 0.4f, RollMode::speedup),
    };
    p.wires = {
        wire ("w1", "kick", "snare", 0.75f, 2), wire ("w2", "kick", "hat", 0.85f, 1),
        wire ("w3", "snare", "clap", 0.55f, 2), wire ("w4", "snare", "hat", 0.4f, 1),
        wire ("w5", "hat", "kick", 0.35f, 3), wire ("w6", "hat", "perc", 0.6f, 1),
        wire ("w7", "clap", "kick", 0.45f, 4), wire ("w8", "perc", "hat", 0.5f, 1),
        wire ("w9", "perc", "snare", 0.3f, 2),
    };
    p.settings.bpm = 165.0f; p.settings.chaos = 0.28f; p.settings.damage = 0.18f;
    p.settings.fx = { 0.06f, 0.02f, 0.08f, 0.03f };
    p.settings.master.delayFeedback = 0.5f; p.settings.master.delayTone = 0.4f;
    p.settings.master.reverbSize = 0.7f; p.settings.master.reverbDamping = 0.5f;
    p.settings.master.reverbMix = 0.75f; p.settings.master.filter = -0.04f;
    p.settings.master.glue = 0.28f; p.settings.master.output = 0.66f;
    return p;
}

Patch idmLattice()
{
    Patch p;
    p.name = "IDM Lattice";
    p.nodes = {
        node ("kick", DrumKind::kick, 160, 180, 32, 0.05f, RollMode::none),
        node ("rim", DrumKind::rim, 320, 120, 0, 0.2f, RollMode::stutter),
        node ("hat", DrumKind::hat, 480, 180, 0, 0.45f, RollMode::roll),
        node ("tom", DrumKind::tom, 320, 280, 0, 0.15f, RollMode::slowdown),
        node ("oh", DrumKind::openhat, 480, 300, 0, 0.12f, RollMode::none),
    };
    p.wires = {
        wire ("a", "kick", "rim", 0.7f, 1), wire ("b", "kick", "tom", 0.5f, 2),
        wire ("c", "rim", "hat", 0.8f, 1), wire ("d", "hat", "oh", 0.4f, 2),
        wire ("e", "hat", "rim", 0.35f, 1), wire ("f", "tom", "kick", 0.4f, 4),
        wire ("g", "oh", "tom", 0.45f, 3), wire ("h", "rim", "tom", 0.25f, 3),
    };
    p.settings.bpm = 128.0f; p.settings.chaos = 0.14f; p.settings.damage = 0.08f; p.settings.swing = 0.08f;
    p.settings.fx = { 0.03f, 0.0f, 0.12f, 0.03f };
    p.settings.master.delayFeedback = 0.55f; p.settings.master.delayTone = 0.38f;
    p.settings.master.reverbSize = 0.78f; p.settings.master.reverbDamping = 0.55f;
    p.settings.master.reverbMix = 0.8f; p.settings.master.filter = -0.05f;
    p.settings.master.glue = 0.3f; p.settings.master.output = 0.64f;
    return p;
}

Patch halfTimeGrind()
{
    Patch p;
    p.name = "Half-Time Grind";
    p.nodes = {
        node ("kick", DrumKind::kick, 140, 240, 16, 0.1f, RollMode::none),
        node ("snare", DrumKind::snare, 360, 180, 0, 0.3f, RollMode::burst),
        node ("crash", DrumKind::crash, 560, 140, 0, 0.05f, RollMode::none),
        node ("hat", DrumKind::hat, 360, 320, 0, 0.5f, RollMode::roll),
        node ("clap", DrumKind::clap, 560, 280, 0, 0.2f, RollMode::stutter),
    };
    p.wires = {
        wire ("1", "kick", "hat", 0.9f, 1), wire ("2", "kick", "snare", 0.6f, 4),
        wire ("3", "snare", "clap", 0.7f, 1), wire ("4", "snare", "crash", 0.25f, 2),
        wire ("5", "hat", "kick", 0.3f, 2), wire ("6", "hat", "snare", 0.35f, 3),
        wire ("7", "clap", "hat", 0.55f, 1), wire ("8", "crash", "kick", 0.5f, 8),
    };
    p.settings.bpm = 140.0f; p.settings.chaos = 0.28f; p.settings.damage = 0.22f;
    p.settings.fx = { 0.08f, 0.04f, 0.12f, 0.08f };
    p.settings.master.delayFeedback = 0.52f; p.settings.master.reverbSize = 0.72f;
    p.settings.master.reverbMix = 0.78f; p.settings.master.filter = -0.05f;
    p.settings.master.glue = 0.3f; p.settings.master.output = 0.64f;
    return p;
}

Patch dubTechnoDrift()
{
    Patch p;
    p.name = "Dub Techno Drift";
    auto kick = node ("kick", DrumKind::kick, 50, 230, 4, 0.0f, RollMode::none);
    kick.gain = 0.95f; kick.pitch = -2.0f; kick.tone = { 0.22f, 0.2f, 0.25f };
    kick.env.decayMs = 520.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2400.0f;
    auto oh = node ("oh", DrumKind::openhat, 250, 110, 0, 0.0f, RollMode::none);
    oh.gain = 0.55f; oh.tone = { 0.55f, 0.3f, 0.4f }; oh.env.decayMs = 240.0f;
    oh.fx.filterType = FilterType::highpass; oh.fx.cutoffHz = 6500.0f; oh.fx.pan = 0.15f; oh.fx.reverbSend = 0.25f;
    auto hat = node ("hat", DrumKind::hat, 250, 350, 0, 0.08f, RollMode::roll);
    hat.gain = 0.38f; hat.tone = { 0.6f, 0.35f, 0.35f }; hat.fx.pan = -0.25f; hat.fx.delaySend = 0.2f;
    auto rim = node ("rim", DrumKind::rim, 450, 190, 0, 0.06f, RollMode::slowdown);
    rim.gain = 0.5f; rim.pitch = -3.0f; rim.tone = { 0.4f, 0.25f, 0.3f }; rim.env.decayMs = 70.0f;
    rim.fx.filterType = FilterType::bandpass; rim.fx.cutoffHz = 1400.0f; rim.fx.resonance = 0.45f;
    rim.fx.pan = 0.35f; rim.fx.delaySend = 0.65f; rim.fx.reverbSend = 0.35f;
    auto perc = node ("perc", DrumKind::perc, 640, 320, 0, 0.1f, RollMode::slowdown);
    perc.gain = 0.42f; perc.pitch = -5.0f; perc.tone = { 0.35f, 0.15f, 0.25f }; perc.env.decayMs = 220.0f;
    perc.fx.pan = -0.4f; perc.fx.delaySend = 0.55f; perc.fx.reverbSend = 0.4f;
    auto clap = node ("clap", DrumKind::clap, 450, 420, 0, 0.0f, RollMode::none);
    clap.gain = 0.4f; clap.tone = { 0.4f, 0.2f, 0.3f }; clap.env.decayMs = 380.0f;
    clap.fx.reverbSend = 0.7f; clap.fx.delaySend = 0.3f;
    p.nodes = { kick, oh, hat, rim, perc, clap };
    p.wires = {
        wire ("offbeat", "kick", "oh", 0.92f, 2), wire ("tick", "kick", "hat", 0.45f, 1),
        wire ("dot", "kick", "rim", 0.3f, 3), wire ("echo1", "rim", "perc", 0.55f, 3),
        wire ("echo2", "perc", "rim", 0.25f, 3), wire ("space", "oh", "clap", 0.12f, 4),
    };
    applyDriftSpace (p, 122.0f, 0.08f, 0.12f);
    p.settings.damage = 0.05f;
    return p;
}

Patch rimDelayRoom()
{
    Patch p;
    p.name = "Rim Delay Room";
    auto kick = node ("kick", DrumKind::kick, 60, 240, 4, 0.0f, RollMode::none);
    kick.gain = 0.92f; kick.pitch = -3.0f; kick.tone = { 0.2f, 0.18f, 0.22f };
    kick.env.decayMs = 480.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2100.0f;
    auto rim = node ("rim", DrumKind::rim, 280, 140, 0, 0.05f, RollMode::slowdown);
    rim.gain = 0.48f; rim.pitch = -4.0f; rim.tone = { 0.38f, 0.2f, 0.28f }; rim.env.decayMs = 55.0f;
    rim.fx.filterType = FilterType::bandpass; rim.fx.cutoffHz = 1200.0f; rim.fx.resonance = 0.5f;
    rim.fx.pan = 0.4f; rim.fx.delaySend = 0.78f; rim.fx.reverbSend = 0.4f;
    auto rim2 = node ("rim2", DrumKind::rim, 280, 320, 0, 0.0f, RollMode::none);
    rim2.label = "DOT"; rim2.gain = 0.36f; rim2.pitch = 2.0f; rim2.tone = { 0.45f, 0.3f, 0.35f };
    rim2.env.decayMs = 40.0f; rim2.fx.filterType = FilterType::bandpass; rim2.fx.cutoffHz = 1800.0f;
    rim2.fx.pan = -0.35f; rim2.fx.delaySend = 0.7f; rim2.fx.reverbSend = 0.3f;
    auto hat = node ("hat", DrumKind::hat, 500, 180, 0, 0.06f, RollMode::roll);
    hat.gain = 0.32f; hat.tone = { 0.55f, 0.28f, 0.3f }; hat.fx.pan = -0.2f; hat.fx.delaySend = 0.25f;
    hat.fx.filterType = FilterType::highpass; hat.fx.cutoffHz = 5000.0f;
    auto clap = node ("clap", DrumKind::clap, 500, 340, 0, 0.0f, RollMode::none);
    clap.gain = 0.38f; clap.tone = { 0.35f, 0.18f, 0.25f }; clap.env.decayMs = 420.0f;
    clap.fx.reverbSend = 0.75f; clap.fx.delaySend = 0.35f;
    auto air = node ("air", DrumKind::texture, 720, 240, 0, 0.0f, RollMode::none);
    air.label = "AIR"; air.gain = 0.32f; air.tone = { 0.3f, 0.15f, 0.28f };
    air.fx.filterType = FilterType::lowpass; air.fx.cutoffHz = 1800.0f;
    air.fx.reverbSend = 0.65f; air.fx.delaySend = 0.4f; air.fx.pan = 0.15f;
    p.nodes = { kick, rim, rim2, hat, clap, air };
    p.wires = {
        wire ("ping", "kick", "rim", 0.55f, 3), wire ("tick", "kick", "hat", 0.4f, 1),
        wire ("echo", "rim", "rim2", 0.7f, 3), wire ("fog", "rim2", "air", 0.35f, 2),
        wire ("space", "hat", "clap", 0.18f, 4), wire ("back", "air", "rim", 0.2f, 5),
    };
    applyDriftSpace (p, 118.0f, 0.06f, 0.14f);
    p.settings.master.delayFeedback = 0.7f;
    p.settings.master.delayTone = 0.28f;
    return p;
}

Patch warehouseFog()
{
    Patch p;
    p.name = "Warehouse Fog";
    auto kick = node ("kick", DrumKind::kick, 50, 220, 4, 0.0f, RollMode::none);
    kick.gain = 0.9f; kick.pitch = -1.0f; kick.tone = { 0.25f, 0.22f, 0.28f };
    kick.env.decayMs = 400.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2600.0f;
    auto sub = node ("sub", DrumKind::sub, 50, 380, 8, 0.0f, RollMode::none);
    sub.gain = 0.55f; sub.tone = { 0.28f, 0.12f, 0.3f }; sub.env.decayMs = 700.0f;
    sub.fx.filterType = FilterType::lowpass; sub.fx.cutoffHz = 500.0f;
    auto oh = node ("oh", DrumKind::openhat, 260, 120, 0, 0.0f, RollMode::none);
    oh.gain = 0.48f; oh.tone = { 0.5f, 0.25f, 0.35f }; oh.env.decayMs = 280.0f;
    oh.fx.filterType = FilterType::highpass; oh.fx.cutoffHz = 5800.0f; oh.fx.pan = 0.2f;
    oh.fx.reverbSend = 0.35f; oh.fx.delaySend = 0.15f;
    auto perc = node ("perc", DrumKind::perc, 260, 320, 0, 0.08f, RollMode::slowdown);
    perc.gain = 0.4f; perc.pitch = -6.0f; perc.tone = { 0.3f, 0.12f, 0.22f }; perc.env.decayMs = 260.0f;
    perc.fx.pan = -0.45f; perc.fx.delaySend = 0.6f; perc.fx.reverbSend = 0.45f;
    auto clap = node ("clap", DrumKind::clap, 480, 200, 0, 0.0f, RollMode::none);
    clap.gain = 0.36f; clap.tone = { 0.38f, 0.15f, 0.28f }; clap.env.decayMs = 500.0f;
    clap.fx.reverbSend = 0.8f; clap.fx.delaySend = 0.4f;
    auto fog = node ("fog", DrumKind::texture, 480, 360, 0, 0.0f, RollMode::none);
    fog.label = "FOG"; fog.gain = 0.38f; fog.pitch = -4.0f; fog.tone = { 0.32f, 0.12f, 0.3f };
    fog.fx.filterType = FilterType::lowpass; fog.fx.cutoffHz = 1600.0f;
    fog.fx.reverbSend = 0.7f; fog.fx.delaySend = 0.5f; fog.fx.pan = 0.25f;
    fog.pitchDrift = 0.7f; fog.driftRate = 0.12f;
    p.nodes = { kick, sub, oh, perc, clap, fog };
    p.wires = {
        wire ("off", "kick", "oh", 0.88f, 2), wire ("low", "kick", "sub", 0.55f, 1),
        wire ("tap", "kick", "perc", 0.35f, 3), wire ("wash", "oh", "fog", 0.28f, 4),
        wire ("room", "perc", "clap", 0.22f, 4), wire ("drift", "fog", "perc", 0.2f, 5),
    };
    applyDriftSpace (p, 124.0f, 0.07f, 0.1f);
    p.settings.master.reverbSize = 0.9f;
    p.settings.master.reverbDamping = 0.55f;
    return p;
}

Patch stingFog()
{
    Patch p;
    p.name = "Sting Fog";
    auto kick = node ("kick", DrumKind::kick, 50, 240, 4, 0.0f, RollMode::none);
    kick.gain = 0.92f; kick.pitch = -2.0f; kick.tone = { 0.2f, 0.18f, 0.22f };
    kick.env.decayMs = 500.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2200.0f;
    auto sting = node ("sting", DrumKind::chord, 280, 140, 0, 0.0f, RollMode::none);
    sting.gain = 0.5f; sting.pitch = -7.0f; sting.tone = { 0.42f, 0.12f, 0.38f };
    sting.fx.filterType = FilterType::bandpass; sting.fx.cutoffHz = 1100.0f; sting.fx.resonance = 0.45f;
    sting.fx.delaySend = 0.85f; sting.fx.reverbSend = 0.6f; sting.fx.pan = 0.2f;
    auto sting2 = node ("sting2", DrumKind::chord, 280, 320, 0, 0.0f, RollMode::none);
    sting2.label = "HANG"; sting2.gain = 0.38f; sting2.pitch = 0.0f; sting2.tone = { 0.62f, 0.08f, 0.55f };
    sting2.fx.filterType = FilterType::lowpass; sting2.fx.cutoffHz = 1600.0f;
    sting2.fx.delaySend = 0.7f; sting2.fx.reverbSend = 0.7f; sting2.fx.pan = -0.3f;
    auto rim = node ("rim", DrumKind::rim, 520, 160, 0, 0.05f, RollMode::none);
    rim.gain = 0.42f; rim.pitch = -4.0f; rim.tone = { 0.35f, 0.2f, 0.25f }; rim.env.decayMs = 55.0f;
    rim.fx.filterType = FilterType::bandpass; rim.fx.cutoffHz = 1300.0f; rim.fx.resonance = 0.5f;
    rim.fx.delaySend = 0.7f; rim.fx.reverbSend = 0.35f; rim.fx.pan = 0.35f;
    auto hat = node ("hat", DrumKind::hat, 520, 340, 0, 0.06f, RollMode::roll);
    hat.gain = 0.3f; hat.tone = { 0.5f, 0.25f, 0.28f }; hat.fx.pan = -0.25f; hat.fx.delaySend = 0.2f;
    p.nodes = { kick, sting, sting2, rim, hat };
    p.wires = {
        wire ("hit", "kick", "sting", 0.45f, 8), wire ("off", "kick", "hat", 0.55f, 2),
        wire ("dot", "kick", "rim", 0.3f, 3), wire ("wash", "sting", "sting2", 0.4f, 4),
        wire ("echo", "rim", "sting", 0.22f, 5), wire ("air", "hat", "sting2", 0.15f, 6),
    };
    applyDriftSpace (p, 120.0f, 0.05f, 0.1f);
    p.settings.master.delayFeedback = 0.72f;
    p.settings.master.delayTone = 0.28f;
    p.settings.master.delayDub = 0.85f;
    p.settings.master.reverbSize = 0.9f;
    p.settings.master.filter = -0.1f;
    return p;
}

Patch basicChannelPulse()
{
    Patch p;
    p.name = "Basic Channel Pulse";
    auto kick = node ("kick", DrumKind::kick, 70, 230, 4, 0.0f, RollMode::none);
    kick.gain = 0.94f; kick.pitch = -2.5f; kick.tone = { 0.18f, 0.15f, 0.2f };
    kick.env.decayMs = 560.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 1900.0f;
    auto hat = node ("hat", DrumKind::hat, 280, 120, 0, 0.05f, RollMode::none);
    hat.gain = 0.28f; hat.tone = { 0.5f, 0.22f, 0.28f }; hat.env.decayMs = 45.0f;
    hat.fx.filterType = FilterType::highpass; hat.fx.cutoffHz = 7000.0f; hat.fx.pan = -0.3f;
    auto oh = node ("oh", DrumKind::openhat, 280, 320, 0, 0.0f, RollMode::none);
    oh.gain = 0.42f; oh.tone = { 0.48f, 0.28f, 0.32f }; oh.env.decayMs = 200.0f;
    oh.fx.filterType = FilterType::highpass; oh.fx.cutoffHz = 6200.0f; oh.fx.pan = 0.25f;
    oh.fx.reverbSend = 0.3f; oh.fx.delaySend = 0.2f;
    auto rim = node ("rim", DrumKind::rim, 500, 160, 0, 0.04f, RollMode::none);
    rim.gain = 0.44f; rim.pitch = -5.0f; rim.tone = { 0.35f, 0.2f, 0.25f }; rim.env.decayMs = 65.0f;
    rim.fx.filterType = FilterType::bandpass; rim.fx.cutoffHz = 1100.0f; rim.fx.resonance = 0.55f;
    rim.fx.pan = 0.4f; rim.fx.delaySend = 0.72f; rim.fx.reverbSend = 0.38f;
    auto clap = node ("clap", DrumKind::clap, 500, 340, 0, 0.0f, RollMode::none);
    clap.gain = 0.34f; clap.tone = { 0.32f, 0.12f, 0.22f }; clap.env.decayMs = 450.0f;
    clap.fx.filterType = FilterType::lowpass; clap.fx.cutoffHz = 3200.0f;
    clap.fx.reverbSend = 0.72f; clap.fx.delaySend = 0.45f;
    p.nodes = { kick, hat, oh, rim, clap };
    p.wires = {
        wire ("offbeat", "kick", "oh", 0.9f, 2), wire ("dust", "kick", "hat", 0.55f, 1),
        wire ("dot", "kick", "rim", 0.28f, 5), wire ("ghost", "rim", "clap", 0.2f, 4),
        wire ("air", "oh", "hat", 0.25f, 2),
    };
    applyDriftSpace (p, 120.0f, 0.05f, 0.08f);
    p.settings.master.delayFeedback = 0.68f;
    p.settings.master.delayDub = 0.8f;
    p.settings.master.filter = -0.12f;
    p.settings.master.output = 0.6f;
    return p;
}

Patch slowMoSpace()
{
    Patch p;
    p.name = "Slow-Mo Space";
    auto kick = node ("kick", DrumKind::kick, 50, 150, 32, 0.0f, RollMode::none);
    kick.gain = 0.85f; kick.pitch = -3.0f; kick.tone = { 0.3f, 0.45f, 0.3f }; kick.env.decayMs = 300.0f;
    auto sub = node ("sub", DrumKind::sub, 50, 360, 32, 0.0f, RollMode::none);
    sub.gain = 0.72f; sub.tone = { 0.3f, 0.15f, 0.35f }; sub.env.decayMs = 1400.0f; sub.env.releaseMs = 300.0f;
    sub.pitchDrift = 0.25f; sub.driftRate = 0.1f; sub.fx.filterType = FilterType::lowpass; sub.fx.cutoffHz = 900.0f;
    auto snare = node ("snare", DrumKind::snare, 290, 80, 0, 0.05f, RollMode::slowdown);
    snare.gain = 0.7f; snare.pitch = -2.0f; snare.tone = { 0.45f, 0.65f, 0.35f }; snare.env.decayMs = 240.0f;
    snare.flamChance = 0.18f; snare.flamMs = 26.0f; snare.fx.reverbSend = 0.35f; snare.fx.delaySend = 0.12f;
    auto ghost = node ("ghost", DrumKind::ghostSnare, 290, 290, 0, 0.12f, RollMode::roll);
    ghost.label = "GHOST"; ghost.gain = 0.55f; ghost.ghostChance = 0.75f; ghost.ghostLevel = 0.3f;
    ghost.flamChance = 0.3f; ghost.flamMs = 18.0f; ghost.velocityDrift = 0.4f; ghost.fx.pan = -0.2f; ghost.fx.reverbSend = 0.2f;
    auto hat = node ("hat", DrumKind::hat, 530, 40, 4, 0.28f, RollMode::roll);
    hat.gain = 0.4f; hat.tone = { 0.6f, 0.5f, 0.45f }; hat.env.decayMs = 35.0f; hat.ghostChance = 0.45f;
    hat.ghostLevel = 0.35f; hat.velocityDrift = 0.5f; hat.pitchDrift = 0.6f; hat.driftRate = 0.4f; hat.fx.pan = 0.3f;
    hat.stepLocks[14].delayOn = true; hat.stepLocks[14].delaySend = 0.6f;
    auto knock = node ("knock", DrumKind::rim, 530, 230, 0, 0.1f, RollMode::stutter);
    knock.label = "KNOCK"; knock.gain = 0.5f; knock.pitch = -7.0f; knock.tone = { 0.35f, 0.7f, 0.3f };
    knock.env.decayMs = 45.0f; knock.fx.crush = 0.45f; knock.fx.filterType = FilterType::bandpass;
    knock.fx.cutoffHz = 1800.0f; knock.fx.resonance = 0.35f; knock.fx.pan = 0.4f; knock.fx.delaySend = 0.2f;
    knock.pitchDrift = 0.8f; knock.chanceDrift = 0.4f;
    auto perc = node ("drop", DrumKind::perc, 530, 400, 0, 0.0f, RollMode::none);
    perc.label = "DROP"; perc.gain = 0.4f; perc.pitch = -12.0f; perc.tone = { 0.3f, 0.3f, 0.2f };
    perc.env.decayMs = 350.0f; perc.fx.pan = -0.45f; perc.fx.reverbSend = 0.6f; perc.fx.delaySend = 0.4f;
    p.nodes = { kick, sub, snare, ghost, hat, knock, perc };
    auto throwWire = wire ("throw", "snare", "knock", 0.4f, 3);
    throwWire.locks.delayOn = true; throwWire.locks.delaySend = 0.85f;
    throwWire.locks.reverbOn = true; throwWire.locks.reverbSend = 0.5f;
    auto darkWire = wire ("dark", "knock", "drop", 0.35f, 5);
    darkWire.locks.filterOn = true; darkWire.locks.cutoffHz = 700.0f;
    darkWire.locks.decayOn = true; darkWire.locks.decayScale = 1.8f;
    p.wires = {
        wire ("backbeat", "kick", "snare", 0.95f, 16), wire ("bounce", "sub", "ghost", 0.45f, 7),
        wire ("after", "snare", "ghost", 0.6f, 3), throwWire, wire ("skip", "ghost", "knock", 0.3f, 2), darkWire,
    };
    p.settings.bpm = 140.0f; p.settings.chaos = 0.1f; p.settings.damage = 0.08f; p.settings.swing = 0.22f;
    p.settings.fx = { 0.03f, 0.0f, 0.12f, 0.0f };
    p.settings.master.delayDivision = 2; p.settings.master.delayFeedback = 0.55f;
    p.settings.master.delayTone = 0.3f; p.settings.master.delayMix = 0.8f;
    p.settings.master.reverbSize = 0.8f; p.settings.master.reverbDamping = 0.65f;
    p.settings.master.reverbMix = 0.7f; p.settings.master.filter = -0.08f;
    p.settings.master.glue = 0.3f; p.settings.master.output = 0.6f;
    return p;
}

Patch blipGarden()
{
    Patch p;
    p.name = "Blip Garden";
    auto kick = node ("kick", DrumKind::kick, 80, 240, 16, 0.0f, RollMode::none);
    kick.gain = 0.8f; kick.pitch = -1.0f; kick.tone = { 0.35f, 0.3f, 0.3f };
    auto blip1 = node ("blip1", DrumKind::blip, 280, 120, 0, 0.55f, RollMode::stutter);
    blip1.label = "PLING"; blip1.gain = 0.55f; blip1.tone = { 0.6f, 0.8f, 0.7f }; blip1.fx.pan = 0.45f; blip1.fx.delaySend = 0.35f;
    auto blip2 = node ("blip2", DrumKind::blip, 280, 300, 0, 0.4f, RollMode::burst);
    blip2.label = "TICK"; blip2.gain = 0.45f; blip2.pitch = 5.0f; blip2.tone = { 0.4f, 0.65f, 0.55f };
    blip2.fx.pan = -0.4f; blip2.fx.reverbSend = 0.25f;
    auto hat = node ("hat", DrumKind::hat, 500, 200, 0, 0.25f, RollMode::roll);
    hat.gain = 0.35f; hat.ghostChance = 0.4f;
    auto texture = node ("air", DrumKind::texture, 500, 360, 0, 0.0f, RollMode::none);
    texture.label = "AIR"; texture.gain = 0.34f; texture.tone = { 0.32f, 0.18f, 0.3f };
    texture.fx.filterType = FilterType::lowpass; texture.fx.cutoffHz = 2000.0f;
    texture.fx.reverbSend = 0.65f; texture.fx.delaySend = 0.3f; texture.fx.pan = 0.2f;
    p.nodes = { kick, blip1, blip2, hat, texture };
    p.wires = {
        wire ("a", "kick", "blip1", 0.7f, 1), wire ("b", "kick", "hat", 0.55f, 1),
        wire ("c", "blip1", "blip2", 0.5f, 2), wire ("d", "blip2", "air", 0.25f, 3),
        wire ("e", "hat", "blip1", 0.3f, 1), wire ("f", "air", "hat", 0.2f, 4),
    };
    p.settings.bpm = 128.0f; p.settings.chaos = 0.15f; p.settings.swing = 0.18f;
    p.settings.fx.reverbThrow = 0.15f;
    p.settings.master.delayMix = 0.75f; p.settings.master.reverbMix = 0.8f; p.settings.master.output = 0.65f;
    p.lfos[0] = { true, LfoShape::sine, true, 0.5f, 4, 0.0f, true };
    p.modRoutes.push_back ({ true, 0, ModTarget::pitch, "blip1", {}, 0.35f });
    p.modRoutes.push_back ({ true, 0, ModTarget::seqChance, "blip2", {}, 0.4f });
    return p;
}

Patch clayAndDust()
{
    Patch p;
    p.name = "Clay & Dust";
    auto kick = node ("kick", DrumKind::kick, 70, 200, 16, 0.0f, RollMode::none);
    kick.gain = 0.75f; kick.tone = { 0.25f, 0.35f, 0.25f }; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 1800.0f;
    auto tex1 = node ("tex1", DrumKind::texture, 280, 120, 8, 0.05f, RollMode::slowdown);
    tex1.label = "CLAY"; tex1.gain = 0.42f; tex1.tone = { 0.42f, 0.18f, 0.28f };
    tex1.fx.filterType = FilterType::lowpass; tex1.fx.cutoffHz = 1700.0f;
    tex1.fx.reverbSend = 0.55f; tex1.fx.delaySend = 0.25f; tex1.fx.pan = -0.3f;
    auto tex2 = node ("tex2", DrumKind::texture, 280, 320, 0, 0.0f, RollMode::none);
    tex2.label = "DUST"; tex2.gain = 0.36f; tex2.pitch = 3.0f; tex2.tone = { 0.28f, 0.25f, 0.48f };
    tex2.fx.filterType = FilterType::highpass; tex2.fx.cutoffHz = 1400.0f; tex2.fx.pan = 0.4f;
    tex2.fx.delaySend = 0.45f; tex2.fx.reverbSend = 0.5f;
    auto rim = node ("rim", DrumKind::rim, 500, 220, 0, 0.15f, RollMode::stutter);
    rim.gain = 0.4f; rim.pitch = -4.0f; rim.fx.crush = 0.2f; rim.fx.reverbSend = 0.3f;
    auto sub = node ("sub", DrumKind::sub, 70, 360, 16, 0.0f, RollMode::none);
    sub.gain = 0.6f; sub.tone = { 0.25f, 0.1f, 0.3f };
    p.nodes = { kick, tex1, tex2, rim, sub };
    p.wires = {
        wire ("a", "kick", "tex1", 0.4f, 2), wire ("b", "kick", "rim", 0.35f, 3),
        wire ("c", "tex1", "tex2", 0.55f, 4), wire ("d", "tex2", "rim", 0.3f, 2),
        wire ("e", "sub", "tex1", 0.25f, 5),
    };
    applyDriftSpace (p, 100.0f, 0.08f, 0.1f);
    p.settings.master.filter = -0.15f;
    p.settings.master.output = 0.58f;
    return p;
}

Patch footworkFlicker()
{
    Patch p;
    p.name = "Footwork Flicker";
    p.nodes = {
        node ("kick", DrumKind::kick, 100, 220, 8, 0.0f, RollMode::none),
        node ("hat", DrumKind::hat, 300, 120, 0, 0.55f, RollMode::roll),
        node ("hat2", DrumKind::hat, 300, 300, 0, 0.4f, RollMode::stutter),
        node ("rim", DrumKind::rim, 520, 160, 0, 0.35f, RollMode::burst),
        node ("blip", DrumKind::blip, 520, 320, 0, 0.5f, RollMode::speedup),
    };
    p.nodes[0].tone = { 0.3f, 0.25f, 0.28f }; p.nodes[0].fx.filterType = FilterType::lowpass; p.nodes[0].fx.cutoffHz = 2800.0f;
    p.nodes[1].gain = 0.45f; p.nodes[1].ghostChance = 0.5f;
    p.nodes[2].gain = 0.35f; p.nodes[2].pitch = 3.0f; p.nodes[2].fx.pan = -0.35f;
    p.nodes[3].gain = 0.5f; p.nodes[3].fx.delaySend = 0.35f;
    p.nodes[4].gain = 0.5f; p.nodes[4].tone = { 0.7f, 0.85f, 0.75f }; p.nodes[4].fx.delaySend = 0.3f;
    p.wires = {
        wire ("a", "kick", "hat", 0.9f, 1), wire ("b", "kick", "hat2", 0.7f, 1),
        wire ("c", "hat", "rim", 0.55f, 1), wire ("d", "hat2", "blip", 0.45f, 1),
        wire ("e", "rim", "kick", 0.25f, 2), wire ("f", "blip", "hat", 0.35f, 1),
    };
    p.settings.bpm = 158.0f; p.settings.chaos = 0.2f; p.settings.swing = 0.08f; p.settings.damage = 0.1f;
    p.settings.master.delayFeedback = 0.48f; p.settings.master.reverbMix = 0.7f;
    p.settings.master.filter = -0.04f; p.settings.master.glue = 0.28f; p.settings.master.output = 0.66f;
    return p;
}

Patch ukGarageSkip()
{
    Patch p;
    p.name = "UK Garage Skip";
    auto kick = node ("kick", DrumKind::kick, 80, 240, 16, 0.0f, RollMode::none);
    kick.tone = { 0.4f, 0.5f, 0.35f };
    auto snare = node ("snare", DrumKind::snare, 300, 140, 0, 0.1f, RollMode::none);
    snare.flamChance = 0.15f;
    auto clap = node ("clap", DrumKind::clap, 300, 320, 0, 0.05f, RollMode::none);
    clap.gain = 0.55f; clap.fx.reverbSend = 0.25f;
    auto hat = node ("hat", DrumKind::hat, 520, 180, 0, 0.35f, RollMode::roll);
    hat.ghostChance = 0.55f; hat.fx.pan = 0.25f;
    auto oh = node ("oh", DrumKind::openhat, 520, 340, 0, 0.0f, RollMode::none);
    oh.gain = 0.4f; oh.fx.reverbSend = 0.35f;
    p.nodes = { kick, snare, clap, hat, oh };
    p.wires = {
        wire ("a", "kick", "hat", 0.85f, 1), wire ("b", "kick", "snare", 0.7f, 4),
        wire ("c", "snare", "clap", 0.4f, 2), wire ("d", "hat", "oh", 0.2f, 2),
        wire ("e", "clap", "hat", 0.35f, 1), wire ("f", "oh", "kick", 0.15f, 3),
    };
    p.settings.bpm = 132.0f; p.settings.chaos = 0.1f; p.settings.swing = 0.35f; p.settings.swingGrid = 0;
    p.settings.master.delayFeedback = 0.55f; p.settings.master.reverbSize = 0.75f;
    p.settings.master.reverbMix = 0.78f; p.settings.master.filter = -0.05f;
    p.settings.master.glue = 0.3f; p.settings.master.output = 0.64f;
    return p;
}

Patch ambientPulse()
{
    Patch p;
    p.name = "Ambient Pulse";
    auto kick = node ("kick", DrumKind::kick, 60, 220, 32, 0.0f, RollMode::none);
    kick.gain = 0.55f; kick.pitch = -4.0f; kick.env.decayMs = 600.0f; kick.fx.reverbSend = 0.4f;
    auto tex = node ("tex", DrumKind::texture, 280, 140, 16, 0.0f, RollMode::none);
    tex.gain = 0.4f; tex.tone = { 0.36f, 0.16f, 0.34f };
    tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 1800.0f;
    tex.fx.reverbSend = 0.75f; tex.fx.delaySend = 0.4f;
    auto tex2 = node ("tex2", DrumKind::texture, 280, 340, 0, 0.0f, RollMode::none);
    tex2.gain = 0.32f; tex2.pitch = -7.0f; tex2.tone = { 0.3f, 0.12f, 0.28f };
    tex2.fx.filterType = FilterType::lowpass; tex2.fx.cutoffHz = 1400.0f;
    tex2.fx.pan = -0.35f; tex2.fx.reverbSend = 0.7f; tex2.fx.delaySend = 0.35f;
    auto blip = node ("blip", DrumKind::blip, 520, 240, 0, 0.2f, RollMode::slowdown);
    blip.gain = 0.35f; blip.fx.delaySend = 0.6f; blip.fx.reverbSend = 0.45f; blip.fx.pan = 0.4f;
    auto sub = node ("sub", DrumKind::sub, 60, 380, 32, 0.0f, RollMode::none);
    sub.gain = 0.5f;
    p.nodes = { kick, tex, tex2, blip, sub };
    p.wires = {
        wire ("a", "kick", "tex", 0.6f, 4), wire ("b", "tex", "tex2", 0.5f, 6),
        wire ("c", "tex2", "blip", 0.35f, 3), wire ("d", "sub", "tex", 0.3f, 8),
    };
    p.settings.bpm = 84.0f; p.settings.chaos = 0.05f;
    p.settings.master.reverbSize = 0.95f; p.settings.master.reverbMix = 0.95f;
    p.settings.master.delayMix = 0.7f; p.settings.master.output = 0.55f;
    p.lfos[0] = { true, LfoShape::triangle, true, 0.2f, 6, 0.0f, true };
    p.lfos[1] = { true, LfoShape::sine, true, 0.2f, 5, 0.25f, true };
    p.modRoutes = {
        { true, 0, ModTarget::cutoff, "tex", {}, 0.45f },
        { true, 1, ModTarget::pan, "blip", {}, 0.6f },
        { true, 0, ModTarget::reverbMix, {}, {}, 0.25f },
    };
    return p;
}

Patch jungleRattle()
{
    Patch p;
    p.name = "Jungle Rattle";
    p.nodes = {
        node ("kick", DrumKind::kick, 90, 230, 16, 0.05f, RollMode::none),
        node ("snare", DrumKind::snare, 300, 120, 0, 0.25f, RollMode::burst),
        node ("hat", DrumKind::hat, 300, 320, 0, 0.6f, RollMode::roll),
        node ("rim", DrumKind::rim, 520, 180, 0, 0.4f, RollMode::stutter),
        node ("crash", DrumKind::crash, 520, 340, 0, 0.0f, RollMode::none),
    };
    p.nodes[1].flamChance = 0.2f; p.nodes[2].ghostChance = 0.35f; p.nodes[3].fx.crush = 0.25f;
    p.wires = {
        wire ("a", "kick", "hat", 0.95f, 1), wire ("b", "kick", "snare", 0.65f, 4),
        wire ("c", "snare", "rim", 0.5f, 1), wire ("d", "hat", "rim", 0.4f, 1),
        wire ("e", "rim", "hat", 0.35f, 1), wire ("f", "snare", "crash", 0.15f, 2),
        wire ("g", "crash", "kick", 0.4f, 8),
    };
    p.settings.bpm = 174.0f; p.settings.chaos = 0.22f; p.settings.damage = 0.14f;
    p.settings.master.delayFeedback = 0.48f; p.settings.master.reverbSize = 0.68f;
    p.settings.master.reverbMix = 0.7f; p.settings.master.filter = -0.03f;
    p.settings.master.glue = 0.28f; p.settings.master.output = 0.66f;
    return p;
}

Patch softMachine()
{
    Patch p;
    p.name = "Soft Machine";
    auto kick = node ("kick", DrumKind::kick, 70, 200, 16, 0.0f, RollMode::none);
    kick.gain = 0.7f; kick.tone = { 0.3f, 0.25f, 0.3f };
    auto ghost = node ("ghost", DrumKind::ghostSnare, 280, 120, 0, 0.2f, RollMode::roll);
    ghost.ghostChance = 0.8f; ghost.gain = 0.5f; ghost.fx.reverbSend = 0.35f;
    auto hat = node ("hat", DrumKind::hat, 280, 320, 0, 0.15f, RollMode::roll);
    hat.gain = 0.3f; hat.ghostChance = 0.6f; hat.fx.pan = 0.3f;
    auto tex = node ("tex", DrumKind::texture, 500, 200, 0, 0.0f, RollMode::none);
    tex.gain = 0.36f; tex.tone = { 0.34f, 0.16f, 0.32f };
    tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 1900.0f;
    tex.fx.reverbSend = 0.6f; tex.fx.delaySend = 0.3f;
    auto tom = node ("tom", DrumKind::tom, 500, 360, 0, 0.1f, RollMode::slowdown);
    tom.gain = 0.45f; tom.pitch = -5.0f; tom.fx.reverbSend = 0.4f;
    p.nodes = { kick, ghost, hat, tex, tom };
    p.wires = {
        wire ("a", "kick", "ghost", 0.55f, 3), wire ("b", "kick", "hat", 0.7f, 1),
        wire ("c", "ghost", "tex", 0.4f, 4), wire ("d", "hat", "tom", 0.3f, 2),
        wire ("e", "tex", "ghost", 0.25f, 5),
    };
    applyDriftSpace (p, 110.0f, 0.1f, 0.2f);
    return p;
}

Patch metallicInsects()
{
    Patch p;
    p.name = "Metallic Insects";
    p.nodes = {
        node ("b1", DrumKind::blip, 120, 140, 8, 0.65f, RollMode::stutter),
        node ("b2", DrumKind::blip, 120, 280, 0, 0.5f, RollMode::burst),
        node ("b3", DrumKind::blip, 340, 200, 0, 0.55f, RollMode::speedup),
        node ("rim", DrumKind::rim, 560, 140, 0, 0.3f, RollMode::stutter),
        node ("tex", DrumKind::texture, 560, 320, 0, 0.0f, RollMode::none),
    };
    p.nodes[0].label = "ANT"; p.nodes[0].tone = { 0.7f, 0.9f, 0.8f }; p.nodes[0].fx.pan = -0.4f;
    p.nodes[1].label = "MITE"; p.nodes[1].pitch = 7.0f; p.nodes[1].tone = { 0.5f, 0.75f, 0.6f }; p.nodes[1].fx.pan = 0.35f;
    p.nodes[2].label = "CLICK"; p.nodes[2].pitch = -3.0f; p.nodes[2].fx.delaySend = 0.4f;
    p.nodes[3].gain = 0.4f; p.nodes[3].fx.crush = 0.35f;
    p.nodes[4].label = "NEST"; p.nodes[4].gain = 0.3f; p.nodes[4].tone = { 0.3f, 0.14f, 0.28f };
    p.nodes[4].fx.filterType = FilterType::lowpass; p.nodes[4].fx.cutoffHz = 1600.0f;
    p.nodes[4].fx.reverbSend = 0.65f; p.nodes[4].fx.delaySend = 0.3f;
    p.wires = {
        wire ("a", "b1", "b2", 0.6f, 1), wire ("b", "b2", "b3", 0.55f, 1),
        wire ("c", "b3", "rim", 0.4f, 2), wire ("d", "rim", "tex", 0.3f, 3),
        wire ("e", "b1", "b3", 0.35f, 2), wire ("f", "tex", "b1", 0.2f, 5),
    };
    p.settings.bpm = 136.0f; p.settings.chaos = 0.22f;
    p.lfos[0] = { true, LfoShape::sampleHold, true, 1.0f, 2, 0.0f, true };
    p.modRoutes.push_back ({ true, 0, ModTarget::pitch, "b3", {}, 0.55f });
    return p;
}

Patch denseLattice()
{
    Patch p;
    p.name = "Dense Lattice";
    p.nodes = {
        node ("kick", DrumKind::kick, 60, 200, 8, 0.0f, RollMode::none),
        node ("snare", DrumKind::snare, 220, 100, 0, 0.2f, RollMode::stutter),
        node ("hat", DrumKind::hat, 220, 300, 0, 0.5f, RollMode::roll),
        node ("perc", DrumKind::perc, 400, 140, 0, 0.35f, RollMode::burst),
        node ("rim", DrumKind::rim, 400, 280, 0, 0.3f, RollMode::speedup),
        node ("blip", DrumKind::blip, 580, 200, 0, 0.4f, RollMode::stutter),
        node ("clap", DrumKind::clap, 580, 340, 0, 0.15f, RollMode::none),
    };
    p.wires = {
        wire ("a", "kick", "hat", 0.9f, 1), wire ("b", "kick", "snare", 0.55f, 2),
        wire ("c", "hat", "perc", 0.6f, 1), wire ("d", "hat", "rim", 0.5f, 1),
        wire ("e", "snare", "blip", 0.45f, 1), wire ("f", "perc", "blip", 0.4f, 1),
        wire ("g", "rim", "clap", 0.35f, 2), wire ("h", "blip", "hat", 0.3f, 1),
        wire ("i", "clap", "kick", 0.25f, 3), wire ("j", "perc", "snare", 0.2f, 3),
    };
    p.settings.bpm = 148.0f; p.settings.chaos = 0.35f; p.settings.damage = 0.15f;
    return p;
}

Patch sparseEcho()
{
    Patch p;
    p.name = "Sparse Echo";
    auto kick = node ("kick", DrumKind::kick, 100, 220, 32, 0.0f, RollMode::none);
    kick.gain = 0.7f;
    auto rim = node ("rim", DrumKind::rim, 340, 140, 0, 0.0f, RollMode::none);
    rim.gain = 0.45f; rim.fx.delaySend = 0.8f; rim.fx.reverbSend = 0.4f;
    auto tex = node ("tex", DrumKind::texture, 340, 340, 0, 0.0f, RollMode::none);
    tex.gain = 0.34f; tex.tone = { 0.3f, 0.12f, 0.28f };
    tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 1600.0f;
    tex.fx.reverbSend = 0.75f; tex.fx.delaySend = 0.5f;
    auto clap = node ("clap", DrumKind::clap, 560, 240, 0, 0.0f, RollMode::none);
    clap.gain = 0.4f; clap.fx.reverbSend = 0.6f;
    p.nodes = { kick, rim, tex, clap };
    auto echo = wire ("echo", "kick", "rim", 0.55f, 6);
    echo.locks.delayOn = true; echo.locks.delaySend = 0.9f;
    p.wires = { echo, wire ("wash", "rim", "tex", 0.4f, 4), wire ("far", "tex", "clap", 0.25f, 5) };
    applyDriftSpace (p, 96.0f, 0.05f, 0.1f);
    p.settings.master.delayDivision = 3;
    p.settings.master.delayFeedback = 0.7f;
    p.settings.master.delayMix = 0.9f;
    return p;
}

Patch seqFourFloor()
{
    Patch p;
    p.name = "Seq Four Floor";
    p.settings.mode = PatchMode::sequencer;
    auto kick = node ("kick", DrumKind::kick, 120, 200, 16, 0.0f, RollMode::none);
    kick.seqLength = 16;
    setStep (kick, 0, 1.0f); setStep (kick, 4, 0.9f); setStep (kick, 8, 1.0f); setStep (kick, 12, 0.85f);
    auto hat = node ("hat", DrumKind::hat, 360, 110, 0, 0.2f, RollMode::roll);
    hat.seqLength = 16; hat.gain = 0.4f;
    for (int i = 0; i < 16; i += 2) setStep (hat, i, 0.55f, i % 4 == 0 ? 1.0f : 0.7f);
    auto snare = node ("snare", DrumKind::snare, 360, 290, 0, 0.1f, RollMode::none);
    snare.seqLength = 16; setStep (snare, 4, 0.9f); setStep (snare, 12, 0.85f);
    auto blip = node ("blip", DrumKind::blip, 600, 200, 0, 0.35f, RollMode::stutter);
    blip.seqLength = 12; blip.gain = 0.45f;
    setStep (blip, 3, 0.7f, 0.7f); setStep (blip, 7, 0.6f, 0.6f); setStep (blip, 10, 0.8f);
    p.nodes = { kick, hat, snare, blip };
    p.wires = {
        wire ("w1", "kick", "hat", 0.85f, 1), wire ("w2", "kick", "snare", 0.7f, 2),
        wire ("w3", "snare", "blip", 0.45f, 3), wire ("w4", "hat", "blip", 0.35f, 2),
        wire ("w5", "blip", "kick", 0.4f, 1),
    };
    p.settings.bpm = 124.0f; p.settings.swing = 0.12f;
    return p;
}

Patch seqBrokenSeven()
{
    Patch p;
    p.name = "Seq Broken Seven";
    p.settings.mode = PatchMode::sequencer;
    auto kick = node ("kick", DrumKind::kick, 120, 200, 16, 0.0f, RollMode::none);
    kick.seqLength = 7; setStep (kick, 0, 1.0f); setStep (kick, 3, 0.8f);
    auto rim = node ("rim", DrumKind::rim, 360, 110, 0, 0.25f, RollMode::stutter);
    rim.seqLength = 5; setStep (rim, 1, 0.7f); setStep (rim, 3, 0.55f, 0.7f);
    auto hat = node ("hat", DrumKind::hat, 360, 290, 0, 0.4f, RollMode::roll);
    hat.seqLength = 16; hat.gain = 0.35f;
    for (int i = 0; i < 16; ++i) if (i % 3 != 0) setStep (hat, i, 0.4f + (i % 2) * 0.2f, 0.8f);
    auto tex = node ("tex", DrumKind::texture, 600, 200, 0, 0.0f, RollMode::none);
    tex.seqLength = 16; tex.gain = 0.4f; setStep (tex, 0, 0.6f); setStep (tex, 8, 0.5f, 0.7f);
    tex.fx.reverbSend = 0.55f;
    p.nodes = { kick, rim, hat, tex };
    p.wires = {
        wire ("w1", "kick", "rim", 0.7f, 3), wire ("w2", "kick", "hat", 0.8f, 1),
        wire ("w3", "rim", "hat", 0.5f, 2), wire ("w4", "hat", "tex", 0.3f, 4),
        wire ("w5", "tex", "kick", 0.35f, 3), wire ("w6", "hat", "rim", 0.4f, 1),
    };
    p.settings.bpm = 118.0f; p.settings.chaos = 0.12f; p.settings.swing = 0.2f;
    return p;
}

Patch seqHatRain()
{
    Patch p;
    p.name = "Seq Hat Rain";
    p.settings.mode = PatchMode::sequencer;
    auto kick = node ("kick", DrumKind::kick, 120, 200, 16, 0.0f, RollMode::none);
    kick.seqLength = 16; setStep (kick, 0, 0.9f); setStep (kick, 10, 0.7f);
    auto h1 = node ("h1", DrumKind::hat, 360, 110, 0, 0.5f, RollMode::roll);
    h1.seqLength = 16; h1.gain = 0.35f; h1.fx.pan = -0.4f;
    for (int i = 0; i < 16; ++i) setStep (h1, i, 0.3f + (i % 4) * 0.1f, 0.55f + (i % 3) * 0.1f);
    auto h2 = node ("h2", DrumKind::openhat, 360, 290, 0, 0.1f, RollMode::none);
    h2.seqLength = 12; h2.gain = 0.4f; h2.fx.pan = 0.35f; h2.fx.reverbSend = 0.3f;
    setStep (h2, 2, 0.6f); setStep (h2, 6, 0.5f, 0.7f); setStep (h2, 9, 0.7f);
    auto blip = node ("blip", DrumKind::blip, 600, 200, 0, 0.45f, RollMode::burst);
    blip.seqLength = 9; blip.gain = 0.4f;
    setStep (blip, 1, 0.7f, 0.6f); setStep (blip, 4, 0.55f); setStep (blip, 7, 0.8f, 0.75f);
    p.nodes = { kick, h1, h2, blip };
    p.wires = {
        wire ("w1", "kick", "h1", 0.9f, 1), wire ("w2", "h1", "h2", 0.5f, 2),
        wire ("w4", "h2", "blip", 0.45f, 1),
        wire ("w5", "blip", "kick", 0.35f, 3), wire ("w6", "kick", "h2", 0.6f, 3),
    };
    p.settings.bpm = 140.0f; p.settings.swing = 0.28f;
    p.lfos[0] = { true, LfoShape::sine, true, 0.5f, 3, 0.0f, false };
    p.modRoutes.push_back ({ true, 0, ModTarget::seqChance, "h1", {}, 0.5f });
    return p;
}

Patch midnightBus()
{
    Patch p;
    p.name = "Midnight Bus";
    auto kick = node ("kick", DrumKind::kick, 60, 240, 16, 0.0f, RollMode::none);
    kick.pitch = -2.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2200.0f;
    auto sub = node ("sub", DrumKind::sub, 60, 380, 16, 0.0f, RollMode::none);
    sub.gain = 0.65f;
    auto snare = node ("snare", DrumKind::snare, 300, 140, 0, 0.1f, RollMode::none);
    snare.fx.reverbSend = 0.35f; snare.ghostChance = 0.2f;
    auto hat = node ("hat", DrumKind::hat, 300, 320, 0, 0.2f, RollMode::roll);
    hat.gain = 0.32f; hat.fx.pan = 0.25f;
    auto tex = node ("tex", DrumKind::texture, 540, 240, 0, 0.0f, RollMode::none);
    tex.gain = 0.34f; tex.tone = { 0.3f, 0.14f, 0.3f };
    tex.fx.reverbSend = 0.7f; tex.fx.delaySend = 0.35f;
    tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 1700.0f;
    p.nodes = { kick, sub, snare, hat, tex };
    p.wires = {
        wire ("a", "kick", "hat", 0.75f, 1), wire ("b", "kick", "snare", 0.7f, 8),
        wire ("c", "snare", "tex", 0.35f, 3), wire ("d", "sub", "tex", 0.2f, 4),
        wire ("e", "hat", "snare", 0.15f, 3),
    };
    p.settings.bpm = 118.0f; p.settings.chaos = 0.08f; p.settings.swing = 0.15f; p.settings.damage = 0.12f;
    p.settings.master.filter = -0.2f; p.settings.master.glue = 0.4f; p.settings.master.output = 0.58f;
    p.settings.master.reverbMix = 0.7f;
    return p;
}

Patch technoChain()
{
    Patch p;
    p.name = "Techno Chain";
    auto kick = node ("kick", DrumKind::kick, 80, 220, 4, 0.0f, RollMode::none);
    kick.gain = 0.95f; kick.pitch = -1.5f; kick.tone = { 0.24f, 0.22f, 0.26f };
    kick.env.decayMs = 420.0f; kick.fx.filterType = FilterType::lowpass; kick.fx.cutoffHz = 2500.0f;
    auto hat = node ("hat", DrumKind::hat, 280, 120, 0, 0.2f, RollMode::roll);
    hat.gain = 0.36f; hat.tone = { 0.55f, 0.3f, 0.32f }; hat.fx.pan = -0.2f; hat.fx.delaySend = 0.15f;
    auto oh = node ("oh", DrumKind::openhat, 280, 300, 0, 0.05f, RollMode::none);
    oh.gain = 0.42f; oh.fx.reverbSend = 0.28f; oh.fx.delaySend = 0.18f;
    auto perc = node ("perc", DrumKind::perc, 500, 160, 0, 0.15f, RollMode::slowdown);
    perc.pitch = -4.0f; perc.fx.delaySend = 0.5f; perc.fx.reverbSend = 0.3f; perc.fx.pan = -0.35f;
    auto rim = node ("rim", DrumKind::rim, 500, 320, 0, 0.1f, RollMode::stutter);
    rim.gain = 0.42f; rim.pitch = -3.0f; rim.fx.pan = 0.35f; rim.fx.delaySend = 0.55f; rim.fx.reverbSend = 0.25f;
    rim.fx.filterType = FilterType::bandpass; rim.fx.cutoffHz = 1300.0f; rim.fx.resonance = 0.4f;
    p.nodes = { kick, hat, oh, perc, rim };
    p.wires = {
        wire ("a", "kick", "hat", 0.9f, 1), wire ("b", "kick", "oh", 0.55f, 2),
        wire ("c", "hat", "perc", 0.35f, 2), wire ("d", "oh", "rim", 0.4f, 3),
        wire ("e", "perc", "rim", 0.3f, 2), wire ("f", "rim", "hat", 0.2f, 2),
    };
    applyDriftSpace (p, 128.0f, 0.08f, 0.1f);
    p.settings.damage = 0.1f;
    return p;
}

Patch glitchKitchen()
{
    Patch p;
    p.name = "Glitch Kitchen";
    p.nodes = {
        node ("kick", DrumKind::kick, 70, 230, 16, 0.1f, RollMode::stutter),
        node ("snare", DrumKind::snare, 250, 120, 0, 0.35f, RollMode::burst),
        node ("blip", DrumKind::blip, 250, 320, 0, 0.6f, RollMode::speedup),
        node ("rim", DrumKind::rim, 450, 180, 0, 0.45f, RollMode::stutter),
        node ("clap", DrumKind::clap, 450, 340, 0, 0.25f, RollMode::burst),
        node ("tex", DrumKind::texture, 620, 250, 0, 0.1f, RollMode::slowdown),
    };
    p.nodes[2].tone = { 0.65f, 0.9f, 0.8f }; p.nodes[3].fx.crush = 0.4f;
    p.nodes[5].gain = 0.4f; p.nodes[5].fx.crush = 0.2f; p.nodes[5].fx.reverbSend = 0.4f;
    p.wires = {
        wire ("a", "kick", "blip", 0.7f, 1), wire ("b", "kick", "snare", 0.5f, 2),
        wire ("c", "blip", "rim", 0.6f, 1), wire ("d", "snare", "clap", 0.55f, 1),
        wire ("e", "rim", "tex", 0.4f, 2), wire ("f", "clap", "blip", 0.35f, 1),
        wire ("g", "tex", "kick", 0.2f, 4),
    };
    p.settings.bpm = 152.0f; p.settings.chaos = 0.45f; p.settings.damage = 0.35f;
    p.settings.fx = { 0.12f, 0.05f, 0.08f, 0.08f };
    return p;
}

Patch subPressure()
{
    Patch p;
    p.name = "Sub Pressure";
    auto kick = node ("kick", DrumKind::kick, 80, 180, 16, 0.0f, RollMode::none);
    kick.pitch = -4.0f; kick.env.decayMs = 450.0f;
    auto sub = node ("sub", DrumKind::sub, 80, 340, 16, 0.0f, RollMode::none);
    sub.gain = 0.8f; sub.tone = { 0.35f, 0.2f, 0.4f }; sub.env.decayMs = 1200.0f;
    auto hat = node ("hat", DrumKind::hat, 320, 140, 0, 0.15f, RollMode::roll);
    hat.gain = 0.3f;
    auto snare = node ("snare", DrumKind::snare, 320, 300, 0, 0.05f, RollMode::none);
    snare.gain = 0.55f; snare.fx.reverbSend = 0.25f;
    auto tex = node ("tex", DrumKind::texture, 560, 220, 0, 0.0f, RollMode::none);
    tex.gain = 0.35f; tex.pitch = -8.0f; tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 800.0f;
    tex.fx.reverbSend = 0.5f;
    p.nodes = { kick, sub, hat, snare, tex };
    p.wires = {
        wire ("a", "kick", "hat", 0.7f, 1), wire ("b", "kick", "snare", 0.75f, 8),
        wire ("c", "sub", "tex", 0.35f, 4), wire ("d", "snare", "tex", 0.25f, 3),
    };
    p.settings.bpm = 126.0f; p.settings.chaos = 0.06f; p.settings.damage = 0.08f;
    p.settings.master.filter = -0.25f; p.settings.master.glue = 0.45f; p.settings.master.output = 0.55f;
    return p;
}

Patch downtempoBloom()
{
    Patch p;
    p.name = "Downtempo Bloom";
    auto kick = node ("kick", DrumKind::kick, 70, 220, 16, 0.0f, RollMode::none);
    kick.gain = 0.75f; kick.env.decayMs = 400.0f;
    auto snare = node ("snare", DrumKind::snare, 280, 120, 0, 0.08f, RollMode::none);
    snare.fx.reverbSend = 0.45f; snare.flamChance = 0.12f;
    auto tex = node ("tex", DrumKind::texture, 280, 320, 8, 0.0f, RollMode::none);
    tex.gain = 0.38f; tex.tone = { 0.34f, 0.16f, 0.36f };
    tex.fx.filterType = FilterType::lowpass; tex.fx.cutoffHz = 1750.0f;
    tex.fx.reverbSend = 0.72f; tex.fx.delaySend = 0.42f;
    auto oh = node ("oh", DrumKind::openhat, 520, 160, 0, 0.0f, RollMode::none);
    oh.gain = 0.4f; oh.fx.reverbSend = 0.35f;
    auto blip = node ("blip", DrumKind::blip, 520, 340, 0, 0.2f, RollMode::slowdown);
    blip.gain = 0.35f; blip.fx.delaySend = 0.5f; blip.fx.pan = -0.3f;
    p.nodes = { kick, snare, tex, oh, blip };
    p.wires = {
        wire ("a", "kick", "snare", 0.8f, 8), wire ("b", "kick", "tex", 0.45f, 2),
        wire ("c", "snare", "oh", 0.35f, 2), wire ("d", "tex", "blip", 0.4f, 3),
        wire ("e", "blip", "oh", 0.25f, 2),
    };
    p.settings.bpm = 92.0f; p.settings.chaos = 0.08f; p.settings.swing = 0.18f;
    p.settings.master.reverbSize = 0.9f; p.settings.master.reverbMix = 0.9f;
    p.settings.master.delayMix = 0.65f; p.settings.master.output = 0.6f;
    return p;
}

struct Entry { const char* name; Patch (*fn)(); };
const Entry catalog[] = {
    { "Dub Techno Drift", dubTechnoDrift },
    { "Sting Fog", stingFog },
    { "Rim Delay Room", rimDelayRoom },
    { "Warehouse Fog", warehouseFog },
    { "Basic Channel Pulse", basicChannelPulse },
    { "Slow-Mo Space", slowMoSpace },
    { "Clay & Dust", clayAndDust },
    { "Soft Machine", softMachine },
    { "Ambient Pulse", ambientPulse },
    { "Downtempo Bloom", downtempoBloom },
    { "Midnight Bus", midnightBus },
    { "Blip Garden", blipGarden },
    { "IDM Lattice", idmLattice },
    { "UK Garage Skip", ukGarageSkip },
    { "Techno Chain", technoChain },
    { "Footwork Flicker", footworkFlicker },
    { "Breakcore Starter", breakcoreStarter },
    { "Half-Time Grind", halfTimeGrind },
    { "Jungle Rattle", jungleRattle },
    { "Metallic Insects", metallicInsects },
    { "Dense Lattice", denseLattice },
    { "Sparse Echo", sparseEcho },
    { "Glitch Kitchen", glitchKitchen },
    { "Sub Pressure", subPressure },
    { "Seq Four Floor", seqFourFloor },
    { "Seq Broken Seven", seqBrokenSeven },
    { "Seq Hat Rain", seqHatRain },
};
}

juce::StringArray Presets::names()
{
    juce::StringArray out;
    for (const auto& e : catalog)
        out.add (e.name);
    return out;
}

Patch Presets::byName (const juce::String& name)
{
    for (const auto& e : catalog)
        if (name == e.name)
            return e.fn();
    return dubTechnoDrift();
}
