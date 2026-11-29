#pragma once

#include "Types.h"

namespace PatchIO
{
inline std::unique_ptr<juce::XmlElement> toXml (const Patch& patch)
{
    auto xml = std::make_unique<juce::XmlElement> ("ChainReaction");
    xml->setAttribute ("name", patch.name);
    xml->setAttribute ("bpm", patch.settings.bpm);
    xml->setAttribute ("chaos", patch.settings.chaos);
    xml->setAttribute ("damage", patch.settings.damage);
    xml->setAttribute ("swing", patch.settings.swing);
    xml->setAttribute ("locked", patch.settings.locked);
    xml->setAttribute ("dropout", patch.settings.fx.dropout);
    xml->setAttribute ("tapeStop", patch.settings.fx.tapeStop);
    xml->setAttribute ("reverbThrow", patch.settings.fx.reverbThrow);
    xml->setAttribute ("halfTime", patch.settings.fx.halfTime);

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
        e->setAttribute ("decay", n.tone.decay);
        e->setAttribute ("tone", n.tone.tone);
        e->setAttribute ("snap", n.tone.snap);
        e->setAttribute ("color", n.tone.color);
        e->setAttribute ("samplePath", n.samplePath);
        e->setAttribute ("sampleName", n.sampleName);
        e->setAttribute ("useSample", n.useSample);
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
    }
    return xml;
}

inline bool fromXml (const juce::XmlElement& xml, Patch& patch)
{
    if (! xml.hasTagName ("ChainReaction"))
        return false;

    patch = {};
    patch.name = xml.getStringAttribute ("name", "Patch");
    patch.settings.bpm = (float) xml.getDoubleAttribute ("bpm", 140.0);
    patch.settings.chaos = (float) xml.getDoubleAttribute ("chaos", 0.25);
    patch.settings.damage = (float) xml.getDoubleAttribute ("damage", 0.15);
    patch.settings.swing = (float) xml.getDoubleAttribute ("swing", 0.0);
    patch.settings.locked = xml.getBoolAttribute ("locked", false);
    patch.settings.fx.dropout = (float) xml.getDoubleAttribute ("dropout", 0.05);
    patch.settings.fx.tapeStop = (float) xml.getDoubleAttribute ("tapeStop", 0.02);
    patch.settings.fx.reverbThrow = (float) xml.getDoubleAttribute ("reverbThrow", 0.04);
    patch.settings.fx.halfTime = (float) xml.getDoubleAttribute ("halfTime", 0.03);

    if (auto* nodesXml = xml.getChildByName ("Nodes"))
    {
        for (auto* e : nodesXml->getChildIterator())
        {
            DrumNode n;
            n.id = e->getStringAttribute ("id");
            n.label = e->getStringAttribute ("label");
            n.kind = (DrumKind) e->getIntAttribute ("kind", 0);
            n.x = (float) e->getDoubleAttribute ("x");
            n.y = (float) e->getDoubleAttribute ("y");
            n.rollChance = (float) e->getDoubleAttribute ("rollChance", 0.15);
            n.rollMode = (RollMode) e->getIntAttribute ("rollMode", 0);
            n.gain = (float) e->getDoubleAttribute ("gain", 0.9);
            n.pitch = (float) e->getDoubleAttribute ("pitch", 0.0);
            n.seedEvery = e->getIntAttribute ("seedEvery", 0);
            n.tone.decay = (float) e->getDoubleAttribute ("decay", 0.5);
            n.tone.tone = (float) e->getDoubleAttribute ("tone", 0.5);
            n.tone.snap = (float) e->getDoubleAttribute ("snap", 0.45);
            n.tone.color = (float) e->getDoubleAttribute ("color", 0.5);
            n.samplePath = e->getStringAttribute ("samplePath");
            n.sampleName = e->getStringAttribute ("sampleName");
            n.useSample = e->getBoolAttribute ("useSample", false);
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
            w.chance = (float) e->getDoubleAttribute ("chance", 0.7);
            w.delay = e->getIntAttribute ("delay", 1);
            patch.wires.push_back (w);
        }
    }
    return true;
}
}
