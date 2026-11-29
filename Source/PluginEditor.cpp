#include "PluginEditor.h"
#include "Presets.h"

namespace
{
constexpr juce::uint32 bgTop = 0xff0b0d12;
constexpr juce::uint32 bgBot = 0xff12151c;
constexpr juce::uint32 panel = 0xff161a24;
constexpr juce::uint32 stroke = 0xff252b3a;
constexpr juce::uint32 textMain = 0xfff2f4f8;
constexpr juce::uint32 textMuted = 0xff8b93a7;
constexpr juce::uint32 accent = 0xff3dff9a;
constexpr juce::uint32 accentWarm = 0xffff6b4a;
constexpr juce::uint32 accentCool = 0xff5ec8ff;

constexpr int inspectorWidth = 350;
constexpr int bottomHeight = 112;
constexpr int rowH = 44;

void setPercent (juce::Slider& s, double lo = 0.0, double hi = 1.0)
{
    s.setRange (lo, hi, 0.01);
    s.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
    s.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
}

void setMs (juce::Slider& s, double lo, double hi, double mid)
{
    s.setRange (lo, hi, 0.1);
    s.setSkewFactorFromMidPoint (mid);
    s.textFromValueFunction = [] (double v)
    {
        if (v >= 1000.0) return juce::String (v / 1000.0, 2) + " s";
        if (v < 10.0)    return juce::String (v, 1) + " ms";
        return juce::String (juce::roundToInt (v)) + " ms";
    };
    s.valueFromTextFunction = [] (const juce::String& t)
    {
        const auto v = t.getDoubleValue();
        return t.containsIgnoreCase ("ms") || ! t.containsIgnoreCase ("s") ? v : v * 1000.0;
    };
}

void setHz (juce::Slider& s)
{
    s.setRange (20.0, 20000.0, 1.0);
    s.setSkewFactorFromMidPoint (1000.0);
    s.textFromValueFunction = [] (double v)
    {
        return v >= 1000.0 ? juce::String (v / 1000.0, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    };
    s.valueFromTextFunction = [] (const juce::String& t)
    {
        const auto v = t.getDoubleValue();
        return t.containsIgnoreCase ("k") ? v * 1000.0 : v;
    };
}

void styleSlider (juce::Slider& slider, juce::Colour thumb, juce::Colour track)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 18);
    slider.setColour (juce::Slider::thumbColourId, thumb);
    slider.setColour (juce::Slider::trackColourId, track);
    slider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0e1118));
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e1118));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (stroke));
}

void setSemis (juce::Slider& s, double lo, double hi)
{
    s.setRange (lo, hi, 0.1);
    s.textFromValueFunction = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st"; };
    s.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
}
}

//==============================================================================
LabeledSlider::LabeledSlider (const juce::String& labelText)
{
    label.setText (labelText, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    label.setFont (juce::FontOptions (11.0f));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    styleSlider (slider, juce::Colour (accent), juce::Colour (0xff2f6b52));
    addAndMakeVisible (slider);
}

void LabeledSlider::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r.removeFromTop (juce::jmin (24, r.getHeight())));
}

void LabeledSlider::setEnabled (bool shouldBeEnabled)
{
    Component::setEnabled (shouldBeEnabled);
    setAlpha (shouldBeEnabled ? 1.0f : 0.35f);
}

LabeledCombo::LabeledCombo (const juce::String& labelText)
{
    label.setText (labelText, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    label.setFont (juce::FontOptions (11.0f));
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    combo.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0e1118));
    combo.setColour (juce::ComboBox::outlineColourId, juce::Colour (stroke));
    combo.setColour (juce::ComboBox::textColourId, juce::Colour (textMain));
    combo.setColour (juce::ComboBox::arrowColourId, juce::Colour (textMuted));
    addAndMakeVisible (combo);
}

void LabeledCombo::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    combo.setBounds (r.removeFromTop (juce::jmin (24, r.getHeight())));
}

void LabeledCombo::setEnabled (bool shouldBeEnabled)
{
    Component::setEnabled (shouldBeEnabled);
    setAlpha (shouldBeEnabled ? 1.0f : 0.35f);
}

SegmentedTabs::SegmentedTabs (const juce::StringArray& names)
{
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i]));
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff222a3a));
        b->setColour (juce::TextButton::textColourOffId, juce::Colour (textMuted));
        b->setColour (juce::TextButton::textColourOnId, juce::Colour (textMain));
        b->setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        b->onClick = [this, i]
        {
            setSelected (i);
            if (onChange) onChange (i);
        };
        addAndMakeVisible (b);
    }
    setSelected (0);
}

void SegmentedTabs::setSelected (int index)
{
    selected = juce::jlimit (0, buttons.size() - 1, index);
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == selected, juce::dontSendNotification);
    repaint();
}

void SegmentedTabs::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff0e1118));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 7.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 7.0f, 1.0f);
}

void SegmentedTabs::resized()
{
    auto r = getLocalBounds().reduced (2);
    const int w = r.getWidth() / juce::jmax (1, buttons.size());
    for (auto* b : buttons)
        b->setBounds (r.removeFromLeft (w));
}

void EnvelopeView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1118));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto plot = r.reduced (10.0f, 12.0f);
    const float a = juce::jmax (0.0f, env.attackMs);
    const float tail = env.sustain > 0.0005f ? env.gateMs + juce::jmax (1.0f, env.releaseMs) : 0.0f;
    const float total = juce::jmax (1.0f, a + env.holdMs + juce::jmax (1.0f, env.decayMs) + tail);

    // Square-law time axis so short attacks stay visible next to long tails.
    juce::Path line, fill;
    constexpr int points = 140;
    for (int k = 0; k <= points; ++k)
    {
        const float xn = (float) k / (float) points;
        bool finished = false;
        const float level = DrumSynth::envelopeLevel (env, total * xn * xn, finished);
        const float x = plot.getX() + xn * plot.getWidth();
        const float y = plot.getBottom() - level * plot.getHeight();
        if (k == 0) { line.startNewSubPath (x, y); fill.startNewSubPath (x, plot.getBottom()); }
        else        line.lineTo (x, y);
        fill.lineTo (x, y);
    }
    fill.lineTo (plot.getRight(), plot.getBottom());
    fill.closeSubPath();

    g.setGradientFill (juce::ColourGradient (juce::Colour (accent).withAlpha (0.28f), 0, plot.getY(),
                                             juce::Colour (accent).withAlpha (0.02f), 0, plot.getBottom(), false));
    g.fillPath (fill);
    g.setColour (juce::Colour (accent));
    g.strokePath (line, juce::PathStrokeType (1.6f));

    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (10.0f));
    const auto lengthText = total >= 1000.0f ? juce::String (total / 1000.0f, 2) + " s" : juce::String (juce::roundToInt (total)) + " ms";
    g.drawText (lengthText, r.reduced (8.0f, 4.0f), juce::Justification::topRight);
    if (std::abs (env.pitchEnvSemis) > 0.05f)
    {
        g.setColour (juce::Colour (accentCool));
        g.drawText ("pitch " + juce::String (env.pitchEnvSemis, 1) + " st", r.reduced (8.0f, 4.0f), juce::Justification::topLeft);
    }
}

