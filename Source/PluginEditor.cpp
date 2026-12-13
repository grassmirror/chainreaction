#include "PluginEditor.h"
#include "Palettes.h"
#include "Presets.h"

namespace
{
using Theme::stroke;
using Theme::textMain;
using Theme::textMuted;
using Theme::accent;
using Theme::accentWarm;
using Theme::accentCool;

constexpr int inspectorWidth = 380;
constexpr int bottomHeight = 112;
constexpr int neuralBottomHeight = 156; // header + two slider rows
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

void styleSlider (juce::Slider& slider)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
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
    label.setText (labelText.toUpperCase(), juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    label.setFont (Theme::caption (9.5f));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setMinimumHorizontalScale (0.8f);
    label.setInterceptsMouseClicks (false, false);
    label.setBorderSize ({ 0, 2, 0, 0 });
    addAndMakeVisible (label);

    valueLabel.setColour (juce::Label::textColourId, juce::Colour (textMain));
    valueLabel.setFont (juce::FontOptions (10.5f));
    valueLabel.setJustificationType (juce::Justification::centredRight);
    valueLabel.setBorderSize ({ 0, 0, 0, 2 });
    valueLabel.setEditable (false, true, false);
    valueLabel.onTextChange = [this]
    {
        slider.setValue (slider.getValueFromText (valueLabel.getText()), juce::sendNotificationSync);
        sliderValueChanged (&slider);
    };
    valueLabel.onEditorHide = [this] { updateValueVisibility(); };
    addChildComponent (valueLabel);

    styleSlider (slider);
    slider.addListener (this);
    addAndMakeVisible (slider);
    addMouseListener (this, true);
}

LabeledSlider::~LabeledSlider()
{
    slider.removeListener (this);
}

void LabeledSlider::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (16);
    valueLabel.setBounds (top.removeFromRight (juce::jmin (90, top.getWidth() / 2)));
    label.setBounds (top);
    slider.setBounds (r.removeFromTop (juce::jmin (24, r.getHeight())));
}

void LabeledSlider::sliderValueChanged (juce::Slider*)
{
    if (! valueLabel.isBeingEdited())
        valueLabel.setText (slider.getTextFromValue (slider.getValue()), juce::dontSendNotification);
}

void LabeledSlider::setValueAlwaysVisible (bool shouldShow)
{
    alwaysShowValue = shouldShow;
    valueLabel.setEditable (shouldShow, true, false);
    valueLabel.setMouseCursor (shouldShow ? juce::MouseCursor::IBeamCursor : juce::MouseCursor::NormalCursor);
    updateValueVisibility();
}

void LabeledSlider::updateValueVisibility()
{
    const bool active = isEnabled() && (isMouseOverOrDragging (true) || slider.isMouseButtonDown()
                                        || valueLabel.isBeingEdited());
    if (active || alwaysShowValue)
        sliderValueChanged (&slider);
    valueLabel.setVisible (active || alwaysShowValue);
    label.setColour (juce::Label::textColourId, juce::Colour (active ? textMain : textMuted));
}

void LabeledSlider::setEnabled (bool shouldBeEnabled)
{
    Component::setEnabled (shouldBeEnabled);
    setAlpha (shouldBeEnabled ? 1.0f : 0.35f);
}

