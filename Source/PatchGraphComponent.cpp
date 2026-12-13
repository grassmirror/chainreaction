#include "PatchGraphComponent.h"
#include "Theme.h"
#include <unordered_map>

namespace
{
constexpr float nodeW = 136.0f;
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
    spreadStackedNodes();
    keepNodesInside();
    repaint();
}

void PatchGraphComponent::spreadStackedNodes()
{
    if (! isShowing() || (float) getWidth() < nodeW * 3.0f || (float) getHeight() < nodeH * 3.0f || dragNode.isNotEmpty())
        return;
    const auto nodes = engine.getNodes();
    bool stacked = false;
    for (size_t i = 0; i < nodes.size() && ! stacked; ++i)
        for (size_t j = i + 1; j < nodes.size() && ! stacked; ++j)
            stacked = std::abs (nodes[i].x - nodes[j].x) < 12.0f && std::abs (nodes[i].y - nodes[j].y) < 12.0f;
    if (! stacked)
        return;

    const auto centre = getLocalBounds().toFloat().withTrimmedBottom (28.0f).getCentre();
    const float rx = juce::jmax (nodeW, (float) getWidth() * 0.5f - nodeW * 0.5f - 40.0f);
    const float ry = juce::jmax (nodeH, (float) getHeight() * 0.5f - nodeH * 0.5f - 48.0f);
    const auto count = (float) nodes.size();
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / count - juce::MathConstants<float>::halfPi;
        engine.updateNodePosition (nodes[i].id,
                                   centre.x + std::cos (a) * rx - nodeW * 0.5f,
                                   centre.y + std::sin (a) * ry - nodeH * 0.5f);
    }
    if (onPatchChanged) onPatchChanged();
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
                                    bool selected, bool twoWay, std::vector<Chip>& chips)
{
    if (a == nullptr || b == nullptr) return;

    const auto line = wireLine (*a, *b, twoWay);
    auto c1 = line.getStart();
    auto c2 = line.getEnd();
    const bool neural = engine.getSettings().mode == PatchMode::neural;
    const float wt = neural ? w.effectiveNeuralWeight() : w.chance;
    if (selected)
        g.setColour (juce::Colour (Theme::ink));
    else if (neural)
        g.setColour (juce::Colour (0xff3e3e44).interpolatedWith (juce::Colour (Theme::inkSoft), wt));
    else
        g.setColour (juce::Colour (0xff4a4a50));
    g.drawLine ({ c1, c2 }, selected ? 2.0f : (neural ? juce::jmap (wt, 0.8f, 2.0f) : 1.2f));

    auto dir = (c2 - c1);
    const float len = dir.getDistanceFromOrigin();
    if (len > 1.0f)
    {
        dir /= len;
        const auto tip = c2 - dir * (nodeW * 0.42f);
        const auto left = tip - dir * 8.0f + juce::Point<float> (-dir.y, dir.x) * 4.0f;
        const auto right = tip - dir * 8.0f - juce::Point<float> (-dir.y, dir.x) * 4.0f;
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
    const juce::Font chipFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    const bool locked = w.locks.any();
    const float shown = neural ? w.effectiveNeuralWeight() : w.chance;
    auto text = juce::String ((int) std::round (shown * 100.0f)) + ui ("% · ") + juce::String (w.delay);
    if (neural)
        text = ui ("N ") + text;
    if (locked)
        text += ui (" · L");
    const float chipW = juce::GlyphArrangement::getStringWidth (chipFont, text) + 12.0f;

    auto chipAt = [&] (float f)
    {
        const auto mid = c1 + delta * (exitT + visible * f);
        return juce::Rectangle<float> (mid.x - chipW * 0.5f, mid.y - 10.0f, chipW, 20.0f);
    };
    auto clear = [&] (juce::Rectangle<float> r)
    {
        for (const auto& c : chips)
            if (c.area.expanded (2.0f).intersects (r))
                return false;
        return true;
    };

    const float base = twoWay ? 0.28f : 0.5f;
    auto chip = chipAt (base);
    for (float f : { base, base - 0.15f, base + 0.15f, base - 0.3f, base + 0.3f })
    {
        const auto candidate = chipAt (juce::jlimit (0.05f, 0.95f, f));
        if (clear (candidate)) { chip = candidate; break; }
    }
    if (! clear (chip))
    {
        // Short wire with no free spot on it: step sideways instead.
        const juce::Point<float> normal (-delta.y, delta.x);
        const auto n = normal / juce::jmax (1.0f, normal.getDistanceFromOrigin());
        for (int k = 1; k <= 3 && ! clear (chip); ++k)
            chip = chipAt (base) + n * (22.0f * (float) k);
    }
    chips.push_back ({ chip, text, selected, locked, w.id });
}

void PatchGraphComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (Theme::well));
    g.fillRoundedRectangle (bounds, 18.0f);
    g.setColour (juce::Colour (Theme::hairline));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 18.0f, 1.0f);

    // Dot grid.
    g.setColour (juce::Colour (0xff232327));
    for (float y = 24.0f; y < bounds.getHeight() - 28.0f; y += 24.0f)
        for (float x = 24.0f; x < bounds.getWidth() - 12.0f; x += 24.0f)
            g.fillRect (x, y, 1.5f, 1.5f);

    auto nodes = engine.getNodes();
    auto wires = engine.getWires();
    auto find = [&] (const juce::String& id) -> const DrumNode*
    {
        for (auto& n : nodes)
            if (n.id == id) return &n;
        return nullptr;
    };

    std::vector<Chip> chips;
    for (const auto& w : wires)
        drawWire (g, w, find (w.from), find (w.to), w.id == selectedWire, isTwoWay (w, wires), chips);

    const juce::Font chipFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    g.setFont (chipFont);
    for (const auto& c : chips)
    {
        g.setColour (juce::Colour (c.selected ? Theme::ink : Theme::card));
        g.fillRoundedRectangle (c.area, c.area.getHeight() * 0.5f);
        g.setColour (juce::Colour (c.locked ? Theme::inkSoft : Theme::stroke));
        g.drawRoundedRectangle (c.area.reduced (0.5f), c.area.getHeight() * 0.5f, 1.0f);
        g.setColour (c.selected ? juce::Colour (Theme::bg) : juce::Colour (Theme::textMuted));
        g.drawText (c.text, c.area, juce::Justification::centred);
    }
    lastChips = chips;

    if (wiring)
        if (auto* a = find (wireFrom))
        {
            juce::Path p;
            p.startNewSubPath (nodeBounds (*a).getCentre());
            p.lineTo (wireDragPos);
            juce::Path dashed;
            const float dashes[] = { 4.0f, 4.0f };
            juce::PathStrokeType (1.4f).createDashedStroke (dashed, p, dashes, 2);
            g.setColour (juce::Colour (Theme::ink));
            g.fillPath (dashed);
        }

    const bool neuralMode = engine.getSettings().mode == PatchMode::neural;
    const auto acts = neuralMode ? engine.getNeuralActivations() : std::unordered_map<std::string, float>{};

    for (const auto& n : nodes)
    {
        auto r = nodeBounds (n);
        const bool selected = n.id == selectedNode;
        const bool flash = flashIds.contains (n.id);
        const bool dropHover = draggingFiles && n.id == dropHoverNode;
        float act = 0.0f;
        if (neuralMode)
        {
            const auto it = acts.find (n.id.toStdString());
            if (it != acts.end())
                act = juce::jlimit (0.0f, 1.0f, it->second);
        }

        const auto tint = Theme::kindTint (n.useSample ? DrumKind::sample : n.kind);
        const float radius = 16.0f;

        if (neuralMode && act > 0.05f && ! flash)
        {
            g.setColour (tint.withAlpha (0.06f + act * 0.22f));
            g.fillRoundedRectangle (r.expanded (3.0f + act * 6.0f), radius + 4.0f);
        }

        auto body = juce::Colour (selected ? Theme::raised : Theme::card);
        if (flash)          body = body.interpolatedWith (tint, 0.35f);
        else if (dropHover) body = juce::Colour (Theme::raised);
        else if (act > 0.0f) body = body.interpolatedWith (tint, act * 0.12f);
        g.setColour (body);
        g.fillRoundedRectangle (r, radius);
        g.setColour (dropHover ? juce::Colour (Theme::inkSoft)
                               : selected ? juce::Colour (Theme::ink)
                                          : flash ? tint
                                                  : (neuralMode && act > 0.2f ? tint.withAlpha (0.35f + act * 0.6f)
                                                                              : juce::Colour (Theme::stroke)));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, selected ? 1.5f : 1.0f);

        const bool emptySample = n.kind == DrumKind::sample && ! n.useSample;

        // Badges: G ghost notes, F flams, ~ drift, L step locks.
        auto inner = r.reduced (12.0f, 10.0f);
        auto titleRow = inner.removeFromTop (18.0f);
        {
            struct Badge { const char* text; bool on; };
            bool anyLock = false;
            for (const auto& l : n.stepLocks) anyLock = anyLock || l.any();
            const Badge badges[] = {
                { "L", anyLock },
                { "~", n.pitchDrift > 0.001f || n.velocityDrift > 0.001f || n.chanceDrift > 0.001f },
                { "F", n.flamChance > 0.001f },
                { "G", n.ghostChance > 0.001f },
            };
            g.setFont (juce::FontOptions (8.5f));
            for (const auto& b : badges)
            {
                if (! b.on) continue;
                auto pill = titleRow.removeFromRight (13.0f).withSizeKeepingCentre (13.0f, 13.0f);
                titleRow.removeFromRight (3.0f);
                g.setColour (juce::Colour (Theme::detent));
                g.drawEllipse (pill.reduced (0.5f), 1.0f);
                g.setColour (juce::Colour (Theme::textMuted));
                g.drawText (b.text, pill, juce::Justification::centred);
            }
        }

        // Kind tint: the one spot of colour on each module.
        auto dot = titleRow.removeFromLeft (14.0f).withSizeKeepingCentre (8.0f, 8.0f);
        if (n.useSample || n.kind == DrumKind::sample)
        {
            g.setColour (tint);
            g.drawEllipse (dot.reduced (0.5f), 1.4f);
        }
        else
        {
            g.setColour (flash ? tint.brighter (0.4f) : tint);
            g.fillEllipse (dot);
        }

        g.setColour (juce::Colour (selected ? Theme::ink : Theme::textMain));
        g.setFont (juce::FontOptions (12.0f).withStyle ("Bold"));
        g.drawText (n.label, titleRow, juce::Justification::centredLeft);

        g.setColour (emptySample ? juce::Colour (Theme::inkSoft) : juce::Colour (Theme::textMuted));
        g.setFont (juce::FontOptions (9.5f));
        juce::String meta;
        if (emptySample)
            meta = "Drop a sample here";
        else
        {
            const juce::String kindName = n.useSample ? "SAMPLE" : drumKindName (n.kind);
            meta = kindName.equalsIgnoreCase (n.label) ? juce::String() : kindName;
            if (n.seedEvery > 0)
                meta += juce::String (meta.isEmpty() ? "" : ui (" · ")) + "seed " + juce::String (n.seedEvery);
            if (n.rollMode != RollMode::none && n.rollChance > 0.001f)
                meta += juce::String (meta.isEmpty() ? "" : ui (" · ")) + juce::String (rollModeName (n.rollMode)).toLowerCase();
            if (meta.isEmpty())
                meta = "follows wires";
        }
        g.drawText (meta.toUpperCase(), inner.removeFromBottom (18.0f).withTrimmedLeft (14.0f), juce::Justification::centredLeft);
    }

    if (draggingFiles && dropHoverNode.isEmpty())
    {
        juce::Rectangle<float> ghost (dropPos.x - nodeW * 0.5f, dropPos.y - nodeH * 0.5f, nodeW, nodeH);
        juce::Path outline;
        outline.addRoundedRectangle (ghost, 12.0f);
        juce::Path dashed;
        const float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (juce::Colour (Theme::inkSoft));
        g.fillPath (dashed);
        g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
        g.drawText ("New Sample", ghost, juce::Justification::centred);
    }

    g.setColour (juce::Colour (Theme::textFaint));
    g.setFont (juce::FontOptions (10.0f));
    g.drawText (ui ("Right-click to add · Drag modules · Shift-drag to connect · Drop audio for a Sample"),
                getLocalBounds().removeFromBottom (24).reduced (14, 0),
                juce::Justification::centredLeft);
}