//==============================================================================
LockEditor::LockEditor()
{
    const char* names[numRows] = { "Delay send", "Reverb send", "Cutoff", "Pitch", "Decay", "Level" };
    for (int i = 0; i < numRows; ++i)
    {
        auto& row = rows[(size_t) i];
        row.toggle.setButtonText (names[i]);
        row.toggle.setColour (juce::ToggleButton::textColourId, juce::Colour (textMain));
        row.toggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (accentWarm));
        row.toggle.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (textMuted));
        row.toggle.onClick = [this]
        {
            refreshEnablement();
            if (onChange) onChange();
        };
        styleSlider (row.slider, juce::Colour (accentWarm), juce::Colour (0xff6b3426));
        row.slider.onValueChange = [this] { if (onChange) onChange(); };
        addAndMakeVisible (row.toggle);
        addAndMakeVisible (row.slider);
    }

    setPercent (rows[0].slider);
    setPercent (rows[1].slider);
    setHz (rows[2].slider);
    setSemis (rows[3].slider, -24.0, 24.0);
    auto& decay = rows[4].slider;
    decay.setRange (0.25, 4.0, 0.01);
    decay.setSkewFactorFromMidPoint (1.0);
    decay.textFromValueFunction = [] (double v) { return ui ("×") + juce::String (v, 2); };
    decay.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
    setPercent (rows[5].slider, 0.0, 1.5);
    for (auto& row : rows)
        row.slider.updateText();
    refreshEnablement();
}

void LockEditor::setLocks (const LockSet& l)
{
    const auto n = juce::dontSendNotification;
    rows[0].toggle.setToggleState (l.delayOn, n);  rows[0].slider.setValue (l.delaySend, n);
    rows[1].toggle.setToggleState (l.reverbOn, n); rows[1].slider.setValue (l.reverbSend, n);
    rows[2].toggle.setToggleState (l.filterOn, n); rows[2].slider.setValue (l.cutoffHz, n);
    rows[3].toggle.setToggleState (l.pitchOn, n);  rows[3].slider.setValue (l.pitchSemis, n);
    rows[4].toggle.setToggleState (l.decayOn, n);  rows[4].slider.setValue (l.decayScale, n);
    rows[5].toggle.setToggleState (l.levelOn, n);  rows[5].slider.setValue (l.level, n);
    refreshEnablement();
}

LockSet LockEditor::getLocks() const
{
    LockSet l;
    l.delayOn = rows[0].toggle.getToggleState();  l.delaySend = (float) rows[0].slider.getValue();
    l.reverbOn = rows[1].toggle.getToggleState(); l.reverbSend = (float) rows[1].slider.getValue();
    l.filterOn = rows[2].toggle.getToggleState(); l.cutoffHz = (float) rows[2].slider.getValue();
    l.pitchOn = rows[3].toggle.getToggleState();  l.pitchSemis = (float) rows[3].slider.getValue();
    l.decayOn = rows[4].toggle.getToggleState();  l.decayScale = (float) rows[4].slider.getValue();
    l.levelOn = rows[5].toggle.getToggleState();  l.level = (float) rows[5].slider.getValue();
    return l;
}

void LockEditor::refreshEnablement()
{
    for (auto& row : rows)
        row.slider.setAlpha (row.toggle.getToggleState() ? 1.0f : 0.35f);
}

void LockEditor::resized()
{
    auto r = getLocalBounds();
    for (auto& row : rows)
    {
        auto line = r.removeFromTop (rowHeight - 4);
        r.removeFromTop (4);
        row.toggle.setBounds (line.removeFromLeft (128));
        row.slider.setBounds (line.withSizeKeepingCentre (line.getWidth(), 22));
    }
}

void StepStrip::setState (int selectedStep, const std::array<bool, lockSteps>& locked)
{
    selected = selectedStep;
    hasLock = locked;
    repaint();
}

void StepStrip::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / (float) lockSteps;
    g.setFont (juce::FontOptions (9.0f).withStyle ("Bold"));
    for (int i = 0; i < lockSteps; ++i)
    {
        auto cell = juce::Rectangle<float> ((float) i * w, 0.0f, w, (float) getHeight()).reduced (1.5f, 0.0f);
        const bool on = hasLock[(size_t) i];
        g.setColour (on ? juce::Colour (accentWarm).withAlpha (0.35f)
                        : juce::Colour (i % 4 == 0 ? 0xff1d2331 : 0xff11151d));
        g.fillRoundedRectangle (cell, 4.0f);
        if (i == selected)
        {
            g.setColour (juce::Colour (accent));
            g.drawRoundedRectangle (cell.reduced (0.5f), 4.0f, 1.5f);
        }
        g.setColour (on ? juce::Colour (textMain) : juce::Colour (textMuted));
        g.drawText (juce::String (i + 1), cell, juce::Justification::centred);
    }
}

void StepStrip::mouseDown (const juce::MouseEvent& e)
{
    const int step = juce::jlimit (0, lockSteps - 1, (int) ((float) e.x / ((float) getWidth() / (float) lockSteps)));
    if (onSelect) onSelect (step);
}