LabeledCombo::LabeledCombo (const juce::String& labelText)
{
    label.setText (labelText.toUpperCase(), juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    label.setFont (Theme::caption (9.5f));
    label.setMinimumHorizontalScale (0.8f);
    label.setBorderSize ({ 0, 2, 0, 0 });
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    combo.setColour (juce::ComboBox::backgroundColourId, juce::Colour (Theme::well));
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
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (Theme::raised));
        b->setColour (juce::TextButton::textColourOffId, juce::Colour (textMuted));
        b->setColour (juce::TextButton::textColourOnId, juce::Colour (Theme::ink));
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
    auto r = getLocalBounds().toFloat();
    const float radius = juce::jmin (10.0f, r.getHeight() * 0.5f);
    g.setColour (juce::Colour (Theme::well));
    g.fillRoundedRectangle (r, radius);
    g.setColour (juce::Colour (Theme::hairline));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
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
    g.setColour (juce::Colour (Theme::well));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (juce::Colour (Theme::hairline));
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);

    auto plot = r.reduced (12.0f, 14.0f);
    g.setColour (juce::Colour (Theme::hairline));
    for (int i = 1; i < 4; ++i)
        g.drawVerticalLine (juce::roundToInt (plot.getX() + plot.getWidth() * (float) i / 4.0f), r.getY() + 1.0f, r.getBottom() - 1.0f);
    g.drawHorizontalLine (juce::roundToInt (plot.getCentreY()), r.getX() + 1.0f, r.getRight() - 1.0f);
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

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), 0, plot.getY(),
                                             juce::Colours::white.withAlpha (0.0f), 0, plot.getBottom(), false));
    g.fillPath (fill);
    g.setColour (juce::Colour (Theme::inkSoft));
    g.strokePath (line, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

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
        g.setColour (on ? juce::Colour (Theme::fill)
                        : juce::Colour (i % 4 == 0 ? Theme::raised : Theme::well));
        g.fillRoundedRectangle (cell, cell.getWidth() * 0.5f);
        if (i == selected)
        {
            g.setColour (juce::Colour (Theme::ink));
            g.drawRoundedRectangle (cell.reduced (0.75f), cell.getWidth() * 0.5f, 1.5f);
        }
        g.setColour (on ? juce::Colour (Theme::ink) : juce::Colour (Theme::textFaint));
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
      graph (p.getEngine()),
      sequencer (p.getEngine()),
      mixer (p.getEngine()),
      modMatrix (p.getEngine())
{
    // Text drawn straight into Graphics resolves fonts through the default LookAndFeel.
    ++lookAndFeel->openEditors;
    juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel.getObject());
    juce::Typeface::clearTypefaceCache();
    setLookAndFeel (&lookAndFeel.getObject());
    setWantsKeyboardFocus (true);

    brandLabel.setText ("REFRACTOR", juce::dontSendNotification);
    brandLabel.setFont (Theme::caption (15.0f, true).withExtraKerningFactor (0.28f));
    brandLabel.setColour (juce::Label::textColourId, juce::Colour (textMain));
    addAndMakeVisible (brandLabel);

    subtitleLabel.setText ("Probabilistic drum graph", juce::dontSendNotification);
    subtitleLabel.setFont (juce::FontOptions (9.5f));
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    addAndMakeVisible (subtitleLabel);

    addAndMakeVisible (viewTabs);
    viewTabs.onChange = [this] (int index)
    {
        const auto view = (EditorView) juce::jlimit (0, 4, index);
        const bool overlay = editorView == EditorView::mixer || editorView == EditorView::modMatrix;
        if (overlay && (view == editorView || view == lastPlayView))
        {
            setEditorView (lastPlayView, false);
            return;
        }
        setEditorView (view, true);
    };

    addAndMakeVisible (graph);
    addChildComponent (sequencer);
    addChildComponent (mixer);
    addChildComponent (modMatrix);

    sectionMachine.setText ("Machine", juce::dontSendNotification);
    sectionMachine.setFont (Theme::caption (11.0f));
    sectionMachine.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    sectionMachine.setBorderSize ({ 0, 2, 0, 0 });
    addAndMakeVisible (sectionMachine);

    inspectorTitle.setText ("Inspector", juce::dontSendNotification);
    inspectorTitle.setFont (Theme::caption (13.0f));
    inspectorTitle.setColour (juce::Label::textColourId, juce::Colour (textMain));
    inspectorTitle.setBorderSize ({ 0, 2, 0, 0 });
    addAndMakeVisible (inspectorTitle);

    inspectorHint.setFont (juce::FontOptions (10.5f));
    inspectorHint.setBorderSize ({ 0, 2, 0, 0 });
    inspectorHint.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    addAndMakeVisible (inspectorHint);
    auditionButton.setClickingTogglesState (true);
    auditionButton.setTooltip ("Pulse the selected module while you sculpt it");
    styleButton (auditionButton, juce::Colour (accentCool));
    addAndMakeVisible (auditionButton);
    auditionButton.setVisible (false);
    auditionButton.onClick = [this]
    {
        auditionTick = 0;
        if (auditionButton.getToggleState() && inspectNodeId.isNotEmpty())
            proc.getEngine().auditionNode (inspectNodeId);
    };

    styleButton (playButton, juce::Colour (accent));
    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (Theme::ink));
    playButton.setColour (juce::TextButton::textColourOffId, juce::Colour (Theme::bg));
    styleButton (lockButton, juce::Colour (accentWarm));
    styleButton (randomizeButton, juce::Colour (accentCool));
    styleButton (paletteButton, juce::Colour (0xffffc857));
    styleButton (saveButton, juce::Colour (textMain));
    styleButton (loadButton, juce::Colour (textMain));
    styleButton (deleteButton, juce::Colour (accentWarm));
    styleButton (loadSampleButton, juce::Colour (accentCool));
    styleButton (clearSampleButton, juce::Colour (textMuted));
    styleButton (resetEnvButton, juce::Colour (textMuted));
    for (auto* b : { &playButton, &lockButton, &randomizeButton, &paletteButton, &saveButton, &loadButton, &deleteButton })
        addAndMakeVisible (*b);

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

    randomizeButton.onClick = [this] { showRandomizeMenu(); };
    paletteButton.onClick = [this] { showPaletteMenu(); };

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
        sequencer.refresh();
        modMatrix.refresh();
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
        sequencer.selectNode (id);
        for (auto& n : proc.getEngine().getNodes())
            if (n.id == id) { showNodeInspector (n); break; }
        graph.repaint();
        sequencer.refresh();
        modMatrix.refresh();
    };

    deleteButton.onClick = [this]
    {
        if (inspectNodeId.isNotEmpty())
            proc.getEngine().removeNode (inspectNodeId);
        else if (inspectWireId.isNotEmpty())
            proc.getEngine().removeWire (inspectWireId);
        clearInspector();
        graph.repaint();
        sequencer.refresh();
        modMatrix.refresh();
    };

    // ---- global controls ----
    {
        auto& bpm = bpmSlider.getSlider();
        bpm.setRange (60.0, 240.0, 1.0);
        bpm.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)); };
        bpm.valueFromTextFunction = [] (const juce::String& t)
        {
            return (double) juce::roundToInt (t.retainCharacters ("0123456789.").getDoubleValue());
        };
        bpmSlider.setValueAlwaysVisible (true);
    }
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
    setPercent (delayDubSlider.getSlider());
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
    setPercent (tapeGritSlider.getSlider());
    auto& out = outputSlider.getSlider();
    out.setRange (0.0, 1.0, 0.01);
    out.textFromValueFunction = [] (double v)
    {
        return v <= 0.001 ? juce::String ("-inf dB") : juce::String (juce::Decibels::gainToDecibels (v * 1.25), 1) + " dB";
    };
    out.valueFromTextFunction = [] (const juce::String& t) { return juce::Decibels::decibelsToGain (t.getDoubleValue()) / 1.25; };

    for (auto* s : { &bpmSlider, &chaosSlider, &swingSlider,
                     &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider,
                     &delayFeedbackSlider, &delayToneSlider, &delayDubSlider, &delayMixSlider,
                     &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider,
                     &masterFilterSlider, &damageSlider, &glueSlider, &tapeGritSlider, &outputSlider })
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

    sectionNeural.setText ("NEURAL", juce::dontSendNotification);
    sectionNeural.setText ("Neural", juce::dontSendNotification);
    sectionNeural.setFont (Theme::caption (11.0f));
    sectionNeural.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    sectionNeural.setBorderSize ({ 0, 2, 0, 0 });
    addChildComponent (sectionNeural);

    for (auto* s : { &neuralLearnSlider, &neuralDecaySlider, &neuralThreshSlider, &neuralRefractorySlider,
                     &neuralInhibitSlider, &neuralDensitySlider, &neuralExploreSlider, &neuralMetricSlider,
                     &neuralToneDriftSlider })
    {
        setPercent (s->getSlider());
        addChildComponent (*s);
        s->getSlider().onValueChange = [this] { pushSettings(); };
    }
    styleButton (resetNeuralButton, juce::Colour (accentWarm));
    addChildComponent (resetNeuralButton);
    resetNeuralButton.onClick = [this]
    {
        proc.getEngine().resetNeuralState();
        refreshInspectorFromEngine();
        graph.repaint();
    };

    addAndMakeVisible (globalTabs);
    globalTabs.onChange = [this] (int) { updateBottomVisibility(); };

    // ---- module inspector ----
    addChildComponent (moduleTabs);
    moduleTabs.onChange = [this] (int) { updateInspectorVisibility(); resized(); };

    for (int i = 0; i < (int) DrumKind::count; ++i)
        kindCombo.getCombo().addItem (drumKindName ((DrumKind) i), i + 1);

    // Id 1 = Off; synth kinds use id kind + 2 (samples can't be a layer).
    layerKindCombo.getCombo().addItem ("Off", 1);
    for (int i = 0; i < (int) DrumKind::count; ++i)
        if ((DrumKind) i != DrumKind::sample)
            layerKindCombo.getCombo().addItem (drumKindName ((DrumKind) i), i + 2);
    addChildComponent (layerKindCombo);
    layerKindCombo.getCombo().onChange = [this] { applyNodeFromUi(); };

    setPercent (layerLevelSlider.getSlider());
    setSemis (layerPitchSlider.getSlider(), -24.0, 24.0);
    layerPitchSlider.getSlider().setDoubleClickReturnValue (true, 0.0);
    auto& ld = layerDecaySlider.getSlider();
    ld.setRange (0.25, 3.0, 0.01);
    ld.setSkewFactorFromMidPoint (1.0);
    ld.setDoubleClickReturnValue (true, 1.0);
    ld.textFromValueFunction = [] (double v) { return juce::String (v, 2) + "x"; };
    ld.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
    for (auto* s : { &layerLevelSlider, &layerPitchSlider, &layerDecaySlider })
    {
        addChildComponent (*s);
        s->getSlider().onValueChange = [this] { applyNodeFromUi(); };
    }

    layerHint.setText ("Stack a second synth voice on this module. It fires with every hit, "
                       "shares tone and FX, and keeps its own envelope. Try Blip + Texture, or a Sub under a sample.",
                       juce::dontSendNotification);
    layerHint.setFont (juce::FontOptions (11.0f));
    layerHint.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    layerHint.setJustificationType (juce::Justification::topLeft);
    addChildComponent (layerHint);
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
    setPercent (grainSlider.getSlider());
    setPercent (spraySlider.getSlider());
    setPercent (freezeSlider.getSlider());
    setPercent (bassSineSlider.getSlider());
    setPercent (bassWobbleSlider.getSlider());
    setPercent (bassRateSlider.getSlider());
    setPercent (bassShapeSlider.getSlider());
    {
        auto& s = bassFmRatioSlider.getSlider();
        s.setRange (0.5, 4.0, 0.01);
        s.setSkewFactorFromMidPoint (2.0);
        s.setDoubleClickReturnValue (true, 2.0);
        s.textFromValueFunction = [] (double v) { return juce::String (v, 2) + "x"; };
        s.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };
    }
    setPercent (bassFmIndexSlider.getSlider());
    setPercent (bassFmDecaySlider.getSlider());
    setPercent (bassOttSlider.getSlider());
    setPercent (bassGritSlider.getSlider());
    setPercent (bassFilterSlider.getSlider());

    for (auto* s : { &bassSineSlider, &bassWobbleSlider, &bassRateSlider, &bassShapeSlider,
                     &bassFmRatioSlider, &bassFmIndexSlider, &bassFmDecaySlider,
                     &bassOttSlider, &bassGritSlider, &bassFilterSlider })
        addChildComponent (*s);

    styleButton (randomizeBassButton, juce::Colour (0xffffc857));
    randomizeBassButton.setTooltip ("Cycle Sub through dubby sine, pressure, dirty, filtered, wobble, growl");
    addChildComponent (randomizeBassButton);
    randomizeBassButton.onClick = [this]
    {
        if (inspectNodeId.isEmpty()) return;
        for (auto n : proc.getEngine().getNodes())
        {
            if (n.id != inspectNodeId) continue;
            const auto name = applyBassFlavor (n, n.bass.flavor + 1);
            proc.getEngine().updateNode (n);
            showNodeInspector (n);
            inspectorHint.setText (ui ("Bass · ") + name, juce::dontSendNotification);
            if (auditionButton.getToggleState())
                proc.getEngine().auditionNode (n.id);
            graph.repaint();
            break;
        }
    };

    bassHint.setText ("Dubby sine is the baseline. FM ratio/index add metal and punch; decay lets it settle back to sine. Dice bass cycles flavors.",
                      juce::dontSendNotification);
    bassHint.setFont (juce::FontOptions (11.0f));
    bassHint.setColour (juce::Label::textColourId, juce::Colour (textMuted));
    bassHint.setJustificationType (juce::Justification::topLeft);
    addChildComponent (bassHint);
    setPercent (sampleStartSlider.getSlider(), 0.0, 0.99);
    setPercent (sampleEndSlider.getSlider(), 0.01, 1.0);
    setPercent (sampleFadeInSlider.getSlider(), 0.0, 0.49);
    setPercent (sampleFadeOutSlider.getSlider(), 0.0, 0.49);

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
                     &grainSlider, &spraySlider, &freezeSlider,
                     &bassSineSlider, &bassWobbleSlider, &bassRateSlider, &bassShapeSlider,
                     &bassFmRatioSlider, &bassFmIndexSlider, &bassFmDecaySlider,
                     &bassOttSlider, &bassGritSlider, &bassFilterSlider,
                     &sampleStartSlider, &sampleEndSlider, &sampleFadeInSlider, &sampleFadeOutSlider,
                     &attackSlider, &holdSlider, &decaySlider, &sustainSlider, &gateSlider,
                     &releaseSlider, &curveSlider, &pitchEnvSlider, &pitchEnvTimeSlider, &cutoffSlider,
                     &resonanceSlider, &driveSlider, &crushSlider, &panSlider, &delaySendSlider, &reverbSendSlider,
                     &ghostChanceSlider, &ghostLevelSlider, &flamChanceSlider, &flamGapSlider,
                     &pitchDriftSlider, &velocityDriftSlider, &chanceDriftSlider, &driftRateSlider })
    {
        addChildComponent (*s);
        s->getSlider().onValueChange = [this]
        {
            if (! syncing)
            {
                toneShape.setTone ({ (float) toneSlider.getSlider().getValue(),
                                     (float) snapSlider.getSlider().getValue(),
                                     (float) colorSlider.getSlider().getValue() });
                sampleWave.setRegion ((float) sampleStartSlider.getSlider().getValue(),
                                      (float) sampleEndSlider.getSlider().getValue(),
                                      (float) sampleFadeInSlider.getSlider().getValue(),
                                      (float) sampleFadeOutSlider.getSlider().getValue(),
                                      reverseToggle.getToggleState());
            }
            applyNodeFromUi();
        };
    }

    addChildComponent (toneShape);
    toneShape.onChange = [this] (DrumTone t)
    {
        if (syncing) return;
        syncing = true;
        toneSlider.getSlider().setValue (t.tone, juce::dontSendNotification);
        snapSlider.getSlider().setValue (t.snap, juce::dontSendNotification);
        colorSlider.getSlider().setValue (t.color, juce::dontSendNotification);
        syncing = false;
        applyNodeFromUi();
    };

    addChildComponent (sampleWave);
    sampleWave.onChange = [this] (float s, float e, float fi, float fo)
    {
        if (syncing) return;
        syncing = true;
        sampleStartSlider.getSlider().setValue (s, juce::dontSendNotification);
        sampleEndSlider.getSlider().setValue (e, juce::dontSendNotification);
        sampleFadeInSlider.getSlider().setValue (fi, juce::dontSendNotification);
        sampleFadeOutSlider.getSlider().setValue (fo, juce::dontSendNotification);
        syncing = false;
        applyNodeFromUi();
    };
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

    sequencer.onNodeSelected = [this] (const DrumNode& n)
    {
        graph.clearSelection();
        showNodeInspector (n);
    };
    sequencer.onPatchChanged = [this] { refreshInspectorFromEngine(); };
    mixer.onNodeSelected = [this] (const DrumNode& n)
    {
        showNodeInspector (n);
        mixer.selectNode (n.id);
    };
    mixer.onPatchChanged = [this]
    {
        refreshInspectorFromEngine();
        graph.repaint();
    };
    modMatrix.onPatchChanged = [this] { refreshInspectorFromEngine(); };

    setSize (1220, 800);
    setResizable (true, true);
    setResizeLimits (1080, 720, 1900, 1300);

    syncFromEngine();
    clearInspector();
    updateBottomVisibility();
    updateViewVisibility();
    startTimerHz (12);
}

