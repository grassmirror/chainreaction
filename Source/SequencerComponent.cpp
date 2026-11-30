#include "SequencerComponent.h"

namespace
{
constexpr juce::uint32 bg = 0xff0e1016;
constexpr juce::uint32 panel = 0xff141924;
constexpr juce::uint32 stroke = 0xff252b3a;
constexpr juce::uint32 textMain = 0xfff2f4f8;
constexpr juce::uint32 textMuted = 0xff8b93a7;
constexpr juce::uint32 accent = 0xff3dff9a;
constexpr juce::uint32 accentWarm = 0xffff6b4a;
constexpr juce::uint32 accentCool = 0xff5ec8ff;
}

SequencerComponent::SequencerComponent (ChainEngine& e)
    : engine (e)
{
    chanceLabel.setText ("Chance", juce::dontSendNotification);
    chanceLabel.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    chanceLabel.setFont (juce::FontOptions (11.0f));
    addAndMakeVisible (chanceLabel);

    chanceSlider.setRange (0.0, 1.0, 0.01);
    chanceSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    chanceSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 18);
    chanceSlider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
    chanceSlider.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
    chanceSlider.setColour (juce::Slider::thumbColourId, juce::Colour (accentCool));
    chanceSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xff2a4a5c));
    chanceSlider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0e1118));
    chanceSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
    chanceSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e1118));
    chanceSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (stroke));
    chanceSlider.onValueChange = [this] { if (! syncing) pushSelectedStep(); };
    addAndMakeVisible (chanceSlider);

    lengthLabel.setText ("Lane length", juce::dontSendNotification);
    lengthLabel.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    lengthLabel.setFont (juce::FontOptions (11.0f));
    addAndMakeVisible (lengthLabel);

    lengthSlider.setRange (1.0, (double) lockSteps, 1.0);
    lengthSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    lengthSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 18);
    lengthSlider.setColour (juce::Slider::thumbColourId, juce::Colour (accent));
    lengthSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xff2f6b52));
    lengthSlider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0e1118));
    lengthSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
    lengthSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e1118));
    lengthSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (stroke));
    lengthSlider.onValueChange = [this]
    {
        if (syncing) return;
        auto list = engine.getNodes();
        if (auto* n = findSelected (list))
        {
            n->seqLength = juce::jlimit (1, lockSteps, (int) lengthSlider.getValue());
            selectedStep = juce::jmin (selectedStep, n->seqLength - 1);
            engine.updateNode (*n);
            refreshFromEngine();
            if (onPatchChanged) onPatchChanged();
        }
    };
    addAndMakeVisible (lengthSlider);

    lockHint.setText ("Step locks — unique sound on this step", juce::dontSendNotification);
    lockHint.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    lockHint.setFont (juce::FontOptions (11.0f));
    addAndMakeVisible (lockHint);

    lockEditor.onChange = [this] { if (! syncing) pushSelectedStep(); };
    addAndMakeVisible (lockEditor);

    clearStepButton.setColour (juce::TextButton::buttonColourId, juce::Colour (panel));
    clearStepButton.setColour (juce::TextButton::textColourOffId, juce::Colour (textMain));
    clearStepButton.onClick = [this]
    {
        auto list = engine.getNodes();
        if (auto* n = findSelected (list))
        {
            auto& s = n->seqSteps[(size_t) selectedStep];
            s = {};
            engine.updateNode (*n);
            refreshFromEngine();
            syncDetailControls (false);
            if (onPatchChanged) onPatchChanged();
        }
    };
    addAndMakeVisible (clearStepButton);

    clearLaneButton.setColour (juce::TextButton::buttonColourId, juce::Colour (panel));
    clearLaneButton.setColour (juce::TextButton::textColourOffId, juce::Colour (accentWarm));
    clearLaneButton.onClick = [this]
    {
        auto list = engine.getNodes();
        if (auto* n = findSelected (list))
        {
            n->seqSteps = {};
            engine.updateNode (*n);
            refreshFromEngine();
            syncDetailControls (false);
            if (onPatchChanged) onPatchChanged();
        }
    };
    addAndMakeVisible (clearLaneButton);

    refreshFromEngine();
    syncDetailControls (false);
    startTimerHz (24);
}

void SequencerComponent::timerCallback()
{
    if (! isShowing())
        return;

    const int step = engine.getGlobalStep();
    if (step != playheadStep)
    {
        playheadStep = step;
        repaint();
    }
}

