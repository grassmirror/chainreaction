#include "PluginEditor.h"
#include "Presets.h"

namespace
{
constexpr auto bgTop = 0xff0b0d12;
constexpr auto bgBot = 0xff12151c;
constexpr auto panel = 0xff161a24;
constexpr auto stroke = 0xff252b3a;
constexpr auto textMain = 0xfff2f4f8;
constexpr auto textMuted = 0xff8b93a7;
constexpr auto accent = 0xff3dff9a;
constexpr auto accentWarm = 0xffff6b4a;
constexpr auto accentCool = 0xff5ec8ff;
}

LabeledSlider::LabeledSlider (const juce::String& labelText, juce::Slider::SliderStyle style)
{
    label.setText (labelText, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    label.setFont (juce::FontOptions (11.0f).withStyle ("Medium"));
    label.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (label);

    slider.setSliderStyle (style);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (accent));
    slider.setColour (juce::Slider::trackColourId, juce::Colour (0xff2a3142));
    slider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0e1118));
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e1118));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (stroke));
    addAndMakeVisible (slider);
}

void LabeledSlider::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

void LabeledSlider::setEnabled (bool shouldBeEnabled)
{
    Component::setEnabled (shouldBeEnabled);
    slider.setEnabled (shouldBeEnabled);
    label.setAlpha (shouldBeEnabled ? 1.0f : 0.35f);
    slider.setAlpha (shouldBeEnabled ? 1.0f : 0.35f);
}

