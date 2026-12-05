#include "MixerComponent.h"
#include "Theme.h"

namespace
{
constexpr juce::uint32 stroke = Theme::hairline;
using Theme::textMain;
using Theme::textMuted;
using Theme::accent;
constexpr int stripW = 92;
}

MixerComponent::Strip::Strip (MixerComponent& o, const juce::String& id)
    : owner (o), nodeId (id)
{
    name.setJustificationType (juce::Justification::centred);
    name.setColour (juce::Label::textColourId, juce::Colour (textMain));
    name.setFont (juce::FontOptions (10.5f));
    name.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (name);

    auto styleBtn = [] (juce::TextButton& b)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (Theme::ink));
        b.setColour (juce::TextButton::textColourOffId, juce::Colour (textMuted));
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (Theme::bg));
    };
    styleBtn (mute);
    styleBtn (solo);
    addAndMakeVisible (mute);
    addAndMakeVisible (solo);
    mute.onClick = [this] { pushToEngine(); };
    solo.onClick = [this] { pushToEngine(); };

    auto styleVert = [] (juce::Slider& s, juce::Colour)
    {
        s.setSliderStyle (juce::Slider::LinearVertical);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    };
    auto styleKnob = [] (juce::Slider& s, juce::Colour)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    };

    fader.setRange (0.0, 1.5, 0.01);
    fader.setDoubleClickReturnValue (true, 0.9);
    styleVert (fader, juce::Colour (accent));
    fader.onValueChange = [this] { if (! syncing) pushToEngine(); };
    addAndMakeVisible (fader);

    pan.setRange (-1.0, 1.0, 0.01);
    pan.setDoubleClickReturnValue (true, 0.0);
    styleKnob (pan, juce::Colour (accent));
    pan.onValueChange = [this] { if (! syncing) pushToEngine(); };
    addAndMakeVisible (pan);

    for (auto* s : { &eqLow, &eqMid, &eqHigh })
    {
        s->setRange (-12.0, 12.0, 0.1);
        s->setDoubleClickReturnValue (true, 0.0);
        styleKnob (*s, juce::Colour (accent));
        s->onValueChange = [this] { if (! syncing) pushToEngine(); };
        addAndMakeVisible (*s);
    }
}

void MixerComponent::Strip::setNode (const DrumNode& n)
{
    syncing = true;
    name.setText (n.label, juce::dontSendNotification);
    mute.setToggleState (n.muted, juce::dontSendNotification);
    solo.setToggleState (n.solo, juce::dontSendNotification);
    fader.setValue (n.gain, juce::dontSendNotification);
    pan.setValue (n.fx.pan, juce::dontSendNotification);
    eqLow.setValue (n.fx.eqLow, juce::dontSendNotification);
    eqMid.setValue (n.fx.eqMid, juce::dontSendNotification);
    eqHigh.setValue (n.fx.eqHigh, juce::dontSendNotification);
    syncing = false;
    repaint();
}

void MixerComponent::Strip::setMeter (float level01)
{
    meter = juce::jlimit (0.0f, 1.0f, level01);
    meterSmooth = juce::jmax (meter, meterSmooth * 0.82f);
    if (meter > meterSmooth)
        meterSmooth = meter;
    repaint();
}

void MixerComponent::Strip::pushToEngine()
{
    for (auto n : owner.engine.getNodes())
    {
        if (n.id != nodeId) continue;
        n.gain = (float) fader.getValue();
        n.fx.pan = (float) pan.getValue();
        n.fx.eqLow = (float) eqLow.getValue();
        n.fx.eqMid = (float) eqMid.getValue();
        n.fx.eqHigh = (float) eqHigh.getValue();
        n.muted = mute.getToggleState();
        n.solo = solo.getToggleState();
        owner.engine.updateNode (n);
        if (owner.onPatchChanged)
            owner.onPatchChanged();
        if (owner.onNodeSelected)
            owner.onNodeSelected (n);
        break;
    }
}

void MixerComponent::Strip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool selected = owner.selectedId == nodeId;
    g.setColour (juce::Colour (selected ? Theme::raised : Theme::well));
    g.fillRoundedRectangle (r, 16.0f);
    g.setColour (juce::Colour (selected ? Theme::detent : stroke));
    g.drawRoundedRectangle (r.reduced (0.5f), 16.0f, 1.0f);

    // Meter beside fader: thin pill, brightens toward the top.
    auto meterArea = juce::Rectangle<float> ((float) fader.getX() - 10.0f,
                                             (float) fader.getY() + 8.0f,
                                             4.0f,
                                             (float) fader.getHeight() - 16.0f);
    g.setColour (juce::Colour (Theme::bg));
    g.fillRoundedRectangle (meterArea, 2.0f);
    const float h = meterSmooth * meterArea.getHeight();
    auto fill = meterArea.removeFromBottom (h);
    g.setColour (meterSmooth > 0.9f ? juce::Colour (Theme::ink)
                                    : meterSmooth > 0.65f ? juce::Colour (Theme::inkSoft)
                                                         : juce::Colour (0xff76767c));
    g.fillRoundedRectangle (fill, 2.0f);

    g.setColour (juce::Colour (Theme::textFaint));
    g.setFont (juce::FontOptions (8.0f));
    g.drawText ("L", eqLow.getBounds().translated (0, 14), juce::Justification::centred);
    g.drawText ("M", eqMid.getBounds().translated (0, 14), juce::Justification::centred);
    g.drawText ("H", eqHigh.getBounds().translated (0, 14), juce::Justification::centred);
    g.drawText ("PAN", pan.getBounds().withTrimmedTop (pan.getHeight() - 10), juce::Justification::centred);
}