void SequencerComponent::refreshFromEngine()
{
    nodes = engine.getNodes();
    if (selectedNodeId.isNotEmpty())
    {
        bool found = false;
        for (const auto& n : nodes)
            if (n.id == selectedNodeId) { found = true; break; }
        if (! found)
            selectedNodeId = {};
    }
    if (selectedNodeId.isEmpty() && ! nodes.empty())
    {
        selectedNodeId = nodes.front().id;
        selectedStep = 0;
        if (onNodeSelected) onNodeSelected (nodes.front());
    }
    layoutDetail();
    repaint();
}

DrumNode* SequencerComponent::findSelected (std::vector<DrumNode>& list)
{
    for (auto& n : list)
        if (n.id == selectedNodeId)
            return &n;
    return nullptr;
}

void SequencerComponent::selectNode (const juce::String& id)
{
    selectedNodeId = id;
    selectedStep = 0;
    refreshFromEngine();
    syncDetailControls (false);
    for (const auto& n : nodes)
        if (n.id == id && onNodeSelected)
            onNodeSelected (n);
}

void SequencerComponent::clearSelection()
{
    selectedNodeId = {};
    selectedStep = 0;
    syncDetailControls (false);
    repaint();
}

void SequencerComponent::refresh()
{
    refreshFromEngine();
    syncDetailControls (false);
}

void SequencerComponent::syncDetailControls (bool notify)
{
    syncing = true;
    const auto n = juce::dontSendNotification;
    bool enabled = false;
    if (auto* node = findSelected (nodes))
    {
        enabled = true;
        const int step = juce::jlimit (0, juce::jmax (0, node->seqLength - 1), selectedStep);
        selectedStep = step;
        const auto& cell = node->seqSteps[(size_t) step];
        chanceSlider.setValue (cell.chance, n);
        lengthSlider.setValue (node->seqLength, n);
        lockEditor.setLocks (cell.locks);
        lockHint.setText ("Step " + juce::String (step + 1) + " locks — unique sound on this step", n);
    }
    else
    {
        chanceSlider.setValue (1.0, n);
        lengthSlider.setValue (16.0, n);
        lockEditor.setLocks ({});
        lockHint.setText ("Select a lane to edit step chance and locks", n);
    }

    for (auto* c : std::initializer_list<juce::Component*> { &chanceLabel, &chanceSlider, &lengthLabel, &lengthSlider,
                                                             &lockHint, &lockEditor, &clearStepButton, &clearLaneButton })
        c->setEnabled (enabled);

    syncing = false;
    juce::ignoreUnused (notify);
}

void SequencerComponent::pushSelectedStep()
{
    auto list = engine.getNodes();
    if (auto* n = findSelected (list))
    {
        auto& s = n->seqSteps[(size_t) selectedStep];
        s.chance = (float) chanceSlider.getValue();
        s.locks = lockEditor.getLocks();
        engine.updateNode (*n);
        refreshFromEngine();
        if (onPatchChanged) onPatchChanged();
    }
}

juce::Rectangle<int> SequencerComponent::laneBounds (int index) const
{
    auto grid = getLocalBounds().reduced (10, 8);
    grid.removeFromBottom (detailH + 8);
    grid.removeFromTop (headerH);
    return { grid.getX(), grid.getY() + index * (laneH + laneGap) - scrollY, grid.getWidth(), laneH };
}

juce::Rectangle<int> SequencerComponent::stepCell (int laneIndex, int step) const
{
    auto lane = laneBounds (laneIndex);
    lane.removeFromLeft (labelW + lengthW + 8);
    const float w = (float) lane.getWidth() / (float) lockSteps;
    return juce::Rectangle<float> ((float) lane.getX() + (float) step * w,
                                   (float) lane.getY(),
                                   w,
                                   (float) lane.getHeight()).reduced (1.5f, 4.0f).toNearestInt();
}

juce::Rectangle<int> SequencerComponent::lengthHit (int laneIndex) const
{
    auto lane = laneBounds (laneIndex);
    return lane.removeFromLeft (labelW + lengthW).removeFromRight (lengthW);
}

int SequencerComponent::hitLane (juce::Point<int> p) const
{
    for (int i = 0; i < (int) nodes.size(); ++i)
        if (laneBounds (i).contains (p))
            return i;
    return -1;
}

int SequencerComponent::hitStep (int laneIndex, juce::Point<int> p) const
{
    if (! juce::isPositiveAndBelow (laneIndex, (int) nodes.size()))
        return -1;
    const int len = juce::jlimit (1, lockSteps, nodes[(size_t) laneIndex].seqLength);
    for (int s = 0; s < len; ++s)
        if (stepCell (laneIndex, s).contains (p))
            return s;
    return -1;
}