//==============================================================================
ChainReactionAudioProcessorEditor::ChainReactionAudioProcessorEditor (ChainReactionAudioProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      graph (p.getEngine())
{
    setSize (1180, 780);
    setResizable (true, true);
    setResizeLimits (1040, 700, 1800, 1200);

    brandLabel.setText ("CHAIN REACTION", juce::dontSendNotification);
    brandLabel.setFont (juce::FontOptions (26.0f).withStyle ("Bold"));
    brandLabel.setColour (juce::Label::textColourId, juce::Colour (textMain));
    addAndMakeVisible (brandLabel);

    subtitleLabel.setText ("Probabilistic drum graph", juce::dontSendNotification);
    subtitleLabel.setFont (juce::FontOptions (12.0f));
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    addAndMakeVisible (subtitleLabel);

    sectionMachine.setText ("MACHINE", juce::dontSendNotification);
    sectionMachine.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    sectionMachine.setColour (juce::Label::textColourId, juce::Colour (accentCool));
    addAndMakeVisible (sectionMachine);

    sectionFx.setText ("FX ODDS", juce::dontSendNotification);
    sectionFx.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    sectionFx.setColour (juce::Label::textColourId, juce::Colour (accentCool));
    addAndMakeVisible (sectionFx);

    inspectorTitle.setText ("Inspector", juce::dontSendNotification);
    inspectorTitle.setFont (juce::FontOptions (14.0f).withStyle ("Bold"));
    inspectorTitle.setColour (juce::Label::textColourId, juce::Colour (textMain));
    addAndMakeVisible (inspectorTitle);

    inspectorHint.setText ("Select a module or connection", juce::dontSendNotification);
    inspectorHint.setFont (juce::FontOptions (12.0f));
    inspectorHint.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    addAndMakeVisible (inspectorHint);

    addAndMakeVisible (graph);
    styleButton (playButton, juce::Colour (accent));
    styleButton (lockButton, juce::Colour (accentWarm));
    styleButton (randomizeButton, juce::Colour (accentCool));
    styleButton (saveButton, juce::Colour (textMain));
    styleButton (loadButton, juce::Colour (textMain));
    styleButton (deleteButton, juce::Colour (accentWarm));
    styleButton (clearSampleButton, juce::Colour (textMuted));

    for (auto* b : { &playButton, &lockButton, &randomizeButton, &saveButton, &loadButton, &deleteButton, &clearSampleButton })
        addAndMakeVisible (*b);

    styleCombo (presetBox);
    styleCombo (addKindBox);
    styleCombo (kindBox);
    styleCombo (rollModeBox);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (addKindBox);
    addAndMakeVisible (kindBox);
    addAndMakeVisible (rollModeBox);

    playButton.onClick = [this]
    {
        auto& eng = proc.getEngine();
        const bool next = ! eng.isPlaying();
        eng.setPlaying (next);
        playButton.setButtonText (next ? "Stop" : "Play");
        playButton.setToggleState (next, juce::dontSendNotification);
    };

    lockButton.setClickingTogglesState (true);
    lockButton.onClick = [this]
    {
        auto s = proc.getEngine().getSettings();
        s.locked = lockButton.getToggleState();
        proc.getEngine().setSettings (s);
        lockButton.setButtonText (s.locked ? "Locked" : "Lock");
    };

    randomizeButton.onClick = [this]
    {
        proc.getEngine().randomizePattern();
        syncFromEngine();
        if (inspectNodeId.isNotEmpty())
        {
            for (auto& n : proc.getEngine().getNodes())
                if (n.id == inspectNodeId) { showNodeInspector (n); break; }
        }
        else if (inspectWireId.isNotEmpty())
        {
            for (auto& w : proc.getEngine().getWires())
                if (w.id == inspectWireId) { showWireInspector (w); break; }
        }
        graph.repaint();
    };

    saveButton.onClick = [this] { saveUserPreset(); };
    loadButton.onClick = [this] { loadUserPreset(); };

    for (auto name : Presets::names())
        presetBox.addItem (name, presetBox.getNumItems() + 1);
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        proc.getEngine().setPatch (Presets::byName (presetBox.getText()));
        clearInspector();
        syncFromEngine();
        graph.repaint();
    };

    for (int i = 0; i < (int) DrumKind::count; ++i)
        addKindBox.addItem (drumKindName ((DrumKind) i), i + 1);
    addKindBox.setTextWhenNothingSelected ("+ Add module");
    addKindBox.setSelectedId (0, juce::dontSendNotification);
    addKindBox.onChange = [this]
    {
        const int idx = addKindBox.getSelectedItemIndex();
        if (idx < 0) return;
        proc.getEngine().addNode ((DrumKind) idx, 90.0f + (float) idx * 20.0f, 90.0f + (float) idx * 14.0f);
        addKindBox.setSelectedId (0, juce::dontSendNotification);
        graph.repaint();
    };

    bpmSlider.getSlider().setRange (60.0, 240.0, 0.1);
    bpmSlider.getSlider().setTextValueSuffix (" bpm");
    chaosSlider.getSlider().setRange (0.0, 1.0, 0.01);
    damageSlider.getSlider().setRange (0.0, 1.0, 0.01);
    swingSlider.getSlider().setRange (0.0, 1.0, 0.01);
    dropoutSlider.getSlider().setRange (0.0, 0.5, 0.01);
    tapeSlider.getSlider().setRange (0.0, 0.4, 0.01);
    reverbSlider.getSlider().setRange (0.0, 0.5, 0.01);
    halfSlider.getSlider().setRange (0.0, 0.4, 0.01);

    for (auto* s : { &bpmSlider, &chaosSlider, &damageSlider, &swingSlider,
                     &dropoutSlider, &tapeSlider, &reverbSlider, &halfSlider })
    {
        addAndMakeVisible (*s);
        s->getSlider().onValueChange = [this] { pushSettings(); };
    }

    rollSlider.getSlider().setRange (0.0, 1.0, 0.01);
    gainSlider.getSlider().setRange (0.0, 1.0, 0.01);
    pitchSlider.getSlider().setRange (-12.0, 12.0, 0.1);
    seedSlider.getSlider().setRange (0.0, 32.0, 1.0);
    decaySlider.getSlider().setRange (0.0, 1.0, 0.01);
    toneSlider.getSlider().setRange (0.0, 1.0, 0.01);
    snapSlider.getSlider().setRange (0.0, 1.0, 0.01);
    colorSlider.getSlider().setRange (0.0, 1.0, 0.01);
    chanceSlider.getSlider().setRange (0.05, 1.0, 0.01);
    chanceSlider.getSlider().textFromValueFunction = [] (double v)
    {
        return juce::String ((int) std::round (v * 100.0)) + " %";
    };
    chanceSlider.getSlider().valueFromTextFunction = [] (const juce::String& t)
    {
        return juce::jlimit (0.05, 1.0, t.getDoubleValue() / 100.0);
    };
    delaySlider.getSlider().setRange (1.0, 8.0, 1.0);

    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider,
                     &decaySlider, &toneSlider, &snapSlider, &colorSlider,
                     &chanceSlider, &delaySlider })
    {
        addAndMakeVisible (*s);
        s->setEnabled (false);
    }

    for (int i = 0; i < (int) DrumKind::count; ++i)
        kindBox.addItem (drumKindName ((DrumKind) i), i + 1);
    rollModeBox.addItemList ({ "Off", "Roll", "Burst", "Stutter", "Speed up", "Slow down" }, 1);
    kindBox.setEnabled (false);
    rollModeBox.setEnabled (false);
    clearSampleButton.setEnabled (false);

    rollSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    gainSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    pitchSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    seedSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    decaySlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    toneSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    snapSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    colorSlider.getSlider().onValueChange = [this] { applyNodeFromUi(); };
    kindBox.onChange = [this] { applyNodeFromUi(); };
    rollModeBox.onChange = [this] { applyNodeFromUi(); };
    chanceSlider.getSlider().onValueChange = [this] { applyWireFromUi(); };
    delaySlider.getSlider().onValueChange = [this] { applyWireFromUi(); };

    deleteButton.onClick = [this]
    {
        if (inspectNodeId.isNotEmpty())
            proc.getEngine().removeNode (inspectNodeId);
        else if (inspectWireId.isNotEmpty())
            proc.getEngine().removeWire (inspectWireId);
        clearInspector();
        graph.repaint();
    };

    clearSampleButton.onClick = [this]
    {
        if (inspectNodeId.isEmpty()) return;
        proc.getEngine().clearSampleOnNode (inspectNodeId);
        for (auto& n : proc.getEngine().getNodes())
            if (n.id == inspectNodeId) { showNodeInspector (n); break; }
        graph.repaint();
    };

    graph.onNodeSelected = [this] (const DrumNode& n) { showNodeInspector (n); };
    graph.onWireSelected = [this] (const Wire& w) { showWireInspector (w); };
    graph.onPatchChanged = [this]
    {
        if (inspectNodeId.isNotEmpty())
            for (auto& n : proc.getEngine().getNodes())
                if (n.id == inspectNodeId) { showNodeInspector (n); return; }
        if (inspectWireId.isNotEmpty())
            for (auto& w : proc.getEngine().getWires())
                if (w.id == inspectWireId) { showWireInspector (w); return; }
    };

    syncFromEngine();
    startTimerHz (12);
}

