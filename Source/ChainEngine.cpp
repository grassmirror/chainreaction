#include "ChainEngine.h"
#include "Palettes.h"
#include "PatchIO.h"
#include <algorithm>
#include <cmath>

namespace
{
juce::String makeId (const char* prefix)
{
    return juce::String (prefix) + "_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt());
}
}

void ChainEngine::setPatch (const Patch& p)
{
    std::unordered_map<std::string, SampleData> decoded;
    for (const auto& n : p.nodes)
    {
        SampleData data;
        if (n.useSample && n.samplePath.isNotEmpty() && decodeSample (juce::File (n.samplePath), data))
            decoded[n.id.toStdString()] = std::move (data);
    }

    const juce::ScopedLock sl (lock);
    patch = p;
    settings = p.settings;
    pending.clear();
    lockedPattern.clear();
    recordingLock = settings.locked;
    globalStep = 0;
    sampleCounter = 0.0;
    neuralAct.clear();
    neuralRefractoryUntil.clear();
    neuralSilence = 0;
    ensureNeuralWeights();
    synth.setMaster (settings.master);
    samples = std::move (decoded);
}

Patch ChainEngine::getPatch() const
{
    const juce::ScopedLock sl (lock);
    Patch out = patch;
    out.settings = settings;
    return out;
}

void ChainEngine::setSettings (const MachineSettings& s)
{
    const juce::ScopedLock sl (lock);
    const bool wasLocked = settings.locked;
    settings = s;
    if (settings.locked && ! wasLocked)
    {
        lockedPattern.clear();
        recordingLock = true;
    }
    if (! settings.locked)
    {
        lockedPattern.clear();
        recordingLock = false;
    }
    synth.setDamage (settings.damage);
    synth.setMaster (settings.master);
}

void ChainEngine::prepare (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    if (formatManager.getNumKnownFormats() == 0)
        formatManager.registerBasicFormats();
    synth.prepare (sampleRate, samplesPerBlock);
    samplesPerSixteenth = (sr * 60.0) / (settings.bpm * 4.0);
}

void ChainEngine::reset()
{
    const juce::ScopedLock sl (lock);
    pending.clear();
    globalStep = 0;
    sampleCounter = 0.0;
    halfTime = false;
    tapeStopSamplesLeft = 0;
    dropoutSamplesLeft = 0;
    lfoPhase = {};
    lfoHeld = {};
    lfoLevels = {};
    neuralAct.clear();
    neuralRefractoryUntil.clear();
    neuralSilence = 0;
    synth.reset();
    recentFires.clear();
}

void ChainEngine::setPlaying (bool shouldPlay)
{
    const juce::ScopedLock sl (lock);
    settings.running = shouldPlay;
    if (shouldPlay)
        sampleCounter = 0.0;
    else
    {
        synth.setTapeRate (1.0f);
    }
}

void ChainEngine::setHostTempo (double bpm) { hostBpm = bpm; }

void ChainEngine::triggerLayer (const DrumNode& node, const VoiceTrigger& main)
{
    const auto& layer = node.layer;
    if (! layer.on || layer.level < 0.001f || layer.kind == DrumKind::sample || layer.kind == DrumKind::count)
        return;

    VoiceTrigger t = main;
    t.kind = layer.kind;
    t.sample = nullptr;
    t.pitchSemis = main.pitchSemis + layer.pitch;
    t.velocity = juce::jlimit (0.0f, 1.0f, main.velocity * layer.level);

    const float d = juce::jlimit (0.1f, 4.0f, layer.decay);
    t.env = defaultEnvelopeFor (layer.kind);
    t.env.decayMs *= d;
    t.env.gateMs *= d;
    t.env.releaseMs *= d;
    synth.trigger (t);
}

void ChainEngine::auditionNode (const juce::String& id)
{
    const juce::ScopedLock sl (lock);
    pendingAudition = id;
}

void ChainEngine::playAudition (DrumNode& node, juce::MidiBuffer& midiOut)
{
    VoiceTrigger trig;
    trig.nodeId = node.id;
    trig.kind = node.kind;
    trig.pitchSemis = node.pitch;
    trig.gain = node.gain;
    trig.tone = node.tone;
    trig.cloudGrain = node.cloud.grain;
    trig.cloudSpray = node.cloud.spray;
    trig.cloudFreeze = node.cloud.freeze;
    trig.bass = node.bass;
    trig.env = node.env;
    trig.fx = node.fx;
    trig.sampleStart = node.sampleStart;
    trig.sampleEnd = node.sampleEnd;
    trig.sampleFadeIn = node.sampleFadeIn;
    trig.sampleFadeOut = node.sampleFadeOut;
    trig.sampleReverse = node.sampleReverse;
    trig.velocity = 0.92f;
    if (node.useSample)
    {
        auto it = samples.find (node.id.toStdString());
        if (it != samples.end())
        {
            trig.sample = &it->second.buffer;
            trig.sampleRate = it->second.sampleRate;
        }
    }
    applyNodeModulation (trig, node);
    synth.trigger (trig);
    triggerLayer (node, trig);
    node.flashing = true;
    recentFires.add (node.id);

    const int note = midiNoteFor (node.kind);
    midiOut.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) 110), 0);
    midiOut.addEvent (juce::MidiMessage::noteOff (10, note), 64);
}
void ChainEngine::setHostPlaying (bool hostIsPlaying) { followHostTransport = hostIsPlaying; }

int ChainEngine::midiNoteFor (DrumKind k) const
{
    switch (k)
    {
        case DrumKind::kick:    return 36;
        case DrumKind::snare:   return 38;
        case DrumKind::hat:     return 42;
        case DrumKind::openhat: return 46;
        case DrumKind::clap:    return 39;
        case DrumKind::tom:     return 45;
        case DrumKind::rim:     return 37;
        case DrumKind::crash:   return 49;
        case DrumKind::perc:    return 41;
        case DrumKind::sample:  return 60;
        case DrumKind::sub:     return 35;
        case DrumKind::ghostSnare: return 40;
        case DrumKind::blip:    return 62;
        case DrumKind::texture: return 64;
        case DrumKind::chord:   return 65;
        case DrumKind::count:
        default:                return 36;
    }
}

DrumNode* ChainEngine::findNode (const juce::String& id)
{
    for (auto& n : patch.nodes)
        if (n.id == id) return &n;
    return nullptr;
}

const DrumNode* ChainEngine::findNode (const juce::String& id) const
{
    for (auto& n : patch.nodes)
        if (n.id == id) return &n;
    return nullptr;
}

namespace
{
float hashToUnit (juce::uint32 x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return (float) x / 4294967295.0f * 2.0f - 1.0f;
}

void applyLocks (VoiceTrigger& t, const LockSet& l)
{
    if (l.delayOn)  t.fx.delaySend = l.delaySend;
    if (l.reverbOn) t.fx.reverbSend = l.reverbSend;
    if (l.filterOn)
    {
        if (t.fx.filterType == FilterType::off)
            t.fx.filterType = FilterType::lowpass;
        t.fx.cutoffHz = l.cutoffHz;
    }
    if (l.pitchOn) t.pitchSemis += l.pitchSemis;
    if (l.decayOn)
    {
        t.env.decayMs *= l.decayScale;
        t.env.gateMs *= l.decayScale;
        t.env.releaseMs *= l.decayScale;
    }
    if (l.levelOn) t.gain *= l.level;
}
}

float ChainEngine::driftValue (const DrumNode& node, int channel) const
{
    // 0 -> one cycle per 8 bars, 1 -> one per beat.
    const double period = 128.0 * std::pow (1.0 / 32.0, (double) juce::jlimit (0.0f, 1.0f, node.driftRate));
    const double pos = ((double) globalStep + sampleCounter / juce::jmax (1.0, samplesPerSixteenth)) / period;
    const auto cell = (juce::int64) std::floor (pos);
    float fr = (float) (pos - (double) cell);
    fr = fr * fr * (3.0f - 2.0f * fr);
    const auto seed = (juce::uint32) node.id.hashCode() ^ ((juce::uint32) channel * 0x9E3779B9u);
    const float a = hashToUnit (seed ^ ((juce::uint32) cell * 0x85EBCA6Bu));
    const float b = hashToUnit (seed ^ ((juce::uint32) (cell + 1) * 0x85EBCA6Bu));
    return a + (b - a) * fr;
}

float ChainEngine::effectiveChance (const Wire& w, const DrumNode& from) const
{
    float chance = w.chance;
    if (from.chanceDrift > 0.001f)
        chance = juce::jlimit (0.02f, 1.0f, chance + from.chanceDrift * 0.35f * driftValue (from, 2));
    chance = modulate01 (chance, modDepth (ModTarget::wireChance, {}, w.id));
    return juce::jlimit (0.02f, 1.0f, chance);
}