ChainReactionAudioProcessorEditor::~ChainReactionAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
    if (--lookAndFeel->openEditors == 0)
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

void ChainReactionAudioProcessorEditor::styleButton (juce::TextButton& button, juce::Colour role)
{
    // Monochrome: the role colour only decides primary vs. quiet text.
    const bool quiet = role == juce::Colour (textMuted);
    button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::textColourOffId, juce::Colour (quiet ? textMuted : textMain));
    button.setColour (juce::TextButton::buttonOnColourId, juce::Colour (Theme::ink));
    button.setColour (juce::TextButton::textColourOnId, juce::Colour (Theme::bg));
}

void ChainReactionAudioProcessorEditor::styleCombo (juce::ComboBox& box)
{
    box.setColour (juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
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
    m.delayDub = (float) delayDubSlider.getSlider().getValue();
    m.delayMix = (float) delayMixSlider.getSlider().getValue();
    m.reverbSize = (float) reverbSizeSlider.getSlider().getValue();
    m.reverbDamping = (float) reverbDampSlider.getSlider().getValue();
    m.reverbWidth = (float) reverbWidthSlider.getSlider().getValue();
    m.reverbMix = (float) reverbMixSlider.getSlider().getValue();
    m.filter = (float) masterFilterSlider.getSlider().getValue();
    m.glue = (float) glueSlider.getSlider().getValue();
    m.tape = (float) tapeGritSlider.getSlider().getValue();
    m.output = (float) outputSlider.getSlider().getValue();

    auto& nn = s.neural;
    nn.learningRate = (float) neuralLearnSlider.getSlider().getValue();
    nn.decay = (float) neuralDecaySlider.getSlider().getValue();
    nn.threshold = (float) neuralThreshSlider.getSlider().getValue();
    nn.refractory = (float) neuralRefractorySlider.getSlider().getValue();
    nn.inhibition = (float) neuralInhibitSlider.getSlider().getValue();
    nn.density = (float) neuralDensitySlider.getSlider().getValue();
    nn.explore = (float) neuralExploreSlider.getSlider().getValue();
    nn.metric = (float) neuralMetricSlider.getSlider().getValue();
    nn.toneDrift = (float) neuralToneDriftSlider.getSlider().getValue();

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
    delayDubSlider.getSlider().setValue (m.delayDub, n);
    delayMixSlider.getSlider().setValue (m.delayMix, n);
    reverbSizeSlider.getSlider().setValue (m.reverbSize, n);
    reverbDampSlider.getSlider().setValue (m.reverbDamping, n);
    reverbWidthSlider.getSlider().setValue (m.reverbWidth, n);
    reverbMixSlider.getSlider().setValue (m.reverbMix, n);
    masterFilterSlider.getSlider().setValue (m.filter, n);
    glueSlider.getSlider().setValue (m.glue, n);
    tapeGritSlider.getSlider().setValue (m.tape, n);
    outputSlider.getSlider().setValue (m.output, n);

    lockButton.setToggleState (s.locked, n);
    lockButton.setButtonText (s.locked ? "Locked" : "Lock");
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");

    neuralLearnSlider.getSlider().setValue (s.neural.learningRate, n);
    neuralDecaySlider.getSlider().setValue (s.neural.decay, n);
    neuralThreshSlider.getSlider().setValue (s.neural.threshold, n);
    neuralRefractorySlider.getSlider().setValue (s.neural.refractory, n);
    neuralInhibitSlider.getSlider().setValue (s.neural.inhibition, n);
    neuralDensitySlider.getSlider().setValue (s.neural.density, n);
    neuralExploreSlider.getSlider().setValue (s.neural.explore, n);
    neuralMetricSlider.getSlider().setValue (s.neural.metric, n);
    neuralToneDriftSlider.getSlider().setValue (s.neural.toneDrift, n);

    if (editorView != EditorView::modMatrix && editorView != EditorView::mixer)
    {
        EditorView v = EditorView::reaction;
        if (s.mode == PatchMode::sequencer) v = EditorView::sequencer;
        else if (s.mode == PatchMode::neural) v = EditorView::neural;
        setEditorView (v, false);
    }
    else
        updateViewVisibility();

    syncing = false;
}

//==============================================================================
void ChainReactionAudioProcessorEditor::applyRandomize (const RandomizeOptions& options)
{
    proc.getEngine().randomizePattern (options);
    syncFromEngine();
    refreshInspectorFromEngine();
    graph.repaint();
    sequencer.refresh();
    modMatrix.refresh();
}

void ChainReactionAudioProcessorEditor::showPaletteMenu()
{
    juce::PopupMenu menu;
    const auto names = Palettes::names();
    menu.addItem (1000, "Randomize palette");
    menu.addSeparator();
    for (int i = 0; i < names.size(); ++i)
    {
        const auto desc = Palettes::description (names[i]);
        menu.addItem (i + 1, names[i] + (desc.isNotEmpty() ? "  —  " + desc : juce::String()));
    }

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&paletteButton),
                        [this, names] (int result)
                        {
                            juce::String name;
                            if (result == 1000)
                            {
                                if (names.isEmpty())
                                    return;
                                int idx = juce::Random::getSystemRandom().nextInt (names.size());
                                if (names.size() > 1 && names[idx] == lastPalette)
                                    idx = (idx + 1) % names.size();
                                name = names[idx];
                            }
                            else if (result > 0 && result <= names.size())
                                name = names[result - 1];
                            else
                                return;

                            if (! proc.getEngine().applyPalette (name))
                                return;
                            lastPalette = name;
                            syncFromEngine();
                            refreshInspectorFromEngine();
                            mixer.refresh();
                            graph.repaint();
                            sequencer.refresh();
                            inspectorHint.setText (ui ("Palette · ") + name, juce::dontSendNotification);
                        });
}

