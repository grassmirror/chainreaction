#include "PatchGraphComponent.h"

namespace
{
constexpr float nodeW = 124.0f;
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
    keepNodesInside();
    repaint();
}

void PatchGraphComponent::keepNodesInside()
{
    if (getWidth() < nodeW || getHeight() < nodeH + 28.0f || dragNode.isNotEmpty())
        return;
    const float maxX = (float) getWidth() - nodeW - 8.0f;
    const float maxY = (float) getHeight() - nodeH - 32.0f;
    for (const auto& n : engine.getNodes())
    {
        const float x = juce::jlimit (8.0f, maxX, n.x);
        const float y = juce::jlimit (8.0f, maxY, n.y);
        if (x != n.x || y != n.y)
            engine.updateNodePosition (n.id, x, y);
    }
}

juce::Rectangle<float> PatchGraphComponent::nodeBounds (const DrumNode& n) const
{
    return { n.x, n.y, nodeW, nodeH };
}

juce::Point<float> PatchGraphComponent::findFreeSpot() const
{
    const auto nodes = engine.getNodes();
    const float maxX = juce::jmax (8.0f, (float) getWidth() - nodeW - 8.0f);
    const float maxY = juce::jmax (8.0f, (float) getHeight() - nodeH - 32.0f);
    for (float y = 24.0f; y <= maxY; y += 40.0f)
    {
        for (float x = 24.0f; x <= maxX; x += 40.0f)
        {
            const juce::Rectangle<float> candidate (x - 16.0f, y - 16.0f, nodeW + 32.0f, nodeH + 32.0f);
            bool clear = true;
            for (const auto& n : nodes)
                if (candidate.intersects (nodeBounds (n))) { clear = false; break; }
            if (clear)
                return { x, y };
        }
    }
    return { 24.0f, 24.0f };
}

juce::String PatchGraphComponent::hitNodeId (juce::Point<float> p) const
{
    auto nodes = engine.getNodes();
    for (auto& n : nodes)
        if (nodeBounds (n).contains (p))
            return n.id;
    return {};
}

bool PatchGraphComponent::isTwoWay (const Wire& w, const std::vector<Wire>& wires)
{
    for (const auto& o : wires)
        if (o.from == w.to && o.to == w.from)
            return true;
    return false;
}

juce::Line<float> PatchGraphComponent::wireLine (const DrumNode& a, const DrumNode& b, bool twoWay) const
{
    auto c1 = nodeBounds (a).getCentre();
    auto c2 = nodeBounds (b).getCentre();
    if (twoWay)
    {
        auto dir = c2 - c1;
        const float len = dir.getDistanceFromOrigin();
        if (len > 1.0f)
        {
            // Each direction shifts to its own right-hand side, so the pair separates.
            const juce::Point<float> normal (-dir.y / len, dir.x / len);
            c1 += normal * 10.0f;
            c2 += normal * 10.0f;
        }
    }
    return { c1, c2 };
}

