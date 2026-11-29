#include "ChainEngine.h"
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
    if (from.chanceDrift <= 0.001f)
        return w.chance;
    return juce::jlimit (0.02f, 1.0f, w.chance + from.chanceDrift * 0.35f * driftValue (from, 2));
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
    float vel = hit.velocity;
    if (node.velocityDrift > 0.001f)
        vel *= 1.0f + node.velocityDrift * 0.45f * driftValue (node, 1);
    vel = juce::jlimit (0.0f, 1.0f, vel);

    VoiceTrigger trig;
    trig.kind = node.kind;
    trig.pitchSemis = node.pitch + hit.pitchOffset + node.pitchDrift * driftValue (node, 0);
    trig.gain = node.gain;
    trig.roll = hit.mode;
    trig.tone = node.tone;
    trig.env = node.env;
    trig.fx = node.fx;
    trig.sampleStart = node.sampleStart;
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

    applyLocks (trig, node.stepLocks[(size_t) (stepIndex % lockSteps)]);
    if (auto* w = findWire (hit.wireId))
        applyLocks (trig, w->locks);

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
    if (node->rollMode != RollMode::none && rng.nextFloat() < node->rollChance)
        hit.mode = node->rollMode;
    if (settings.chaos > 0.4f && rng.nextFloat() < settings.chaos * 0.2f)
        hit.mode = (RollMode) rng.nextInt ({ 1, 6 });

    float vel = pulse.velocity * (0.75f + 0.25f * rng.nextFloat());
    if (settings.chaos > 0.0f)
        vel *= (1.0f - settings.chaos * 0.35f * rng.nextFloat());
    hit.velocity = vel;

    if (settings.chaos > 0.5f && rng.nextFloat() < settings.chaos * 0.15f)
        hit.pitchOffset = rng.nextFloat() * 4.0f - 2.0f;

    hit.ghost = rng.nextFloat() < node->ghostChance;
    hit.flam = rng.nextFloat() < node->flamChance;

    triggerNodeSound (*node, hit, stepIndex, sampleOffset, midiOut);

    recentFires.add (pulse.nodeId);
    node->flashing = true;

    if (settings.locked && recordingLock)
    {
        FireEvent ev;
        ev.nodeId = pulse.nodeId;
        ev.wireId = pulse.wireId;
        ev.step = stepIndex % 64;
        ev.velocity = vel;
        ev.rollMode = hit.mode;
        ev.ghost = hit.ghost;
        ev.flam = hit.flam;
        lockedPattern.push_back (ev);
        if ((int) lockedPattern.size() > 128)
            recordingLock = false;
    }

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
    if (settings.chaos > 0.0f && rng.nextFloat() < settings.chaos * 0.45f)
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

    const float fireProb = juce::jlimit (0.05f, 1.0f, chosen.second + (1.0f - chosen.second) * settings.chaos * 0.3f);
    if (rng.nextFloat() > fireProb)
        return;

    int delay = juce::jmax (1, chosen.first->delay);
    if (halfTime) delay *= 2;
    if (settings.chaos > 0.6f && rng.nextFloat() < 0.2f)
        delay += rng.nextInt (3);

    pending.push_back ({ chosen.first->to, stepIndex + delay, vel * 0.95f, chosen.first->id });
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
                    triggerNodeSound (*n, hit, stepIndex, sampleOffset, midiOut);
                    recentFires.add (ev.nodeId);
                }
            }
        }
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

    synth.setDamage (settings.damage);
    synth.setTempo (bpm);

    if (run)
    {
        int processed = 0;
        while (processed < numSamples)
        {
            // Swing lengthens the on-beat step and shortens the off-beat by the same amount,
            // so pairs keep their total length and tempo stays put. 0 -> 50 %, 1 -> 75 %.
            const double ratio = 0.5 + 0.25 * (double) juce::jlimit (0.0f, 1.0f, settings.swing);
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
        n->label = drumKindName (n->kind);
        n->env = defaultEnvelopeFor (n->kind);
    }
}

void ChainEngine::randomizePattern()
{
    const juce::ScopedLock sl (lock);
    for (auto& w : patch.wires)
    {
        w.chance = 0.2f + rng.nextFloat() * 0.75f;
        w.delay = 1 + rng.nextInt (4);
    }
    for (auto& n : patch.nodes)
    {
        n.rollChance = rng.nextFloat() * 0.45f;
        n.pitch = rng.nextFloat() * 6.0f - 3.0f;
        const auto base = defaultEnvelopeFor (n.useSample ? DrumKind::sample : n.kind);
        n.env.decayMs = base.decayMs * (0.6f + rng.nextFloat() * 0.9f);
        n.env.curve = juce::jlimit (0.0f, 1.0f, base.curve + (rng.nextFloat() - 0.5f) * 0.4f);
        n.tone.tone = 0.25f + rng.nextFloat() * 0.6f;
        n.tone.snap = 0.2f + rng.nextFloat() * 0.7f;
        n.tone.color = 0.2f + rng.nextFloat() * 0.7f;
        if (n.seedEvery > 0)
            n.seedEvery = (rng.nextBool() ? 8 : 16);

        const bool dynamicKind = n.kind == DrumKind::snare || n.kind == DrumKind::ghostSnare
                              || n.kind == DrumKind::hat || n.kind == DrumKind::rim || n.kind == DrumKind::clap;
        if (dynamicKind)
        {
            n.ghostChance = juce::jlimit (0.0f, 0.9f, (n.kind == DrumKind::ghostSnare ? 0.5f : 0.0f) + rng.nextFloat() * 0.35f);
            n.flamChance = n.kind == DrumKind::hat ? 0.0f : rng.nextFloat() * 0.2f;
        }
    }
    settings.chaos = juce::jlimit (0.1f, 0.7f, settings.chaos + (rng.nextFloat() - 0.5f) * 0.25f);
    lockedPattern.clear();
    recordingLock = settings.locked;
    pending.clear();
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
