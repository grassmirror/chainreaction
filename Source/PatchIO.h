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
    xml->setAttribute ("version", 3);
    xml->setAttribute ("name", patch.name);
    xml->setAttribute ("bpm", patch.settings.bpm);
    xml->setAttribute ("chaos", patch.settings.chaos);
    xml->setAttribute ("damage", patch.settings.damage);
    xml->setAttribute ("swing", patch.settings.swing);
    xml->setAttribute ("swingGrid", patch.settings.swingGrid);
    xml->setAttribute ("locked", patch.settings.locked);
    xml->setAttribute ("dropout", patch.settings.fx.dropout);
    xml->setAttribute ("tapeStop", patch.settings.fx.tapeStop);
    xml->setAttribute ("reverbThrow", patch.settings.fx.reverbThrow);
    xml->setAttribute ("halfTime", patch.settings.fx.halfTime);

    const auto& m = patch.settings.master;
    auto* mx = xml->createNewChildElement ("Master");
    mx->setAttribute ("delayDivision", m.delayDivision);
    mx->setAttribute ("delayFeedback", m.delayFeedback);
    mx->setAttribute ("delayTone", m.delayTone);
    mx->setAttribute ("delayMix", m.delayMix);
    mx->setAttribute ("reverbSize", m.reverbSize);
    mx->setAttribute ("reverbDamping", m.reverbDamping);
    mx->setAttribute ("reverbWidth", m.reverbWidth);
    mx->setAttribute ("reverbMix", m.reverbMix);
    mx->setAttribute ("filter", m.filter);
    mx->setAttribute ("glue", m.glue);
    mx->setAttribute ("output", m.output);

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

        e->setAttribute ("samplePath", n.samplePath);
        e->setAttribute ("sampleName", n.sampleName);
        e->setAttribute ("useSample", n.useSample);
        e->setAttribute ("sampleStart", n.sampleStart);
        e->setAttribute ("sampleReverse", n.sampleReverse);

        e->setAttribute ("ghostChance", n.ghostChance);
        e->setAttribute ("ghostLevel", n.ghostLevel);
        e->setAttribute ("flamChance", n.flamChance);
        e->setAttribute ("flamMs", n.flamMs);
        e->setAttribute ("pitchDrift", n.pitchDrift);
        e->setAttribute ("velocityDrift", n.velocityDrift);
        e->setAttribute ("chanceDrift", n.chanceDrift);
        e->setAttribute ("driftRate", n.driftRate);

        for (int step = 0; step < lockSteps; ++step)
        {
            if (! n.stepLocks[(size_t) step].any())
                continue;
            auto* lx = e->createNewChildElement ("StepLock");
            lx->setAttribute ("step", step);
            writeLocks (*lx, n.stepLocks[(size_t) step]);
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
        if (w.locks.any())
            writeLocks (*e->createNewChildElement ("Locks"), w.locks);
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
        m.delayMix = f (*mx, "delayMix", d.delayMix);
        m.reverbSize = f (*mx, "reverbSize", d.reverbSize);
        m.reverbDamping = f (*mx, "reverbDamping", d.reverbDamping);
        m.reverbWidth = f (*mx, "reverbWidth", d.reverbWidth);
        m.reverbMix = f (*mx, "reverbMix", d.reverbMix);
        m.filter = f (*mx, "filter", d.filter);
        m.glue = f (*mx, "glue", d.glue);
        m.output = f (*mx, "output", d.output);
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

            n.samplePath = e->getStringAttribute ("samplePath");
            n.sampleName = e->getStringAttribute ("sampleName");
            n.useSample = e->getBoolAttribute ("useSample", false);
            n.sampleStart = f (*e, "sampleStart", 0.0);
            n.sampleReverse = e->getBoolAttribute ("sampleReverse", false);

            n.ghostChance = f (*e, "ghostChance", 0.0);
            n.ghostLevel = f (*e, "ghostLevel", 0.35);
            n.flamChance = f (*e, "flamChance", 0.0);
            n.flamMs = f (*e, "flamMs", 22.0);
            n.pitchDrift = f (*e, "pitchDrift", 0.0);
            n.velocityDrift = f (*e, "velocityDrift", 0.0);
            n.chanceDrift = f (*e, "chanceDrift", 0.0);
            n.driftRate = f (*e, "driftRate", 0.3);

            for (auto* lx : e->getChildWithTagNameIterator ("StepLock"))
            {
                const int step = lx->getIntAttribute ("step", -1);
                if (juce::isPositiveAndBelow (step, lockSteps))
                    n.stepLocks[(size_t) step] = readLocks (*lx);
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
            if (auto* lx = e->getChildByName ("Locks"))
                w.locks = readLocks (*lx);
            patch.wires.push_back (w);
        }
    }
    return true;
}
}
