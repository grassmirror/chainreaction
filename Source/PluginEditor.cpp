#include "PluginEditor.h"
#include "Presets.h"

namespace
{
void styleSlider (juce::Slider& s, const juce::String& name)
{
    s.setName (name);
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 54, 18);
    s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffc8f542));
    s.setColour (juce::Slider::trackColourId, juce::Colour (0xff3a372e));
    s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1a1915));
    s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xfff2efe6));
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void styleLabel (juce::Label& l, const juce::String& text)
{
    l.setText (text, juce::dontSendNotification);
    l.setColour (juce::Label::textColourId, juce::Colour (0xff8a8678));
    l.setFont (juce::FontOptions (11.0f));
}
}

ChainReactionAudioProcessorEditor::ChainReactionAudioProcessorEditor (ChainReactionAudioProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      graph (p.getEngine())
{
    setSize (980, 640);
    setResizable (true, true);
    setResizeLimits (860, 560, 1600, 1000);

    titleLabel.setText ("CHAIN REACTION", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (28.0f).withStyle ("Bold"));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff2efe6));
    addAndMakeVisible (titleLabel);

    inspectorLabel.setText ("Select a box or wire", juce::dontSendNotification);
    inspectorLabel.setColour (juce::Label::textColourId, juce::Colour (0xffc8f542));
    inspectorLabel.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
    addAndMakeVisible (inspectorLabel);

    addAndMakeVisible (graph);
    addAndMakeVisible (playButton);
    addAndMakeVisible (lockButton);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (addKindBox);
    addAndMakeVisible (deleteButton);

    auto setupBtn = [] (juce::TextButton& b, juce::Colour c)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1915));
        b.setColour (juce::TextButton::textColourOffId, c);
        b.setColour (juce::TextButton::buttonOnColourId, c.darker (0.4f));
    };
    setupBtn (playButton, juce::Colour (0xffc8f542));
    setupBtn (lockButton, juce::Colour (0xffff5a36));
    setupBtn (deleteButton, juce::Colour (0xffff5a36));

    playButton.onClick = [this]
    {
        auto& eng = proc.getEngine();
        const bool next = ! eng.isPlaying();
        eng.setPlaying (next);
        playButton.setButtonText (next ? "STOP" : "PLAY");
        playButton.setToggleState (next, juce::dontSendNotification);
    };

    lockButton.setClickingTogglesState (true);
    lockButton.onClick = [this]
    {
        auto s = proc.getEngine().getSettings();
        s.locked = lockButton.getToggleState();
        proc.getEngine().setSettings (s);
    };

    for (auto name : Presets::names())
        presetBox.addItem (name, presetBox.getNumItems() + 1);
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        proc.getEngine().setPatch (Presets::byName (presetBox.getText()));
        syncFromEngine();
        graph.repaint();
    };
    addAndMakeVisible (presetBox);

    for (int i = 0; i < (int) DrumKind::count; ++i)
        addKindBox.addItem (drumKindName ((DrumKind) i), i + 1);
    addKindBox.setTextWhenNothingSelected ("+ ADD");
    addKindBox.setSelectedId (0, juce::dontSendNotification);
    addKindBox.onChange = [this]
    {
        const int idx = addKindBox.getSelectedItemIndex();
        if (idx < 0)
            return;
        proc.getEngine().addNode ((DrumKind) idx, 80.0f + (float) idx * 18.0f, 80.0f + (float) idx * 12.0f);
        addKindBox.setSelectedId (0, juce::dontSendNotification);
        graph.repaint();
    };

    styleSlider (bpmSlider, "BPM");
    bpmSlider.setRange (60.0, 240.0, 0.1);
    styleSlider (chaosSlider, "Chaos");
    chaosSlider.setRange (0.0, 1.0, 0.01);
    styleSlider (damageSlider, "Damage");
    damageSlider.setRange (0.0, 1.0, 0.01);
    styleSlider (swingSlider, "Swing");
    swingSlider.setRange (0.0, 1.0, 0.01);
    styleSlider (dropoutSlider, "Drop");
    dropoutSlider.setRange (0.0, 0.5, 0.01);
    styleSlider (tapeSlider, "Tape");
    tapeSlider.setRange (0.0, 0.4, 0.01);
    styleSlider (reverbSlider, "Verb");
    reverbSlider.setRange (0.0, 0.5, 0.01);
    styleSlider (halfSlider, "Half");
    halfSlider.setRange (0.0, 0.4, 0.01);

    auto bind = [this] (juce::Slider& s)
    {
        addAndMakeVisible (s);
        s.onValueChange = [this] { pushSettings(); };
    };
    bind (bpmSlider); bind (chaosSlider); bind (damageSlider); bind (swingSlider);
    bind (dropoutSlider); bind (tapeSlider); bind (reverbSlider); bind (halfSlider);

    styleSlider (rollSlider, "Roll%");
    rollSlider.setRange (0.0, 1.0, 0.01);
    styleSlider (chanceSlider, "Wire%");
    chanceSlider.setRange (0.05, 1.0, 0.01);
    styleSlider (delaySlider, "Delay");
    delaySlider.setRange (1.0, 8.0, 1.0);
    styleSlider (gainSlider, "Gain");
    gainSlider.setRange (0.0, 1.0, 0.01);
    styleSlider (pitchSlider, "Pitch");
    pitchSlider.setRange (-12.0, 12.0, 0.1);
    styleSlider (seedSlider, "Seed");
    seedSlider.setRange (0.0, 32.0, 1.0);

    for (auto* s : { &rollSlider, &chanceSlider, &delaySlider, &gainSlider, &pitchSlider, &seedSlider })
    {
        addAndMakeVisible (*s);
        s->setEnabled (false);
    }

    for (int i = 0; i < (int) DrumKind::count; ++i)
        kindBox.addItem (drumKindName ((DrumKind) i), i + 1);
    rollModeBox.addItem ("OFF", 1);
    rollModeBox.addItem ("ROLL", 2);
    rollModeBox.addItem ("BRST", 3);
    rollModeBox.addItem ("STUT", 4);
    rollModeBox.addItem ("FAST", 5);
    rollModeBox.addItem ("SLOW", 6);
    addAndMakeVisible (kindBox);
    addAndMakeVisible (rollModeBox);
    kindBox.setEnabled (false);
    rollModeBox.setEnabled (false);

    auto applyNode = [this]
    {
        if (syncing || inspectNodeId.isEmpty())
            return;
        auto nodes = proc.getEngine().getNodes();
        for (auto n : nodes)
        {
            if (n.id == inspectNodeId)
            {
                n.rollChance = (float) rollSlider.getValue();
                n.gain = (float) gainSlider.getValue();
                n.pitch = (float) pitchSlider.getValue();
                n.seedEvery = (int) seedSlider.getValue();
                n.kind = (DrumKind) (kindBox.getSelectedItemIndex());
                n.label = drumKindName (n.kind);
                n.rollMode = (RollMode) juce::jmax (0, rollModeBox.getSelectedItemIndex());
                proc.getEngine().updateNode (n);
                graph.repaint();
                break;
            }
        }
    };

    auto applyWire = [this]
    {
        if (syncing || inspectWireId.isEmpty())
            return;
        auto wires = proc.getEngine().getWires();
        for (auto w : wires)
        {
            if (w.id == inspectWireId)
            {
                w.chance = (float) chanceSlider.getValue();
                w.delay = (int) delaySlider.getValue();
                proc.getEngine().updateWire (w);
                graph.repaint();
                break;
            }
        }
    };

    rollSlider.onValueChange = applyNode;
    gainSlider.onValueChange = applyNode;
    pitchSlider.onValueChange = applyNode;
    seedSlider.onValueChange = applyNode;
    kindBox.onChange = applyNode;
    rollModeBox.onChange = applyNode;
    chanceSlider.onValueChange = applyWire;
    delaySlider.onValueChange = applyWire;

    deleteButton.onClick = [this]
    {
        if (inspectNodeId.isNotEmpty())
        {
            proc.getEngine().removeNode (inspectNodeId);
            inspectNodeId = {};
        }
        else if (inspectWireId.isNotEmpty())
        {
            proc.getEngine().removeWire (inspectWireId);
            inspectWireId = {};
        }
        graph.repaint();
    };

    graph.onNodeSelected = [this] (const DrumNode& n) { showNodeInspector (n); };
    graph.onWireSelected = [this] (const Wire& w) { showWireInspector (w); };

    syncFromEngine();
    startTimerHz (12);
}