void ChainReactionAudioProcessorEditor::showRandomizeMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Randomize Everything");
    menu.addItem (2, "Randomize Selected");
    {
        juce::PopupMenu dna, dnaOne;
        const auto families = soundDnaFamilyNames();
        for (int i = 0; i < families.size(); ++i)
        {
            dna.addItem (100 + i, families[i]);
            dnaOne.addItem (200 + i, families[i], inspectNodeId.isNotEmpty());
        }
        dna.addSeparator();
        dna.addSubMenu ("Selected module only", dnaOne, inspectNodeId.isNotEmpty());
        menu.addSubMenu ("Sound DNA (mutate in family)", dna);
    }
    menu.addSeparator();
    menu.addItem (10, "Pattern (wires / steps)", true, randomizeOptions.pattern);
    menu.addItem (11, "Sound (tone / pitch / gain)", true, randomizeOptions.sound);
    menu.addItem (12, "Envelope", true, randomizeOptions.envelope);
    menu.addItem (13, "Module FX", true, randomizeOptions.moduleFx);
    menu.addItem (14, "Feel (ghost / flam / drift)", true, randomizeOptions.feel);
    menu.addItem (15, "Rolls", true, randomizeOptions.rolls);
    menu.addItem (16, "Machine (chaos / swing)", true, randomizeOptions.machine);
    menu.addItem (17, "Master FX", true, randomizeOptions.master);
    menu.addItem (18, "LFOs", true, randomizeOptions.lfos);
    menu.addItem (19, "Mod routes", true, randomizeOptions.modRoutes);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&randomizeButton),
                        [this] (int result)
                        {
                            if (result == 0)
                                return;
                            if (result == 1)
                            {
                                applyRandomize (RandomizeOptions::everything());
                                return;
                            }
                            if (result == 2)
                            {
                                applyRandomize (randomizeOptions);
                                return;
                            }
                            if ((result >= 100 && result < 100 + (int) SoundDnaFamily::count)
                                || (result >= 200 && result < 200 + (int) SoundDnaFamily::count))
                            {
                                const bool one = result >= 200;
                                const auto family = (SoundDnaFamily) (result - (one ? 200 : 100));
                                proc.getEngine().mutateSoundDna (family, 0.6f, one ? inspectNodeId : juce::String());
                                syncFromEngine();
                                refreshInspectorFromEngine();
                                graph.repaint();
                                inspectorHint.setText (ui ("Sound DNA · ") + soundDnaFamilyNames()[(int) family],
                                                       juce::dontSendNotification);
                                return;
                            }

                            switch (result)
                            {
                                case 10: randomizeOptions.pattern = ! randomizeOptions.pattern; break;
                                case 11: randomizeOptions.sound = ! randomizeOptions.sound; break;
                                case 12: randomizeOptions.envelope = ! randomizeOptions.envelope; break;
                                case 13: randomizeOptions.moduleFx = ! randomizeOptions.moduleFx; break;
                                case 14: randomizeOptions.feel = ! randomizeOptions.feel; break;
                                case 15: randomizeOptions.rolls = ! randomizeOptions.rolls; break;
                                case 16: randomizeOptions.machine = ! randomizeOptions.machine; break;
                                case 17: randomizeOptions.master = ! randomizeOptions.master; break;
                                case 18: randomizeOptions.lfos = ! randomizeOptions.lfos; break;
                                case 19: randomizeOptions.modRoutes = ! randomizeOptions.modRoutes; break;
                                default: break;
                            }
                            showRandomizeMenu();
                        });
}

