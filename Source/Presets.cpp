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
}

Patch Presets::breakcoreStarter()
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
        wire ("w1", "kick", "snare", 0.75f, 2),
        wire ("w2", "kick", "hat", 0.85f, 1),
        wire ("w3", "snare", "clap", 0.55f, 2),
        wire ("w4", "snare", "hat", 0.4f, 1),
        wire ("w5", "hat", "kick", 0.35f, 3),
        wire ("w6", "hat", "perc", 0.6f, 1),
        wire ("w7", "clap", "kick", 0.45f, 4),
        wire ("w8", "perc", "hat", 0.5f, 1),
        wire ("w9", "perc", "snare", 0.3f, 2),
    };
    p.settings.bpm = 165.0f;
    p.settings.chaos = 0.35f;
    p.settings.damage = 0.25f;
    p.settings.fx.dropout = 0.08f;
    p.settings.fx.tapeStop = 0.03f;
    p.settings.fx.reverbThrow = 0.06f;
    p.settings.fx.halfTime = 0.04f;
    return p;
}

Patch Presets::idmLattice()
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
        wire ("a", "kick", "rim", 0.7f, 1),
        wire ("b", "kick", "tom", 0.5f, 2),
        wire ("c", "rim", "hat", 0.8f, 1),
        wire ("d", "hat", "oh", 0.4f, 2),
        wire ("e", "hat", "rim", 0.35f, 1),
        wire ("f", "tom", "kick", 0.4f, 4),
        wire ("g", "oh", "tom", 0.45f, 3),
        wire ("h", "rim", "tom", 0.25f, 3),
    };
    p.settings.bpm = 128.0f;
    p.settings.chaos = 0.2f;
    p.settings.damage = 0.1f;
    p.settings.fx.dropout = 0.04f;
    p.settings.fx.reverbThrow = 0.08f;
    p.settings.fx.halfTime = 0.05f;
    return p;
}

Patch Presets::halfTimeGrind()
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
        wire ("1", "kick", "hat", 0.9f, 1),
        wire ("2", "kick", "snare", 0.6f, 4),
        wire ("3", "snare", "clap", 0.7f, 1),
        wire ("4", "snare", "crash", 0.25f, 2),
        wire ("5", "hat", "kick", 0.3f, 2),
        wire ("6", "hat", "snare", 0.35f, 3),
        wire ("7", "clap", "hat", 0.55f, 1),
        wire ("8", "crash", "kick", 0.5f, 8),
    };
    p.settings.bpm = 140.0f;
    p.settings.chaos = 0.4f;
    p.settings.damage = 0.4f;
    p.settings.fx.dropout = 0.1f;
    p.settings.fx.tapeStop = 0.06f;
    p.settings.fx.reverbThrow = 0.1f;
    p.settings.fx.halfTime = 0.12f;
    return p;
}