//==============================================================================
ChainReactionAudioProcessorEditor::ChainReactionAudioProcessorEditor (ChainReactionAudioProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      graph (p.getEngine())
{
    // Text drawn straight into Graphics resolves fonts through the default LookAndFeel.
    ++lookAndFeel->openEditors;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel.getObject());
    juce::Typeface::clearTypefaceCache();
    setLookAndFeel (&lookAndFeel.getObject());

    brandLabel.setText ("CHAIN REACTION", juce::dontSendNotification);
    brandLabel.setFont (juce::FontOptions (24.0f).withStyle ("Bold"));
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

    inspectorTitle.setText ("Inspector", juce::dontSendNotification);
    inspectorTitle.setFont (juce::FontOptions (14.0f).withStyle ("Bold"));
    inspectorTitle.setColour (juce::Label::textColourId, juce::Colour (textMain));
    addAndMakeVisible (inspectorTitle);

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
    styleButton (loadSampleButton, juce::Colour (accentCool));
    styleButton (clearSampleButton, juce::Colour (textMuted));
    styleButton (resetEnvButton, juce::Colour (textMuted));
    for (auto* b : { &playButton, &lockButton, &randomizeButton, &saveButton, &loadButton, &deleteButton })
        addAndMakeVisible (*b);

    reverseToggle.setColour (juce::ToggleButton::textColourId, juce::Colour (textMain));
    reverseToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (accent));

    styleCombo (presetBox);
    styleCombo (addKindBox);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (addKindBox);

    // ---- header actions ----
    playButton.onClick = [this]
    {
        auto& eng = proc.getEngine();
        const bool next = ! eng.isPlaying();
        eng.setPlaying (next);
        playButton.setButtonText (next ? "Stop" : "Play");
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
        refreshInspectorFromEngine();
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
    addKindBox.onChange = [this]
    {
        const int idx = addKindBox.getSelectedItemIndex();
        if (idx < 0) return;
        const auto spot = graph.findFreeSpot();
        const auto id = proc.getEngine().addNode ((DrumKind) idx, spot.x, spot.y);
        addKindBox.setSelectedId (0, juce::dontSendNotification);
        graph.selectNode (id);
        for (auto& n : proc.getEngine().getNodes())
            if (n.id == id) { showNodeInspector (n); break; }
        graph.repaint();
    };

    deleteButton.onClick = [this]
    {
        if (inspectNodeId.isNotEmpty())
            proc.getEngine().removeNode (inspectNodeId);
        else if (inspectWireId.isNotEmpty())
            proc.getEngine().removeWire (inspectWireId);
        clearInspector();
        graph.repaint();
    };

    // ---- global controls ----
    bpmSlider.getSlider().setRange (60.0, 240.0, 0.1);
    bpmSlider.getSlider().setTextValueSuffix (" bpm");
    setPercent (chaosSlider.getSlider());
    auto& swing = swingSlider.getSlider();
    swing.setRange (0.0, 1.0, 0.01);
    swing.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (50.0 + v * 25.0)) + " %"; };
    swing.valueFromTextFunction = [] (const juce::String& t) { return (t.getDoubleValue() - 50.0) / 25.0; };
    swingGridCombo.getCombo().addItemList ({ "16ths", "8ths" }, 1);
    setPercent (dropoutSlider.getSlider(), 0.0, 0.5);
    setPercent (tapeSlider.getSlider(), 0.0, 0.4);
    setPercent (throwSlider.getSlider(), 0.0, 0.5);
    setPercent (halfSlider.getSlider(), 0.0, 0.4);

    delayTimeCombo.getCombo().addItemList (delayDivisionNames(), 1);
    setPercent (delayFeedbackSlider.getSlider(), 0.0, 0.95);
    setPercent (delayToneSlider.getSlider());
    setPercent (delayMixSlider.getSlider());
    setPercent (reverbSizeSlider.getSlider());
    setPercent (reverbDampSlider.getSlider());
    setPercent (reverbWidthSlider.getSlider());
    setPercent (reverbMixSlider.getSlider());

    auto& mf = masterFilterSlider.getSlider();
    mf.setRange (-1.0, 1.0, 0.01);
    mf.setDoubleClickReturnValue (true, 0.0);
    mf.textFromValueFunction = [] (double v)
    {
        if (std::abs (v) <= 0.02) return juce::String ("Off");
        return juce::String (v < 0 ? "LP " : "HP ") + juce::String (juce::roundToInt (std::abs (v) * 100.0)) + " %";
    };
    mf.valueFromTextFunction = [] (const juce::String& t)
    {
        const auto v = t.getDoubleValue() / 100.0;
        return t.containsIgnoreCase ("LP") ? -v : v;
    };
    setPercent (damageSlider.getSlider());
    setPercent (glueSlider.getSlider());
    auto& out = outputSlider.getSlider();
    out.setRange (0.0, 1.0, 0.01);
    out.textFromValueFunction = [] (double v)
    {
        return v <= 0.001 ? juce::String ("-inf dB") : juce::String (juce::Decibels::gainToDecibels (v * 1.25), 1) + " dB";
    };
    out.valueFromTextFunction = [] (const juce::String& t) { return juce::Decibels::decibelsToGain (t.getDoubleValue()) / 1.25; };

    for (auto* s : { &bpmSlider, &chaosSlider, &swingSlider,
                     &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider,
                     &delayFeedbackSlider, &delayToneSlider, &delayMixSlider,
                     &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider,
                     &masterFilterSlider, &damageSlider, &glueSlider, &outputSlider })
    {
        addChildComponent (*s);
        s->getSlider().onValueChange = [this] { pushSettings(); };
    }
    addChildComponent (delayTimeCombo);
    delayTimeCombo.getCombo().onChange = [this] { pushSettings(); };
    for (auto* s : { &bpmSlider, &chaosSlider, &swingSlider })
        s->setVisible (true);
    addAndMakeVisible (swingGridCombo);
    swingGridCombo.getCombo().onChange = [this] { pushSettings(); };

    addAndMakeVisible (globalTabs);
    globalTabs.onChange = [this] (int) { updateBottomVisibility(); };

    // ---- module inspector ----
    addChildComponent (moduleTabs);
    moduleTabs.onChange = [this] (int) { updateInspectorVisibility(); resized(); };

    for (int i = 0; i < (int) DrumKind::count; ++i)
        kindCombo.getCombo().addItem (drumKindName ((DrumKind) i), i + 1);
    rollModeCombo.getCombo().addItemList ({ "Off", "Roll", "Burst", "Stutter", "Speed up", "Slow down" }, 1);

    setPercent (gainSlider.getSlider());
    setSemis (pitchSlider.getSlider(), -24.0, 24.0);
    pitchSlider.getSlider().setDoubleClickReturnValue (true, 0.0);
    setPercent (rollSlider.getSlider());
    seedSlider.getSlider().setRange (0.0, 32.0, 1.0);
    seedSlider.getSlider().textFromValueFunction = [] (double v) { return v < 0.5 ? juce::String ("Off") : juce::String ((int) v); };
    setPercent (toneSlider.getSlider());
    setPercent (snapSlider.getSlider());
    setPercent (colorSlider.getSlider());
    setPercent (sampleStartSlider.getSlider(), 0.0, 0.95);

    setMs (attackSlider.getSlider(), 0.0, 500.0, 20.0);
    setMs (holdSlider.getSlider(), 0.0, 500.0, 40.0);
    setMs (decaySlider.getSlider(), 5.0, 4000.0, 300.0);
    setPercent (sustainSlider.getSlider());
    setMs (gateSlider.getSlider(), 0.0, 4000.0, 400.0);
    setMs (releaseSlider.getSlider(), 5.0, 3000.0, 150.0);
    setPercent (curveSlider.getSlider());
    setSemis (pitchEnvSlider.getSlider(), -24.0, 48.0);
    pitchEnvSlider.getSlider().setDoubleClickReturnValue (true, 0.0);
    setMs (pitchEnvTimeSlider.getSlider(), 2.0, 500.0, 40.0);

    filterTypeCombo.getCombo().addItemList ({ "Off", "Low-pass", "High-pass", "Band-pass" }, 1);
    setHz (cutoffSlider.getSlider());
    setPercent (resonanceSlider.getSlider());
    setPercent (driveSlider.getSlider());
    setPercent (crushSlider.getSlider());
    auto& pan = panSlider.getSlider();
    pan.setRange (-1.0, 1.0, 0.01);
    pan.setDoubleClickReturnValue (true, 0.0);
    pan.textFromValueFunction = [] (double v)
    {
        if (std::abs (v) < 0.01) return juce::String ("C");
        return juce::String (v < 0 ? "L " : "R ") + juce::String (juce::roundToInt (std::abs (v) * 100.0));
    };
    pan.valueFromTextFunction = [] (const juce::String& t)
    {
        const auto v = t.retainCharacters ("0123456789.").getDoubleValue() / 100.0;
        return t.containsIgnoreCase ("L") ? -v : v;
    };
    setPercent (delaySendSlider.getSlider());
    setPercent (reverbSendSlider.getSlider());

    setPercent (ghostChanceSlider.getSlider());
    setPercent (ghostLevelSlider.getSlider(), 0.05, 1.0);
    setPercent (flamChanceSlider.getSlider());
    setMs (flamGapSlider.getSlider(), 5.0, 80.0, 25.0);
    auto& pd = pitchDriftSlider.getSlider();
    pd.setRange (0.0, 12.0, 0.05);
    pd.setSkewFactorFromMidPoint (1.5);
    pd.textFromValueFunction = [] (double v) { return v < 0.01 ? juce::String ("Off") : ui ("±") + juce::String (v, 2) + " st"; };
    pd.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
    setPercent (velocityDriftSlider.getSlider());
    setPercent (chanceDriftSlider.getSlider());
    auto& rate = driftRateSlider.getSlider();
    rate.setRange (0.0, 1.0, 0.01);
    rate.textFromValueFunction = [] (double v)
    {
        const double steps = 128.0 * std::pow (1.0 / 32.0, v);
        return steps >= 16.0 ? juce::String (steps / 16.0, 1) + " bar" : juce::String (steps / 4.0, 1) + " beat";
    };
    rate.valueFromTextFunction = [] (const juce::String& t)
    {
        const double steps = t.getDoubleValue() * (t.containsIgnoreCase ("bar") ? 16.0 : 4.0);
        return std::log (juce::jmax (1.0, steps) / 128.0) / std::log (1.0 / 32.0);
    };

    feelHint.setText ("Ghosts play softer and shorter. A flam adds a quiet grace hit just before the main one. "
                      "Drift slowly wanders pitch, velocity and this module's outgoing connection odds.",
                      juce::dontSendNotification);
    stepLockHint.setJustificationType (juce::Justification::centredLeft);
    wireLockHint.setText ("Hits arriving through this connection use:", juce::dontSendNotification);
    for (auto* l : { &feelHint, &stepLockHint, &wireLockHint })
    {
        l->setFont (juce::FontOptions (11.0f));
        l->setColour (juce::Label::textColourId, juce::Colour (textMuted));
        l->setJustificationType (juce::Justification::topLeft);
        l->setMinimumHorizontalScale (1.0f);
        addChildComponent (*l);
    }

    for (auto* s : { &gainSlider, &pitchSlider, &rollSlider, &seedSlider, &toneSlider, &snapSlider, &colorSlider,
                     &sampleStartSlider, &attackSlider, &holdSlider, &decaySlider, &sustainSlider, &gateSlider,
                     &releaseSlider, &curveSlider, &pitchEnvSlider, &pitchEnvTimeSlider, &cutoffSlider,
                     &resonanceSlider, &driveSlider, &crushSlider, &panSlider, &delaySendSlider, &reverbSendSlider,
                     &ghostChanceSlider, &ghostLevelSlider, &flamChanceSlider, &flamGapSlider,
                     &pitchDriftSlider, &velocityDriftSlider, &chanceDriftSlider, &driftRateSlider })
    {
        addChildComponent (*s);
        s->getSlider().onValueChange = [this] { applyNodeFromUi(); };
    }
    for (auto* c : { &kindCombo, &rollModeCombo, &filterTypeCombo })
    {
        addChildComponent (*c);
        c->getCombo().onChange = [this] { applyNodeFromUi(); };
    }
    addChildComponent (envView);
    addChildComponent (reverseToggle);
    reverseToggle.onClick = [this] { applyNodeFromUi(); };
    addChildComponent (loadSampleButton);
    loadSampleButton.onClick = [this] { loadSampleIntoSelected(); };
    addChildComponent (clearSampleButton);
    clearSampleButton.onClick = [this]
    {
        if (inspectNodeId.isEmpty()) return;
        proc.getEngine().clearSampleOnNode (inspectNodeId);
        refreshInspectorFromEngine();
        graph.repaint();
    };
    addChildComponent (resetEnvButton);
    resetEnvButton.onClick = [this]
    {
        if (inspectNodeId.isEmpty()) return;
        for (auto n : proc.getEngine().getNodes())
        {
            if (n.id != inspectNodeId) continue;
            n.env = defaultEnvelopeFor (n.useSample ? DrumKind::sample : n.kind);
            proc.getEngine().updateNode (n);
            showNodeInspector (n);
            break;
        }
    };

    // ---- wire inspector ----
    setPercent (chanceSlider.getSlider(), 0.05, 1.0);
    wireDelaySlider.getSlider().setRange (1.0, 8.0, 1.0);
    for (auto* s : { &chanceSlider, &wireDelaySlider })
    {
        addChildComponent (*s);
        s->getSlider().onValueChange = [this] { applyWireFromUi(); };
    }
    addChildComponent (wireLockEditor);
    wireLockEditor.onChange = [this] { applyWireFromUi(); };
    styleButton (clearWireLocksButton, juce::Colour (textMuted));
    addChildComponent (clearWireLocksButton);
    clearWireLocksButton.onClick = [this]
    {
        wireLockEditor.setLocks ({});
        applyWireFromUi();
    };

    addChildComponent (stepStrip);
    stepStrip.onSelect = [this] (int step)
    {
        lockStep = step;
        refreshInspectorFromEngine();
    };
    addChildComponent (stepLockEditor);
    stepLockEditor.onChange = [this] { applyStepLockFromUi(); };
    styleButton (clearStepLockButton, juce::Colour (textMuted));
    styleButton (clearAllStepLocksButton, juce::Colour (accentWarm));
    addChildComponent (clearStepLockButton);
    addChildComponent (clearAllStepLocksButton);
    clearStepLockButton.onClick = [this]
    {
        stepLockEditor.setLocks ({});
        applyStepLockFromUi();
    };
    clearAllStepLocksButton.onClick = [this]
    {
        for (auto n : proc.getEngine().getNodes())
        {
            if (n.id != inspectNodeId) continue;
            n.stepLocks = {};
            proc.getEngine().updateNode (n);
            showNodeInspector (n);
            graph.repaint();
            break;
        }
    };

    // Custom text formatters only apply on the next value change, so refresh every box once.
    for (auto* child : getChildren())
        if (auto* ls = dynamic_cast<LabeledSlider*> (child))
            ls->getSlider().updateText();

    graph.onNodeSelected = [this] (const DrumNode& n) { showNodeInspector (n); };
    graph.onWireSelected = [this] (const Wire& w) { showWireInspector (w); };
    graph.onPatchChanged = [this] { refreshInspectorFromEngine(); };

    setSize (1220, 800);
    setResizable (true, true);
    setResizeLimits (1080, 720, 1900, 1300);

    syncFromEngine();
    clearInspector();
    updateBottomVisibility();
    startTimerHz (12);
}