void ChainReactionAudioProcessorEditor::setEditorView (EditorView view, bool pushPlaybackMode)
{
    editorView = view;
    if (view != EditorView::mixer && view != EditorView::modMatrix)
        lastPlayView = view;
    viewTabs.setSelected ((int) view);

    if (view == EditorView::modMatrix)
        subtitleLabel.setText ("LFOs and modulation matrix", juce::dontSendNotification);
    else if (view == EditorView::mixer)
        subtitleLabel.setText ("Module levels, pan, mute/solo and EQ", juce::dontSendNotification);
    else if (view == EditorView::sequencer)
        subtitleLabel.setText ("Step sequencer with chance and locks", juce::dontSendNotification);
    else if (view == EditorView::neural)
        subtitleLabel.setText ("Learning network — sparse, rhythmic, evolving", juce::dontSendNotification);
    else
        subtitleLabel.setText ("Probabilistic drum graph", juce::dontSendNotification);

    if (pushPlaybackMode && view != EditorView::modMatrix && view != EditorView::mixer)
    {
        PatchMode mode = PatchMode::reaction;
        if (view == EditorView::sequencer) mode = PatchMode::sequencer;
        else if (view == EditorView::neural) mode = PatchMode::neural;

        auto s = proc.getEngine().getSettings();
        if (s.mode != mode)
        {
            s.mode = mode;
            proc.getEngine().setSettings (s);
            proc.getEngine().reset();
            if (mode == PatchMode::neural)
                proc.getEngine().resetNeuralState();
        }
    }

    if (view == EditorView::reaction || view == EditorView::neural)
        if (proc.getEngine().ensureStarterWires() && view == EditorView::neural)
            proc.getEngine().resetNeuralState();

    if (view == EditorView::sequencer && inspectWireId.isNotEmpty())
    {
        inspectWireId = {};
        graph.clearSelection();
    }

    updateViewVisibility();
    updateBottomVisibility();
    updateInspectorVisibility();
    resized();
}

void ChainReactionAudioProcessorEditor::updateViewVisibility()
{
    const bool showGraph = editorView == EditorView::reaction || editorView == EditorView::neural;
    graph.setVisible (showGraph);
    sequencer.setVisible (editorView == EditorView::sequencer);
    mixer.setVisible (editorView == EditorView::mixer);
    modMatrix.setVisible (editorView == EditorView::modMatrix);

    if (editorView == EditorView::sequencer)
    {
        if (inspectNodeId.isNotEmpty())
            sequencer.selectNode (inspectNodeId);
        else
            sequencer.refresh();
    }
    else if (editorView == EditorView::mixer)
    {
        mixer.refresh();
        if (inspectNodeId.isNotEmpty())
            mixer.selectNode (inspectNodeId);
    }
    else if (editorView == EditorView::modMatrix)
    {
        modMatrix.refresh();
    }
}

