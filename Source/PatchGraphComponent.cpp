#include "PatchGraphComponent.h"

namespace
{
constexpr float nodeW = 88.0f;
constexpr float nodeH = 56.0f;
}

PatchGraphComponent::PatchGraphComponent (ChainEngine& e)
    : engine (e)
{
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}

void PatchGraphComponent::timerCallback()
{
    flashIds = engine.consumeFlashes();
    repaint();
}

juce::Rectangle<float> PatchGraphComponent::nodeBounds (const DrumNode& n) const
{
    return { n.x, n.y, nodeW, nodeH };
}

void PatchGraphComponent::drawWire (juce::Graphics& g, const Wire& w, const DrumNode* a, const DrumNode* b, bool selected)
{
    if (a == nullptr || b == nullptr)
        return;

    auto c1 = nodeBounds (*a).getCentre();
    auto c2 = nodeBounds (*b).getCentre();
    const float thick = selected ? 3.0f : 1.6f;
    g.setColour (selected ? juce::Colour (0xffc8f542) : juce::Colour (0xff8a8678));
    g.drawLine ({ c1, c2 }, thick);

    // arrow tip
    auto dir = (c2 - c1);
    const float len = dir.getDistanceFromOrigin();
    if (len > 1.0f)
    {
        dir /= len;
        const auto tip = c2 - dir * (nodeW * 0.45f);
        const auto left = tip - dir * 10.0f + juce::Point<float> (-dir.y, dir.x) * 6.0f;
        const auto right = tip - dir * 10.0f - juce::Point<float> (-dir.y, dir.x) * 6.0f;
        juce::Path arrow;
        arrow.addTriangle (tip, left, right);
        g.fillPath (arrow);
    }

    // chance label
    const auto mid = (c1 + c2) * 0.5f;
    g.setColour (juce::Colour (0xfff2efe6));
    g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    g.drawText (juce::String ((int) std::round (w.chance * 100.0f)) + "% / " + juce::String (w.delay),
                juce::Rectangle<float> (mid.x - 34.0f, mid.y - 18.0f, 68.0f, 16.0f),
                juce::Justification::centred);
}

void PatchGraphComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff12110f));
    g.fillRoundedRectangle (bounds, 8.0f);

    // subtle grid
    g.setColour (juce::Colour (0xff1c1b17));
    for (float x = 0; x < bounds.getWidth(); x += 40.0f)
        g.drawVerticalLine ((int) x, 0.0f, bounds.getHeight());
    for (float y = 0; y < bounds.getHeight(); y += 40.0f)
        g.drawHorizontalLine ((int) y, 0.0f, bounds.getWidth());

    auto nodes = engine.getNodes();
    auto wires = engine.getWires();
    auto find = [&] (const juce::String& id) -> const DrumNode*
    {
        for (auto& n : nodes)
            if (n.id == id)
                return &n;
        return nullptr;
    };

    for (const auto& w : wires)
        drawWire (g, w, find (w.from), find (w.to), w.id == selectedWire);

    if (wiring)
    {
        if (auto* a = find (wireFrom))
        {
            g.setColour (juce::Colour (0xffff5a36));
            g.drawLine ({ nodeBounds (*a).getCentre(), wireDragPos }, 2.0f);
        }
    }

    for (const auto& n : nodes)
    {
        auto r = nodeBounds (n);
        const bool selected = n.id == selectedNode;
        const bool flash = flashIds.contains (n.id);

        g.setColour (flash ? juce::Colour (0xffc8f542)
                           : selected ? juce::Colour (0xff2a281f)
                                      : juce::Colour (0xff1a1915));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (selected ? juce::Colour (0xffc8f542) : juce::Colour (0xff5ec8ff));
        g.drawRoundedRectangle (r, 4.0f, selected ? 2.0f : 1.2f);

        g.setColour (juce::Colour (0xfff2efe6));
        g.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
        g.drawText (n.label, r.reduced (6.0f, 4.0f).removeFromTop (20.0f), juce::Justification::centredLeft);

        g.setColour (juce::Colour (0xff8a8678));
        g.setFont (juce::FontOptions (10.0f));
        juce::String meta = rollModeName (n.rollMode);
        if (n.seedEvery > 0)
            meta += "  SEED/" + juce::String (n.seedEvery);
        g.drawText (meta, r.reduced (6.0f, 4.0f).removeFromBottom (18.0f), juce::Justification::centredLeft);
    }

    g.setColour (juce::Colour (0xff8a8678));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("drag boxes  ·  shift-drag wire  ·  double-click add  ·  backspace delete",
                getLocalBounds().removeFromBottom (22).reduced (10, 0),
                juce::Justification::centredLeft);
}