ChainReactionAudioProcessorEditor::~ChainReactionAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
    if (--lookAndFeel->openEditors == 0)
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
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

//==============================================================================
void ChainReactionAudioProcessorEditor::pushSettings()
{
    if (syncing) return;
    auto s = proc.getEngine().getSettings();
    s.bpm = (float) bpmSlider.getSlider().getValue();
    s.chaos = (float) chaosSlider.getSlider().getValue();
    s.swing = (float) swingSlider.getSlider().getValue();
    s.swingGrid = juce::jmax (0, swingGridCombo.getCombo().getSelectedItemIndex());
    s.damage = (float) damageSlider.getSlider().getValue();
    s.fx.dropout = (float) dropoutSlider.getSlider().getValue();
    s.fx.tapeStop = (float) tapeSlider.getSlider().getValue();
    s.fx.reverbThrow = (float) throwSlider.getSlider().getValue();
    s.fx.halfTime = (float) halfSlider.getSlider().getValue();

    auto& m = s.master;
    m.delayDivision = juce::jmax (0, delayTimeCombo.getCombo().getSelectedItemIndex());
    m.delayFeedback = (float) delayFeedbackSlider.getSlider().getValue();
    m.delayTone = (float) delayToneSlider.getSlider().getValue();
    m.delayMix = (float) delayMixSlider.getSlider().getValue();
    m.reverbSize = (float) reverbSizeSlider.getSlider().getValue();
    m.reverbDamping = (float) reverbDampSlider.getSlider().getValue();
    m.reverbWidth = (float) reverbWidthSlider.getSlider().getValue();
    m.reverbMix = (float) reverbMixSlider.getSlider().getValue();
    m.filter = (float) masterFilterSlider.getSlider().getValue();
    m.glue = (float) glueSlider.getSlider().getValue();
    m.output = (float) outputSlider.getSlider().getValue();

    s.locked = lockButton.getToggleState();
    proc.getEngine().setSettings (s);
}

