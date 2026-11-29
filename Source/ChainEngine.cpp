#include "ChainEngine.h"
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
    const juce::ScopedLock sl (lock);
    patch = p;
    settings = p.settings;
    pending.clear();
    lockedPattern.clear();
    lockWriteStep = 0;
    recordingLock = settings.locked;
    globalStep = 0;
    sampleCounter = 0.0;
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
        lockWriteStep = 0;
    }
    if (! settings.locked)
    {
        lockedPattern.clear();
        recordingLock = false;
    }
    synth.setDamage (settings.damage);
}

void ChainEngine::prepare (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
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
    synth.reset();
    recentFires.clear();
}

void ChainEngine::setPlaying (bool shouldPlay)
{
    const juce::ScopedLock sl (lock);
    settings.running = shouldPlay;
    if (shouldPlay)
    {
        sampleCounter = 0.0;
        // Seed any auto-seed nodes immediately on start
        for (auto& n : patch.nodes)
            if (n.seedEvery > 0)
                pending.push_back ({ n.id, globalStep, 1.0f });
    }
    else
    {
        synth.setTapeRate (1.0f);
    }
}

void ChainEngine::setHostTempo (double bpm)
{
    hostBpm = bpm;
}

void ChainEngine::setHostPlaying (bool hostIsPlaying)
{
    followHostTransport = hostIsPlaying;
}

float ChainEngine::sixteenthSec() const
{
    const double bpm = hostBpm > 0.0 ? hostBpm : (double) settings.bpm;
    return (float) (60.0 / (bpm * 4.0));
}

int ChainEngine::midiNoteFor (DrumKind k) const
{
    // General MIDI drum map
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
        default:                return 36;
    }
}

DrumNode* ChainEngine::findNode (const juce::String& id)
{
    for (auto& n : patch.nodes)
        if (n.id == id)
            return &n;
    return nullptr;
}

const DrumNode* ChainEngine::findNode (const juce::String& id) const
{
    for (auto& n : patch.nodes)
        if (n.id == id)
            return &n;
    return nullptr;
}

void ChainEngine::fireNode (const juce::String& nodeId, float velocity, int stepIndex,
                            juce::MidiBuffer& midiOut, int sampleOffset)
{
    auto* node = findNode (nodeId);
    if (node == nullptr)
        return;

    // Dropout
    if (dropoutSamplesLeft > 0)
        return;

    RollMode mode = RollMode::none;
    if (node->rollMode != RollMode::none && rng.nextFloat() < node->rollChance)
        mode = node->rollMode;

    // Chaos can randomize roll mode
    if (settings.chaos > 0.4f && rng.nextFloat() < settings.chaos * 0.2f)
        mode = (RollMode) rng.nextInt ({ 1, 6 });

    float vel = velocity * (0.75f + 0.25f * rng.nextFloat());
    if (settings.chaos > 0.0f)
        vel *= (1.0f - settings.chaos * 0.35f * rng.nextFloat());

    float pitch = node->pitch;
    if (settings.chaos > 0.5f && rng.nextFloat() < settings.chaos * 0.15f)
        pitch += rng.nextFloat() * 4.0f - 2.0f;

    synth.trigger (node->kind, vel, pitch, node->gain, mode, 0.0);

    midiOut.addEvent (juce::MidiMessage::noteOn (10, midiNoteFor (node->kind), (juce::uint8) juce::jlimit (1, 127, (int) (vel * 127))),
                      sampleOffset);
    midiOut.addEvent (juce::MidiMessage::noteOff (10, midiNoteFor (node->kind)),
                      sampleOffset + 64);

    recentFires.add (nodeId);
    node->flashing = true;

    if (settings.locked)
    {
        if (recordingLock)
        {
            lockedPattern.push_back ({ nodeId, stepIndex % 64, vel, mode });
            if ((int) lockedPattern.size() > 128)
                recordingLock = false; // captured enough
        }
    }

    // Propagate along one weighted outgoing wire
    std::vector<Wire*> outs;
    float total = 0.0f;
    for (auto& w : patch.wires)
    {
        if (w.from == nodeId && w.chance > 0.001f)
        {
            outs.push_back (&w);
            total += w.chance;
        }
    }

    if (outs.empty())
        return;

    // Chaos: chance to pick a random wire ignoring weights
    Wire* chosen = nullptr;
    if (settings.chaos > 0.0f && rng.nextFloat() < settings.chaos * 0.45f)
    {
        chosen = outs[(size_t) rng.nextInt ((int) outs.size())];
    }
    else
    {
        float r = rng.nextFloat() * total;
        for (auto* w : outs)
        {
            r -= w->chance;
            if (r <= 0.0f)
            {
                chosen = w;
                break;
            }
        }
        if (chosen == nullptr)
            chosen = outs.back();
    }

    // Wire chance can also act as absolute fire probability under chaos
    float fireProb = juce::jlimit (0.05f, 1.0f, chosen->chance + (1.0f - chosen->chance) * settings.chaos * 0.3f);
    if (rng.nextFloat() > fireProb)
        return;

    int delay = juce::jmax (1, chosen->delay);
    if (halfTime)
        delay *= 2;
    if (settings.chaos > 0.6f && rng.nextFloat() < 0.2f)
        delay += rng.nextInt (3);

    pending.push_back ({ chosen->to, stepIndex + delay, vel * 0.95f });
}