Patch Presets::dubTechnoDrift()
{
    Patch p;
    p.name = "Dub Techno Drift";

    auto kick = node ("kick", DrumKind::kick, 50, 230, 4, 0.0f, RollMode::none);
    kick.gain = 0.95f;
    kick.pitch = -2.0f;
    kick.tone = { 0.22f, 0.2f, 0.25f };
    kick.env.decayMs = 520.0f;
    kick.env.curve = 0.55f;
    kick.fx.filterType = FilterType::lowpass;
    kick.fx.cutoffHz = 2400.0f;

    auto oh = node ("oh", DrumKind::openhat, 250, 110, 0, 0.0f, RollMode::none);
    oh.gain = 0.55f;
    oh.tone = { 0.55f, 0.3f, 0.4f };
    oh.env.decayMs = 240.0f;
    oh.fx.filterType = FilterType::highpass;
    oh.fx.cutoffHz = 6500.0f;
    oh.fx.pan = 0.15f;
    oh.fx.reverbSend = 0.25f;

    auto hat = node ("hat", DrumKind::hat, 250, 350, 0, 0.08f, RollMode::roll);
    hat.gain = 0.38f;
    hat.tone = { 0.6f, 0.35f, 0.35f };
    hat.fx.pan = -0.25f;
    hat.fx.delaySend = 0.2f;

    auto rim = node ("rim", DrumKind::rim, 450, 190, 0, 0.06f, RollMode::slowdown);
    rim.gain = 0.5f;
    rim.pitch = -3.0f;
    rim.tone = { 0.4f, 0.25f, 0.3f };
    rim.env.decayMs = 70.0f;
    rim.fx.filterType = FilterType::bandpass;
    rim.fx.cutoffHz = 1400.0f;
    rim.fx.resonance = 0.45f;
    rim.fx.pan = 0.35f;
    rim.fx.delaySend = 0.65f;
    rim.fx.reverbSend = 0.35f;

    auto perc = node ("perc", DrumKind::perc, 640, 320, 0, 0.1f, RollMode::slowdown);
    perc.gain = 0.42f;
    perc.pitch = -5.0f;
    perc.tone = { 0.35f, 0.15f, 0.25f };
    perc.env.decayMs = 220.0f;
    perc.fx.pan = -0.4f;
    perc.fx.delaySend = 0.55f;
    perc.fx.reverbSend = 0.4f;

    auto clap = node ("clap", DrumKind::clap, 450, 420, 0, 0.0f, RollMode::none);
    clap.gain = 0.4f;
    clap.tone = { 0.4f, 0.2f, 0.3f };
    clap.env.decayMs = 380.0f;
    clap.fx.reverbSend = 0.7f;
    clap.fx.delaySend = 0.3f;

    p.nodes = { kick, oh, hat, rim, perc, clap };
    p.wires = {
        wire ("offbeat", "kick", "oh", 0.92f, 2),
        wire ("tick", "kick", "hat", 0.45f, 1),
        wire ("dot", "kick", "rim", 0.3f, 3),
        wire ("echo1", "rim", "perc", 0.55f, 3),
        wire ("echo2", "perc", "rim", 0.25f, 3),
        wire ("space", "oh", "clap", 0.12f, 4),
    };

    p.settings.bpm = 122.0f;
    p.settings.chaos = 0.08f;
    p.settings.damage = 0.05f;
    p.settings.swing = 0.12f;
    p.settings.fx.dropout = 0.02f;
    p.settings.fx.tapeStop = 0.0f;
    p.settings.fx.reverbThrow = 0.22f;
    p.settings.fx.halfTime = 0.0f;
    p.settings.master.delayDivision = 2;
    p.settings.master.delayFeedback = 0.62f;
    p.settings.master.delayTone = 0.35f;
    p.settings.master.delayMix = 0.85f;
    p.settings.master.reverbSize = 0.85f;
    p.settings.master.reverbDamping = 0.6f;
    p.settings.master.reverbMix = 0.9f;
    p.settings.master.glue = 0.35f;
    p.settings.master.output = 0.62f;
    return p;
}