void ChainEngine::advanceLfos (int numSamples)
{
    const double bpm = hostBpm > 0.0 ? hostBpm : (double) settings.bpm;
    const double sixteenthsPerSec = (bpm * 4.0) / 60.0;

    for (int i = 0; i < numLfos; ++i)
    {
        const auto& lfo = patch.lfos[(size_t) i];
        if (! lfo.enabled)
        {
            lfoLevels[(size_t) i] = 0.0f;
            continue;
        }

        double inc = 0.0;
        if (lfo.sync)
        {
            const int steps = lfoSyncSteps()[(size_t) juce::jlimit (0, (int) lfoSyncSteps().size() - 1, lfo.syncDivision)];
            const double periodSec = (double) steps / juce::jmax (0.001, sixteenthsPerSec);
            inc = (periodSec > 0.0 ? 1.0 / (periodSec * sr) : 0.0) * (double) numSamples;
        }
        else
        {
            inc = ((double) juce::jlimit (0.01f, 40.0f, lfo.rateHz) / sr) * (double) numSamples;
        }

        float& phase = lfoPhase[(size_t) i];
        const float before = phase;
        phase += (float) inc;
        bool wrapped = false;
        while (phase >= 1.0f) { phase -= 1.0f; wrapped = true; }

        const float shapedPhase = phase + lfo.phaseOffset;
        const float p = shapedPhase - std::floor (shapedPhase);
        float raw = 0.0f;
        switch (lfo.shape)
        {
            case LfoShape::sine:
                raw = std::sin (p * juce::MathConstants<float>::twoPi);
                break;
            case LfoShape::triangle:
                raw = p < 0.5f ? (p * 4.0f - 1.0f) : (3.0f - p * 4.0f);
                break;
            case LfoShape::saw:
                raw = p * 2.0f - 1.0f;
                break;
            case LfoShape::square:
                raw = p < 0.5f ? 1.0f : -1.0f;
                break;
            case LfoShape::sampleHold:
                if (wrapped || before < 0.0001f)
                    lfoHeld[(size_t) i] = rng.nextFloat() * 2.0f - 1.0f;
                raw = lfoHeld[(size_t) i];
                break;
            case LfoShape::count:
            default:
                break;
        }

        lfoLevels[(size_t) i] = lfo.bipolar ? raw : (raw * 0.5f + 0.5f);
    }
}

float ChainEngine::lfoOutput (int index) const
{
    if (! juce::isPositiveAndBelow (index, numLfos))
        return 0.0f;
    if (! patch.lfos[(size_t) index].enabled)
        return 0.0f;
    return lfoLevels[(size_t) index];
}

float ChainEngine::modDepth (ModTarget target, const juce::String& nodeId, const juce::String& wireId) const
{
    float sum = 0.0f;
    for (const auto& r : patch.modRoutes)
    {
        if (! r.enabled || r.target != target)
            continue;
        if (modTargetNeedsNode (target) && r.nodeId != nodeId)
            continue;
        if (modTargetNeedsWire (target) && r.wireId != wireId)
            continue;
        sum += lfoOutput (r.source) * juce::jlimit (-1.0f, 1.0f, r.amount);
    }
    return sum;
}

float ChainEngine::modulate01 (float base, float depth)
{
    return juce::jlimit (0.0f, 1.0f, base + depth);
}

float ChainEngine::modulateMs (float base, float depth)
{
    return juce::jlimit (0.05f, 8000.0f, base * juce::jlimit (0.05f, 8.0f, 1.0f + depth));
}

float ChainEngine::modulateHz (float base, float depth)
{
    return juce::jlimit (20.0f, 20000.0f, base * std::pow (2.0f, depth * 3.0f));
}

MachineSettings ChainEngine::modulatedSettings() const
{
    auto s = settings;
    s.chaos = modulate01 (s.chaos, modDepth (ModTarget::chaos));
    s.swing = modulate01 (s.swing, modDepth (ModTarget::swing));
    s.damage = modulate01 (s.damage, modDepth (ModTarget::damage));
    s.master.filter = juce::jlimit (-1.0f, 1.0f, s.master.filter + modDepth (ModTarget::masterFilter));
    s.master.delayMix = modulate01 (s.master.delayMix, modDepth (ModTarget::delayMix));
    s.master.reverbMix = modulate01 (s.master.reverbMix, modDepth (ModTarget::reverbMix));
    s.master.output = modulate01 (s.master.output, modDepth (ModTarget::output));
    return s;
}

void ChainEngine::applyNodeModulation (VoiceTrigger& trig, const DrumNode& node) const
{
    const auto& id = node.id;
    trig.gain = modulate01 (trig.gain, modDepth (ModTarget::gain, id));
    trig.pitchSemis += modDepth (ModTarget::pitch, id) * 12.0f;
    trig.env.attackMs = modulateMs (trig.env.attackMs, modDepth (ModTarget::attack, id));
    trig.env.holdMs = modulateMs (trig.env.holdMs, modDepth (ModTarget::hold, id));
    trig.env.decayMs = modulateMs (trig.env.decayMs, modDepth (ModTarget::decay, id));
    trig.env.sustain = modulate01 (trig.env.sustain, modDepth (ModTarget::sustain, id));
    trig.env.gateMs = modulateMs (trig.env.gateMs, modDepth (ModTarget::gate, id));
    trig.env.releaseMs = modulateMs (trig.env.releaseMs, modDepth (ModTarget::release, id));
    trig.tone.tone = modulate01 (trig.tone.tone, modDepth (ModTarget::tone, id));
    trig.tone.snap = modulate01 (trig.tone.snap, modDepth (ModTarget::snap, id));
    trig.tone.color = modulate01 (trig.tone.color, modDepth (ModTarget::color, id));
    trig.fx.cutoffHz = modulateHz (trig.fx.cutoffHz, modDepth (ModTarget::cutoff, id));
    trig.fx.resonance = modulate01 (trig.fx.resonance, modDepth (ModTarget::resonance, id));
    trig.fx.drive = modulate01 (trig.fx.drive, modDepth (ModTarget::drive, id));
    trig.fx.crush = modulate01 (trig.fx.crush, modDepth (ModTarget::crush, id));
    trig.fx.pan = juce::jlimit (-1.0f, 1.0f, trig.fx.pan + modDepth (ModTarget::pan, id));
    trig.fx.delaySend = modulate01 (trig.fx.delaySend, modDepth (ModTarget::delaySend, id));
    trig.fx.reverbSend = modulate01 (trig.fx.reverbSend, modDepth (ModTarget::reverbSend, id));
    trig.sampleStart = modulate01 (trig.sampleStart, modDepth (ModTarget::sampleStart, id));
}

const Wire* ChainEngine::findWire (const juce::String& id) const
{
    if (id.isEmpty()) return nullptr;
    for (auto& w : patch.wires)
        if (w.id == id) return &w;
    return nullptr;
}

void ChainEngine::triggerNodeSound (const DrumNode& node, const Hit& hit, int stepIndex, int sampleOffset,
                                    juce::MidiBuffer& midiOut)
{
    if (node.muted)
        return;
    bool anySolo = false;
    for (const auto& n : patch.nodes)
        if (n.solo) { anySolo = true; break; }
    if (anySolo && ! node.solo)
        return;

    float vel = hit.velocity;
    if (node.velocityDrift > 0.001f)
        vel *= 1.0f + node.velocityDrift * 0.45f * driftValue (node, 1);
    vel = juce::jlimit (0.0f, 1.0f, vel);

    VoiceTrigger trig;
    trig.nodeId = node.id;
    trig.kind = node.kind;
    trig.pitchSemis = node.pitch + hit.pitchOffset + node.pitchDrift * driftValue (node, 0);
    trig.gain = node.gain;
    trig.roll = hit.mode;
    trig.tone = node.tone;
    trig.cloudGrain = node.cloud.grain;
    trig.cloudSpray = node.cloud.spray;
    trig.cloudFreeze = node.cloud.freeze;
    trig.bass = node.bass;
    trig.env = node.env;
    trig.fx = node.fx;
    trig.sampleStart = node.sampleStart;
    trig.sampleEnd = node.sampleEnd;
    trig.sampleFadeIn = node.sampleFadeIn;
    trig.sampleFadeOut = node.sampleFadeOut;
    trig.sampleReverse = node.sampleReverse;
    if (node.useSample)
    {
        auto it = samples.find (node.id.toStdString());
        if (it != samples.end())
        {
            trig.sample = &it->second.buffer;
            trig.sampleRate = it->second.sampleRate;
        }
    }

    if (hit.ghost)
    {
        vel *= juce::jlimit (0.05f, 1.0f, node.ghostLevel);
        trig.env.decayMs *= 0.7f;
        trig.env.gateMs *= 0.7f;
    }
    trig.velocity = vel;

    if (hit.fromSequencer)
    {
        const int laneStep = juce::jlimit (0, lockSteps - 1, hit.seqStepIndex);
        applyLocks (trig, node.seqSteps[(size_t) laneStep].locks);
    }
    else
    {
        applyLocks (trig, node.stepLocks[(size_t) (stepIndex % lockSteps)]);
        if (auto* w = findWire (hit.wireId))
            applyLocks (trig, w->locks);
    }

    applyNodeModulation (trig, node);

    trig.startDelay = sampleOffset;
    if (hit.flam)
    {
        auto grace = trig;
        grace.velocity = vel * 0.45f;
        grace.roll = RollMode::none;
        synth.trigger (grace);
        trig.startDelay += (int) (sr * juce::jlimit (5.0f, 80.0f, node.flamMs) * 0.001);
    }
    synth.trigger (trig);
    triggerLayer (node, trig);

    const int note = midiNoteFor (node.kind);
    midiOut.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) juce::jlimit (1, 127, (int) (vel * 127))),
                      sampleOffset);
    midiOut.addEvent (juce::MidiMessage::noteOff (10, note), sampleOffset + 64);
}