void ChainEngine::advanceStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset)
{
    // FX dice rolls at bar boundaries
    if (stepIndex % 16 == 0)
    {
        if (rng.nextFloat() < settings.fx.halfTime)
            halfTime = ! halfTime;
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

    // Locked pattern replay
    if (settings.locked && ! recordingLock && ! lockedPattern.empty())
    {
        const int pos = stepIndex % 64;
        for (const auto& ev : lockedPattern)
        {
            if (ev.step == pos)
            {
                if (auto* n = findNode (ev.nodeId))
                {
                    synth.trigger (n->kind, ev.velocity, n->pitch, n->gain, ev.rollMode, 0.0);
                    recentFires.add (ev.nodeId);
                    midiOut.addEvent (juce::MidiMessage::noteOn (10, midiNoteFor (n->kind),
                                                                (juce::uint8) juce::jlimit (1, 127, (int) (ev.velocity * 127))),
                                      sampleOffset);
                }
            }
        }
        return;
    }

    // Auto-seed nodes
    for (auto& n : patch.nodes)
    {
        if (n.seedEvery > 0 && (stepIndex % n.seedEvery) == 0)
            pending.push_back ({ n.id, stepIndex, 1.0f });
    }

    // Deliver pulses due now
    std::deque<Pulse> keep;
    while (! pending.empty())
    {
        auto p = pending.front();
        pending.pop_front();
        if (p.step <= stepIndex)
            fireNode (p.nodeId, p.velocity, stepIndex, midiOut, sampleOffset);
        else
            keep.push_back (p);
    }
    pending.swap (keep);

    // If the chain died, gently reseed the first seed node
    if (pending.empty())
    {
        for (auto& n : patch.nodes)
        {
            if (n.seedEvery > 0)
            {
                pending.push_back ({ n.id, stepIndex + n.seedEvery, 0.9f });
                break;
            }
        }
    }
}

void ChainEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiOut)
{
    const juce::ScopedLock sl (lock);

    const bool run = settings.running || followHostTransport;
    const double bpm = hostBpm > 0.0 ? hostBpm : (double) settings.bpm;
    samplesPerSixteenth = (sr * 60.0) / (bpm * 4.0);

    // Swing stretches odd sixteenths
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

    synth.setDamage (settings.damage);

    if (run)
    {
        int processed = 0;
        while (processed < numSamples)
        {
            double stepLen = samplesPerSixteenth;
            if ((globalStep % 2) == 1)
                stepLen *= (1.0 + settings.swing * 0.5);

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

std::vector<DrumNode> ChainEngine::getNodes() const
{
    const juce::ScopedLock sl (lock);
    return patch.nodes;
}

std::vector<Wire> ChainEngine::getWires() const
{
    const juce::ScopedLock sl (lock);
    return patch.wires;
}

void ChainEngine::updateNodePosition (const juce::String& id, float x, float y)
{
    const juce::ScopedLock sl (lock);
    if (auto* n = findNode (id))
    {
        n->x = x;
        n->y = y;
    }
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
    {
        if (w.id == wire.id)
        {
            w = wire;
            return;
        }
    }
}

void ChainEngine::addNode (DrumKind kind, float x, float y)
{
    const juce::ScopedLock sl (lock);
    DrumNode n;
    n.id = makeId ("n");
    n.kind = kind;
    n.label = drumKindName (kind);
    n.x = x;
    n.y = y;
    n.seedEvery = patch.nodes.empty() ? 16 : 0;
    n.rollChance = 0.12f;
    n.rollMode = RollMode::burst;
    patch.nodes.push_back (n);
}

void ChainEngine::removeNode (const juce::String& id)
{
    const juce::ScopedLock sl (lock);
    patch.nodes.erase (std::remove_if (patch.nodes.begin(), patch.nodes.end(),
                                       [&] (const DrumNode& n) { return n.id == id; }),
                       patch.nodes.end());
    patch.wires.erase (std::remove_if (patch.wires.begin(), patch.wires.end(),
                                       [&] (const Wire& w) { return w.from == id || w.to == id; }),
                       patch.wires.end());
}

bool ChainEngine::addWire (const juce::String& from, const juce::String& to)
{
    const juce::ScopedLock sl (lock);
    if (from == to)
        return false;
    for (const auto& w : patch.wires)
        if (w.from == from && w.to == to)
            return false;

    Wire w;
    w.id = makeId ("w");
    w.from = from;
    w.to = to;
    w.chance = 0.65f;
    w.delay = 1;
    patch.wires.push_back (w);
    return true;
}

void ChainEngine::removeWire (const juce::String& id)
{
    const juce::ScopedLock sl (lock);
    patch.wires.erase (std::remove_if (patch.wires.begin(), patch.wires.end(),
                                       [&] (const Wire& w) { return w.id == id; }),
                       patch.wires.end());
}

juce::StringArray ChainEngine::consumeFlashes()
{
    const juce::ScopedLock sl (lock);
    juce::StringArray out = recentFires;
    recentFires.clear();
    for (auto& n : patch.nodes)
        n.flashing = false;
    return out;
}