void ChainReactionAudioProcessorEditor::syncFromEngine()
{
    syncing = true;
    const auto s = proc.getEngine().getSettings();
    const auto n = juce::dontSendNotification;
    bpmSlider.getSlider().setValue (s.bpm, n);
    chaosSlider.getSlider().setValue (s.chaos, n);
    swingSlider.getSlider().setValue (s.swing, n);
    swingGridCombo.getCombo().setSelectedItemIndex (s.swingGrid, n);
    damageSlider.getSlider().setValue (s.damage, n);
    dropoutSlider.getSlider().setValue (s.fx.dropout, n);
    tapeSlider.getSlider().setValue (s.fx.tapeStop, n);
    throwSlider.getSlider().setValue (s.fx.reverbThrow, n);
    halfSlider.getSlider().setValue (s.fx.halfTime, n);

    const auto& m = s.master;
    delayTimeCombo.getCombo().setSelectedItemIndex (m.delayDivision, n);
    delayFeedbackSlider.getSlider().setValue (m.delayFeedback, n);
    delayToneSlider.getSlider().setValue (m.delayTone, n);
    delayMixSlider.getSlider().setValue (m.delayMix, n);
    reverbSizeSlider.getSlider().setValue (m.reverbSize, n);
    reverbDampSlider.getSlider().setValue (m.reverbDamping, n);
    reverbWidthSlider.getSlider().setValue (m.reverbWidth, n);
    reverbMixSlider.getSlider().setValue (m.reverbMix, n);
    masterFilterSlider.getSlider().setValue (m.filter, n);
    glueSlider.getSlider().setValue (m.glue, n);
    outputSlider.getSlider().setValue (m.output, n);

    lockButton.setToggleState (s.locked, n);
    lockButton.setButtonText (s.locked ? "Locked" : "Lock");
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");
    syncing = false;
}

//==============================================================================
void ChainReactionAudioProcessorEditor::clearInspector()
{
    inspectNodeId = {};
    inspectWireId = {};
    graph.clearSelection();
    inspectorHint.setText ("Select a module or a connection.", juce::dontSendNotification);
    updateInspectorVisibility();
    resized();
}

void ChainReactionAudioProcessorEditor::refreshInspectorFromEngine()
{
    if (inspectNodeId.isNotEmpty())
    {
        for (auto& n : proc.getEngine().getNodes())
            if (n.id == inspectNodeId) { showNodeInspector (n); return; }
        clearInspector();
    }
    else if (inspectWireId.isNotEmpty())
    {
        for (auto& w : proc.getEngine().getWires())
            if (w.id == inspectWireId) { showWireInspector (w); return; }
        clearInspector();
    }
}

void ChainReactionAudioProcessorEditor::showNodeInspector (const DrumNode& node)
{
    syncing = true;
    const bool changedTarget = inspectNodeId != node.id;
    inspectNodeId = node.id;
    inspectWireId = {};

    juce::String hint = ui ("Module · ") + node.label;
    if (node.kind == DrumKind::sample && ! node.useSample)
        hint = ui ("Sample module · drop audio on it or click Load sample");
    else if (node.useSample)
        hint = ui ("Sample · ") + node.sampleName;
    inspectorHint.setText (hint, juce::dontSendNotification);

    const auto n = juce::dontSendNotification;
    kindCombo.getCombo().setSelectedItemIndex ((int) node.kind, n);
    rollModeCombo.getCombo().setSelectedItemIndex ((int) node.rollMode, n);
    gainSlider.getSlider().setValue (node.gain, n);
    pitchSlider.getSlider().setValue (node.pitch, n);
    rollSlider.getSlider().setValue (node.rollChance, n);
    seedSlider.getSlider().setValue (node.seedEvery, n);
    toneSlider.getSlider().setValue (node.tone.tone, n);
    snapSlider.getSlider().setValue (node.tone.snap, n);
    colorSlider.getSlider().setValue (node.tone.color, n);
    sampleStartSlider.getSlider().setValue (node.sampleStart, n);
    reverseToggle.setToggleState (node.sampleReverse, n);

    attackSlider.getSlider().setValue (node.env.attackMs, n);
    holdSlider.getSlider().setValue (node.env.holdMs, n);
    decaySlider.getSlider().setValue (node.env.decayMs, n);
    sustainSlider.getSlider().setValue (node.env.sustain, n);
    gateSlider.getSlider().setValue (node.env.gateMs, n);
    releaseSlider.getSlider().setValue (node.env.releaseMs, n);
    curveSlider.getSlider().setValue (node.env.curve, n);
    pitchEnvSlider.getSlider().setValue (node.env.pitchEnvSemis, n);
    pitchEnvTimeSlider.getSlider().setValue (node.env.pitchEnvMs, n);
    envView.setEnvelope (node.env);

    filterTypeCombo.getCombo().setSelectedItemIndex ((int) node.fx.filterType, n);
    cutoffSlider.getSlider().setValue (node.fx.cutoffHz, n);
    resonanceSlider.getSlider().setValue (node.fx.resonance, n);
    driveSlider.getSlider().setValue (node.fx.drive, n);
    crushSlider.getSlider().setValue (node.fx.crush, n);
    panSlider.getSlider().setValue (node.fx.pan, n);
    delaySendSlider.getSlider().setValue (node.fx.delaySend, n);
    reverbSendSlider.getSlider().setValue (node.fx.reverbSend, n);

    ghostChanceSlider.getSlider().setValue (node.ghostChance, n);
    ghostLevelSlider.getSlider().setValue (node.ghostLevel, n);
    flamChanceSlider.getSlider().setValue (node.flamChance, n);
    flamGapSlider.getSlider().setValue (node.flamMs, n);
    pitchDriftSlider.getSlider().setValue (node.pitchDrift, n);
    velocityDriftSlider.getSlider().setValue (node.velocityDrift, n);
    chanceDriftSlider.getSlider().setValue (node.chanceDrift, n);
    driftRateSlider.getSlider().setValue (node.driftRate, n);
    ghostLevelSlider.setEnabled (node.ghostChance > 0.001f);
    flamGapSlider.setEnabled (node.flamChance > 0.001f);

    stepLockEditor.setLocks (node.stepLocks[(size_t) lockStep]);
    refreshStepStrip (node);

    sampleStartSlider.setEnabled (node.useSample);
    reverseToggle.setEnabled (node.useSample);
    clearSampleButton.setEnabled (node.useSample);
    toneSlider.setEnabled (! node.useSample);
    const bool filterOn = node.fx.filterType != FilterType::off;
    cutoffSlider.setEnabled (filterOn);
    resonanceSlider.setEnabled (filterOn);
    syncing = false;

    if (changedTarget)
    {
        updateInspectorVisibility();
        resized();
    }
}