void ChainEngine::fireNode (const Pulse& pulse, int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset)
{
    auto* node = findNode (pulse.nodeId);
    if (node == nullptr || dropoutSamplesLeft > 0)
        return;

    Hit hit;
    hit.wireId = pulse.wireId;
    const float rollChance = modulate01 (node->rollChance, modDepth (ModTarget::rollChance, node->id));
    if (node->rollMode != RollMode::none && rng.nextFloat() < rollChance)
        hit.mode = node->rollMode;
    const auto live = modulatedSettings();
    if (live.chaos > 0.4f && rng.nextFloat() < live.chaos * 0.2f)
        hit.mode = (RollMode) rng.nextInt ({ 1, 6 });

    float vel = pulse.velocity * (0.75f + 0.25f * rng.nextFloat());
    if (live.chaos > 0.0f)
        vel *= (1.0f - live.chaos * 0.35f * rng.nextFloat());
    hit.velocity = vel;

    if (live.chaos > 0.5f && rng.nextFloat() < live.chaos * 0.15f)
        hit.pitchOffset = rng.nextFloat() * 4.0f - 2.0f;

    hit.ghost = rng.nextFloat() < modulate01 (node->ghostChance, modDepth (ModTarget::ghostChance, node->id));
    hit.flam = rng.nextFloat() < modulate01 (node->flamChance, modDepth (ModTarget::flamChance, node->id));

    triggerNodeSound (*node, hit, stepIndex, sampleOffset, midiOut);

    recentFires.add (pulse.nodeId);
    node->flashing = true;
    recordLockEvent (pulse.nodeId, hit, stepIndex, vel);

    std::vector<std::pair<Wire*, float>> outs;
    float total = 0.0f;
    for (auto& w : patch.wires)
    {
        if (w.from == pulse.nodeId && w.chance > 0.001f)
        {
            const float c = effectiveChance (w, *node);
            outs.push_back ({ &w, c });
            total += c;
        }
    }
    if (outs.empty())
        return;

    std::pair<Wire*, float> chosen { nullptr, 0.0f };
    if (live.chaos > 0.0f && rng.nextFloat() < live.chaos * 0.45f)
        chosen = outs[(size_t) rng.nextInt ((int) outs.size())];
    else
    {
        float r = rng.nextFloat() * total;
        for (auto& o : outs)
        {
            r -= o.second;
            if (r <= 0.0f) { chosen = o; break; }
        }
        if (chosen.first == nullptr) chosen = outs.back();
    }

    const float fireProb = juce::jlimit (0.05f, 1.0f, chosen.second + (1.0f - chosen.second) * live.chaos * 0.3f);
    if (rng.nextFloat() > fireProb)
        return;

    const float delayDepth = modDepth (ModTarget::wireDelay, {}, chosen.first->id);
    int delay = juce::jmax (1, juce::roundToInt ((float) chosen.first->delay + delayDepth * 4.0f));
    if (halfTime) delay *= 2;
    if (live.chaos > 0.6f && rng.nextFloat() < 0.2f)
        delay += rng.nextInt (3);

    pending.push_back ({ chosen.first->to, stepIndex + delay, vel * 0.95f, chosen.first->id });
}

void ChainEngine::recordLockEvent (const juce::String& nodeId, const Hit& hit, int stepIndex, float velocity)
{
    if (! (settings.locked && recordingLock))
        return;

    FireEvent ev;
    ev.nodeId = nodeId;
    ev.wireId = hit.wireId;
    ev.step = stepIndex % 64;
    ev.velocity = velocity;
    ev.rollMode = hit.mode;
    ev.ghost = hit.ghost;
    ev.flam = hit.flam;
    lockedPattern.push_back (ev);
    if ((int) lockedPattern.size() > 128)
        recordingLock = false;
}

void ChainEngine::advanceSequencerStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset)
{
    for (auto& n : patch.nodes)
    {
        const int len = juce::jlimit (1, lockSteps, n.seqLength);
        const int laneStep = ((stepIndex % len) + len) % len;
        const auto& cell = n.seqSteps[(size_t) laneStep];
        if (! cell.active())
            continue;

        float chance = juce::jlimit (0.0f, 1.0f, cell.chance);
        if (n.chanceDrift > 0.001f)
            chance = juce::jlimit (0.0f, 1.0f, chance + n.chanceDrift * 0.35f * driftValue (n, 2));
        chance = modulate01 (chance, modDepth (ModTarget::seqChance, n.id));
        if (rng.nextFloat() > chance)
            continue;

        Hit hit;
        hit.fromSequencer = true;
        hit.seqStepIndex = laneStep;
        hit.velocity = modulate01 (cell.velocity, modDepth (ModTarget::seqVelocity, n.id));
        const float rollChance = modulate01 (n.rollChance, modDepth (ModTarget::rollChance, n.id));
        if (n.rollMode != RollMode::none && rng.nextFloat() < rollChance)
            hit.mode = n.rollMode;
        const auto live = modulatedSettings();
        if (live.chaos > 0.4f && rng.nextFloat() < live.chaos * 0.2f)
            hit.mode = (RollMode) rng.nextInt ({ 1, 6 });
        if (live.chaos > 0.0f)
            hit.velocity *= (1.0f - live.chaos * 0.25f * rng.nextFloat());
        if (live.chaos > 0.5f && rng.nextFloat() < live.chaos * 0.15f)
            hit.pitchOffset = rng.nextFloat() * 4.0f - 2.0f;
        hit.ghost = rng.nextFloat() < modulate01 (n.ghostChance, modDepth (ModTarget::ghostChance, n.id));
        hit.flam = rng.nextFloat() < modulate01 (n.flamChance, modDepth (ModTarget::flamChance, n.id));

        triggerNodeSound (n, hit, stepIndex, sampleOffset, midiOut);
        recentFires.add (n.id);
        n.flashing = true;
        recordLockEvent (n.id, hit, stepIndex, hit.velocity);
    }
}

void ChainEngine::advanceStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset)
{
    if (stepIndex % 16 == 0)
    {
        if (rng.nextFloat() < settings.fx.halfTime) halfTime = ! halfTime;
        if (rng.nextFloat() < settings.fx.dropout)
            dropoutSamplesLeft = (int) (sr * (0.1 + rng.nextFloat() * 0.35));
        if (rng.nextFloat() < settings.fx.tapeStop)
        {
            tapeStopSamplesLeft = (int) (sr * (0.35 + rng.nextFloat() * 0.8));
            synth.setTapeRate (0.15f);
        }
        if (rng.nextFloat() < settings.fx.reverbThrow)
            synth.throwReverb (0.45f + rng.nextFloat() * 0.4f);
    }

    if (settings.locked && ! recordingLock && ! lockedPattern.empty())
    {
        const int pos = stepIndex % 64;
        for (const auto& ev : lockedPattern)
        {
            if (ev.step == pos)
            {
                if (auto* n = findNode (ev.nodeId))
                {
                    Hit hit;
                    hit.velocity = ev.velocity;
                    hit.mode = ev.rollMode;
                    hit.ghost = ev.ghost;
                    hit.flam = ev.flam;
                    hit.wireId = ev.wireId;
                    hit.fromSequencer = settings.mode == PatchMode::sequencer;
                    if (hit.fromSequencer)
                    {
                        const int len = juce::jlimit (1, lockSteps, n->seqLength);
                        hit.seqStepIndex = ((stepIndex % len) + len) % len;
                    }
                    triggerNodeSound (*n, hit, stepIndex, sampleOffset, midiOut);
                    recentFires.add (ev.nodeId);
                }
            }
        }
        return;
    }

    if (settings.mode == PatchMode::sequencer)
    {
        pending.clear();
        advanceSequencerStep (stepIndex, midiOut, sampleOffset);
        return;
    }

    if (settings.mode == PatchMode::neural)
    {
        advanceNeuralStep (stepIndex, midiOut, sampleOffset);
        return;
    }

    for (auto& n : patch.nodes)
        if (n.seedEvery > 0 && (stepIndex % n.seedEvery) == 0)
            pending.push_back ({ n.id, stepIndex, 1.0f, {} });

    std::deque<Pulse> keep;
    while (! pending.empty())
    {
        auto p = pending.front();
        pending.pop_front();
        if (p.step <= stepIndex)
            fireNode (p, stepIndex, midiOut, sampleOffset);
        else
            keep.push_back (p);
    }
    pending.swap (keep);
}

void ChainEngine::ensureNeuralWeights()
{
    for (auto& w : patch.wires)
        if (w.neuralWeight < 0.0f)
            w.neuralWeight = juce::jlimit (0.05f, 1.0f, w.chance);
}

int ChainEngine::neuralRefractorySteps (const DrumNode& node) const
{
    const float r = juce::jlimit (0.0f, 1.0f, settings.neural.refractory);
    int base = 1 + (int) std::round (r * 5.0f); // 1..6
    switch (node.kind)
    {
        case DrumKind::kick:
        case DrumKind::sub:     base += 2; break;
        case DrumKind::snare:
        case DrumKind::clap:
        case DrumKind::tom:     base += 1; break;
        case DrumKind::hat:
        case DrumKind::openhat:
        case DrumKind::blip:
        case DrumKind::rim:     base = juce::jmax (1, base - 1); break;
        case DrumKind::texture: base += 1; break;
        case DrumKind::chord:   base += 3; break;
        default: break;
    }
    return juce::jlimit (1, 10, base);
}