void SequencerComponent::setVelocityAt (int laneIndex, int step, float velocity)
{
    if (! juce::isPositiveAndBelow (laneIndex, (int) nodes.size()))
        return;
    auto node = nodes[(size_t) laneIndex];
    if (! juce::isPositiveAndBelow (step, juce::jlimit (1, lockSteps, node.seqLength)))
        return;
    node.seqSteps[(size_t) step].velocity = juce::jlimit (0.0f, 1.0f, velocity);
    engine.updateNode (node);
    refreshFromEngine();
    if (onPatchChanged) onPatchChanged();
}

void SequencerComponent::layoutDetail()
{
    auto detail = getLocalBounds().reduced (10, 8).removeFromBottom (detailH);
    auto top = detail.removeFromTop (28);
    lengthLabel.setBounds (top.removeFromLeft (90));
    lengthSlider.setBounds (top.removeFromLeft (180).withHeight (22).withY (top.getY() + 3));
    top.removeFromLeft (16);
    chanceLabel.setBounds (top.removeFromLeft (60));
    chanceSlider.setBounds (top.removeFromLeft (200).withHeight (22).withY (top.getY() + 3));

    auto buttons = detail.removeFromBottom (28);
    clearStepButton.setBounds (buttons.removeFromLeft (110));
    buttons.removeFromLeft (8);
    clearLaneButton.setBounds (buttons.removeFromLeft (110));

    lockHint.setBounds (detail.removeFromTop (20));
    lockEditor.setBounds (detail);
}

void SequencerComponent::resized()
{
    layoutDetail();
}

void SequencerComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (bg));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 10.0f, 1.0f);

    auto header = getLocalBounds().reduced (10, 8).removeFromTop (headerH);
    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Lane", header.removeFromLeft (labelW), juce::Justification::centredLeft);
    g.drawText ("Len", header.removeFromLeft (lengthW), juce::Justification::centred);
    {
        const float w = (float) header.getWidth() / (float) lockSteps;
        for (int i = 0; i < lockSteps; ++i)
        {
            auto cell = juce::Rectangle<float> ((float) header.getX() + (float) i * w, (float) header.getY(),
                                                w, (float) header.getHeight());
            g.setColour (juce::Colour (i % 4 == 0 ? textMain : textMuted));
            g.drawText (juce::String (i + 1), cell.toNearestInt(), juce::Justification::centred);
        }
    }

    if (nodes.empty())
    {
        g.setColour (juce::Colour (textMuted));
        g.setFont (juce::FontOptions (14.0f));
        g.drawText ("Add a module to start sequencing",
                    getLocalBounds().withTrimmedBottom (detailH),
                    juce::Justification::centred);
        return;
    }

    for (int li = 0; li < (int) nodes.size(); ++li)
    {
        const auto& n = nodes[(size_t) li];
        auto lane = laneBounds (li);
        if (lane.getBottom() < headerH || lane.getY() > getHeight() - detailH)
            continue;

        const bool selected = n.id == selectedNodeId;
        g.setColour (selected ? juce::Colour (0xff1a2233) : juce::Colour (panel));
        g.fillRoundedRectangle (lane.toFloat(), 8.0f);
        if (selected)
        {
            g.setColour (juce::Colour (accent).withAlpha (0.7f));
            g.drawRoundedRectangle (lane.toFloat().reduced (0.5f), 8.0f, 1.2f);
        }

        auto nameArea = lane.removeFromLeft (labelW).reduced (8, 0);
        g.setColour (juce::Colour (textMain));
        g.setFont (juce::FontOptions (12.0f).withStyle ("Bold"));
        g.drawFittedText (n.label.isNotEmpty() ? n.label : juce::String (drumKindName (n.kind)),
                          nameArea, juce::Justification::centredLeft, 2);

        auto lenArea = lane.removeFromLeft (lengthW);
        g.setColour (juce::Colour (textMuted));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (juce::String (n.seqLength), lenArea, juce::Justification::centred);

        const int len = juce::jlimit (1, lockSteps, n.seqLength);
        const int lanePlay = ((playheadStep % len) + len) % len;
        const bool flashing = n.flashing;

        for (int s = 0; s < lockSteps; ++s)
        {
            auto cell = stepCell (li, s).toFloat();
            const bool inLane = s < len;
            const auto& step = n.seqSteps[(size_t) s];
            const bool on = inLane && step.active();
            const bool isSel = selected && s == selectedStep;
            const bool isPlay = inLane && s == lanePlay && engine.isPlaying();

            if (! inLane)
            {
                g.setColour (juce::Colour (0xff0a0c10));
                g.fillRoundedRectangle (cell, 4.0f);
                continue;
            }

            g.setColour (on ? juce::Colour (accent).withAlpha (0.12f + 0.35f * step.velocity)
                            : juce::Colour (s % 4 == 0 ? 0xff1d2331 : 0xff11151d));
            g.fillRoundedRectangle (cell, 4.0f);

            if (on)
            {
                auto bar = cell.reduced (4.0f, 6.0f);
                const float h = bar.getHeight() * step.velocity;
                auto fill = bar.removeFromBottom (h);
                g.setColour (juce::Colour (accent).withAlpha (flashing && s == lanePlay ? 1.0f : 0.85f));
                g.fillRoundedRectangle (fill, 3.0f);

                if (step.chance < 0.999f)
                {
                    g.setColour (juce::Colour (accentCool));
                    g.fillEllipse (cell.getX() + 3.0f, cell.getY() + 3.0f, 5.0f, 5.0f);
                }
                if (step.locks.any())
                {
                    g.setColour (juce::Colour (accentWarm));
                    g.fillEllipse (cell.getRight() - 8.0f, cell.getY() + 3.0f, 5.0f, 5.0f);
                }
            }

            if (isPlay)
            {
                g.setColour (juce::Colour (accent));
                g.fillEllipse (cell.getCentreX() - 2.5f, cell.getY() + 2.0f, 5.0f, 5.0f);
            }
            if (isSel)
            {
                g.setColour (juce::Colour (accentWarm));
                g.drawRoundedRectangle (cell.reduced (0.5f), 4.0f, 1.4f);
            }
        }
    }
}