void ChainReactionAudioProcessorEditor::showWireInspector (const Wire& w)
{
    syncing = true;
    const bool changedTarget = inspectWireId != w.id;
    inspectWireId = w.id;
    inspectNodeId = {};

    juce::String fromLabel = w.from, toLabel = w.to;
    for (auto& n : proc.getEngine().getNodes())
    {
        if (n.id == w.from) fromLabel = n.label;
        if (n.id == w.to)   toLabel = n.label;
    }
    inspectorHint.setText (ui ("Connection · ") + fromLabel + ui (" → ") + toLabel, juce::dontSendNotification);
    chanceSlider.getSlider().setValue (w.chance, juce::dontSendNotification);
    wireDelaySlider.getSlider().setValue (w.delay, juce::dontSendNotification);
    wireLockEditor.setLocks (w.locks);
    syncing = false;

    if (changedTarget)
    {
        updateInspectorVisibility();
        resized();
    }
}

void ChainReactionAudioProcessorEditor::applyNodeFromUi()
{
    if (syncing || inspectNodeId.isEmpty()) return;
    for (auto n : proc.getEngine().getNodes())
    {
        if (n.id != inspectNodeId) continue;

        const auto newKind = (DrumKind) juce::jmax (0, kindCombo.getCombo().getSelectedItemIndex());
        const bool kindChanged = newKind != n.kind;
        const auto newFilter = (FilterType) juce::jmax (0, filterTypeCombo.getCombo().getSelectedItemIndex());
        const bool filterChanged = newFilter != n.fx.filterType;

        n.kind = newKind;
        n.rollMode = (RollMode) juce::jmax (0, rollModeCombo.getCombo().getSelectedItemIndex());
        n.gain = (float) gainSlider.getSlider().getValue();
        n.pitch = (float) pitchSlider.getSlider().getValue();
        n.rollChance = (float) rollSlider.getSlider().getValue();
        n.seedEvery = (int) seedSlider.getSlider().getValue();
        n.tone.tone = (float) toneSlider.getSlider().getValue();
        n.tone.snap = (float) snapSlider.getSlider().getValue();
        n.tone.color = (float) colorSlider.getSlider().getValue();
        n.sampleStart = (float) sampleStartSlider.getSlider().getValue();
        n.sampleReverse = reverseToggle.getToggleState();

        n.env.attackMs = (float) attackSlider.getSlider().getValue();
        n.env.holdMs = (float) holdSlider.getSlider().getValue();
        n.env.decayMs = (float) decaySlider.getSlider().getValue();
        n.env.sustain = (float) sustainSlider.getSlider().getValue();
        n.env.gateMs = (float) gateSlider.getSlider().getValue();
        n.env.releaseMs = (float) releaseSlider.getSlider().getValue();
        n.env.curve = (float) curveSlider.getSlider().getValue();
        n.env.pitchEnvSemis = (float) pitchEnvSlider.getSlider().getValue();
        n.env.pitchEnvMs = (float) pitchEnvTimeSlider.getSlider().getValue();

        n.fx.filterType = newFilter;
        n.fx.cutoffHz = (float) cutoffSlider.getSlider().getValue();
        n.fx.resonance = (float) resonanceSlider.getSlider().getValue();
        n.fx.drive = (float) driveSlider.getSlider().getValue();
        n.fx.crush = (float) crushSlider.getSlider().getValue();
        n.fx.pan = (float) panSlider.getSlider().getValue();
        n.fx.delaySend = (float) delaySendSlider.getSlider().getValue();
        n.fx.reverbSend = (float) reverbSendSlider.getSlider().getValue();

        n.ghostChance = (float) ghostChanceSlider.getSlider().getValue();
        n.ghostLevel = (float) ghostLevelSlider.getSlider().getValue();
        n.flamChance = (float) flamChanceSlider.getSlider().getValue();
        n.flamMs = (float) flamGapSlider.getSlider().getValue();
        n.pitchDrift = (float) pitchDriftSlider.getSlider().getValue();
        n.velocityDrift = (float) velocityDriftSlider.getSlider().getValue();
        n.chanceDrift = (float) chanceDriftSlider.getSlider().getValue();
        n.driftRate = (float) driftRateSlider.getSlider().getValue();
        ghostLevelSlider.setEnabled (n.ghostChance > 0.001f);
        flamGapSlider.setEnabled (n.flamChance > 0.001f);

        if (kindChanged && ! n.useSample)
        {
            n.env = defaultEnvelopeFor (n.kind);
            n.label = drumKindName (n.kind);
        }

        proc.getEngine().updateNode (n);
        envView.setEnvelope (n.env);
        if (kindChanged || filterChanged)
            showNodeInspector (n);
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
        w.delay = (int) wireDelaySlider.getSlider().getValue();
        w.locks = wireLockEditor.getLocks();
        proc.getEngine().updateWire (w);
        graph.repaint();
        break;
    }
}

