#pragma once

#include "Types.h"

namespace PatchIO
{
inline void writeLocks (juce::XmlElement& e, const LockSet& l)
{
    e.setAttribute ("delayOn", l.delayOn);   e.setAttribute ("delaySend", l.delaySend);
    e.setAttribute ("reverbOn", l.reverbOn); e.setAttribute ("reverbSend", l.reverbSend);
    e.setAttribute ("filterOn", l.filterOn); e.setAttribute ("cutoff", l.cutoffHz);
    e.setAttribute ("pitchOn", l.pitchOn);   e.setAttribute ("pitch", l.pitchSemis);
    e.setAttribute ("decayOn", l.decayOn);   e.setAttribute ("decayScale", l.decayScale);
    e.setAttribute ("levelOn", l.levelOn);   e.setAttribute ("level", l.level);
}

inline LockSet readLocks (const juce::XmlElement& e)
{
    LockSet l;
    l.delayOn = e.getBoolAttribute ("delayOn");   l.delaySend = (float) e.getDoubleAttribute ("delaySend", l.delaySend);
    l.reverbOn = e.getBoolAttribute ("reverbOn"); l.reverbSend = (float) e.getDoubleAttribute ("reverbSend", l.reverbSend);
    l.filterOn = e.getBoolAttribute ("filterOn"); l.cutoffHz = (float) e.getDoubleAttribute ("cutoff", l.cutoffHz);
    l.pitchOn = e.getBoolAttribute ("pitchOn");   l.pitchSemis = (float) e.getDoubleAttribute ("pitch", l.pitchSemis);
    l.decayOn = e.getBoolAttribute ("decayOn");   l.decayScale = (float) e.getDoubleAttribute ("decayScale", l.decayScale);
    l.levelOn = e.getBoolAttribute ("levelOn");   l.level = (float) e.getDoubleAttribute ("level", l.level);
    return l;
}

inline std::unique_ptr<juce::XmlElement> toXml (const Patch& patch)
{
    auto xml = std::make_unique<juce::XmlElement> ("ChainReaction");
    xml->setAttribute ("version", 6);
    xml->setAttribute ("name", patch.name);
    xml->setAttribute ("bpm", patch.settings.bpm);
    xml->setAttribute ("chaos", patch.settings.chaos);
    xml->setAttribute ("damage", patch.settings.damage);
    xml->setAttribute ("swing", patch.settings.swing);
    xml->setAttribute ("swingGrid", patch.settings.swingGrid);
    xml->setAttribute ("locked", patch.settings.locked);
    xml->setAttribute ("mode", (int) patch.settings.mode);

    {
        const auto& n = patch.settings.neural;
        auto* nx = xml->createNewChildElement ("Neural");
        nx->setAttribute ("learningRate", n.learningRate);
        nx->setAttribute ("decay", n.decay);
        nx->setAttribute ("threshold", n.threshold);
        nx->setAttribute ("refractory", n.refractory);
        nx->setAttribute ("inhibition", n.inhibition);
        nx->setAttribute ("density", n.density);
        nx->setAttribute ("explore", n.explore);
        nx->setAttribute ("metric", n.metric);
        nx->setAttribute ("toneDrift", n.toneDrift);
    }
    xml->setAttribute ("dropout", patch.settings.fx.dropout);
    xml->setAttribute ("tapeStop", patch.settings.fx.tapeStop);
    xml->setAttribute ("reverbThrow", patch.settings.fx.reverbThrow);
    xml->setAttribute ("halfTime", patch.settings.fx.halfTime);

    const auto& m = patch.settings.master;
    auto* mx = xml->createNewChildElement ("Master");
    mx->setAttribute ("delayDivision", m.delayDivision);
    mx->setAttribute ("delayFeedback", m.delayFeedback);
    mx->setAttribute ("delayTone", m.delayTone);
    mx->setAttribute ("delayDub", m.delayDub);
    mx->setAttribute ("delayMix", m.delayMix);
    mx->setAttribute ("reverbSize", m.reverbSize);
    mx->setAttribute ("reverbDamping", m.reverbDamping);
    mx->setAttribute ("reverbWidth", m.reverbWidth);
    mx->setAttribute ("reverbMix", m.reverbMix);
    mx->setAttribute ("filter", m.filter);
    mx->setAttribute ("glue", m.glue);
    mx->setAttribute ("output", m.output);
    mx->setAttribute ("tape", m.tape);

    auto* nodesXml = xml->createNewChildElement ("Nodes");
    for (const auto& n : patch.nodes)
    {
        auto* e = nodesXml->createNewChildElement ("Node");
        e->setAttribute ("id", n.id);
        e->setAttribute ("label", n.label);
        e->setAttribute ("kind", (int) n.kind);
        e->setAttribute ("x", n.x);
        e->setAttribute ("y", n.y);
        e->setAttribute ("rollChance", n.rollChance);
        e->setAttribute ("rollMode", (int) n.rollMode);
        e->setAttribute ("gain", n.gain);
        e->setAttribute ("pitch", n.pitch);
        e->setAttribute ("seedEvery", n.seedEvery);
        e->setAttribute ("tone", n.tone.tone);
        e->setAttribute ("snap", n.tone.snap);
        e->setAttribute ("color", n.tone.color);
        e->setAttribute ("grain", n.cloud.grain);
        e->setAttribute ("spray", n.cloud.spray);
        e->setAttribute ("freeze", n.cloud.freeze);
        e->setAttribute ("bassSine", n.bass.sine);
        e->setAttribute ("bassWobble", n.bass.wobble);
        e->setAttribute ("bassWobbleRate", n.bass.wobbleRate);
        e->setAttribute ("bassWobbleShape", n.bass.wobbleShape);
        e->setAttribute ("bassFmRatio", n.bass.fmRatio);
        e->setAttribute ("bassFmIndex", n.bass.fmIndex);
        e->setAttribute ("bassFmDecay", n.bass.fmDecay);
        e->setAttribute ("bassOtt", n.bass.ott);
        e->setAttribute ("bassGrit", n.bass.grit);
        e->setAttribute ("bassFilter", n.bass.filter);
        e->setAttribute ("bassFlavor", n.bass.flavor);
        e->setAttribute ("layerOn", n.layer.on);
        e->setAttribute ("layerKind", (int) n.layer.kind);
        e->setAttribute ("layerLevel", n.layer.level);
        e->setAttribute ("layerPitch", n.layer.pitch);
        e->setAttribute ("layerDecay", n.layer.decay);

        e->setAttribute ("attack", n.env.attackMs);
        e->setAttribute ("hold", n.env.holdMs);
        e->setAttribute ("envDecay", n.env.decayMs);
        e->setAttribute ("sustain", n.env.sustain);
        e->setAttribute ("gate", n.env.gateMs);
        e->setAttribute ("release", n.env.releaseMs);
        e->setAttribute ("curve", n.env.curve);
        e->setAttribute ("pitchEnv", n.env.pitchEnvSemis);
        e->setAttribute ("pitchEnvMs", n.env.pitchEnvMs);

        e->setAttribute ("filterType", (int) n.fx.filterType);
        e->setAttribute ("cutoff", n.fx.cutoffHz);
        e->setAttribute ("resonance", n.fx.resonance);
        e->setAttribute ("drive", n.fx.drive);
        e->setAttribute ("crush", n.fx.crush);
        e->setAttribute ("pan", n.fx.pan);
        e->setAttribute ("delaySend", n.fx.delaySend);
        e->setAttribute ("reverbSend", n.fx.reverbSend);
        e->setAttribute ("eqLow", n.fx.eqLow);
        e->setAttribute ("eqMid", n.fx.eqMid);
        e->setAttribute ("eqHigh", n.fx.eqHigh);
        e->setAttribute ("muted", n.muted);
        e->setAttribute ("solo", n.solo);

        e->setAttribute ("samplePath", n.samplePath);
        e->setAttribute ("sampleName", n.sampleName);
        e->setAttribute ("useSample", n.useSample);
        e->setAttribute ("sampleStart", n.sampleStart);
        e->setAttribute ("sampleEnd", n.sampleEnd);
        e->setAttribute ("sampleFadeIn", n.sampleFadeIn);
        e->setAttribute ("sampleFadeOut", n.sampleFadeOut);
        e->setAttribute ("sampleReverse", n.sampleReverse);

        e->setAttribute ("ghostChance", n.ghostChance);
        e->setAttribute ("ghostLevel", n.ghostLevel);
        e->setAttribute ("flamChance", n.flamChance);
        e->setAttribute ("flamMs", n.flamMs);
        e->setAttribute ("pitchDrift", n.pitchDrift);
        e->setAttribute ("velocityDrift", n.velocityDrift);
        e->setAttribute ("chanceDrift", n.chanceDrift);
        e->setAttribute ("driftRate", n.driftRate);
        e->setAttribute ("seqLength", n.seqLength);

        for (int step = 0; step < lockSteps; ++step)
        {
            if (! n.stepLocks[(size_t) step].any())
                continue;
            auto* lx = e->createNewChildElement ("StepLock");
            lx->setAttribute ("step", step);
            writeLocks (*lx, n.stepLocks[(size_t) step]);
        }

        for (int step = 0; step < lockSteps; ++step)
        {
            const auto& s = n.seqSteps[(size_t) step];
            if (! s.active() && s.chance >= 0.999f && ! s.locks.any())
                continue;
            auto* sx = e->createNewChildElement ("SeqStep");
            sx->setAttribute ("step", step);
            sx->setAttribute ("velocity", s.velocity);
            sx->setAttribute ("chance", s.chance);
            if (s.locks.any())
                writeLocks (*sx->createNewChildElement ("Locks"), s.locks);
        }
    }

    auto* wiresXml = xml->createNewChildElement ("Wires");
    for (const auto& w : patch.wires)
    {
        auto* e = wiresXml->createNewChildElement ("Wire");
        e->setAttribute ("id", w.id);
        e->setAttribute ("from", w.from);
        e->setAttribute ("to", w.to);
        e->setAttribute ("chance", w.chance);
        e->setAttribute ("delay", w.delay);
        if (w.neuralWeight >= 0.0f)
            e->setAttribute ("neuralWeight", w.neuralWeight);
        if (w.locks.any())
            writeLocks (*e->createNewChildElement ("Locks"), w.locks);
    }

    auto* lfosXml = xml->createNewChildElement ("Lfos");
    for (int i = 0; i < numLfos; ++i)
    {
        const auto& l = patch.lfos[(size_t) i];
        auto* e = lfosXml->createNewChildElement ("Lfo");
        e->setAttribute ("index", i);
        e->setAttribute ("enabled", l.enabled);
        e->setAttribute ("shape", (int) l.shape);
        e->setAttribute ("sync", l.sync);
        e->setAttribute ("rateHz", l.rateHz);
        e->setAttribute ("syncDivision", l.syncDivision);
        e->setAttribute ("phase", l.phaseOffset);
        e->setAttribute ("bipolar", l.bipolar);
    }

    auto* routesXml = xml->createNewChildElement ("ModRoutes");
    for (const auto& r : patch.modRoutes)
    {
        auto* e = routesXml->createNewChildElement ("Route");
        e->setAttribute ("enabled", r.enabled);
        e->setAttribute ("source", r.source);
        e->setAttribute ("target", (int) r.target);
        e->setAttribute ("nodeId", r.nodeId);
        e->setAttribute ("wireId", r.wireId);
        e->setAttribute ("amount", r.amount);
    }
    return xml;
}

inline bool fromXml (const juce::XmlElement& xml, Patch& patch)
{
    if (! xml.hasTagName ("ChainReaction"))
        return false;

    auto f = [] (const juce::XmlElement& e, const char* name, double fallback)
    {
        return (float) e.getDoubleAttribute (name, fallback);
    };

    patch = {};
    patch.name = xml.getStringAttribute ("name", "Patch");
    patch.settings.bpm = f (xml, "bpm", 140.0);
    patch.settings.chaos = f (xml, "chaos", 0.25);
    patch.settings.damage = f (xml, "damage", 0.15);
    patch.settings.swing = f (xml, "swing", 0.0);
    patch.settings.swingGrid = juce::jlimit (0, 1, xml.getIntAttribute ("swingGrid", 0));
    patch.settings.locked = xml.getBoolAttribute ("locked", false);
    patch.settings.mode = (PatchMode) juce::jlimit (0, 2, xml.getIntAttribute ("mode", (int) PatchMode::reaction));

    if (auto* nx = xml.getChildByName ("Neural"))
    {
        auto& n = patch.settings.neural;
        const NeuralSettings d;
        n.learningRate = f (*nx, "learningRate", d.learningRate);
        n.decay = f (*nx, "decay", d.decay);
        n.threshold = f (*nx, "threshold", d.threshold);
        n.refractory = f (*nx, "refractory", d.refractory);
        n.inhibition = f (*nx, "inhibition", d.inhibition);
        n.density = f (*nx, "density", d.density);
        n.explore = f (*nx, "explore", d.explore);
        n.metric = f (*nx, "metric", d.metric);
        n.toneDrift = f (*nx, "toneDrift", d.toneDrift);
    }
    patch.settings.fx.dropout = f (xml, "dropout", 0.05);
    patch.settings.fx.tapeStop = f (xml, "tapeStop", 0.02);
    patch.settings.fx.reverbThrow = f (xml, "reverbThrow", 0.04);
    patch.settings.fx.halfTime = f (xml, "halfTime", 0.03);

    if (auto* mx = xml.getChildByName ("Master"))
    {
        auto& m = patch.settings.master;
        const MasterFx d;
        m.delayDivision = juce::jlimit (0, (int) delayDivisionSteps().size() - 1,
                                        mx->getIntAttribute ("delayDivision", d.delayDivision));
        m.delayFeedback = f (*mx, "delayFeedback", d.delayFeedback);
        m.delayTone = f (*mx, "delayTone", d.delayTone);
        m.delayDub = f (*mx, "delayDub", d.delayDub);
        m.delayMix = f (*mx, "delayMix", d.delayMix);
        m.reverbSize = f (*mx, "reverbSize", d.reverbSize);
        m.reverbDamping = f (*mx, "reverbDamping", d.reverbDamping);
        m.reverbWidth = f (*mx, "reverbWidth", d.reverbWidth);
        m.reverbMix = f (*mx, "reverbMix", d.reverbMix);
        m.filter = f (*mx, "filter", d.filter);
        m.glue = f (*mx, "glue", d.glue);
        m.output = f (*mx, "output", d.output);
        m.tape = f (*mx, "tape", d.tape);
    }

    if (auto* nodesXml = xml.getChildByName ("Nodes"))
    {
        for (auto* e : nodesXml->getChildIterator())
        {
            DrumNode n;
            n.id = e->getStringAttribute ("id");
            n.label = e->getStringAttribute ("label");
            n.kind = (DrumKind) juce::jlimit (0, (int) DrumKind::count - 1, e->getIntAttribute ("kind", 0));
            n.x = f (*e, "x", 0.0);
            n.y = f (*e, "y", 0.0);
            n.rollChance = f (*e, "rollChance", 0.15);
            n.rollMode = (RollMode) e->getIntAttribute ("rollMode", 0);
            n.gain = f (*e, "gain", 0.9);
            n.pitch = f (*e, "pitch", 0.0);
            n.seedEvery = e->getIntAttribute ("seedEvery", 0);
            n.tone.tone = f (*e, "tone", 0.5);
            n.tone.snap = f (*e, "snap", 0.45);
            n.tone.color = f (*e, "color", 0.5);
            n.cloud.grain = f (*e, "grain", 0.4);
            n.cloud.spray = f (*e, "spray", 0.25);
            n.cloud.freeze = f (*e, "freeze", 0.0);
            n.bass.sine = f (*e, "bassSine", 1.0);
            n.bass.wobble = f (*e, "bassWobble", 0.0);
            n.bass.wobbleRate = f (*e, "bassWobbleRate", 0.35);
            n.bass.wobbleShape = f (*e, "bassWobbleShape", 0.0);
            n.bass.fmRatio = f (*e, "bassFmRatio", 2.0);
            n.bass.fmIndex = f (*e, "bassFmIndex", 0.0);
            n.bass.fmDecay = f (*e, "bassFmDecay", 0.55);
            n.bass.ott = f (*e, "bassOtt", 0.0);
            n.bass.grit = f (*e, "bassGrit", 0.0);
            n.bass.filter = f (*e, "bassFilter", 0.45);
            n.bass.flavor = e->getIntAttribute ("bassFlavor", 0);
            n.layer.on = e->getBoolAttribute ("layerOn", false);
            n.layer.kind = (DrumKind) juce::jlimit (0, (int) DrumKind::count - 1,
                                                    e->getIntAttribute ("layerKind", (int) DrumKind::texture));
            if (n.layer.kind == DrumKind::sample)
                n.layer.kind = DrumKind::texture;
            n.layer.level = f (*e, "layerLevel", 0.5);
            n.layer.pitch = f (*e, "layerPitch", 0.0);
            n.layer.decay = f (*e, "layerDecay", 1.0);

            const auto d = defaultEnvelopeFor (n.kind);
            n.env.attackMs = f (*e, "attack", d.attackMs);
            n.env.holdMs = f (*e, "hold", d.holdMs);
            n.env.decayMs = f (*e, "envDecay", d.decayMs);
            n.env.sustain = f (*e, "sustain", d.sustain);
            n.env.gateMs = f (*e, "gate", d.gateMs);
            n.env.releaseMs = f (*e, "release", d.releaseMs);
            n.env.curve = f (*e, "curve", d.curve);
            n.env.pitchEnvSemis = f (*e, "pitchEnv", d.pitchEnvSemis);
            n.env.pitchEnvMs = f (*e, "pitchEnvMs", d.pitchEnvMs);
            // v1 patches stored a 0..1 "decay" macro instead of an envelope.
            if (! e->hasAttribute ("envDecay") && e->hasAttribute ("decay"))
                n.env.decayMs *= juce::jmap (f (*e, "decay", 0.5), 0.35f, 1.8f);

            n.fx.filterType = (FilterType) juce::jlimit (0, 3, e->getIntAttribute ("filterType", 0));
            n.fx.cutoffHz = f (*e, "cutoff", 8000.0);
            n.fx.resonance = f (*e, "resonance", 0.2);
            n.fx.drive = f (*e, "drive", 0.0);
            n.fx.crush = f (*e, "crush", 0.0);
            n.fx.pan = f (*e, "pan", 0.0);
            n.fx.delaySend = f (*e, "delaySend", 0.0);
            n.fx.reverbSend = f (*e, "reverbSend", 0.0);
            n.fx.eqLow = f (*e, "eqLow", 0.0);
            n.fx.eqMid = f (*e, "eqMid", 0.0);
            n.fx.eqHigh = f (*e, "eqHigh", 0.0);
            n.muted = e->getBoolAttribute ("muted", false);
            n.solo = e->getBoolAttribute ("solo", false);

            n.samplePath = e->getStringAttribute ("samplePath");
            n.sampleName = e->getStringAttribute ("sampleName");
            n.useSample = e->getBoolAttribute ("useSample", false);
            n.sampleStart = f (*e, "sampleStart", 0.0);
            n.sampleEnd = f (*e, "sampleEnd", 1.0);
            n.sampleFadeIn = f (*e, "sampleFadeIn", 0.02);
            n.sampleFadeOut = f (*e, "sampleFadeOut", 0.08);
            n.sampleReverse = e->getBoolAttribute ("sampleReverse", false);
            if (n.sampleEnd <= n.sampleStart + 0.002f)
                n.sampleEnd = juce::jmin (1.0f, n.sampleStart + 0.002f);

            n.ghostChance = f (*e, "ghostChance", 0.0);
            n.ghostLevel = f (*e, "ghostLevel", 0.35);
            n.flamChance = f (*e, "flamChance", 0.0);
            n.flamMs = f (*e, "flamMs", 22.0);
            n.pitchDrift = f (*e, "pitchDrift", 0.0);
            n.velocityDrift = f (*e, "velocityDrift", 0.0);
            n.chanceDrift = f (*e, "chanceDrift", 0.0);
            n.driftRate = f (*e, "driftRate", 0.3);
            n.seqLength = juce::jlimit (1, lockSteps, e->getIntAttribute ("seqLength", lockSteps));

            for (auto* lx : e->getChildWithTagNameIterator ("StepLock"))
            {
                const int step = lx->getIntAttribute ("step", -1);
                if (juce::isPositiveAndBelow (step, lockSteps))
                    n.stepLocks[(size_t) step] = readLocks (*lx);
            }

            for (auto* sx : e->getChildWithTagNameIterator ("SeqStep"))
            {
                const int step = sx->getIntAttribute ("step", -1);
                if (! juce::isPositiveAndBelow (step, lockSteps))
                    continue;
                auto& s = n.seqSteps[(size_t) step];
                s.velocity = f (*sx, "velocity", 0.0);
                s.chance = f (*sx, "chance", 1.0);
                if (auto* lx = sx->getChildByName ("Locks"))
                    s.locks = readLocks (*lx);
            }
            patch.nodes.push_back (n);
        }
    }

    if (auto* wiresXml = xml.getChildByName ("Wires"))
    {
        for (auto* e : wiresXml->getChildIterator())
        {
            Wire w;
            w.id = e->getStringAttribute ("id");
            w.from = e->getStringAttribute ("from");
            w.to = e->getStringAttribute ("to");
            w.chance = f (*e, "chance", 0.7);
            w.delay = e->getIntAttribute ("delay", 1);
            w.neuralWeight = e->hasAttribute ("neuralWeight") ? f (*e, "neuralWeight", -1.0) : -1.0f;
            if (auto* lx = e->getChildByName ("Locks"))
                w.locks = readLocks (*lx);
            patch.wires.push_back (w);
        }
    }

    if (auto* lfosXml = xml.getChildByName ("Lfos"))
    {
        for (auto* e : lfosXml->getChildWithTagNameIterator ("Lfo"))
        {
            const int index = e->getIntAttribute ("index", -1);
            if (! juce::isPositiveAndBelow (index, numLfos))
                continue;
            auto& l = patch.lfos[(size_t) index];
            l.enabled = e->getBoolAttribute ("enabled", true);
            l.shape = (LfoShape) juce::jlimit (0, (int) LfoShape::count - 1, e->getIntAttribute ("shape", 0));
            l.sync = e->getBoolAttribute ("sync", true);
            l.rateHz = f (*e, "rateHz", 0.5);
            l.syncDivision = juce::jlimit (0, (int) lfoSyncSteps().size() - 1, e->getIntAttribute ("syncDivision", 4));
            l.phaseOffset = f (*e, "phase", 0.0);
            l.bipolar = e->getBoolAttribute ("bipolar", true);
        }
    }

    if (auto* routesXml = xml.getChildByName ("ModRoutes"))
    {
        for (auto* e : routesXml->getChildWithTagNameIterator ("Route"))
        {
            ModRoute r;
            r.enabled = e->getBoolAttribute ("enabled", true);
            r.source = juce::jlimit (0, numLfos - 1, e->getIntAttribute ("source", 0));
            r.target = (ModTarget) juce::jlimit (0, (int) ModTarget::count - 1, e->getIntAttribute ("target", 0));
            r.nodeId = e->getStringAttribute ("nodeId");
            r.wireId = e->getStringAttribute ("wireId");
            r.amount = f (*e, "amount", 0.5);
            patch.modRoutes.push_back (r);
        }
    }
    return true;
}
}