bool ChainEngine::neuralIsRefractory (const juce::String& nodeId, int stepIndex) const
{
    const auto key = nodeId.toStdString();
    const auto it = neuralRefractoryUntil.find (key);
    return it != neuralRefractoryUntil.end() && stepIndex < it->second;
}

float ChainEngine::neuralMetricBias (const DrumNode& node, int stepIndex) const
{
    const float m = juce::jlimit (0.0f, 1.0f, settings.neural.metric);
    if (m < 0.001f)
        return 1.0f;

    const int pos = ((stepIndex % 16) + 16) % 16;
    const bool heavy = node.kind == DrumKind::kick || node.kind == DrumKind::sub
                    || node.kind == DrumKind::tom;
    const bool backbeat = node.kind == DrumKind::snare || node.kind == DrumKind::clap
                       || node.kind == DrumKind::ghostSnare;
    const bool light = node.kind == DrumKind::hat || node.kind == DrumKind::openhat
                    || node.kind == DrumKind::blip || node.kind == DrumKind::rim
                    || node.kind == DrumKind::perc;

    float bias = 1.0f;
    if (pos == 0)            bias = heavy ? 1.0f + 0.4f * m : backbeat ? 0.85f : 0.95f;
    else if (pos == 8)       bias = backbeat ? 1.0f + 0.4f * m : heavy ? 1.0f + 0.15f * m : 1.0f + 0.08f * m;
    else if (pos == 4 || pos == 12)
                             bias = backbeat ? 1.0f + 0.18f * m : heavy ? 1.0f + 0.1f * m : 1.0f + 0.12f * m;
    else if (pos % 2 == 1)   bias = light ? 1.0f + 0.28f * m : 1.0f - 0.08f * m;
    else                     bias = light ? 1.0f + 0.12f * m : 1.0f;
    return bias;
}

int ChainEngine::neuralMaxFires() const
{
    const float d = juce::jlimit (0.0f, 1.0f, settings.neural.density);
    if (d > 0.78f) return 3;
    if (d > 0.32f) return 2;
    return 1;
}

void ChainEngine::neuralInhibitOthers (const juce::String& exceptId)
{
    const float inh = juce::jlimit (0.0f, 1.0f, settings.neural.inhibition);
    if (inh < 0.01f)
        return;

    for (auto& n : patch.nodes)
    {
        if (n.id == exceptId)
            continue;
        auto& a = neuralAct[n.id.toStdString()];
        a *= (1.0f - inh * 0.4f);
        a = juce::jmax (0.0f, a - inh * 0.06f);
    }
}

void ChainEngine::fireNeuralNode (const juce::String& nodeId, float velocity, const juce::String& wireId,
                                  int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset,
                                  bool applyInhibition)
{
    auto* node = findNode (nodeId);
    if (node == nullptr || dropoutSamplesLeft > 0)
        return;

    Hit hit;
    hit.wireId = wireId;
    hit.velocity = juce::jlimit (0.15f, 1.0f, velocity);
    const float rollChance = modulate01 (node->rollChance, modDepth (ModTarget::rollChance, node->id));
    if (node->rollMode != RollMode::none && rng.nextFloat() < rollChance * 0.65f)
        hit.mode = node->rollMode;
    hit.ghost = rng.nextFloat() < modulate01 (node->ghostChance, modDepth (ModTarget::ghostChance, node->id)) * 0.7f;
    hit.flam = rng.nextFloat() < modulate01 (node->flamChance, modDepth (ModTarget::flamChance, node->id)) * 0.7f;

    triggerNodeSound (*node, hit, stepIndex, sampleOffset, midiOut);
    recentFires.add (nodeId);
    node->flashing = true;
    recordLockEvent (nodeId, hit, stepIndex, hit.velocity);
    driftNeuralTone (*node, wireId);

    neuralAct[nodeId.toStdString()] = 0.0f;
    neuralRefractoryUntil[nodeId.toStdString()] = stepIndex + neuralRefractorySteps (*node);
    neuralSilence = 0;

    if (applyInhibition)
        neuralInhibitOthers (nodeId);

    // Schedule outgoing synapses — usually one, sometimes two when density is up.
    std::vector<std::pair<Wire*, float>> outs;
    float total = 0.0f;
    for (auto& w : patch.wires)
    {
        if (w.from != nodeId)
            continue;
        const float wt = w.effectiveNeuralWeight();
        if (wt < 0.04f)
            continue;
        outs.push_back ({ &w, wt });
        total += wt;
    }
    if (outs.empty() || total <= 0.0f)
        return;

    const float dens = juce::jlimit (0.0f, 1.0f, settings.neural.density);
    const int maxOut = dens > 0.62f ? 2 : 1;
    std::vector<Wire*> chosen;
    auto pool = outs;
    float poolTotal = total;
    for (int i = 0; i < maxOut && ! pool.empty() && poolTotal > 0.0f; ++i)
    {
        float pick = rng.nextFloat() * poolTotal;
        size_t idx = 0;
        for (; idx < pool.size(); ++idx)
        {
            pick -= pool[idx].second;
            if (pick <= 0.0f) break;
        }
        if (idx >= pool.size()) idx = pool.size() - 1;

        Wire* w = pool[idx].first;
        const float prop = juce::jlimit (0.4f, 0.97f,
                                         w->effectiveNeuralWeight() * 0.75f + 0.22f + hit.velocity * 0.08f);
        // Second hop is less reliable — keeps branching musical.
        const float gate = i == 0 ? prop : prop * 0.55f;
        if (rng.nextFloat() <= gate)
            chosen.push_back (w);

        poolTotal -= pool[idx].second;
        pool.erase (pool.begin() + (int) idx);
    }

    for (Wire* w : chosen)
    {
        int delay = juce::jmax (1, w->delay);
        if (halfTime) delay *= 2;
        const float velOut = hit.velocity * (0.72f + 0.28f * w->effectiveNeuralWeight());
        pending.push_back ({ w->to, stepIndex + delay, velOut, w->id });

        if (! settings.locked)
        {
            const float lr = juce::jlimit (0.0f, 1.0f, settings.neural.learningRate) * 0.22f;
            if (w->neuralWeight < 0.0f)
                w->neuralWeight = w->chance;
            w->neuralWeight = juce::jlimit (0.05f, 1.0f, w->neuralWeight + lr * (1.0f - w->neuralWeight));
        }
    }
}

