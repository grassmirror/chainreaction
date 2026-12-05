#include "LockEditor.h"
#include "Theme.h"

namespace
{

void setPercent (juce::Slider& s, double lo = 0.0, double hi = 1.0)
{
    s.setRange (lo, hi, 0.01);
    s.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
    s.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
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

void setSemis (juce::Slider& s, double lo, double hi)
{
    s.setRange (lo, hi, 0.1);
    s.textFromValueFunction = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st"; };
    s.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
}

void styleSlider (juce::Slider& slider)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 18);
}
}

LockEditor::LockEditor()
{
    const char* names[numRows] = { "Delay send", "Reverb send", "Cutoff", "Pitch", "Decay", "Level" };
    for (int i = 0; i < numRows; ++i)
    {
        auto& row = rows[(size_t) i];
        row.toggle.setButtonText (names[i]);
        row.toggle.onClick = [this]
        {
            refreshEnablement();
            if (onChange) onChange();
        };
        styleSlider (row.slider);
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