void SequencerComponent::mouseDown (const juce::MouseEvent& e)
{
    refreshFromEngine();
    const int li = hitLane (e.getPosition());
    if (li < 0)
        return;

    const auto& n = nodes[(size_t) li];
    selectedNodeId = n.id;
    if (onNodeSelected) onNodeSelected (n);

    const int step = hitStep (li, e.getPosition());
    if (step < 0)
    {
        syncDetailControls (false);
        repaint();
        return;
    }

    selectedStep = step;
    auto cell = n.seqSteps[(size_t) step];
    if (e.mods.isShiftDown())
    {
        cell.chance = cell.chance > 0.95f ? 0.6f : 1.0f;
        auto node = n;
        node.seqSteps[(size_t) step] = cell;
        engine.updateNode (node);
        refreshFromEngine();
        if (onPatchChanged) onPatchChanged();
    }
    else
    {
        draggingVelocity = true;
        dragLane = li;
        dragStep = step;
        stepWasActiveOnDown = cell.active();
        if (! cell.active())
            setVelocityAt (li, step, 0.85f);
    }

    syncDetailControls (false);
    repaint();
}

void SequencerComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (! draggingVelocity || dragLane < 0 || dragStep < 0)
        return;

    auto cell = stepCell (dragLane, dragStep);
    if (cell.getHeight() <= 1)
        return;

    const float vel = 1.0f - juce::jlimit (0.0f, 1.0f,
                                           (float) (e.y - cell.getY()) / (float) cell.getHeight());
    setVelocityAt (dragLane, dragStep, juce::jmax (0.05f, vel));
    selectedStep = dragStep;
    syncDetailControls (false);
}

void SequencerComponent::mouseUp (const juce::MouseEvent& e)
{
    if (draggingVelocity && dragLane >= 0 && dragStep >= 0
        && ! e.mouseWasDraggedSinceMouseDown() && stepWasActiveOnDown)
    {
        setVelocityAt (dragLane, dragStep, 0.0f);
    }
    draggingVelocity = false;
    stepWasActiveOnDown = false;
    dragLane = -1;
    dragStep = -1;
    syncDetailControls (false);
}

void SequencerComponent::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const int contentH = (int) nodes.size() * (laneH + laneGap);
    const int viewH = juce::jmax (0, getHeight() - detailH - headerH - 24);
    const int maxScroll = juce::jmax (0, contentH - viewH);
    scrollY = juce::jlimit (0, maxScroll, scrollY - (int) (wheel.deltaY * 48.0f));
    repaint();
}