void MixerComponent::Strip::resized()
{
    auto r = getLocalBounds().reduced (8, 8);
    name.setBounds (r.removeFromTop (18));
    r.removeFromTop (4);
    auto ms = r.removeFromTop (22);
    mute.setBounds (ms.removeFromLeft (ms.getWidth() / 2).reduced (2, 0));
    solo.setBounds (ms.reduced (2, 0));
    r.removeFromTop (6);

    auto eq = r.removeFromBottom (52);
    const int ew = eq.getWidth() / 3;
    eqLow.setBounds (eq.removeFromLeft (ew).reduced (2, 0));
    eqMid.setBounds (eq.removeFromLeft (ew).reduced (2, 0));
    eqHigh.setBounds (eq.reduced (2, 0));
    r.removeFromBottom (12);

    pan.setBounds (r.removeFromBottom (40).withSizeKeepingCentre (40, 40));
    r.removeFromBottom (4);

    fader.setBounds (r.withTrimmedLeft (14).reduced (4, 0));
}

void MixerComponent::Strip::mouseDown (const juce::MouseEvent&)
{
    owner.selectNode (nodeId);
    for (auto n : owner.engine.getNodes())
        if (n.id == nodeId && owner.onNodeSelected)
            owner.onNodeSelected (n);
}

//==============================================================================
MixerComponent::MixerComponent (ChainEngine& e)
    : engine (e)
{
    viewport.setViewedComponent (&stripRow, false);
    viewport.setScrollBarsShown (false, true);
    addAndMakeVisible (viewport);
    startTimerHz (30);
    refresh();
}

MixerComponent::~MixerComponent()
{
    stopTimer();
}

void MixerComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    Theme::drawCard (g, bounds, 18.0f);

    g.setColour (juce::Colour (textMuted));
    g.setFont (Theme::caption (11.0f));
    g.drawText (ui ("Mixer"),
                getLocalBounds().reduced (16, 10).removeFromTop (18),
                juce::Justification::centredLeft);
}

void MixerComponent::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (24);
    viewport.setBounds (r);
    stripRow.setBounds (0, 0, juce::jmax (r.getWidth(), strips.size() * stripW + 8), r.getHeight());
    int x = 4;
    for (auto* s : strips)
    {
        s->setBounds (x, 0, stripW - 6, stripRow.getHeight());
        x += stripW;
    }
}

void MixerComponent::selectNode (const juce::String& id)
{
    selectedId = id;
    for (auto* s : strips)
        s->repaint();
}

void MixerComponent::rebuildStrips()
{
    const auto nodes = engine.getNodes();
    bool same = strips.size() == (int) nodes.size();
    if (same)
    {
        for (int i = 0; i < strips.size(); ++i)
            if (strips[i]->getNodeId() != nodes[(size_t) i].id)
            { same = false; break; }
    }

    if (! same)
    {
        strips.clear();
        stripRow.removeAllChildren();
        for (const auto& n : nodes)
        {
            auto* s = strips.add (new Strip (*this, n.id));
            stripRow.addAndMakeVisible (s);
        }
        resized();
    }

    for (int i = 0; i < strips.size(); ++i)
        strips[i]->setNode (nodes[(size_t) i]);
}

void MixerComponent::refresh()
{
    rebuildStrips();
}

void MixerComponent::timerCallback()
{
    if (! isShowing())
        return;

    auto peaks = engine.getNodeMeters();
    for (auto& kv : peaks)
        meters[kv.first] = juce::jmax (kv.second, meters[kv.first] * 0.85f);

    bool needRebuild = strips.size() != (int) engine.getNodes().size();
    if (! needRebuild)
    {
        const auto nodes = engine.getNodes();
        for (int i = 0; i < strips.size(); ++i)
            if (strips[i]->getNodeId() != nodes[(size_t) i].id)
            { needRebuild = true; break; }
    }
    if (needRebuild)
        rebuildStrips();

    for (auto* s : strips)
    {
        const auto it = meters.find (s->getNodeId().toStdString());
        s->setMeter (it != meters.end() ? it->second : 0.0f);
    }
    for (auto& kv : meters)
        kv.second *= 0.88f;
}