void ChainReactionAudioProcessorEditor::clearInspector()
{
    inspectNodeId = {};
    inspectWireId = {};
    graph.clearSelection();
    sequencer.clearSelection();
    inspectorHint.setText (editorView == EditorView::sequencer ? "Select a lane to edit its sound."
                           : editorView == EditorView::modMatrix ? "Map LFOs to module, wire, or global params."
                           : editorView == EditorView::mixer ? "Select a strip to inspect that module."
                           : editorView == EditorView::neural ? "Same graph — weights learn as it plays. Lock freezes learning."
                                                             : "Select a module or a connection.",
                           juce::dontSendNotification);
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
    else if (node.kind == DrumKind::texture)
        hint = ui ("Texture cloud · grain length, spray, freeze");
    else if (node.kind == DrumKind::sub)
    {
        const auto flavors = bassFlavorNames();
        const int fi = juce::jlimit (0, flavors.size() - 1, node.bass.flavor);
        hint = ui ("Bass · ") + flavors[fi] + ui (" · dice to cycle");
    }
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
    layerKindCombo.getCombo().setSelectedId (node.layer.on ? (int) node.layer.kind + 2 : 1, n);
    layerLevelSlider.getSlider().setValue (node.layer.level, n);
    layerPitchSlider.getSlider().setValue (node.layer.pitch, n);
    layerDecaySlider.getSlider().setValue (node.layer.decay, n);
    for (auto* s : { &layerLevelSlider, &layerPitchSlider, &layerDecaySlider })
        s->setEnabled (node.layer.on);
    grainSlider.getSlider().setValue (node.cloud.grain, n);
    spraySlider.getSlider().setValue (node.cloud.spray, n);
    freezeSlider.getSlider().setValue (node.cloud.freeze, n);
    bassSineSlider.getSlider().setValue (node.bass.sine, n);
    bassWobbleSlider.getSlider().setValue (node.bass.wobble, n);
    bassRateSlider.getSlider().setValue (node.bass.wobbleRate, n);
    bassShapeSlider.getSlider().setValue (node.bass.wobbleShape, n);
    bassFmRatioSlider.getSlider().setValue (node.bass.fmRatio, n);
    bassFmIndexSlider.getSlider().setValue (node.bass.fmIndex, n);
    bassFmDecaySlider.getSlider().setValue (node.bass.fmDecay, n);
    bassOttSlider.getSlider().setValue (node.bass.ott, n);
    bassGritSlider.getSlider().setValue (node.bass.grit, n);
    bassFilterSlider.getSlider().setValue (node.bass.filter, n);
    sampleStartSlider.getSlider().setValue (node.sampleStart, n);
    sampleEndSlider.getSlider().setValue (node.sampleEnd, n);
    sampleFadeInSlider.getSlider().setValue (node.sampleFadeIn, n);
    sampleFadeOutSlider.getSlider().setValue (node.sampleFadeOut, n);
    reverseToggle.setToggleState (node.sampleReverse, n);
    toneShape.setTone (node.tone);
    toneShape.setKind (node.kind);
    refreshSampleWaveform (node);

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
    sampleEndSlider.setEnabled (node.useSample);
    sampleFadeInSlider.setEnabled (node.useSample);
    sampleFadeOutSlider.setEnabled (node.useSample);
    reverseToggle.setEnabled (node.useSample);
    clearSampleButton.setEnabled (node.useSample);
    toneSlider.setEnabled (true);
    snapSlider.setEnabled (true);
    colorSlider.setEnabled (true);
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
        n.cloud.grain = (float) grainSlider.getSlider().getValue();
        n.cloud.spray = (float) spraySlider.getSlider().getValue();
        n.cloud.freeze = (float) freezeSlider.getSlider().getValue();
        n.bass.sine = (float) bassSineSlider.getSlider().getValue();
        n.bass.wobble = (float) bassWobbleSlider.getSlider().getValue();
        n.bass.wobbleRate = (float) bassRateSlider.getSlider().getValue();
        n.bass.wobbleShape = (float) bassShapeSlider.getSlider().getValue();
        n.bass.fmRatio = (float) bassFmRatioSlider.getSlider().getValue();
        n.bass.fmIndex = (float) bassFmIndexSlider.getSlider().getValue();
        n.bass.fmDecay = (float) bassFmDecaySlider.getSlider().getValue();
        n.bass.ott = (float) bassOttSlider.getSlider().getValue();
        n.bass.grit = (float) bassGritSlider.getSlider().getValue();
        n.bass.filter = (float) bassFilterSlider.getSlider().getValue();
        {
            const int layerId = layerKindCombo.getCombo().getSelectedId();
            n.layer.on = layerId >= 2;
            if (n.layer.on)
                n.layer.kind = (DrumKind) (layerId - 2);
            n.layer.level = (float) layerLevelSlider.getSlider().getValue();
            n.layer.pitch = (float) layerPitchSlider.getSlider().getValue();
            n.layer.decay = (float) layerDecaySlider.getSlider().getValue();
            for (auto* s : { &layerLevelSlider, &layerPitchSlider, &layerDecaySlider })
                s->setEnabled (n.layer.on);
        }
        n.sampleStart = (float) sampleStartSlider.getSlider().getValue();
        n.sampleEnd = (float) sampleEndSlider.getSlider().getValue();
        n.sampleFadeIn = (float) sampleFadeInSlider.getSlider().getValue();
        n.sampleFadeOut = (float) sampleFadeOutSlider.getSlider().getValue();
        if (n.sampleEnd <= n.sampleStart + 0.01f)
            n.sampleEnd = juce::jmin (1.0f, n.sampleStart + 0.01f);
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
        toneShape.setTone (n.tone);
        toneShape.setKind (n.kind);
        if (! syncing)
            sampleWave.setRegion (n.sampleStart, n.sampleEnd, n.sampleFadeIn, n.sampleFadeOut, n.sampleReverse);
        if (kindChanged || filterChanged)
            showNodeInspector (n);
        if (editorView == EditorView::mixer)
            mixer.refresh();
        graph.repaint();
        break;
    }
}

void ChainReactionAudioProcessorEditor::refreshSampleWaveform (const DrumNode& node)
{
    if (! node.useSample)
    {
        sampleWave.clear();
        return;
    }
    sampleWave.setPeaks (proc.getEngine().getSamplePeaks (node.id, 180),
                         proc.getEngine().getSampleLengthSeconds (node.id));
    sampleWave.setRegion (node.sampleStart, node.sampleEnd, node.sampleFadeIn, node.sampleFadeOut, node.sampleReverse);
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
                             .getChildFile ("Refractor")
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
                           .getChildFile ("Refractor");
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
                                      sequencer.refresh();
                                      modMatrix.refresh();
                                      inspectorHint.setText (ui ("Loaded · ") + file.getFileName(), juce::dontSendNotification);
                                  }
                              });
}