void ChainReactionAudioProcessorEditor::styleButton (juce::TextButton& button, juce::Colour accentColour)
{
    button.setColour (juce::TextButton::buttonColourId, juce::Colour (panel));
    button.setColour (juce::TextButton::textColourOffId, accentColour);
    button.setColour (juce::TextButton::buttonOnColourId, accentColour.withAlpha (0.25f));
    button.setColour (juce::TextButton::textColourOnId, accentColour);
}

void ChainReactionAudioProcessorEditor::styleCombo (juce::ComboBox& box)
{
    box.setColour (juce::ComboBox::backgroundColourId, juce::Colour (panel));
    box.setColour (juce::ComboBox::outlineColourId, juce::Colour (stroke));
    box.setColour (juce::ComboBox::textColourId, juce::Colour (textMain));
    box.setColour (juce::ComboBox::arrowColourId, juce::Colour (textMuted));
}

void ChainReactionAudioProcessorEditor::pushSettings()
{
    if (syncing) return;
    auto s = proc.getEngine().getSettings();
    s.bpm = (float) bpmSlider.getSlider().getValue();
    s.chaos = (float) chaosSlider.getSlider().getValue();
    s.damage = (float) damageSlider.getSlider().getValue();
    s.swing = (float) swingSlider.getSlider().getValue();
    s.fx.dropout = (float) dropoutSlider.getSlider().getValue();
    s.fx.tapeStop = (float) tapeSlider.getSlider().getValue();
    s.fx.reverbThrow = (float) reverbSlider.getSlider().getValue();
    s.fx.halfTime = (float) halfSlider.getSlider().getValue();
    s.locked = lockButton.getToggleState();
    proc.getEngine().setSettings (s);
}