void ChainEngine::advanceNeuralStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset)
{
    ensureNeuralWeights();
    const auto& ns = settings.neural;
    const float decay = juce::jlimit (0.05f, 0.95f, ns.decay);
    const float threshold = juce::jlimit (0.2f, 0.95f, ns.threshold);
    const float explore = juce::jlimit (0.0f, 1.0f, ns.explore);
    const float dens = juce::jlimit (0.0f, 1.0f, ns.density);
    const int budget = neuralMaxFires();
    int fired = 0;
    juce::StringArray firedIds;

    auto markFired = [&] (const juce::String& id)
    {
        firedIds.addIfNotAlreadyThere (id);
        ++fired;
    };

    // 1) Decay activations (viz + spontaneous scoring).
    for (auto& n : patch.nodes)
    {
        auto& a = neuralAct[n.id.toStdString()];
        a *= (1.0f - decay);
        if (a < 0.001f) a = 0.0f;
    }

    // 2) Wired pulses actually fire — this is what makes the graph feel alive.
    std::deque<Pulse> keep;
    struct Arrival { Pulse pulse; float strength; };
    std::vector<Arrival> arrivals;
    while (! pending.empty())
    {
        auto p = pending.front();
        pending.pop_front();
        if (p.step > stepIndex)
        {
            keep.push_back (p);
            continue;
        }

        float strength = p.velocity * 0.9f;
        if (auto* w = findWire (p.wireId))
            strength *= (0.45f + 0.55f * w->effectiveNeuralWeight());
        neuralAct[p.nodeId.toStdString()] = juce::jmin (1.35f, neuralAct[p.nodeId.toStdString()] + strength);
        arrivals.push_back ({ p, strength });
    }
    pending.swap (keep);

    std::sort (arrivals.begin(), arrivals.end(),
               [] (const Arrival& a, const Arrival& b) { return a.strength > b.strength; });

    for (auto& ar : arrivals)
    {
        if (fired >= budget)
            break;
        if (firedIds.contains (ar.pulse.nodeId) || neuralIsRefractory (ar.pulse.nodeId, stepIndex))
            continue;

        // Chain hits usually land — weight only softens, doesn't silence.
        const float land = juce::jlimit (0.55f, 0.98f, 0.6f + ar.strength * 0.35f);
        if (rng.nextFloat() > land)
            continue;

        const float vel = juce::jlimit (0.3f, 1.0f, ar.pulse.velocity);
        fireNeuralNode (ar.pulse.nodeId, vel, ar.pulse.wireId, stepIndex, midiOut, sampleOffset, false);
        markFired (ar.pulse.nodeId);
    }

    // Mild shared inhibition after the chain burst so spontaneous rivals don't pile on.
    if (fired > 0)
        neuralInhibitOthers ({});

    // 3) Seed anchors + silence rescue inject energy (and often fire when there's budget).
    ++neuralSilence;
    for (auto& n : patch.nodes)
    {
        if (n.seedEvery <= 0 || (stepIndex % n.seedEvery) != 0)
            continue;
        neuralAct[n.id.toStdString()] = juce::jmax (neuralAct[n.id.toStdString()], threshold + 0.12f);
        if (fired < budget && ! firedIds.contains (n.id) && ! neuralIsRefractory (n.id, stepIndex)
            && rng.nextFloat() < 0.85f)
        {
            fireNeuralNode (n.id, 0.9f, {}, stepIndex, midiOut, sampleOffset, false);
            markFired (n.id);
        }
    }

    if (neuralSilence >= 6 && fired == 0)
    {
        DrumNode* seed = nullptr;
        for (auto& n : patch.nodes)
            if (n.seedEvery > 0) { seed = &n; break; }
        if (seed == nullptr)
            for (auto& n : patch.nodes)
                if (n.kind == DrumKind::kick || n.kind == DrumKind::sub) { seed = &n; break; }
        if (seed == nullptr && ! patch.nodes.empty())
            seed = &patch.nodes.front();
        if (seed != nullptr && ! neuralIsRefractory (seed->id, stepIndex))
        {
            fireNeuralNode (seed->id, 0.85f, {}, stepIndex, midiOut, sampleOffset, true);
            markFired (seed->id);
        }
        neuralSilence = 0;
    }

    // 4) Role-aware spontaneous sparks fill remaining budget (hats on offs, snares on backbeats).
    if (fired < budget)
    {
        struct Cand { DrumNode* node; float score; };
        std::vector<Cand> cands;
        for (auto& n : patch.nodes)
        {
            if (firedIds.contains (n.id) || neuralIsRefractory (n.id, stepIndex))
                continue;

            const float bias = neuralMetricBias (n, stepIndex);
            float act = neuralAct[n.id.toStdString()];

            // Ambient curiosity: light drums can wake without a wire pulse.
            const bool light = n.kind == DrumKind::hat || n.kind == DrumKind::openhat
                            || n.kind == DrumKind::blip || n.kind == DrumKind::rim
                            || n.kind == DrumKind::perc;
            const bool backbeat = n.kind == DrumKind::snare || n.kind == DrumKind::clap
                               || n.kind == DrumKind::ghostSnare;
            const int pos = ((stepIndex % 16) + 16) % 16;
            float spark = explore * dens * 0.45f;
            if (light && (pos % 2) == 1) spark += 0.18f * dens;
            if (backbeat && (pos == 4 || pos == 8 || pos == 12)) spark += 0.16f * dens;
            if (spark > 0.0f && rng.nextFloat() < spark)
                act = juce::jmax (act, threshold * (0.7f + 0.4f * rng.nextFloat()));

            float score = act * bias + (rng.nextFloat() - 0.5f) * explore * 0.5f;
            if (score >= threshold * 0.85f)
                cands.push_back ({ &n, score });
        }

        std::sort (cands.begin(), cands.end(), [] (const Cand& a, const Cand& b) { return a.score > b.score; });

        for (auto& c : cands)
        {
            if (fired >= budget)
                break;

            const float over = juce::jlimit (0.0f, 1.0f, (c.score - threshold) / juce::jmax (0.05f, 1.0f - threshold));
            const float fireProb = juce::jlimit (0.28f, 0.95f, 0.4f + over * 0.5f + dens * 0.2f);
            if (rng.nextFloat() > fireProb)
                continue;

            const float vel = juce::jlimit (0.32f, 1.0f, 0.4f + over * 0.55f);
            fireNeuralNode (c.node->id, vel, {}, stepIndex, midiOut, sampleOffset, true);
            markFired (c.node->id);
        }
    }

    // 5) Slow weight homeostasis toward chance (prior).
    if (! settings.locked)
    {
        const float lr = juce::jlimit (0.0f, 1.0f, ns.learningRate);
        const float forget = lr * 0.012f;
        for (auto& w : patch.wires)
        {
            if (w.neuralWeight < 0.0f)
                w.neuralWeight = w.chance;
            w.neuralWeight += (w.chance - w.neuralWeight) * forget;
            w.neuralWeight = juce::jlimit (0.05f, 1.0f, w.neuralWeight);
        }
    }
}

std::unordered_map<std::string, float> ChainEngine::getNeuralActivations() const
{
    const juce::ScopedLock sl (lock);
    return neuralAct;
}

std::unordered_map<std::string, float> ChainEngine::getNodeMeters()
{
    return synth.consumeNodePeaks();
}

void ChainEngine::driftNeuralTone (DrumNode& node, const juce::String& wireId)
{
    const float drift = juce::jlimit (0.0f, 1.0f, settings.neural.toneDrift);
    if (drift < 0.001f || settings.locked || node.useSample)
        return;

    auto [it, isNew] = toneHome.try_emplace (node.id.toStdString(), ToneHome { node.tone.color, node.fx.cutoffHz });
    juce::ignoreUnused (isNew);
    const auto& home = it->second;
    const float explore = juce::jlimit (0.0f, 1.0f, settings.neural.explore);

    // Hebbian pull: the node that sent this pulse drags our color/cutoff toward its own.
    const DrumNode* sender = nullptr;
    if (auto* w = findWire (wireId))
        sender = findNode (w->from);

    float color = node.tone.color;
    if (sender != nullptr)
        color += (sender->tone.color - color) * drift * 0.09f;
    color += (rng.nextFloat() - 0.5f) * drift * (0.03f + explore * 0.07f);
    color += (home.color - color) * 0.015f; // homeostasis keeps it near where it started
    node.tone.color = juce::jlimit (0.05f, 0.95f, color);

    if (node.fx.filterType != FilterType::off)
    {
        float oct = std::log2 (juce::jmax (40.0f, node.fx.cutoffHz));
        if (sender != nullptr && sender->fx.filterType != FilterType::off)
            oct += (std::log2 (juce::jmax (40.0f, sender->fx.cutoffHz)) - oct) * drift * 0.07f;
        oct += (rng.nextFloat() - 0.5f) * drift * (0.15f + explore * 0.35f);
        oct += (std::log2 (juce::jmax (40.0f, home.cutoffHz)) - oct) * 0.015f;
        node.fx.cutoffHz = juce::jlimit (60.0f, 16000.0f, std::pow (2.0f, oct));
    }
}

void ChainEngine::resetNeuralState()
{
    const juce::ScopedLock sl (lock);
    neuralAct.clear();
    neuralRefractoryUntil.clear();
    neuralSilence = 0;
    pending.clear();
    // Forget drifted tone: put every module back where drift started.
    for (auto& n : patch.nodes)
    {
        auto it = toneHome.find (n.id.toStdString());
        if (it == toneHome.end()) continue;
        n.tone.color = it->second.color;
        n.fx.cutoffHz = it->second.cutoffHz;
    }
    toneHome.clear();
    ensureNeuralWeights();
}

Patterns::Style ChainEngine::generatePattern (Patterns::Style style, float variation, const juce::String& onlyNodeId,
                                              const std::vector<Patterns::Favourite>& favourites)
{
    const juce::ScopedLock sl (lock);
    return Patterns::generate (patch.nodes, style, variation, rng, onlyNodeId, favourites);
}

void ChainEngine::varyPattern (float amount, const juce::String& onlyNodeId)
{
    const juce::ScopedLock sl (lock);
    Patterns::vary (patch.nodes, amount, rng, onlyNodeId);
}

void ChainEngine::applyPatternFavourite (const Patterns::Favourite& fav, const juce::String& onlyNodeId)
{
    const juce::ScopedLock sl (lock);
    Patterns::apply (patch.nodes, fav, onlyNodeId);
}

Patterns::Favourite ChainEngine::capturePattern (Patterns::Style style, const juce::String& name) const
{
    const juce::ScopedLock sl (lock);
    return Patterns::capture (patch.nodes, style, name);
}