void ChainReactionAudioProcessorEditor::pushSettings()
{
    if (syncing)
        return;
    auto s = proc.getEngine().getSettings();
    s.bpm = (float) bpmSlider.getValue();
    s.chaos = (float) chaosSlider.getValue();
    s.damage = (float) damageSlider.getValue();
    s.swing = (float) swingSlider.getValue();
    s.fx.dropout = (float) dropoutSlider.getValue();
    s.fx.tapeStop = (float) tapeSlider.getValue();
    s.fx.reverbThrow = (float) reverbSlider.getValue();
    s.fx.halfTime = (float) halfSlider.getValue();
    s.locked = lockButton.getToggleState();
    proc.getEngine().setSettings (s);
}

void ChainReactionAudioProcessorEditor::syncFromEngine()
{
    syncing = true;
    auto s = proc.getEngine().getSettings();
    bpmSlider.setValue (s.bpm, juce::dontSendNotification);
    chaosSlider.setValue (s.chaos, juce::dontSendNotification);
    damageSlider.setValue (s.damage, juce::dontSendNotification);
    swingSlider.setValue (s.swing, juce::dontSendNotification);
    dropoutSlider.setValue (s.fx.dropout, juce::dontSendNotification);
    tapeSlider.setValue (s.fx.tapeStop, juce::dontSendNotification);
    reverbSlider.setValue (s.fx.reverbThrow, juce::dontSendNotification);
    halfSlider.setValue (s.fx.halfTime, juce::dontSendNotification);
    lockButton.setToggleState (s.locked, juce::dontSendNotification);
    playButton.setButtonText (proc.getEngine().isPlaying() ? "STOP" : "PLAY");
    syncing = false;
}