void ChainReactionAudioProcessorEditor::syncFromEngine()
{
    syncing = true;
    auto s = proc.getEngine().getSettings();
    bpmSlider.getSlider().setValue (s.bpm, juce::dontSendNotification);
    chaosSlider.getSlider().setValue (s.chaos, juce::dontSendNotification);
    damageSlider.getSlider().setValue (s.damage, juce::dontSendNotification);
    swingSlider.getSlider().setValue (s.swing, juce::dontSendNotification);
    dropoutSlider.getSlider().setValue (s.fx.dropout, juce::dontSendNotification);
    tapeSlider.getSlider().setValue (s.fx.tapeStop, juce::dontSendNotification);
    reverbSlider.getSlider().setValue (s.fx.reverbThrow, juce::dontSendNotification);
    halfSlider.getSlider().setValue (s.fx.halfTime, juce::dontSendNotification);
    lockButton.setToggleState (s.locked, juce::dontSendNotification);
    lockButton.setButtonText (s.locked ? "Locked" : "Lock");
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");
    syncing = false;
}

void ChainReactionAudioProcessorEditor::clearInspector()
{
    inspectNodeId = {};
    inspectWireId = {};
    inspectorHint.setText ("Select a module or connection", juce::dontSendNotification);
    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider,
                     &decaySlider, &toneSlider, &snapSlider, &colorSlider,
                     &chanceSlider, &delaySlider })
        s->setEnabled (false);
    kindBox.setEnabled (false);
    rollModeBox.setEnabled (false);
    clearSampleButton.setEnabled (false);
}

void ChainReactionAudioProcessorEditor::showNodeInspector (const DrumNode& n)
{
    syncing = true;
    inspectNodeId = n.id;
    inspectWireId = {};
    inspectorHint.setText (n.useSample
                               ? ("Module · " + n.label + " (sample)")
                               : ("Module · " + n.label),
                           juce::dontSendNotification);

    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider,
                     &decaySlider, &toneSlider, &snapSlider, &colorSlider })
        s->setEnabled (true);
    chanceSlider.setEnabled (false);
    delaySlider.setEnabled (false);
    kindBox.setEnabled (true);
    rollModeBox.setEnabled (true);
    clearSampleButton.setEnabled (n.useSample);

    rollSlider.getSlider().setValue (n.rollChance, juce::dontSendNotification);
    gainSlider.getSlider().setValue (n.gain, juce::dontSendNotification);
    pitchSlider.getSlider().setValue (n.pitch, juce::dontSendNotification);
    seedSlider.getSlider().setValue (n.seedEvery, juce::dontSendNotification);
    decaySlider.getSlider().setValue (n.tone.decay, juce::dontSendNotification);
    toneSlider.getSlider().setValue (n.tone.tone, juce::dontSendNotification);
    snapSlider.getSlider().setValue (n.tone.snap, juce::dontSendNotification);
    colorSlider.getSlider().setValue (n.tone.color, juce::dontSendNotification);
    kindBox.setSelectedItemIndex ((int) n.kind, juce::dontSendNotification);
    rollModeBox.setSelectedItemIndex ((int) n.rollMode, juce::dontSendNotification);
    syncing = false;
}

void ChainReactionAudioProcessorEditor::showWireInspector (const Wire& w)
{
    syncing = true;
    inspectWireId = w.id;
    inspectNodeId = {};
    inspectorHint.setText ("Connection · " + w.from + " → " + w.to, juce::dontSendNotification);

    for (auto* s : { &rollSlider, &gainSlider, &pitchSlider, &seedSlider,
                     &decaySlider, &toneSlider, &snapSlider, &colorSlider })
        s->setEnabled (false);
    kindBox.setEnabled (false);
    rollModeBox.setEnabled (false);
    clearSampleButton.setEnabled (false);
    chanceSlider.setEnabled (true);
    delaySlider.setEnabled (true);

    chanceSlider.getSlider().setValue (w.chance, juce::dontSendNotification);
    delaySlider.getSlider().setValue (w.delay, juce::dontSendNotification);
    syncing = false;
}