//==============================================================================
void ChainReactionAudioProcessorEditor::updateInspectorVisibility()
{
    const bool seq = proc.getEngine().getSettings().mode == PatchMode::sequencer;
    const bool node = inspectNodeId.isNotEmpty();
    const bool wire = ! seq && inspectWireId.isNotEmpty();
    const int tab = moduleTabs.getSelected();

    moduleTabs.setVisible (node);
    auditionButton.setVisible (node);

    const bool hasSample = node && [&]()
    {
        for (const auto& n : proc.getEngine().getNodes())
            if (n.id == inspectNodeId) return n.useSample;
        return false;
    }();

    DrumKind inspectKind = DrumKind::kick;
    for (const auto& n : proc.getEngine().getNodes())
        if (n.id == inspectNodeId) { inspectKind = n.kind; break; }
    const bool texture = node && ! hasSample && inspectKind == DrumKind::texture;
    const bool bass = node && ! hasSample && inspectKind == DrumKind::sub;

    const std::vector<juce::Component*> sound { &kindCombo, &rollModeCombo, &gainSlider, &pitchSlider, &rollSlider,
                                                &seedSlider, &toneSlider, &snapSlider, &colorSlider,
                                                &grainSlider, &spraySlider, &freezeSlider,
                                                &bassSineSlider, &bassWobbleSlider, &bassRateSlider, &bassShapeSlider,
                                                &bassFmRatioSlider, &bassFmIndexSlider, &bassFmDecaySlider,
                                                &bassOttSlider, &bassGritSlider, &bassFilterSlider,
                                                &randomizeBassButton, &bassHint,
                                                &toneShape, &sampleWave,
                                                &sampleStartSlider, &sampleEndSlider, &sampleFadeInSlider, &sampleFadeOutSlider,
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
    seedSlider.setVisible (node && tab == 0 && ! seq);
    toneShape.setVisible (node && tab == 0 && ! hasSample);
    grainSlider.setVisible (texture && tab == 0);
    spraySlider.setVisible (texture && tab == 0);
    freezeSlider.setVisible (texture && tab == 0);
    for (auto* c : std::initializer_list<juce::Component*> { &bassSineSlider, &bassWobbleSlider, &bassRateSlider,
                                                             &bassShapeSlider, &bassFmRatioSlider, &bassFmIndexSlider,
                                                             &bassFmDecaySlider, &bassOttSlider, &bassGritSlider,
                                                             &bassFilterSlider, &randomizeBassButton, &bassHint })
        c->setVisible (bass && tab == 0);
    sampleWave.setVisible (node && tab == 0 && hasSample);
    sampleStartSlider.setVisible (node && tab == 0 && hasSample);
    sampleEndSlider.setVisible (node && tab == 0 && hasSample);
    sampleFadeInSlider.setVisible (node && tab == 0 && hasSample);
    sampleFadeOutSlider.setVisible (node && tab == 0 && hasSample);
    reverseToggle.setVisible (node && tab == 0 && hasSample);
    clearSampleButton.setVisible (node && tab == 0);
    for (auto* c : envelope) c->setVisible (node && tab == 1);
    for (auto* c : fx)       c->setVisible (node && tab == 2);
    for (auto* c : feel)     c->setVisible (node && tab == 3);
    // Reaction step-locks live in the inspector; sequencer step locks edit in the grid.
    for (auto* c : locks)    c->setVisible (node && tab == 4 && ! seq);
    for (auto* c : std::initializer_list<juce::Component*> { &layerKindCombo, &layerLevelSlider, &layerPitchSlider,
                                                             &layerDecaySlider, &layerHint })
        c->setVisible (node && tab == 5);
    if (node && tab == 4 && seq)
        stepLockHint.setVisible (true);
    for (auto* c : std::initializer_list<juce::Component*> { &chanceSlider, &wireDelaySlider, &wireLockHint,
                                                             &wireLockEditor, &clearWireLocksButton })
        c->setVisible (wire);
    deleteButton.setEnabled (node || wire);
    repaint (inspectorBounds());
}

void ChainReactionAudioProcessorEditor::updateBottomVisibility()
{
    const bool neural = editorView == EditorView::neural;
    globalTabs.setVisible (! neural);
    sectionNeural.setVisible (neural);
    resetNeuralButton.setVisible (neural);

    for (auto* c : { &neuralLearnSlider, &neuralDecaySlider, &neuralThreshSlider, &neuralRefractorySlider,
                     &neuralInhibitSlider, &neuralDensitySlider, &neuralExploreSlider, &neuralMetricSlider,
                     &neuralToneDriftSlider })
        c->setVisible (neural);

    const int tab = globalTabs.getSelected();
    for (auto* c : std::initializer_list<juce::Component*> { &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider })
        c->setVisible (! neural && tab == 0);
    for (auto* c : std::initializer_list<juce::Component*> { &delayTimeCombo, &delayFeedbackSlider, &delayToneSlider, &delayDubSlider, &delayMixSlider })
        c->setVisible (! neural && tab == 1);
    for (auto* c : std::initializer_list<juce::Component*> { &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider })
        c->setVisible (! neural && tab == 2);
    for (auto* c : std::initializer_list<juce::Component*> { &masterFilterSlider, &damageSlider, &glueSlider, &tapeGritSlider, &outputSlider })
        c->setVisible (! neural && tab == 3);
}

bool ChainReactionAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    // In a host, Space belongs to the host transport, which Refractor already follows.
    if (key == juce::KeyPress::spaceKey && proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
    {
        playButton.triggerClick();
        return true;
    }
    return false;
}

void ChainReactionAudioProcessorEditor::timerCallback()
{
    playButton.setButtonText (proc.getEngine().isPlaying() ? "Stop" : "Play");
    if (editorView == EditorView::neural)
        graph.repaint();

    if (auditionButton.getToggleState() && inspectNodeId.isNotEmpty())
    {
        if (++auditionTick >= 6)
        {
            auditionTick = 0;
            proc.getEngine().auditionNode (inspectNodeId);
        }
    }
    else
        auditionTick = 0;
}

int ChainReactionAudioProcessorEditor::bottomHeightNow() const
{
    return editorView == EditorView::neural ? neuralBottomHeight : bottomHeight;
}

juce::Rectangle<int> ChainReactionAudioProcessorEditor::bottomBounds() const
{
    return getLocalBounds().reduced (14).removeFromBottom (bottomHeightNow());
}

juce::Rectangle<int> ChainReactionAudioProcessorEditor::inspectorBounds() const
{
    auto r = getLocalBounds().reduced (14);
    r.removeFromTop (50);
    r.removeFromBottom (bottomHeightNow() + 10);
    return r.removeFromRight (inspectorWidth);
}

juce::Rectangle<int> ChainReactionAudioProcessorEditor::bodyBounds() const
{
    auto body = getLocalBounds().reduced (14);
    body.removeFromTop (50);
    body.removeFromBottom (bottomHeightNow() + 10);
    body.removeFromRight (inspectorWidth + 10);
    return body;
}

void ChainReactionAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (Theme::bg));

    for (auto area : { bottomBounds(), inspectorBounds() })
        Theme::drawCard (g, area.toFloat(), 18.0f);

    auto bottom = bottomBounds().reduced (18, 14);
    const int machineW = juce::roundToInt (bottom.getWidth() * 0.42f);
    g.setColour (juce::Colour (Theme::hairline));
    g.drawVerticalLine (bottom.getX() + machineW + 8, (float) bottom.getY() + 4.0f, (float) bottom.getBottom() - 4.0f);

    if (inspectNodeId.isEmpty() && inspectWireId.isEmpty())
    {
        auto tips = inspectorBounds().reduced (20).withTrimmedTop (60);
        g.setColour (juce::Colour (textMuted));
        g.setFont (juce::FontOptions (11.0f));
        if (editorView == EditorView::modMatrix)
            g.drawFittedText ("Four LFOs free-run or sync to tempo.\n\n"
                              "Add mappings to route any LFO into module, wire, or global parameters — decay, chance, filter, swing, and more.\n\n"
                              "Amount is bipolar: positive pushes with the LFO, negative inverts.\n\n"
                              "Playback keeps running while you edit the matrix.",
                              tips.removeFromTop (300), juce::Justification::topLeft, 18);
        else if (editorView == EditorView::mixer)
            g.drawFittedText ("Each strip is a module.\n\n"
                              "Fader = level. Meter shows live peaks.\n\n"
                              "Pan and Low / Mid / High EQ (−12 to +12 dB) sit below the fader, with Mute and Solo at the bottom.\n\n"
                              "Click a strip to open it in the inspector.",
                              tips.removeFromTop (300), juce::Justification::topLeft, 18);
        else if (editorView == EditorView::sequencer)
            g.drawFittedText ("Click a lane to shape its sound, envelope and effects.\n\n"
                              "Click a step to toggle it. Drag up/down to set velocity.\n\n"
                              "Shift-click a step to toggle chance. Orange dots mark locks; blue dots mark chance.\n\n"
                              "Lane length can be shorter than 16 — each lane loops independently.",
                              tips.removeFromTop (300), juce::Justification::topLeft, 18);
        else if (editorView == EditorView::neural)
            g.drawFittedText ("Same modules and wires — the net learns which paths to favor.\n\n"
                              "Glow = activation. Wire labels show neural weight.\n\n"
                              "At most one or two hits per step, with refractory gaps so it stays rhythmic.\n\n"
                              "Lock freezes learning. Reset memory clears activation and drifted tone.\n\n"
                              "Density low = sparse. Metric feel favors downbeats for kicks.\n\n"
                              "Tone drift lets firing pull each module's color and cutoff toward its sender.",
                              tips.removeFromTop (300), juce::Justification::topLeft, 18);
        else
            g.drawFittedText ("Click a module to shape its sound, envelope and effects.\n\n"
                              "Feel adds ghost notes, flams and slow drift. Locks give single steps their own sends, filter, pitch or decay.\n\n"
                              "Click a connection to set how often it fires, and lock values for hits that travel through it.\n\n"
                              "Shift-drag between modules to connect them.\n\n"
                              "Drop an audio file on empty canvas to create a Sample module.",
                              tips.removeFromTop (300), juce::Justification::topLeft, 20);
    }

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
    auto titleRow = r.removeFromTop (22);
    auditionButton.setBounds (titleRow.removeFromRight (52));
    inspectorTitle.setBounds (titleRow.withTrimmedRight (8));
    inspectorHint.setBounds (r.removeFromTop (18));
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
        {
            bool hasSample = false;
            bool isTexture = false;
            bool isBass = false;
            for (const auto& n : proc.getEngine().getNodes())
                if (n.id == inspectNodeId)
                {
                    hasSample = n.useSample;
                    isTexture = n.kind == DrumKind::texture;
                    isBass = n.kind == DrumKind::sub;
                    break;
                }

            layoutRows (r, { { &kindCombo, &rollModeCombo }, { &gainSlider, &pitchSlider },
                             { &rollSlider, &seedSlider } }, rowH);

            if (hasSample)
            {
                sampleWave.setBounds (r.removeFromTop (96));
                r.removeFromTop (8);
                layoutRows (r, { { &sampleStartSlider, &sampleEndSlider },
                                 { &sampleFadeInSlider, &sampleFadeOutSlider },
                                 { &toneSlider, &colorSlider },
                                 { &snapSlider, nullptr } }, rowH);
                layoutRows (r, { { &loadSampleButton, &clearSampleButton }, { &reverseToggle, nullptr } }, 28);
            }
            else
            {
                toneShape.setBounds (r.removeFromTop (118));
                r.removeFromTop (8);
                layoutRows (r, { { &toneSlider, &snapSlider }, { &colorSlider, nullptr } }, rowH);
                if (isTexture)
                    layoutRows (r, { { &grainSlider, &spraySlider }, { &freezeSlider, nullptr } }, rowH);
                if (isBass)
                {
                    bassHint.setBounds (r.removeFromTop (36));
                    r.removeFromTop (4);
                    layoutRows (r, { { &bassSineSlider, &bassWobbleSlider },
                                     { &bassRateSlider, &bassShapeSlider },
                                     { &bassFmRatioSlider, &bassFmIndexSlider },
                                     { &bassFmDecaySlider, &bassOttSlider },
                                     { &bassGritSlider, &bassFilterSlider } }, rowH);
                    layoutRows (r, { { &randomizeBassButton, nullptr } }, 28);
                }
                layoutRows (r, { { &loadSampleButton, &clearSampleButton } }, 28);
            }
            break;
        }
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
            if (proc.getEngine().getSettings().mode == PatchMode::sequencer)
            {
                stepLockHint.setText ("Edit chance and parameter locks under the selected step in the sequencer.",
                                      juce::dontSendNotification);
                stepLockHint.setBounds (r.removeFromTop (64));
            }
            else
            {
                stepLockHint.setText ("Each lit step can override sends, filter, pitch, decay or level when a hit lands there.",
                                      juce::dontSendNotification);
                stepStrip.setBounds (r.removeFromTop (30));
                r.removeFromTop (8);
                stepLockHint.setBounds (r.removeFromTop (36));
                r.removeFromTop (6);
                stepLockEditor.setBounds (r.removeFromTop (LockEditor::rowHeight * LockEditor::numRows));
                r.removeFromTop (8);
                {
                    auto buttons = r.removeFromTop (26);
                    clearStepLockButton.setBounds (buttons.removeFromLeft (buttons.getWidth() / 2).withTrimmedRight (6));
                    clearAllStepLocksButton.setBounds (buttons.withTrimmedLeft (6));
                }
            }
            break;
        case 5:
            layerHint.setBounds (r.removeFromTop (48));
            r.removeFromTop (6);
            layoutRows (r, { { &layerKindCombo, &layerLevelSlider },
                             { &layerPitchSlider, &layerDecaySlider } }, rowH);
            break;
    }
}

void ChainReactionAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (14);

    auto top = r.removeFromTop (42);
    auto brand = top.removeFromLeft (158);
    brandLabel.setBounds (brand.removeFromTop (20));
    subtitleLabel.setBounds (brand);

    viewTabs.setBounds (top.removeFromLeft (318).withTrimmedLeft (4).withSizeKeepingCentre (314, 30));

    top.removeFromLeft (8);
    auto tools = top.withSizeKeepingCentre (top.getWidth(), 28);
    auto place = [&] (juce::Component& c, int w) { c.setBounds (tools.removeFromLeft (w).reduced (2, 0)); };
    place (playButton, 46);
    place (lockButton, 48);
    place (randomizeButton, 78);
    place (paletteButton, 62);
    place (saveButton, 44);
    place (loadButton, 44);
    place (presetBox, 108);
    place (addKindBox, 96);
    deleteButton.setBounds (tools.removeFromRight (58).reduced (2, 0));

    // bottom: machine (left) + global FX or neural controls (right)
    auto bottom = bottomBounds().reduced (18, 14);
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

    if (editorView == EditorView::neural)
    {
        bottom = bottom.withTrimmedRight (8);
        auto header = bottom.removeFromTop (22);
        sectionNeural.setBounds (header.removeFromLeft (80));
        resetNeuralButton.setBounds (header.removeFromRight (120));
        bottom.removeFromTop (6);
        auto row1 = bottom.removeFromTop (rowH);
        bottom.removeFromTop (6);
        auto row2 = bottom.removeFromTop (rowH);
        auto placeRow = [] (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items)
        {
            const int gap = 12;
            const int w = (area.getWidth() - gap * 4) / 5;
            for (auto* c : items)
            {
                c->setBounds (area.removeFromLeft (w).withHeight (rowH));
                area.removeFromLeft (gap);
            }
        };
        placeRow (row1, { &neuralLearnSlider, &neuralDecaySlider, &neuralThreshSlider, &neuralRefractorySlider,
                          &neuralInhibitSlider });
        placeRow (row2, { &neuralDensitySlider, &neuralExploreSlider, &neuralMetricSlider, &neuralToneDriftSlider });
    }
    else
    {
        globalTabs.setBounds (bottom.removeFromTop (24).withWidth (juce::jmin (380, bottom.getWidth())));
        bottom.removeFromTop (8);
        auto placeFour = [] (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items)
        {
            const int w = area.getWidth() / 4;
            for (auto* c : items)
                c->setBounds (area.removeFromLeft (w).withTrimmedRight (12).withHeight (rowH));
        };
        placeFour (bottom, { &dropoutSlider, &tapeSlider, &throwSlider, &halfSlider });
        {
            auto delayRow = bottom;
            const int w = delayRow.getWidth() / 5;
            for (auto* c : std::initializer_list<juce::Component*> { &delayTimeCombo, &delayFeedbackSlider, &delayToneSlider, &delayDubSlider, &delayMixSlider })
                c->setBounds (delayRow.removeFromLeft (w).withTrimmedRight (8).withHeight (rowH));
        }
        placeFour (bottom, { &reverbSizeSlider, &reverbDampSlider, &reverbWidthSlider, &reverbMixSlider });
        {
            auto masterRow = bottom;
            const int w = masterRow.getWidth() / 5;
            for (auto* c : std::initializer_list<juce::Component*> { &masterFilterSlider, &damageSlider, &glueSlider, &tapeGritSlider, &outputSlider })
                c->setBounds (masterRow.removeFromLeft (w).withTrimmedRight (8).withHeight (rowH));
        }
    }

    layoutInspector (inspectorBounds());

    const auto body = bodyBounds();
    graph.setBounds (body);
    sequencer.setBounds (body);
    mixer.setBounds (body);
    modMatrix.setBounds (body);
}