void PatchGraphComponent::drawWire (juce::Graphics& g, const Wire& w, const DrumNode* a, const DrumNode* b,
                                    bool selected, bool twoWay)
{
    if (a == nullptr || b == nullptr) return;

    const auto line = wireLine (*a, *b, twoWay);
    auto c1 = line.getStart();
    auto c2 = line.getEnd();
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

    // Chip sits on the visible stretch between the two module boxes.
    const auto delta = c2 - c1;
    const float exitT = juce::jmin (0.5f,
                                    std::abs (delta.x) > 0.001f ? (nodeW * 0.5f) / std::abs (delta.x) : 1.0f,
                                    std::abs (delta.y) > 0.001f ? (nodeH * 0.5f) / std::abs (delta.y) : 1.0f);
    const float visible = 1.0f - 2.0f * exitT;
    const auto mid = c1 + delta * (twoWay ? exitT + visible * 0.28f : 0.5f);
    const juce::Font chipFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    const auto text = juce::String ((int) std::round (w.chance * 100.0f)) + ui ("% · ") + juce::String (w.delay);
    const float chipW = juce::GlyphArrangement::getStringWidth (chipFont, text) + 12.0f;
    juce::Rectangle<float> chip (mid.x - chipW * 0.5f, mid.y - 10.0f, chipW, 20.0f);
    g.setColour (juce::Colour (0xee0f1117));
    g.fillRoundedRectangle (chip, 6.0f);
    g.setColour (selected ? juce::Colour (0xff3dff9a) : juce::Colour (0xffe8eaef));
    g.setFont (chipFont);
    g.drawText (text, chip, juce::Justification::centred);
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
        drawWire (g, w, find (w.from), find (w.to), w.id == selectedWire, isTwoWay (w, wires));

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

        const bool emptySample = n.kind == DrumKind::sample && ! n.useSample;
        if (n.useSample || n.kind == DrumKind::sample)
        {
            g.setColour (juce::Colour (0xff5ec8ff));
            g.fillRoundedRectangle (r.getX() + 10.0f, r.getY() + 5.0f, 18.0f, 2.0f, 1.0f);
        }

        g.setColour (juce::Colour (0xfff4f6fb));
        g.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
        g.drawText (n.label, r.reduced (10.0f, 8.0f).removeFromTop (18.0f), juce::Justification::centredLeft);

        g.setColour (emptySample ? juce::Colour (0xff5ec8ff) : juce::Colour (0xff8b93a7));
        g.setFont (juce::FontOptions (10.0f));
        juce::String meta;
        if (emptySample)
            meta = "Drop a sample here";
        else
        {
            meta = n.useSample ? "SAMPLE" : drumKindName (n.kind);
            if (n.seedEvery > 0)
                meta += ui (" · seed ") + juce::String (n.seedEvery);
            if (n.rollMode != RollMode::none && n.rollChance > 0.001f)
                meta += ui (" · ") + juce::String (rollModeName (n.rollMode)).toLowerCase();
        }
        g.drawText (meta, r.reduced (10.0f, 8.0f).removeFromBottom (20.0f), juce::Justification::centredLeft);
    }

    if (draggingFiles && dropHoverNode.isEmpty())
    {
        juce::Rectangle<float> ghost (dropPos.x - nodeW * 0.5f, dropPos.y - nodeH * 0.5f, nodeW, nodeH);
        juce::Path outline;
        outline.addRoundedRectangle (ghost, 12.0f);
        juce::Path dashed;
        const float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (juce::Colour (0xff5ec8ff));
        g.fillPath (dashed);
        g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
        g.drawText ("New Sample", ghost, juce::Justification::centred);
    }

    g.setColour (juce::Colour (0xff6b7280));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (ui ("Drag modules  ·  Shift-drag to wire  ·  Drop audio on a module, or on empty space for a new Sample  ·  Click a wire to edit %"),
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
        const auto line = wireLine (*a, *b, isTwoWay (w, wires));
        juce::Point<float> ignored;
        if (line.getDistanceFromPoint (p, ignored) < 7.0f)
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
    dropPos = { (float) x, (float) y };
    dropHoverNode = hitNodeId ({ (float) x, (float) y });
    repaint();
}

void PatchGraphComponent::fileDragMove (const juce::StringArray&, int x, int y)
{
    dropPos = { (float) x, (float) y };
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
    dropHoverNode = {};
    if (files.isEmpty()) { repaint(); return; }

    auto id = hitNodeId ({ (float) x, (float) y });
    bool created = false;
    if (id.isEmpty())
    {
        id = engine.addNode (DrumKind::sample,
                             juce::jlimit (0.0f, (float) getWidth() - nodeW, (float) x - nodeW * 0.5f),
                             juce::jlimit (0.0f, (float) getHeight() - nodeH - 28.0f, (float) y - nodeH * 0.5f));
        created = true;
    }

    if (! engine.loadSampleOntoNode (id, juce::File (files[0])))
    {
        if (created)
            engine.removeNode (id);
    }
    else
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