void PatchGraphComponent::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;

    if (e.mods.isShiftDown())
    {
        auto nodes = engine.getNodes();
        for (auto& n : nodes)
        {
            if (nodeBounds (n).contains (p))
            {
                wiring = true;
                wireFrom = n.id;
                wireDragPos = p;
                selectedNode = n.id;
                repaint();
                return;
            }
        }
    }

    auto nodes = engine.getNodes();
    for (auto& n : nodes)
    {
        if (nodeBounds (n).contains (p))
        {
            selectedNode = n.id;
            selectedWire = {};
            dragNode = n.id;
            if (onNodeSelected)
                onNodeSelected (n);
            repaint();
            return;
        }
    }

    // wire hit
    auto wires = engine.getWires();
    auto findN = [&] (const juce::String& id) -> const DrumNode*
    {
        for (auto& n : nodes)
            if (n.id == id) return &n;
        return nullptr;
    };
    for (auto& w : wires)
    {
        auto* a = findN (w.from);
        auto* b = findN (w.to);
        if (a == nullptr || b == nullptr) continue;
        juce::Line<float> line (nodeBounds (*a).getCentre(), nodeBounds (*b).getCentre());
        juce::Point<float> ignored;
        if (line.getDistanceFromPoint (p, ignored) < 6.0f)
        {
            selectedWire = w.id;
            selectedNode = {};
            if (onWireSelected)
                onWireSelected (w);
            repaint();
            return;
        }
    }

    selectedNode = {};
    selectedWire = {};
    repaint();
}

void PatchGraphComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (wiring)
    {
        wireDragPos = e.position;
        repaint();
        return;
    }

    if (dragNode.isNotEmpty())
    {
        engine.updateNodePosition (dragNode,
                                   juce::jlimit (0.0f, (float) getWidth() - nodeW, e.position.x - nodeW * 0.5f),
                                   juce::jlimit (0.0f, (float) getHeight() - nodeH - 24.0f, e.position.y - nodeH * 0.5f));
        repaint();
    }
}

void PatchGraphComponent::mouseUp (const juce::MouseEvent& e)
{
    if (wiring)
    {
        auto nodes = engine.getNodes();
        for (auto& n : nodes)
        {
            if (n.id != wireFrom && nodeBounds (n).contains (e.position))
            {
                engine.addWire (wireFrom, n.id);
                break;
            }
        }
        wiring = false;
        wireFrom = {};
        repaint();
    }
    dragNode = {};
}

void PatchGraphComponent::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isCommandDown() || e.mods.isCtrlDown())
        return;
    engine.addNode (DrumKind::perc, e.position.x - nodeW * 0.5f, e.position.y - nodeH * 0.5f);
    repaint();
}

bool PatchGraphComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::backspaceKey || key == juce::KeyPress::deleteKey)
    {
        if (selectedNode.isNotEmpty())
        {
            engine.removeNode (selectedNode);
            selectedNode = {};
            repaint();
            return true;
        }
        if (selectedWire.isNotEmpty())
        {
            engine.removeWire (selectedWire);
            selectedWire = {};
            repaint();
            return true;
        }
    }
    return false;
}