void ChainReactionAudioProcessorEditor::applyStepLockFromUi()
{
    if (syncing || inspectNodeId.isEmpty()) return;
    for (auto n : proc.getEngine().getNodes())
    {
        if (n.id != inspectNodeId) continue;
        n.stepLocks[(size_t) lockStep] = stepLockEditor.getLocks();
        proc.getEngine().updateNode (n);
        refreshStepStrip (n);
        graph.repaint();
        break;
    }
}

void ChainReactionAudioProcessorEditor::refreshStepStrip (const DrumNode& n)
{
    std::array<bool, lockSteps> locked {};
    int count = 0;
    for (int i = 0; i < lockSteps; ++i)
    {
        locked[(size_t) i] = n.stepLocks[(size_t) i].any();
        count += locked[(size_t) i] ? 1 : 0;
    }
    stepStrip.setState (lockStep, locked);
    const int beat = lockStep / 4 + 1, sixteenth = lockStep % 4 + 1;
    stepLockHint.setText ("Step " + juce::String (lockStep + 1) + " (beat " + juce::String (beat) + "."
                              + juce::String (sixteenth) + ui (") · ") + juce::String (count) + " of 16 locked",
                          juce::dontSendNotification);
}

void ChainReactionAudioProcessorEditor::loadSampleIntoSelected()
{
    if (inspectNodeId.isEmpty()) return;
    const auto target = inspectNodeId;
    fileChooser = std::make_unique<juce::FileChooser> ("Load sample",
                                                       juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.ogg");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, target] (const juce::FileChooser& fc)
                              {
                                  const auto file = fc.getResult();
                                  if (file == juce::File{}) return;
                                  if (proc.getEngine().loadSampleOntoNode (target, file))
                                  {
                                      refreshInspectorFromEngine();
                                      graph.repaint();
                                  }
                                  else
                                  {
                                      inspectorHint.setText ("Couldn't read " + file.getFileName(), juce::dontSendNotification);
                                  }
                              });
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
                                      inspectorHint.setText (ui ("Saved · ") + file.getFileName(), juce::dontSendNotification);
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
                                      inspectorHint.setText (ui ("Loaded · ") + file.getFileName(), juce::dontSendNotification);
                                  }
                              });
}

//==============================================================================
void ChainReactionAudioProcessorEditor::updateInspectorVisibility()
{
    const bool node = inspectNodeId.isNotEmpty();
    const bool wire = inspectWireId.isNotEmpty();
    const int tab = moduleTabs.getSelected();

    moduleTabs.setVisible (node);

    const std::vector<juce::Component*> sound { &kindCombo, &rollModeCombo, &gainSlider, &pitchSlider, &rollSlider,
                                                &seedSlider, &toneSlider, &snapSlider, &colorSlider, &sampleStartSlider,
                                                &reverseToggle, &loadSampleButton, &clearSampleButton };
    const std::vector<juce::Component*> envelope { &envView, &attackSlider, &holdSlider, &decaySlider, &sustainSlider,
                                                   &gateSlider, &releaseSlider, &curveSlider, &resetEnvButton,
                                                   &pitchEnvSlider, &pitchEnvTimeSlider };
    const std::vector<juce::Component*> fx { &filterTypeCombo, &cutoffSlider, &resonanceSlider, &driveSlider,
                                             &crushSlider, &panSlider, &delaySendSlider, &reverbSendSlider };

    const std::vector<juce::Component*> feel { &ghostChanceSlider, &ghostLevelSlider, &flamChanceSlider, &flamGapSlider,
                                               &pitchDriftSlider, &velocityDriftSlider, &chanceDriftSlider,
                                               &driftRateSlider, &feelHint };
    const std::vector<juce::Component*> locks { &stepStrip, &stepLockHint, &stepLockEditor, &clearStepLockButton,
                                                &clearAllStepLocksButton };

    for (auto* c : sound)    c->setVisible (node && tab == 0);
    for (auto* c : envelope) c->setVisible (node && tab == 1);
    for (auto* c : fx)       c->setVisible (node && tab == 2);
    for (auto* c : feel)     c->setVisible (node && tab == 3);
    for (auto* c : locks)    c->setVisible (node && tab == 4);
    for (auto* c : std::initializer_list<juce::Component*> { &chanceSlider, &wireDelaySlider, &wireLockHint,
                                                             &wireLockEditor, &clearWireLocksButton })
        c->setVisible (wire);
    deleteButton.setEnabled (node || wire);
    repaint (inspectorBounds());
}

void ChainReactionAudioProcessorEditor::updateBottomVisibility()
{
    const int tab = globalTabs.getSelected();
    for (auto* c : std::initializer_list<juce::Component*> { &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider })
        c->setVisible (tab == 0);
    for (auto* c : std::initializer_list<juce::Component*> { &delayTimeCombo, &delayFeedbackSlider, &delayToneSlider, &delayMixSlider })
        c->setVisible (tab == 1);
    for (auto* c : std::initializer_list<juce::Component*> { &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider })
        c->setVisible (tab == 2);
    for (auto* c : std::initializer_list<juce::Component*> { &masterFilterSlider, &damageSlider, &glueSlider, &outputSlider })
        c->setVisible (tab == 3);
}

void ChainReactionAudioProcessorEditor::timerCallback()
{
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");
}

juce::Rectangle<int> ChainReactionAudioProcessorEditor::bottomBounds() const
{
    return getLocalBounds().reduced (14).removeFromBottom (bottomHeight);
}

juce::Rectangle<int> ChainReactionAudioProcessorEditor::inspectorBounds() const
{
    auto r = getLocalBounds().reduced (14);
    r.removeFromTop (54);
    r.removeFromBottom (bottomHeight + 10);
    return r.removeFromRight (inspectorWidth);
}

void ChainReactionAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (bgTop), 0, 0,
                                             juce::Colour (bgBot), 0, (float) getHeight(), false));
    g.fillAll();

    g.setColour (juce::Colour (accent));
    g.fillRect (0, 0, getWidth(), 2);

    for (auto area : { bottomBounds(), inspectorBounds() })
    {
        g.setColour (juce::Colour (panel));
        g.fillRoundedRectangle (area.toFloat(), 14.0f);
        g.setColour (juce::Colour (stroke));
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 14.0f, 1.0f);
    }

    auto bottom = bottomBounds().reduced (16, 12);
    const int machineW = juce::roundToInt (bottom.getWidth() * 0.42f);
    g.setColour (juce::Colour (stroke));
    g.drawVerticalLine (bottom.getX() + machineW + 8, (float) bottom.getY(), (float) bottom.getBottom());

    if (inspectNodeId.isEmpty() && inspectWireId.isEmpty())
    {
        auto tips = inspectorBounds().reduced (18).withTrimmedTop (60);
        g.setColour (juce::Colour (textMuted));
        g.setFont (juce::FontOptions (12.0f));
        g.drawFittedText ("Click a module to shape its sound, envelope and effects.\n\n"
                          "Feel adds ghost notes, flams and slow drift. Locks give single steps their own sends, filter, pitch or decay.\n\n"
                          "Click a connection to set how often it fires, and lock values for hits that travel through it.\n\n"
                          "Shift-drag between modules to connect them.\n\n"
                          "Drop an audio file on empty canvas to create a Sample module.",
                          tips.removeFromTop (300), juce::Justification::topLeft, 20);
    }

    g.setColour (juce::Colour (accentCool));
    g.setFont (juce::FontOptions (10.0f).withStyle ("Bold"));
    g.drawText (ui ("VST3  ·  AU  ·  STANDALONE"), getWidth() - 200, 8, 186, 14, juce::Justification::centredRight);
}