void ChainEngine::mutateSoundDna (SoundDnaFamily family, float amount, const juce::String& onlyNodeId)
{
    const juce::ScopedLock sl (lock);
    const float a = juce::jlimit (0.05f, 1.0f, amount);
    auto jitter = [&] (float span) { return (rng.nextFloat() * 2.0f - 1.0f) * span * a; };
    auto scale = [&] (float span) { return std::pow (2.0f, jitter (span)); };

    for (auto& n : patch.nodes)
    {
        if (onlyNodeId.isNotEmpty() && n.id != onlyNodeId)
            continue;

        // Shared DNA: small moves around the current sound.
        n.tone.tone = juce::jlimit (0.05f, 0.95f, n.tone.tone + jitter (0.12f));
        n.tone.snap = juce::jlimit (0.05f, 0.95f, n.tone.snap + jitter (0.12f));
        n.tone.color = juce::jlimit (0.05f, 0.95f, n.tone.color + jitter (0.12f));
        n.pitch = juce::jlimit (-24.0f, 24.0f, n.pitch + jitter (1.0f));
        n.gain = juce::jlimit (0.2f, 1.0f, n.gain * scale (0.15f));
        n.env.decayMs = juce::jlimit (8.0f, 4000.0f, n.env.decayMs * scale (0.35f));
        n.env.releaseMs = juce::jlimit (5.0f, 3000.0f, n.env.releaseMs * scale (0.3f));
        if (n.fx.filterType != FilterType::off)
            n.fx.cutoffHz = juce::jlimit (60.0f, 16000.0f, n.fx.cutoffHz * scale (0.5f));
        n.fx.delaySend = juce::jlimit (0.0f, 1.0f, n.fx.delaySend + jitter (0.08f));
        n.fx.reverbSend = juce::jlimit (0.0f, 1.0f, n.fx.reverbSend + jitter (0.08f));

        if (n.kind == DrumKind::texture)
        {
            n.cloud.grain = juce::jlimit (0.0f, 1.0f, n.cloud.grain + jitter (0.15f));
            n.cloud.spray = juce::jlimit (0.0f, 1.0f, n.cloud.spray + jitter (0.15f));
        }
        if (n.kind == DrumKind::sub)
        {
            n.bass.wobble = juce::jlimit (0.0f, 1.0f, n.bass.wobble + jitter (0.1f));
            n.bass.fmIndex = juce::jlimit (0.0f, 1.0f, n.bass.fmIndex + jitter (0.1f));
            n.bass.filter = juce::jlimit (0.0f, 1.0f, n.bass.filter + jitter (0.1f));
        }

        // Family bias on top of the nudge.
        switch (family)
        {
            case SoundDnaFamily::muted:
                n.tone.color = juce::jlimit (0.05f, 0.95f, n.tone.color - 0.08f * a);
                n.tone.snap = juce::jlimit (0.05f, 0.95f, n.tone.snap - 0.08f * a);
                n.env.decayMs *= 1.0f - 0.12f * a;
                if (n.fx.filterType == FilterType::off)
                {
                    n.fx.filterType = FilterType::lowpass;
                    n.fx.cutoffHz = 3500.0f;
                    n.fx.resonance = 0.15f;
                }
                else if (n.fx.filterType == FilterType::lowpass)
                    n.fx.cutoffHz = juce::jmax (300.0f, n.fx.cutoffHz * (1.0f - 0.3f * a));
                n.fx.eqHigh = juce::jlimit (-12.0f, 12.0f, n.fx.eqHigh - 1.5f * a);
                break;
            case SoundDnaFamily::delayed:
                n.fx.delaySend = juce::jlimit (0.0f, 0.9f, n.fx.delaySend + 0.15f * a);
                n.fx.reverbSend = juce::jlimit (0.0f, 0.9f, n.fx.reverbSend + 0.1f * a);
                n.env.releaseMs *= 1.0f + 0.25f * a;
                n.tone.color = juce::jlimit (0.05f, 0.95f, n.tone.color - 0.04f * a);
                break;
            case SoundDnaFamily::lowChaos:
                n.pitchDrift *= 1.0f - 0.6f * a;
                n.velocityDrift *= 1.0f - 0.5f * a;
                n.chanceDrift *= 1.0f - 0.6f * a;
                n.rollChance *= 1.0f - 0.5f * a;
                n.flamChance *= 1.0f - 0.5f * a;
                break;
            case SoundDnaFamily::technical:
                n.tone.snap = juce::jlimit (0.05f, 0.95f, n.tone.snap + 0.1f * a);
                n.tone.color = juce::jlimit (0.05f, 0.95f, n.tone.color + 0.08f * a);
                n.env.decayMs *= 1.0f - 0.2f * a;
                n.fx.reverbSend *= 1.0f - 0.3f * a;
                n.fx.eqHigh = juce::jlimit (-12.0f, 12.0f, n.fx.eqHigh + 1.5f * a);
                break;
            case SoundDnaFamily::nudge:
            case SoundDnaFamily::count:
            default:
                break;
        }
    }

    if (onlyNodeId.isEmpty())
    {
        if (family == SoundDnaFamily::lowChaos)
        {
            settings.chaos *= 1.0f - 0.5f * a;
            settings.damage *= 1.0f - 0.4f * a;
        }
        else if (family == SoundDnaFamily::delayed)
        {
            settings.master.delayMix = juce::jlimit (0.0f, 1.0f, settings.master.delayMix + 0.08f * a);
            settings.master.delayFeedback = juce::jlimit (0.0f, 0.92f, settings.master.delayFeedback + 0.05f * a);
            synth.setMaster (settings.master);
        }
    }
}

void ChainEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiOut)
{
    const juce::ScopedLock sl (lock);
    const bool run = settings.running || followHostTransport;
    const double bpm = hostBpm > 0.0 ? hostBpm : (double) settings.bpm;
    samplesPerSixteenth = (sr * 60.0) / (bpm * 4.0);

    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    midiOut.clear();

    if (dropoutSamplesLeft > 0)
        dropoutSamplesLeft = juce::jmax (0, dropoutSamplesLeft - numSamples);

    if (tapeStopSamplesLeft > 0)
    {
        tapeStopSamplesLeft -= numSamples;
        if (tapeStopSamplesLeft <= 0)
            synth.setTapeRate (1.0f);
        else
            synth.setTapeRate (juce::jmax (0.05f, (float) tapeStopSamplesLeft / (float) (sr * 1.2)));
    }

    if (pendingAudition.isNotEmpty())
    {
        if (auto* node = findNode (pendingAudition))
            playAudition (*node, midiOut);
        pendingAudition.clear();
    }

    advanceLfos (numSamples);
    const auto live = modulatedSettings();
    synth.setDamage (live.damage);
    synth.setMaster (live.master);
    synth.setTempo (bpm);

    if (run)
    {
        int processed = 0;
        while (processed < numSamples)
        {
            // Swing lengthens the on-beat step and shortens the off-beat by the same amount,
            // so pairs keep their total length and tempo stays put. 0 -> 50 %, 1 -> 75 %.
            const double ratio = 0.5 + 0.25 * (double) juce::jlimit (0.0f, 1.0f, live.swing);
            // The wait before step N is the length of step N - 1.
            const int previous = globalStep - 1;
            const bool onBeat = previous >= 0 && ((settings.swingGrid == 1 ? previous / 2 : previous) % 2) == 0;
            double stepLen = samplesPerSixteenth * 2.0 * (onBeat ? ratio : (1.0 - ratio));

            const double remain = stepLen - sampleCounter;
            const int chunk = (int) std::min<double> (remain, (double) (numSamples - processed));

            if (sampleCounter + 0.0001 >= stepLen || chunk <= 0)
            {
                advanceStep (globalStep, midiOut, processed);
                ++globalStep;
                sampleCounter = 0.0;
                continue;
            }

            sampleCounter += chunk;
            processed += chunk;
        }
    }

    synth.process (buffer, 0, numSamples);
}

std::vector<DrumNode> ChainEngine::getNodes() const { const juce::ScopedLock sl (lock); return patch.nodes; }
std::vector<Wire> ChainEngine::getWires() const { const juce::ScopedLock sl (lock); return patch.wires; }
int ChainEngine::getGlobalStep() const { const juce::ScopedLock sl (lock); return globalStep; }

std::array<Lfo, numLfos> ChainEngine::getLfos() const
{
    const juce::ScopedLock sl (lock);
    return patch.lfos;
}

void ChainEngine::setLfos (const std::array<Lfo, numLfos>& lfos)
{
    const juce::ScopedLock sl (lock);
    patch.lfos = lfos;
}

std::vector<ModRoute> ChainEngine::getModRoutes() const
{
    const juce::ScopedLock sl (lock);
    return patch.modRoutes;
}

void ChainEngine::setModRoutes (const std::vector<ModRoute>& routes)
{
    const juce::ScopedLock sl (lock);
    patch.modRoutes = routes;
}

std::array<float, numLfos> ChainEngine::getLfoLevels() const
{
    const juce::ScopedLock sl (lock);
    return lfoLevels;
}

void ChainEngine::updateNodePosition (const juce::String& id, float x, float y)
{
    const juce::ScopedLock sl (lock);
    if (auto* n = findNode (id)) { n->x = x; n->y = y; }
}

void ChainEngine::updateNode (const DrumNode& node)
{
    const juce::ScopedLock sl (lock);
    if (auto* n = findNode (node.id))
        *n = node;
}

void ChainEngine::updateWire (const Wire& wire)
{
    const juce::ScopedLock sl (lock);
    for (auto& w : patch.wires)
        if (w.id == wire.id) { w = wire; return; }
}

