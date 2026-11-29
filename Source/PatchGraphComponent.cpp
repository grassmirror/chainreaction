#include "PatchGraphComponent.h"

namespace
{
constexpr float nodeW = 100.0f;
constexpr float nodeH = 64.0f;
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

juce::String PatchGraphComponent::hitNodeId (juce::Point<float> p) const
{
    auto nodes = engine.getNodes();
    for (auto& n : nodes)
        if (nodeBounds (n).contains (p))
            return n.id;
    return {};
}

void PatchGraphComponent::drawWire (juce::Graphics& g, const Wire& w, const DrumNode* a, const DrumNode* b, bool selected)
{
    if (a == nullptr || b == nullptr) return;

    auto c1 = nodeBounds (*a).getCentre();
    auto c2 = nodeBounds (*b).getCentre();
    g.setColour (selected ? juce::Colour (0xff3dff9a) : juce::Colour (0xff6b7280));
    g.drawLine ({ c1, c2 }, selected ? 3.0f : 1.8f);

    auto dir = (c2 - c1);
    const float len = dir.getDistanceFromOrigin();
    if (len > 1.0f)
    {
        dir /= len;
        const auto tip = c2 - dir * (nodeW * 0.42f);
        const auto left = tip - dir * 10.0f + juce::Point<float> (-dir.y, dir.x) * 6.0f;
        const auto right = tip - dir * 10.0f - juce::Point<float> (-dir.y, dir.x) * 6.0f;
        juce::Path arrow;
        arrow.addTriangle (tip, left, right);
        g.fillPath (arrow);
    }

    const auto mid = (c1 + c2) * 0.5f;
    juce::Rectangle<float> chip (mid.x - 36.0f, mid.y - 11.0f, 72.0f, 22.0f);
    g.setColour (juce::Colour (0xee0f1117));
    g.fillRoundedRectangle (chip, 6.0f);
    g.setColour (selected ? juce::Colour (0xff3dff9a) : juce::Colour (0xffe8eaef));
    g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    g.drawText (juce::String ((int) std::round (w.chance * 100.0f)) + "%  ·  " + juce::String (w.delay),
                chip, juce::Justification::centred);
}

void PatchGraphComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1016));
    g.fillRoundedRectangle (bounds, 14.0f);
    g.setColour (juce::Colour (0xff1c2230));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 14.0f, 1.0f);

    g.setColour (juce::Colour (0xff161a24));
    for (float x = 24.0f; x < bounds.getWidth(); x += 48.0f)
        g.drawVerticalLine ((int) x, 12.0f, bounds.getHeight() - 28.0f);
    for (float y = 24.0f; y < bounds.getHeight() - 20.0f; y += 48.0f)
        g.drawHorizontalLine ((int) y, 12.0f, bounds.getWidth() - 12.0f);

    auto nodes = engine.getNodes();
    auto wires = engine.getWires();
    auto find = [&] (const juce::String& id) -> const DrumNode*
    {
        for (auto& n : nodes)
            if (n.id == id) return &n;
        return nullptr;
    };

    for (const auto& w : wires)
        drawWire (g, w, find (w.from), find (w.to), w.id == selectedWire);

    if (wiring)
        if (auto* a = find (wireFrom))
        {
            g.setColour (juce::Colour (0xffff6b4a));
            g.drawLine ({ nodeBounds (*a).getCentre(), wireDragPos }, 2.0f);
        }

    for (const auto& n : nodes)
    {
        auto r = nodeBounds (n);
        const bool selected = n.id == selectedNode;
        const bool flash = flashIds.contains (n.id);
        const bool dropHover = draggingFiles && n.id == dropHoverNode;

        g.setColour (flash ? juce::Colour (0xff3dff9a)
                           : dropHover ? juce::Colour (0xff2a3a55)
                           : selected ? juce::Colour (0xff1a2233)
                                      : juce::Colour (0xff141924));
        g.fillRoundedRectangle (r, 12.0f);
        g.setColour (dropHover ? juce::Colour (0xff5ec8ff)
                               : selected ? juce::Colour (0xff3dff9a)
                                          : juce::Colour (0xff3a455c));
        g.drawRoundedRectangle (r, 12.0f, selected || dropHover ? 2.0f : 1.2f);

        g.setColour (juce::Colour (0xfff4f6fb));
        g.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
        g.drawText (n.label, r.reduced (10.0f, 8.0f).removeFromTop (18.0f), juce::Justification::centredLeft);

        g.setColour (juce::Colour (0xff8b93a7));
        g.setFont (juce::FontOptions (10.0f));
        juce::String meta = n.useSample ? "SAMPLE" : drumKindName (n.kind);
        meta += "  ·  " + juce::String (rollModeName (n.rollMode));
        if (n.seedEvery > 0)
            meta += "  ·  seed " + juce::String (n.seedEvery);
        g.drawText (meta, r.reduced (10.0f, 8.0f).removeFromBottom (20.0f), juce::Justification::centredLeft);
    }

    g.setColour (juce::Colour (0xff6b7280));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Drag modules  ·  Shift-drag to wire  ·  Drop wav/aiff/flac onto a module  ·  Click a wire to edit %",
                getLocalBounds().removeFromBottom (24).reduced (14, 0),
                juce::Justification::centredLeft);
}