// Slow-motion trap drums in a dub space: sparse kick + sub, a late snare with
// ghosts and flams around it, trap hats that roll now and then, and a crushed
// knock whose hits get thrown into the delay through parameter locks.
Patch Presets::slowMoSpace()
{
    Patch p;
    p.name = "Slow-Mo Space";

    auto kick = node ("kick", DrumKind::kick, 50, 150, 32, 0.0f, RollMode::none);
    kick.gain = 0.85f;
    kick.pitch = -3.0f;
    kick.tone = { 0.3f, 0.45f, 0.3f };
    kick.env.decayMs = 300.0f;

    auto sub = node ("sub", DrumKind::sub, 50, 360, 32, 0.0f, RollMode::none);
    sub.gain = 0.72f;
    sub.tone = { 0.3f, 0.15f, 0.35f };
    sub.env.decayMs = 1400.0f;
    sub.env.releaseMs = 300.0f;
    sub.pitchDrift = 0.25f;
    sub.driftRate = 0.1f;
    sub.fx.filterType = FilterType::lowpass;
    sub.fx.cutoffHz = 900.0f;

    auto snare = node ("snare", DrumKind::snare, 290, 80, 0, 0.05f, RollMode::slowdown);
    snare.gain = 0.7f;
    snare.pitch = -2.0f;
    snare.tone = { 0.45f, 0.65f, 0.35f };
    snare.env.decayMs = 240.0f;
    snare.flamChance = 0.18f;
    snare.flamMs = 26.0f;
    snare.fx.reverbSend = 0.35f;
    snare.fx.delaySend = 0.12f;

    auto ghost = node ("ghost", DrumKind::ghostSnare, 290, 290, 0, 0.12f, RollMode::roll);
    ghost.label = "GHOST";
    ghost.gain = 0.55f;
    ghost.ghostChance = 0.75f;
    ghost.ghostLevel = 0.3f;
    ghost.flamChance = 0.3f;
    ghost.flamMs = 18.0f;
    ghost.velocityDrift = 0.4f;
    ghost.fx.pan = -0.2f;
    ghost.fx.reverbSend = 0.2f;

    auto hat = node ("hat", DrumKind::hat, 530, 40, 4, 0.28f, RollMode::roll);
    hat.gain = 0.4f;
    hat.tone = { 0.6f, 0.5f, 0.45f };
    hat.env.decayMs = 35.0f;
    hat.ghostChance = 0.45f;
    hat.ghostLevel = 0.35f;
    hat.velocityDrift = 0.5f;
    hat.pitchDrift = 0.6f;
    hat.driftRate = 0.4f;
    hat.fx.pan = 0.3f;
    hat.stepLocks[14].delayOn = true;
    hat.stepLocks[14].delaySend = 0.6f;

    auto knock = node ("knock", DrumKind::rim, 530, 230, 0, 0.1f, RollMode::stutter);
    knock.label = "KNOCK";
    knock.gain = 0.5f;
    knock.pitch = -7.0f;
    knock.tone = { 0.35f, 0.7f, 0.3f };
    knock.env.decayMs = 45.0f;
    knock.fx.crush = 0.45f;
    knock.fx.filterType = FilterType::bandpass;
    knock.fx.cutoffHz = 1800.0f;
    knock.fx.resonance = 0.35f;
    knock.fx.pan = 0.4f;
    knock.fx.delaySend = 0.2f;
    knock.pitchDrift = 0.8f;
    knock.chanceDrift = 0.4f;

    auto perc = node ("drop", DrumKind::perc, 530, 400, 0, 0.0f, RollMode::none);
    perc.label = "DROP";
    perc.gain = 0.4f;
    perc.pitch = -12.0f;
    perc.tone = { 0.3f, 0.3f, 0.2f };
    perc.env.decayMs = 350.0f;
    perc.fx.pan = -0.45f;
    perc.fx.reverbSend = 0.6f;
    perc.fx.delaySend = 0.4f;

    p.nodes = { kick, sub, snare, ghost, hat, knock, perc };

    auto throwWire = wire ("throw", "snare", "knock", 0.4f, 3);
    throwWire.locks.delayOn = true;
    throwWire.locks.delaySend = 0.85f;
    throwWire.locks.reverbOn = true;
    throwWire.locks.reverbSend = 0.5f;

    auto darkWire = wire ("dark", "knock", "drop", 0.35f, 5);
    darkWire.locks.filterOn = true;
    darkWire.locks.cutoffHz = 700.0f;
    darkWire.locks.decayOn = true;
    darkWire.locks.decayScale = 1.8f;

    p.wires = {
        wire ("backbeat", "kick", "snare", 0.95f, 16),
        wire ("bounce", "sub", "ghost", 0.45f, 7),
        wire ("after", "snare", "ghost", 0.6f, 3),
        throwWire,
        wire ("skip", "ghost", "knock", 0.3f, 2),
        darkWire,
    };

    p.settings.bpm = 140.0f;
    p.settings.chaos = 0.1f;
    p.settings.damage = 0.08f;
    p.settings.swing = 0.22f;
    p.settings.swingGrid = 0;
    p.settings.fx.dropout = 0.03f;
    p.settings.fx.reverbThrow = 0.12f;
    p.settings.fx.halfTime = 0.0f;
    p.settings.master.delayDivision = 2;
    p.settings.master.delayFeedback = 0.55f;
    p.settings.master.delayTone = 0.3f;
    p.settings.master.delayMix = 0.8f;
    p.settings.master.reverbSize = 0.8f;
    p.settings.master.reverbDamping = 0.65f;
    p.settings.master.reverbMix = 0.7f;
    p.settings.master.filter = -0.08f;
    p.settings.master.glue = 0.3f;
    p.settings.master.output = 0.6f;
    return p;
}

juce::StringArray Presets::names()
{
    return { "Breakcore Starter", "IDM Lattice", "Half-Time Grind", "Dub Techno Drift", "Slow-Mo Space" };
}

Patch Presets::byName (const juce::String& name)
{
    if (name == "IDM Lattice")
        return idmLattice();
    if (name == "Half-Time Grind")
        return halfTimeGrind();
    if (name == "Dub Techno Drift")
        return dubTechnoDrift();
    if (name == "Slow-Mo Space")
        return slowMoSpace();
    return breakcoreStarter();
}