void PatchGraphComponent::showCanvasMenu (juce::Point<float> pos)
{
    const auto nodeId = hitNodeId (pos);

    juce::PopupMenu add;
    for (int i = 0; i < (int) DrumKind::count; ++i)
        add.addItem (i + 1, drumKindName ((DrumKind) i));

    juce::PopupMenu menu;
    menu.addSubMenu ("Add module", add);
    if (nodeId.isNotEmpty())
        menu.addItem (100, "Delete module");

    const auto screenPos = localPointToGlobal (pos.toInt());
    menu.showMenuAsync (juce::PopupMenu::Options()
                            .withTargetScreenArea ({ screenPos.x, screenPos.y, 1, 1 }),
                        [this, pos, nodeId] (int result)
                        {
                            if (result >= 1 && result < (int) DrumKind::count + 1)
                            {
                                const auto id = engine.addNode ((DrumKind) (result - 1),
                                    juce::jlimit (0.0f, (float) getWidth() - nodeW, pos.x - nodeW * 0.5f),
                                    juce::jlimit (0.0f, (float) getHeight() - nodeH - 28.0f, pos.y - nodeH * 0.5f));
                                selectedNode = id;
                                selectedWire = {};
                                for (auto& n : engine.getNodes())
                                    if (n.id == id && onNodeSelected)
                                        onNodeSelected (n);
                                if (onPatchChanged) onPatchChanged();
                                grabKeyboardFocus();
                                repaint();
                            }
                            else if (result == 100 && nodeId.isNotEmpty())
                            {
                                engine.removeNode (nodeId);
                                if (selectedNode == nodeId)
                                    selectedNode = {};
                                if (onPatchChanged) onPatchChanged();
                                repaint();
                            }
                        });
}

void PatchGraphComponent::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showCanvasMenu (e.position);
        return;
    }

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
    auto chipHit = [&] (const Wire& w)
    {
        for (const auto& c : lastChips)
            if (c.wireId == w.id && c.area.contains (p))
                return true;
        return false;
    };
    // Chips first: they are drawn on top and may sit off their line.
    for (int pass = 0; pass < 2; ++pass)
    for (auto& w : wires)
    {
        auto* a = findN (w.from);
        auto* b = findN (w.to);
        if (a == nullptr || b == nullptr) continue;
        const auto line = wireLine (*a, *b, isTwoWay (w, wires));
        juce::Point<float> ignored;
        if (pass == 0 ? chipHit (w) : line.getDistanceFromPoint (p, ignored) < 7.0f)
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