void ChainReactionAudioProcessorEditor::layoutInspector (juce::Rectangle<int> area)
{
    using Row = std::pair<juce::Component*, juce::Component*>;
    auto layoutRows = [] (juce::Rectangle<int>& r, std::initializer_list<Row> rows, int h)
    {
        for (const auto& row : rows)
        {
            auto line = r.removeFromTop (h);
            r.removeFromTop (6);
            if (row.second == nullptr)
            {
                if (row.first != nullptr) row.first->setBounds (line);
                continue;
            }
            auto left = line.removeFromLeft (line.getWidth() / 2).withTrimmedRight (6);
            row.first->setBounds (left);
            row.second->setBounds (line.withTrimmedLeft (6));
        }
    };

    auto r = area.reduced (16, 14);
    inspectorTitle.setBounds (r.removeFromTop (20));
    inspectorHint.setBounds (r.removeFromTop (20));
    r.removeFromTop (8);

    if (inspectWireId.isNotEmpty())
    {
        layoutRows (r, { { &chanceSlider, &wireDelaySlider } }, rowH);
        r.removeFromTop (8);
        wireLockHint.setBounds (r.removeFromTop (18));
        r.removeFromTop (4);
        wireLockEditor.setBounds (r.removeFromTop (LockEditor::rowHeight * LockEditor::numRows));
        r.removeFromTop (8);
        clearWireLocksButton.setBounds (r.removeFromTop (26).removeFromLeft (150));
        return;
    }
    if (inspectNodeId.isEmpty())
        return;

    moduleTabs.setBounds (r.removeFromTop (28));
    r.removeFromTop (12);

    switch (moduleTabs.getSelected())
    {
        case 0:
            layoutRows (r, { { &kindCombo, &rollModeCombo }, { &gainSlider, &pitchSlider },
                             { &rollSlider, &seedSlider }, { &toneSlider, &snapSlider },
                             { &colorSlider, &sampleStartSlider } }, rowH);
            layoutRows (r, { { &loadSampleButton, &clearSampleButton }, { &reverseToggle, nullptr } }, 28);
            break;
        case 1:
            envView.setBounds (r.removeFromTop (86));
            r.removeFromTop (10);
            layoutRows (r, { { &attackSlider, &holdSlider }, { &decaySlider, &sustainSlider },
                             { &gateSlider, &releaseSlider }, { &pitchEnvSlider, &pitchEnvTimeSlider },
                             { &curveSlider, nullptr } }, rowH);
            {
                auto curveRow = curveSlider.getBounds();
                curveSlider.setBounds (curveRow.removeFromLeft (curveRow.getWidth() / 2).withTrimmedRight (6));
                resetEnvButton.setBounds (curveRow.withTrimmedLeft (6).withTrimmedTop (16).withHeight (24));
            }
            break;
        case 2:
            layoutRows (r, { { &filterTypeCombo, &cutoffSlider }, { &resonanceSlider, &driveSlider },
                             { &crushSlider, &panSlider }, { &delaySendSlider, &reverbSendSlider } }, rowH);
            break;
        case 3:
            layoutRows (r, { { &ghostChanceSlider, &ghostLevelSlider }, { &flamChanceSlider, &flamGapSlider },
                             { &pitchDriftSlider, &velocityDriftSlider }, { &chanceDriftSlider, &driftRateSlider } }, rowH);
            r.removeFromTop (6);
            feelHint.setBounds (r.removeFromTop (64));
            break;
        case 4:
        default:
            stepStrip.setBounds (r.removeFromTop (30));
            r.removeFromTop (8);
            stepLockHint.setBounds (r.removeFromTop (18));
            r.removeFromTop (6);
            stepLockEditor.setBounds (r.removeFromTop (LockEditor::rowHeight * LockEditor::numRows));
            r.removeFromTop (8);
            {
                auto buttons = r.removeFromTop (26);
                clearStepLockButton.setBounds (buttons.removeFromLeft (buttons.getWidth() / 2).withTrimmedRight (6));
                clearAllStepLocksButton.setBounds (buttons.withTrimmedLeft (6));
            }
            break;
    }
}

void ChainReactionAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (14);

    auto top = r.removeFromTop (46);
    auto brand = top.removeFromLeft (230);
    brandLabel.setBounds (brand.removeFromTop (28));
    subtitleLabel.setBounds (brand);

    auto tools = top.withTrimmedTop (6).withTrimmedBottom (6);
    auto place = [&] (juce::Component& c, int w) { c.setBounds (tools.removeFromLeft (w).reduced (3, 0)); };
    place (playButton, 72);
    place (lockButton, 76);
    place (randomizeButton, 104);
    place (saveButton, 64);
    place (loadButton, 64);
    place (presetBox, 170);
    place (addKindBox, 140);
    deleteButton.setBounds (tools.removeFromRight (84).reduced (3, 0));

    // bottom: machine (left) + tabbed global FX (right)
    auto bottom = bottomBounds().reduced (16, 12);
    const int machineW = juce::roundToInt (bottom.getWidth() * 0.42f);
    auto machine = bottom.removeFromLeft (machineW);
    bottom.removeFromLeft (24);

    sectionMachine.setBounds (machine.removeFromTop (24));
    machine.removeFromTop (8);
    {
        const int w = machine.getWidth() / 4;
        for (auto* s : std::initializer_list<juce::Component*> { &bpmSlider, &chaosSlider, &swingSlider, &swingGridCombo })
            s->setBounds (machine.removeFromLeft (w).withTrimmedRight (10).withHeight (rowH));
    }

    globalTabs.setBounds (bottom.removeFromTop (24).withWidth (juce::jmin (380, bottom.getWidth())));
    bottom.removeFromTop (8);
    auto placeFour = [] (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items)
    {
        const int w = area.getWidth() / 4;
        for (auto* c : items)
            c->setBounds (area.removeFromLeft (w).withTrimmedRight (12).withHeight (rowH));
    };
    placeFour (bottom, { &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider });
    placeFour (bottom, { &delayTimeCombo, &delayFeedbackSlider, &delayToneSlider, &delayMixSlider });
    placeFour (bottom, { &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider });
    placeFour (bottom, { &masterFilterSlider, &damageSlider, &glueSlider, &outputSlider });

    layoutInspector (inspectorBounds());

    auto body = getLocalBounds().reduced (14);
    body.removeFromTop (54);
    body.removeFromBottom (bottomHeight + 10);
    body.removeFromRight (inspectorWidth + 10);
    graph.setBounds (body);
}