void PatchGraphComponent::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (e.mods.isShiftDown())
    {
        const auto id = hitNodeId (p);
        if (id.isNotEmpty())
        {
            wiring = true;
            wireFrom = id;
            wireDragPos = p;
            selectedNode = id;
            selectedWire = {};
            repaint();
            return;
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
            if (onNodeSelected) onNodeSelected (n);
            grabKeyboardFocus();
            repaint();
            return;
        }
    }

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
        if (line.getDistanceFromPoint (p, ignored) < 8.0f)
        {
            selectedWire = w.id;
            selectedNode = {};
            if (onWireSelected) onWireSelected (w);
            grabKeyboardFocus();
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
    if (wiring) { wireDragPos = e.position; repaint(); return; }
    if (dragNode.isNotEmpty())
    {
        engine.updateNodePosition (dragNode,
                                   juce::jlimit (0.0f, (float) getWidth() - nodeW, e.position.x - nodeW * 0.5f),
                                   juce::jlimit (0.0f, (float) getHeight() - nodeH - 28.0f, e.position.y - nodeH * 0.5f));
        repaint();
    }
}

void PatchGraphComponent::mouseUp (const juce::MouseEvent& e)
{
    if (wiring)
    {
        const auto id = hitNodeId (e.position);
        if (id.isNotEmpty() && id != wireFrom)
            engine.addWire (wireFrom, id);
        wiring = false;
        wireFrom = {};
        if (onPatchChanged) onPatchChanged();
        repaint();
    }
    dragNode = {};
}

void PatchGraphComponent::mouseDoubleClick (const juce::MouseEvent& e)
{
    engine.addNode (DrumKind::perc, e.position.x - nodeW * 0.5f, e.position.y - nodeH * 0.5f);
    if (onPatchChanged) onPatchChanged();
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
            if (onPatchChanged) onPatchChanged();
            repaint();
            return true;
        }
        if (selectedWire.isNotEmpty())
        {
            engine.removeWire (selectedWire);
            selectedWire = {};
            if (onPatchChanged) onPatchChanged();
            repaint();
            return true;
        }
    }
    return false;
}

bool PatchGraphComponent::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
    {
        const auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac" || ext == ".ogg")
            return true;
    }
    return false;
}

void PatchGraphComponent::fileDragEnter (const juce::StringArray&, int x, int y)
{
    draggingFiles = true;
    dropHoverNode = hitNodeId ({ (float) x, (float) y });
    repaint();
}

void PatchGraphComponent::fileDragMove (const juce::StringArray&, int x, int y)
{
    dropHoverNode = hitNodeId ({ (float) x, (float) y });
    repaint();
}

void PatchGraphComponent::fileDragExit (const juce::StringArray&)
{
    draggingFiles = false;
    dropHoverNode = {};
    repaint();
}

void PatchGraphComponent::filesDropped (const juce::StringArray& files, int x, int y)
{
    draggingFiles = false;
    const auto id = hitNodeId ({ (float) x, (float) y });
    dropHoverNode = {};
    if (id.isEmpty() || files.isEmpty()) { repaint(); return; }

    if (engine.loadSampleOntoNode (id, juce::File (files[0])))
    {
        selectedNode = id;
        auto nodes = engine.getNodes();
        for (auto& n : nodes)
            if (n.id == id && onNodeSelected)
                onNodeSelected (n);
        if (onPatchChanged) onPatchChanged();
    }
    repaint();
}