juce::String ChainEngine::addNode (DrumKind kind, float x, float y)
{
    const juce::ScopedLock sl (lock);
    DrumNode n;
    n.id = makeId ("n");
    n.kind = kind;
    n.label = drumKindName (kind);
    n.env = defaultEnvelopeFor (kind);
    n.x = x;
    n.y = y;
    n.seedEvery = patch.nodes.empty() ? 16 : 0;
    n.rollChance = 0.12f;
    n.rollMode = RollMode::burst;
    if (kind == DrumKind::sample || kind == DrumKind::sub)
    {
        n.rollChance = 0.0f;
        n.rollMode = RollMode::none;
    }
    if (kind == DrumKind::ghostSnare)
    {
        n.ghostChance = 0.65f;
        n.gain = 0.6f;
        n.rollMode = RollMode::roll;
        n.rollChance = 0.1f;
    }
    if (kind == DrumKind::sub)
        n.gain = 0.75f;
    if (kind == DrumKind::blip)
    {
        n.gain = 0.7f;
        n.rollChance = 0.4f;
        n.rollMode = RollMode::stutter;
        n.tone.tone = 0.55f;
        n.tone.snap = 0.72f;
        n.tone.color = 0.68f;
        n.fx.pan = (rng.nextFloat() * 2.0f - 1.0f) * 0.35f;
    }
    if (kind == DrumKind::texture)
    {
        n.gain = 0.42f;
        n.rollChance = 0.05f;
        n.rollMode = RollMode::none;
        n.tone.tone = 0.38f;
        n.tone.snap = 0.22f;
        n.tone.color = 0.36f;
        n.fx.reverbSend = 0.55f;
        n.fx.delaySend = 0.28f;
        n.fx.filterType = FilterType::lowpass;
        n.fx.cutoffHz = 2400.0f;
        n.fx.resonance = 0.18f;
        n.fx.pan = (rng.nextFloat() * 2.0f - 1.0f) * 0.45f;
        n.pitchDrift = 0.55f;
        n.velocityDrift = 0.25f;
        n.driftRate = 0.18f;
    }
    if (kind == DrumKind::chord)
    {
        n.gain = 0.48f;
        n.rollChance = 0.0f;
        n.rollMode = RollMode::none;
        n.tone.tone = 0.45f;
        n.tone.snap = 0.18f;
        n.tone.color = 0.4f;
        n.pitch = -5.0f;
        n.fx.filterType = FilterType::bandpass;
        n.fx.cutoffHz = 1200.0f;
        n.fx.resonance = 0.4f;
        n.fx.delaySend = 0.75f;
        n.fx.reverbSend = 0.55f;
        n.fx.pan = (rng.nextFloat() * 2.0f - 1.0f) * 0.25f;
        n.pitchDrift = 0.2f;
        n.driftRate = 0.1f;
    }
    patch.nodes.push_back (n);
    return n.id;
}

void ChainEngine::removeNode (const juce::String& id)
{
    const juce::ScopedLock sl (lock);
    samples.erase (id.toStdString());
    patch.nodes.erase (std::remove_if (patch.nodes.begin(), patch.nodes.end(),
                                       [&] (const DrumNode& n) { return n.id == id; }),
                       patch.nodes.end());
    patch.wires.erase (std::remove_if (patch.wires.begin(), patch.wires.end(),
                                       [&] (const Wire& w) { return w.from == id || w.to == id; }),
                       patch.wires.end());
    patch.modRoutes.erase (std::remove_if (patch.modRoutes.begin(), patch.modRoutes.end(),
                                           [&] (const ModRoute& r) { return r.nodeId == id; }),
                           patch.modRoutes.end());
}

bool ChainEngine::addWire (const juce::String& from, const juce::String& to)
{
    const juce::ScopedLock sl (lock);
    if (from == to) return false;
    for (const auto& w : patch.wires)
        if (w.from == from && w.to == to) return false;
    Wire w;
    w.id = makeId ("w");
    w.from = from;
    w.to = to;
    w.chance = 0.65f;
    w.delay = 1;
    w.neuralWeight = w.chance;
    patch.wires.push_back (w);
    return true;
}

bool ChainEngine::ensureStarterWires()
{
    const juce::ScopedLock sl (lock);
    if (! patch.wires.empty() || patch.nodes.size() < 2)
        return false;

    size_t hub = 0;
    for (size_t i = 0; i < patch.nodes.size(); ++i)
        if (patch.nodes[i].kind == DrumKind::kick) { hub = i; break; }

    auto add = [this] (const DrumNode& a, const DrumNode& b, float chance, int delay)
    {
        Wire w;
        w.id = makeId ("w");
        w.from = a.id;
        w.to = b.id;
        w.chance = chance;
        w.delay = delay;
        w.neuralWeight = chance;
        patch.wires.push_back (w);
    };

    std::vector<size_t> others;
    for (size_t i = 0; i < patch.nodes.size(); ++i)
        if (i != hub) others.push_back (i);

    for (size_t k = 0; k < others.size(); ++k)
    {
        const auto& from = patch.nodes[hub];
        const auto& to = patch.nodes[others[k]];
        add (from, to, 0.55f + rng.nextFloat() * 0.3f, 1 + (int) (k % 3));
        // Chain each to the next, and the last back to the hub, so activity circulates.
        const auto& next = k + 1 < others.size() ? patch.nodes[others[k + 1]] : patch.nodes[hub];
        add (to, next, 0.35f + rng.nextFloat() * 0.3f, 1 + rng.nextInt (3));
    }

    bool seeded = false;
    for (const auto& n : patch.nodes)
        seeded = seeded || n.seedEvery > 0;
    if (! seeded)
        patch.nodes[hub].seedEvery = 16;
    return true;
}

void ChainEngine::removeWire (const juce::String& id)
{
    const juce::ScopedLock sl (lock);
    patch.wires.erase (std::remove_if (patch.wires.begin(), patch.wires.end(),
                                       [&] (const Wire& w) { return w.id == id; }),
                       patch.wires.end());
    patch.modRoutes.erase (std::remove_if (patch.modRoutes.begin(), patch.modRoutes.end(),
                                           [&] (const ModRoute& r) { return r.wireId == id; }),
                           patch.modRoutes.end());
}

juce::StringArray ChainEngine::consumeFlashes()
{
    const juce::ScopedLock sl (lock);
    juce::StringArray out = recentFires;
    recentFires.clear();
    for (auto& n : patch.nodes) n.flashing = false;
    return out;
}

bool ChainEngine::decodeSample (const juce::File& file, SampleData& out)
{
    if (! file.existsAsFile()) return false;
    if (formatManager.getNumKnownFormats() == 0)
        formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 2) return false;

    // Cap at 30 s so a stray long file can't eat memory.
    const auto maxLength = (juce::int64) (reader->sampleRate * 30.0);
    const auto length = (int) (reader->lengthInSamples < maxLength ? reader->lengthInSamples : maxLength);
    out.buffer.setSize ((int) juce::jlimit (1u, 2u, reader->numChannels), length);
    reader->read (&out.buffer, 0, length, 0, true, true);
    out.sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    return true;
}

bool ChainEngine::loadSampleOntoNode (const juce::String& nodeId, const juce::File& file)
{
    SampleData data;
    if (! decodeSample (file, data))
        return false;

    const juce::ScopedLock sl (lock);
    auto* node = findNode (nodeId);
    if (node == nullptr) return false;

    if (! node->useSample)
        node->env = defaultEnvelopeFor (DrumKind::sample);

    samples[nodeId.toStdString()] = std::move (data);
    node->samplePath = file.getFullPathName();
    node->sampleName = file.getFileNameWithoutExtension();
    node->useSample = true;
    node->sampleStart = 0.0f;
    node->sampleEnd = 1.0f;
    node->sampleFadeIn = 0.01f;
    node->sampleFadeOut = 0.06f;
    node->sampleReverse = false;
    node->label = node->sampleName;
    return true;
}

void ChainEngine::clearSampleOnNode (const juce::String& nodeId)
{
    const juce::ScopedLock sl (lock);
    samples.erase (nodeId.toStdString());
    if (auto* n = findNode (nodeId))
    {
        n->useSample = false;
        n->samplePath = {};
        n->sampleName = {};
        n->sampleStart = 0.0f;
        n->sampleEnd = 1.0f;
        n->sampleFadeIn = 0.02f;
        n->sampleFadeOut = 0.08f;
        n->sampleReverse = false;
        n->label = drumKindName (n->kind);
        n->env = defaultEnvelopeFor (n->kind);
    }
}

std::vector<float> ChainEngine::getSamplePeaks (const juce::String& nodeId, int numBins) const
{
    const juce::ScopedLock sl (lock);
    std::vector<float> peaks;
    const int bins = juce::jmax (8, numBins);
    peaks.assign ((size_t) bins, 0.0f);
    auto it = samples.find (nodeId.toStdString());
    if (it == samples.end())
        return peaks;

    const auto& buf = it->second.buffer;
    const int n = buf.getNumSamples();
    if (n < 2)
        return peaks;

    const float* L = buf.getReadPointer (0);
    const float* R = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : L;
    for (int b = 0; b < bins; ++b)
    {
        const int i0 = (int) ((int64_t) b * n / bins);
        const int i1 = (int) ((int64_t) (b + 1) * n / bins);
        float peak = 0.0f;
        for (int i = i0; i < i1; ++i)
            peak = juce::jmax (peak, std::abs (L[i]), std::abs (R[i]));
        peaks[(size_t) b] = peak;
    }
    return peaks;
}

double ChainEngine::getSampleLengthSeconds (const juce::String& nodeId) const
{
    const juce::ScopedLock sl (lock);
    auto it = samples.find (nodeId.toStdString());
    if (it == samples.end() || it->second.sampleRate <= 0.0)
        return 0.0;
    return (double) it->second.buffer.getNumSamples() / it->second.sampleRate;
}