void ChainReactionAudioProcessorEditor::applyNodeFromUi()
{
    if (syncing || inspectNodeId.isEmpty()) return;
    for (auto n : proc.getEngine().getNodes())
    {
        if (n.id != inspectNodeId) continue;
        n.rollChance = (float) rollSlider.getSlider().getValue();
        n.gain = (float) gainSlider.getSlider().getValue();
        n.pitch = (float) pitchSlider.getSlider().getValue();
        n.seedEvery = (int) seedSlider.getSlider().getValue();
        n.tone.decay = (float) decaySlider.getSlider().getValue();
        n.tone.tone = (float) toneSlider.getSlider().getValue();
        n.tone.snap = (float) snapSlider.getSlider().getValue();
        n.tone.color = (float) colorSlider.getSlider().getValue();
        n.kind = (DrumKind) kindBox.getSelectedItemIndex();
        n.rollMode = (RollMode) juce::jmax (0, rollModeBox.getSelectedItemIndex());
        if (! n.useSample)
            n.label = drumKindName (n.kind);
        proc.getEngine().updateNode (n);
        graph.repaint();
        break;
    }
}

void ChainReactionAudioProcessorEditor::applyWireFromUi()
{
    if (syncing || inspectWireId.isEmpty()) return;
    for (auto w : proc.getEngine().getWires())
    {
        if (w.id != inspectWireId) continue;
        w.chance = (float) chanceSlider.getSlider().getValue();
        w.delay = (int) delaySlider.getSlider().getValue();
        proc.getEngine().updateWire (w);
        graph.repaint();
        break;
    }
}

void ChainReactionAudioProcessorEditor::saveUserPreset()
{
    auto patch = proc.getEngine().getPatch();
    const auto suggest = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                             .getChildFile ("Chain Reaction")
                             .getChildFile (patch.name.isNotEmpty() ? patch.name + ".crpatch" : "My Patch.crpatch");
    suggest.getParentDirectory().createDirectory();

    fileChooser = std::make_unique<juce::FileChooser> ("Save preset", suggest, "*.crpatch");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();
                                  if (file == juce::File{}) return;
                                  if (file.getFileExtension().isEmpty())
                                      file = file.withFileExtension (".crpatch");
                                  if (proc.getEngine().savePatchToFile (file))
                                      inspectorHint.setText ("Saved · " + file.getFileName(), juce::dontSendNotification);
                              });
}

void ChainReactionAudioProcessorEditor::loadUserPreset()
{
    const auto start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                           .getChildFile ("Chain Reaction");
    fileChooser = std::make_unique<juce::FileChooser> ("Load preset", start, "*.crpatch");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto file = fc.getResult();
                                  if (file == juce::File{}) return;
                                  if (proc.getEngine().loadPatchFromFile (file))
                                  {
                                      clearInspector();
                                      syncFromEngine();
                                      graph.repaint();
                                      inspectorHint.setText ("Loaded · " + file.getFileName(), juce::dontSendNotification);
                                  }
                              });
}

void ChainReactionAudioProcessorEditor::timerCallback()
{
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");
}

void ChainReactionAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient grad (juce::Colour (bgTop), 0, 0,
                               juce::Colour (bgBot), 0, (float) getHeight(), false);
    g.setGradientFill (grad);
    g.fillAll();

    // soft vignette wash
    g.setColour (juce::Colour (0x18101820));
    g.fillEllipse (-120.0f, -80.0f, 420.0f, 280.0f);
    g.setColour (juce::Colour (0x14083a28));
    g.fillEllipse ((float) getWidth() - 360.0f, (float) getHeight() - 280.0f, 420.0f, 320.0f);

    g.setColour (juce::Colour (accent));
    g.fillRect (0, 0, getWidth(), 2);

    // bottom machine panel
    auto bottom = getLocalBounds().removeFromBottom (148).reduced (14, 8);
    g.setColour (juce::Colour (panel));
    g.fillRoundedRectangle (bottom.toFloat(), 14.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (bottom.toFloat(), 14.0f, 1.0f);

    // right inspector panel
    auto side = getLocalBounds().reduced (14, 12);
    side.removeFromTop (58);
    side.removeFromBottom (156);
    auto inspect = side.removeFromRight (300);
    g.setColour (juce::Colour (panel));
    g.fillRoundedRectangle (inspect.toFloat(), 14.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (inspect.toFloat(), 14.0f, 1.0f);

    g.setColour (juce::Colour (accentCool));
    g.setFont (juce::FontOptions (10.0f).withStyle ("Bold"));
    g.drawText ("VST3  ·  AU  ·  STANDALONE",
                getWidth() - 200, 14, 186, 16,
                juce::Justification::centredRight);
}

void ChainReactionAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (14);

    auto top = r.removeFromTop (48);
    brandLabel.setBounds (top.removeFromLeft (250).removeFromTop (28));
    subtitleLabel.setBounds (brandLabel.getX(), brandLabel.getBottom() - 2, 240, 18);

    auto tools = top;
    playButton.setBounds (tools.removeFromLeft (72).reduced (3, 8));
    lockButton.setBounds (tools.removeFromLeft (72).reduced (3, 8));
    randomizeButton.setBounds (tools.removeFromLeft (100).reduced (3, 8));
    saveButton.setBounds (tools.removeFromLeft (68).reduced (3, 8));
    loadButton.setBounds (tools.removeFromLeft (68).reduced (3, 8));
    presetBox.setBounds (tools.removeFromLeft (160).reduced (3, 8));
    addKindBox.setBounds (tools.removeFromLeft (130).reduced (3, 8));
    deleteButton.setBounds (tools.removeFromRight (80).reduced (3, 8));

    auto bottom = r.removeFromBottom (148);
    auto bottomInner = bottom.reduced (10, 10);
    auto machineCol = bottomInner.removeFromLeft (bottomInner.getWidth() / 2).reduced (4, 0);
    auto fxCol = bottomInner.reduced (12, 0);

    sectionMachine.setBounds (machineCol.removeFromTop (18));
    sectionFx.setBounds (fxCol.removeFromTop (18));

    auto placeGrid = [] (juce::Rectangle<int> area, std::initializer_list<LabeledSlider*> items, int cols)
    {
        const int rows = ((int) items.size() + cols - 1) / cols;
        const int cellW = area.getWidth() / cols;
        const int cellH = area.getHeight() / juce::jmax (1, rows);
        int i = 0;
        for (auto* item : items)
        {
            const int col = i % cols;
            const int row = i / cols;
            item->setBounds (area.getX() + col * cellW + 4,
                             area.getY() + row * cellH,
                             cellW - 8,
                             juce::jmin (44, cellH - 2));
            ++i;
        }
    };

    placeGrid (machineCol, { &bpmSlider, &chaosSlider, &damageSlider, &swingSlider }, 2);
    placeGrid (fxCol, { &dropoutSlider, &tapeSlider, &reverbSlider, &halfSlider }, 2);

    auto body = r.reduced (0, 6);
    auto inspect = body.removeFromRight (300).reduced (6, 0);
    graph.setBounds (body.reduced (0, 0).withTrimmedRight (8));

    auto ir = inspect.reduced (14, 12);
    inspectorTitle.setBounds (ir.removeFromTop (22));
    inspectorHint.setBounds (ir.removeFromTop (20));
    ir.removeFromTop (6);

    auto comboRow = ir.removeFromTop (28);
    kindBox.setBounds (comboRow.removeFromLeft (comboRow.getWidth() / 2).reduced (0, 2).withTrimmedRight (4));
    rollModeBox.setBounds (comboRow.reduced (0, 2));
    ir.removeFromTop (8);

    auto placeStack = [] (juce::Rectangle<int>& area, LabeledSlider& s, int h = 42)
    {
        s.setBounds (area.removeFromTop (h));
        area.removeFromTop (4);
    };

    placeStack (ir, rollSlider, 40);
    placeStack (ir, gainSlider, 40);
    placeStack (ir, pitchSlider, 40);
    placeStack (ir, seedSlider, 40);

    // Tone shaping in a compact 2×2 grid
    auto toneArea = ir.removeFromTop (88);
    const int tw = toneArea.getWidth() / 2;
    const int th = toneArea.getHeight() / 2;
    decaySlider.setBounds (toneArea.getX(), toneArea.getY(), tw - 4, th - 2);
    toneSlider.setBounds (toneArea.getX() + tw + 2, toneArea.getY(), tw - 4, th - 2);
    snapSlider.setBounds (toneArea.getX(), toneArea.getY() + th, tw - 4, th - 2);
    colorSlider.setBounds (toneArea.getX() + tw + 2, toneArea.getY() + th, tw - 4, th - 2);
    ir.removeFromTop (6);

    placeStack (ir, chanceSlider, 40);
    placeStack (ir, delaySlider, 40);

    clearSampleButton.setBounds (ir.removeFromTop (28).reduced (0, 2));
}