void ChainReactionAudioProcessorEditor::showNodeInspector (const DrumNode& n)
{
    syncing = true;
    inspectNodeId = n.id;
    inspectWireId = {};
    inspectorLabel.setText ("BOX  " + n.label + "  (" + n.id + ")", juce::dontSendNotification);

    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider })
        s->setEnabled (true);
    chanceSlider.setEnabled (false);
    delaySlider.setEnabled (false);
    kindBox.setEnabled (true);
    rollModeBox.setEnabled (true);

    rollSlider.setValue (n.rollChance, juce::dontSendNotification);
    gainSlider.setValue (n.gain, juce::dontSendNotification);
    pitchSlider.setValue (n.pitch, juce::dontSendNotification);
    seedSlider.setValue (n.seedEvery, juce::dontSendNotification);
    kindBox.setSelectedItemIndex ((int) n.kind, juce::dontSendNotification);
    rollModeBox.setSelectedItemIndex ((int) n.rollMode, juce::dontSendNotification);
    syncing = false;
}

void ChainReactionAudioProcessorEditor::showWireInspector (const Wire& w)
{
    syncing = true;
    inspectWireId = w.id;
    inspectNodeId = {};
    inspectorLabel.setText ("WIRE  " + w.from + " → " + w.to, juce::dontSendNotification);

    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider })
        s->setEnabled (false);
    kindBox.setEnabled (false);
    rollModeBox.setEnabled (false);
    chanceSlider.setEnabled (true);
    delaySlider.setEnabled (true);

    chanceSlider.setValue (w.chance, juce::dontSendNotification);
    delaySlider.setValue (w.delay, juce::dontSendNotification);
    syncing = false;
}

void ChainReactionAudioProcessorEditor::timerCallback()
{
    // Keep play button in sync if host transport toggles
    playButton.setButtonText (proc.getEngine().isPlaying() ? "STOP" : "PLAY");
}

void ChainReactionAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad (juce::Colour (0xff0c0b09), 0, 0,
                               juce::Colour (0xff17150f), 0, r.getHeight(), false);
    g.setGradientFill (grad);
    g.fillAll();

    // accent bar
    g.setColour (juce::Colour (0xffc8f542));
    g.fillRect (0, 0, getWidth(), 3);

    g.setColour (juce::Colour (0xff8a8678));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("probabilistic chain drum machine  ·  VST3 / Standalone  ·  Ableton-ready",
                getLocalBounds().removeFromTop (52).removeFromRight (420).reduced (12, 8),
                juce::Justification::centredRight);
}

void ChainReactionAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (40);
    titleLabel.setBounds (top.removeFromLeft (280));
    playButton.setBounds (top.removeFromLeft (80).reduced (4, 4));
    lockButton.setBounds (top.removeFromLeft (80).reduced (4, 4));
    presetBox.setBounds (top.removeFromLeft (180).reduced (4, 4));
    addKindBox.setBounds (top.removeFromLeft (100).reduced (4, 4));
    deleteButton.setBounds (top.removeFromRight (90).reduced (4, 4));

    auto bottom = r.removeFromBottom (150);
    auto leftControls = bottom.removeFromLeft (bottom.getWidth() / 2).reduced (0, 4);
    auto rightInspect = bottom.reduced (8, 4);

    auto row = [&] (juce::Rectangle<int>& area, juce::Slider& s, int h = 22)
    {
        auto line = area.removeFromTop (h);
        s.setBounds (line);
    };

    // labels drawn as slider names via paint? Use compact layout with name prefixes in text box
    bpmSlider.setTextValueSuffix (" bpm");
    row (leftControls, bpmSlider);
    row (leftControls, chaosSlider);
    row (leftControls, damageSlider);
    row (leftControls, swingSlider);
    row (leftControls, dropoutSlider);
    row (leftControls, tapeSlider);
    row (leftControls, reverbSlider);
    row (leftControls, halfSlider);

    inspectorLabel.setBounds (rightInspect.removeFromTop (22));
    auto comboRow = rightInspect.removeFromTop (26);
    kindBox.setBounds (comboRow.removeFromLeft (comboRow.getWidth() / 2).reduced (2, 2));
    rollModeBox.setBounds (comboRow.reduced (2, 2));
    row (rightInspect, rollSlider);
    row (rightInspect, gainSlider);
    row (rightInspect, pitchSlider);
    row (rightInspect, seedSlider);
    row (rightInspect, chanceSlider);
    row (rightInspect, delaySlider);

    graph.setBounds (r.reduced (0, 6));
}