void ChainEngine::randomizePattern (const RandomizeOptions& options)
{
    const juce::ScopedLock sl (lock);

    if (options.pattern)
    {
        if (settings.mode == PatchMode::sequencer)
            Patterns::generate (patch.nodes, Patterns::Style::any, 0.35f, rng, {}, {});
        else
        {
            for (auto& w : patch.wires)
            {
                w.chance = 0.2f + rng.nextFloat() * 0.75f;
                w.delay = 1 + rng.nextInt (4);
            }
            for (auto& n : patch.nodes)
            {
                if (n.seedEvery > 0)
                    n.seedEvery = (rng.nextBool() ? 8 : 16);
            }
        }
    }

    for (auto& n : patch.nodes)
    {
        if (options.rolls)
        {
            n.rollChance = rng.nextFloat() * 0.45f;
            if (n.kind != DrumKind::kick && n.kind != DrumKind::sub && n.kind != DrumKind::sample)
                n.rollMode = (RollMode) rng.nextInt ({ 0, 6 });
        }

        // Sound/FX rolls lean dark and warm: pitch mostly down, little snap, lowpass over highpass.
        const bool bright = n.kind == DrumKind::hat || n.kind == DrumKind::openhat || n.kind == DrumKind::crash;
        if (options.sound)
        {
            n.pitch = rng.nextFloat() * 6.0f - (bright ? 3.5f : 5.0f);
            n.gain = 0.4f + rng.nextFloat() * 0.5f;
            n.tone.tone = 0.15f + rng.nextFloat() * 0.5f;
            n.tone.snap = 0.08f + rng.nextFloat() * 0.45f;
            n.tone.color = 0.12f + rng.nextFloat() * (bright ? 0.5f : 0.42f);
        }

        if (options.envelope)
        {
            const auto base = defaultEnvelopeFor (n.useSample ? DrumKind::sample : n.kind);
            n.env.attackMs = base.attackMs * (0.4f + rng.nextFloat() * 1.4f);
            n.env.holdMs = base.holdMs * (0.3f + rng.nextFloat() * 1.5f);
            n.env.decayMs = base.decayMs * (0.5f + rng.nextFloat() * 1.2f);
            n.env.sustain = juce::jlimit (0.0f, 1.0f, base.sustain + (rng.nextFloat() - 0.5f) * 0.4f);
            n.env.gateMs = base.gateMs * (0.4f + rng.nextFloat() * 1.4f);
            n.env.releaseMs = base.releaseMs * (0.5f + rng.nextFloat() * 1.5f);
            n.env.curve = juce::jlimit (0.0f, 1.0f, base.curve + (rng.nextFloat() - 0.5f) * 0.4f);
            // Keep the kind's own sweep direction; big fast sweeps are what sound chirpy.
            n.env.pitchEnvSemis = base.pitchEnvSemis * (0.5f + rng.nextFloat() * 0.7f) + (rng.nextFloat() - 0.5f) * 1.5f;
            n.env.pitchEnvMs = juce::jmax (8.0f, base.pitchEnvMs * (0.8f + rng.nextFloat() * 0.8f));
        }

        if (options.moduleFx)
        {
            const float roll = rng.nextFloat();
            if (roll < 0.3f)
                n.fx.filterType = FilterType::off;
            else if (roll < 0.88f || ! bright)
                n.fx.filterType = FilterType::lowpass;
            else
                n.fx.filterType = FilterType::highpass;

            if (n.fx.filterType == FilterType::lowpass)
                n.fx.cutoffHz = 700.0f * std::pow (2.0f, rng.nextFloat() * 3.4f); // ~700 Hz – 7.4 kHz
            else if (n.fx.filterType == FilterType::highpass)
                n.fx.cutoffHz = 120.0f + rng.nextFloat() * 380.0f;               // gentle low cut only
            else
                n.fx.cutoffHz = 8000.0f;
            n.fx.resonance = rng.nextFloat() * 0.4f;
            n.fx.drive = rng.nextFloat() * 0.4f;
            n.fx.crush = rng.nextFloat() < 0.15f ? rng.nextFloat() * 0.35f : 0.0f;
            n.fx.pan = rng.nextFloat() * 1.4f - 0.7f;
            n.fx.delaySend = rng.nextFloat() < 0.55f ? rng.nextFloat() * 0.7f : 0.0f;
            n.fx.reverbSend = rng.nextFloat() < 0.55f ? rng.nextFloat() * 0.75f : 0.0f;
        }

        if (options.feel)
        {
            const bool dynamicKind = n.kind == DrumKind::snare || n.kind == DrumKind::ghostSnare
                                  || n.kind == DrumKind::hat || n.kind == DrumKind::rim || n.kind == DrumKind::clap
                                  || n.kind == DrumKind::blip || n.kind == DrumKind::texture;
            if (dynamicKind || rng.nextFloat() < 0.35f)
            {
                n.ghostChance = juce::jlimit (0.0f, 0.9f, (n.kind == DrumKind::ghostSnare ? 0.5f : 0.0f) + rng.nextFloat() * 0.4f);
                n.ghostLevel = 0.2f + rng.nextFloat() * 0.5f;
                n.flamChance = n.kind == DrumKind::hat ? 0.0f : rng.nextFloat() * 0.25f;
                n.flamMs = 12.0f + rng.nextFloat() * 40.0f;
            }
            n.pitchDrift = rng.nextFloat() < 0.45f ? rng.nextFloat() * 1.2f : 0.0f;
            n.velocityDrift = rng.nextFloat() < 0.45f ? rng.nextFloat() * 0.7f : 0.0f;
            n.chanceDrift = rng.nextFloat() < 0.35f ? rng.nextFloat() * 0.6f : 0.0f;
            n.driftRate = 0.1f + rng.nextFloat() * 0.8f;
        }
    }

    if (options.machine)
    {
        settings.chaos = 0.05f + rng.nextFloat() * 0.7f;
        settings.damage = rng.nextFloat() * 0.55f;
        settings.swing = rng.nextFloat() < 0.6f ? rng.nextFloat() * 0.55f : 0.0f;
        settings.swingGrid = rng.nextBool() ? 0 : 1;
        settings.fx.dropout = rng.nextFloat() * 0.2f;
        settings.fx.tapeStop = rng.nextFloat() * 0.12f;
        settings.fx.reverbThrow = rng.nextFloat() * 0.25f;
        settings.fx.halfTime = rng.nextFloat() * 0.15f;
    }

    if (options.master)
    {
        auto& m = settings.master;
        m.delayDivision = rng.nextInt ((int) delayDivisionSteps().size());
        m.delayFeedback = 0.2f + rng.nextFloat() * 0.7f;
        m.delayTone = rng.nextFloat();
        m.delayMix = 0.3f + rng.nextFloat() * 0.7f;
        m.reverbSize = 0.3f + rng.nextFloat() * 0.7f;
        m.reverbDamping = rng.nextFloat();
        m.reverbWidth = 0.5f + rng.nextFloat() * 0.5f;
        m.reverbMix = 0.3f + rng.nextFloat() * 0.7f;
        m.filter = rng.nextFloat() < 0.8f ? -rng.nextFloat() * 0.35f : rng.nextFloat() * 0.08f; // mostly warm lowpass
        m.glue = rng.nextFloat() * 0.55f;
        m.output = 0.45f + rng.nextFloat() * 0.4f;
        synth.setMaster (m);
    }

    if (options.lfos)
    {
        for (auto& lfo : patch.lfos)
        {
            lfo.enabled = rng.nextFloat() > 0.25f;
            lfo.shape = (LfoShape) rng.nextInt ((int) LfoShape::count);
            lfo.sync = rng.nextBool();
            lfo.rateHz = 0.05f + rng.nextFloat() * 4.0f;
            lfo.syncDivision = rng.nextInt ((int) lfoSyncSteps().size());
            lfo.phaseOffset = rng.nextFloat();
            lfo.bipolar = rng.nextFloat() > 0.3f;
        }
    }

    if (options.modRoutes && ! patch.nodes.empty())
    {
        patch.modRoutes.clear();
        const int count = 2 + rng.nextInt (5);
        static const ModTarget pool[] = {
            ModTarget::decay, ModTarget::pitch, ModTarget::gain, ModTarget::cutoff,
            ModTarget::rollChance, ModTarget::ghostChance, ModTarget::seqChance,
            ModTarget::wireChance, ModTarget::chaos, ModTarget::pan, ModTarget::reverbSend
        };
        for (int i = 0; i < count; ++i)
        {
            ModRoute r;
            r.source = rng.nextInt (numLfos);
            r.target = pool[rng.nextInt ((int) (sizeof (pool) / sizeof (pool[0])))];
            r.amount = rng.nextFloat() * 1.4f - 0.7f;
            if (modTargetNeedsNode (r.target))
                r.nodeId = patch.nodes[(size_t) rng.nextInt ((int) patch.nodes.size())].id;
            else if (modTargetNeedsWire (r.target) && ! patch.wires.empty())
                r.wireId = patch.wires[(size_t) rng.nextInt ((int) patch.wires.size())].id;
            else if (modTargetNeedsWire (r.target))
                r.target = ModTarget::chaos;
            patch.modRoutes.push_back (r);
        }
    }

    lockedPattern.clear();
    recordingLock = settings.locked;
    pending.clear();
}

bool ChainEngine::applyPalette (const juce::String& name)
{
    const juce::ScopedLock sl (lock);
    if (! Palettes::apply (patch, name))
        return false;
    settings = patch.settings;
    synth.setMaster (settings.master);
    synth.setDamage (settings.damage);
    return true;
}

bool ChainEngine::savePatchToFile (const juce::File& file) const
{
    auto patchCopy = getPatch();
    auto xml = PatchIO::toXml (patchCopy);
    return xml->writeTo (file);
}

bool ChainEngine::loadPatchFromFile (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr) return false;
    Patch p;
    if (! PatchIO::fromXml (*xml, p)) return false;
    setPatch (p);
    return true;
}
