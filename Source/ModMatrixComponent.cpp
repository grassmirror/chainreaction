#include "ModMatrixComponent.h"

namespace
{
constexpr juce::uint32 bg = 0xff0e1016;
constexpr juce::uint32 panel = 0xff141924;
constexpr juce::uint32 stroke = 0xff252b3a;
constexpr juce::uint32 textMain = 0xfff2f4f8;
constexpr juce::uint32 textMuted = 0xff8b93a7;
constexpr juce::uint32 accent = 0xff3dff9a;
constexpr juce::uint32 accentCool = 0xff5ec8ff;
constexpr juce::uint32 accentWarm = 0xffff6b4a;

void styleCombo (juce::ComboBox& box)
{
    box.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0e1118));
    box.setColour (juce::ComboBox::outlineColourId, juce::Colour (stroke));
    box.setColour (juce::ComboBox::textColourId, juce::Colour (textMain));
    box.setColour (juce::ComboBox::arrowColourId, juce::Colour (textMuted));
}

void styleSlider (juce::Slider& s, juce::Colour thumb)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
    s.setColour (juce::Slider::thumbColourId, thumb);
    s.setColour (juce::Slider::trackColourId, thumb.darker (0.6f));
    s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0e1118));
    s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (textMain));
    s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e1118));
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (stroke));
}
}

//==============================================================================
ModMatrixComponent::LfoCard::LfoCard (int idx, ModMatrixComponent& o)
    : owner (o)
{
    title.setText ("LFO " + juce::String (idx + 1), juce::dontSendNotification);
    title.setColour (juce::Label::textColourId, juce::Colour (textMain));
    title.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
    addAndMakeVisible (title);

    enable.setColour (juce::ToggleButton::textColourId, juce::Colour (textMuted));
    enable.onClick = [this] { push(); };
    addAndMakeVisible (enable);

    for (int i = 0; i < (int) LfoShape::count; ++i)
        shape.addItem (lfoShapeName ((LfoShape) i), i + 1);
    styleCombo (shape);
    shape.onChange = [this] { push(); };
    addAndMakeVisible (shape);

    sync.setColour (juce::ToggleButton::textColourId, juce::Colour (textMuted));
    sync.onClick = [this]
    {
        rate.setVisible (! sync.getToggleState());
        syncDiv.setVisible (sync.getToggleState());
        push();
    };
    addAndMakeVisible (sync);

    rate.setRange (0.05, 20.0, 0.01);
    rate.setSkewFactorFromMidPoint (1.0);
    rate.textFromValueFunction = [] (double v) { return juce::String (v, 2) + " Hz"; };
    rate.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
    styleSlider (rate, juce::Colour (accentCool));
    rate.onValueChange = [this] { push(); };
    addAndMakeVisible (rate);

    syncDiv.addItemList (lfoSyncNames(), 1);
    styleCombo (syncDiv);
    syncDiv.onChange = [this] { push(); };
    addAndMakeVisible (syncDiv);

    phase.setRange (0.0, 1.0, 0.01);
    phase.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 360.0)) + "°"; };
    phase.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 360.0; };
    styleSlider (phase, juce::Colour (accent));
    phase.onValueChange = [this] { push(); };
    addAndMakeVisible (phase);

    bipolar.setColour (juce::ToggleButton::textColourId, juce::Colour (textMuted));
    bipolar.onClick = [this] { push(); };
    addAndMakeVisible (bipolar);
}

void ModMatrixComponent::LfoCard::setLfo (const Lfo& lfo)
{
    syncing = true;
    const auto n = juce::dontSendNotification;
    enable.setToggleState (lfo.enabled, n);
    shape.setSelectedItemIndex ((int) lfo.shape, n);
    sync.setToggleState (lfo.sync, n);
    rate.setValue (lfo.rateHz, n);
    syncDiv.setSelectedItemIndex (lfo.syncDivision, n);
    phase.setValue (lfo.phaseOffset, n);
    bipolar.setToggleState (lfo.bipolar, n);
    rate.setVisible (! lfo.sync);
    syncDiv.setVisible (lfo.sync);
    syncing = false;
}

Lfo ModMatrixComponent::LfoCard::getLfo() const
{
    Lfo l;
    l.enabled = enable.getToggleState();
    l.shape = (LfoShape) juce::jmax (0, shape.getSelectedItemIndex());
    l.sync = sync.getToggleState();
    l.rateHz = (float) rate.getValue();
    l.syncDivision = juce::jmax (0, syncDiv.getSelectedItemIndex());
    l.phaseOffset = (float) phase.getValue();
    l.bipolar = bipolar.getToggleState();
    return l;
}

void ModMatrixComponent::LfoCard::setLevel (float level01)
{
    level = juce::jlimit (0.0f, 1.0f, level01);
    repaint();
}

void ModMatrixComponent::LfoCard::push()
{
    if (! syncing)
        owner.pushLfos();
}

void ModMatrixComponent::LfoCard::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (panel));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 10.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 10.0f, 1.0f);

    auto meter = juce::Rectangle<float> (12.0f, (float) getHeight() - 14.0f, (float) getWidth() - 24.0f, 6.0f);
    g.setColour (juce::Colour (0xff0e1118));
    g.fillRoundedRectangle (meter, 3.0f);
    auto fill = meter;
    fill.setWidth (meter.getWidth() * level);
    g.setColour (juce::Colour (accent).withAlpha (0.85f));
    g.fillRoundedRectangle (fill, 3.0f);
}

void ModMatrixComponent::LfoCard::resized()
{
    auto r = getLocalBounds().reduced (10, 8);
    auto top = r.removeFromTop (22);
    title.setBounds (top.removeFromLeft (64));
    enable.setBounds (top.removeFromLeft (48));
    bipolar.setBounds (top.removeFromRight (78));
    sync.setBounds (top.removeFromRight (64));
    r.removeFromTop (6);
    shape.setBounds (r.removeFromTop (26));
    r.removeFromTop (6);
    auto rateRow = r.removeFromTop (26);
    rate.setBounds (rateRow);
    syncDiv.setBounds (rateRow);
    r.removeFromTop (6);
    phase.setBounds (r.removeFromTop (26));
}

//==============================================================================
ModMatrixComponent::RouteRow::RouteRow (ModMatrixComponent& o)
    : owner (o)
{
    enable.setColour (juce::ToggleButton::textColourId, juce::Colour (textMuted));
    enable.onClick = [this] { push(); };
    addAndMakeVisible (enable);

    for (int i = 0; i < numLfos; ++i)
        source.addItem ("LFO " + juce::String (i + 1), i + 1);
    styleCombo (source);
    source.onChange = [this] { push(); };
    addAndMakeVisible (source);

    for (int i = 0; i < (int) ModTarget::count; ++i)
        target.addItem (modTargetName ((ModTarget) i), i + 1);
    styleCombo (target);
    target.onChange = [this]
    {
        if (syncing) return;
        rebuildScope ((ModTarget) juce::jmax (0, target.getSelectedItemIndex()),
                      owner.engine.getNodes(), owner.engine.getWires(), {}, {});
        push();
    };
    addAndMakeVisible (target);

    styleCombo (scope);
    scope.onChange = [this] { push(); };
    addAndMakeVisible (scope);

    amount.setRange (-1.0, 1.0, 0.01);
    amount.setDoubleClickReturnValue (true, 0.5);
    amount.textFromValueFunction = [] (double v)
    {
        return (v > 0.005 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0)) + " %";
    };
    amount.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
    styleSlider (amount, juce::Colour (accentWarm));
    amount.onValueChange = [this] { push(); };
    addAndMakeVisible (amount);

    remove.setColour (juce::TextButton::buttonColourId, juce::Colour (panel));
    remove.setColour (juce::TextButton::textColourOffId, juce::Colour (accentWarm));
    remove.onClick = [this]
    {
        auto routes = owner.engine.getModRoutes();
        if (juce::isPositiveAndBelow (rowIndex, (int) routes.size()))
        {
            routes.erase (routes.begin() + rowIndex);
            owner.engine.setModRoutes (routes);
            owner.rebuildRoutes();
            if (owner.onPatchChanged) owner.onPatchChanged();
        }
    };
    addAndMakeVisible (remove);
}

void ModMatrixComponent::RouteRow::rebuildScope (ModTarget t, const std::vector<DrumNode>& nodes,
                                                 const std::vector<Wire>& wires,
                                                 const juce::String& nodeId, const juce::String& wireId)
{
    scope.clear (juce::dontSendNotification);
    if (modTargetIsGlobal (t))
    {
        scope.addItem ("Global", 1);
        scope.setSelectedId (1, juce::dontSendNotification);
        scope.setEnabled (false);
        return;
    }

    scope.setEnabled (true);
    if (modTargetNeedsWire (t))
    {
        int selectId = 0;
        for (int i = 0; i < (int) wires.size(); ++i)
        {
            const auto& w = wires[(size_t) i];
            juce::String from = w.from, to = w.to;
            for (const auto& n : nodes)
            {
                if (n.id == w.from) from = n.label;
                if (n.id == w.to) to = n.label;
            }
            const int id = i + 1;
            scope.addItem (from + " → " + to, id);
            if (w.id == wireId) selectId = id;
        }
        if (scope.getNumItems() == 0)
            scope.addItem ("(no wires)", 1);
        scope.setSelectedId (selectId > 0 ? selectId : 1, juce::dontSendNotification);
        return;
    }

    int selectId = 0;
    for (int i = 0; i < (int) nodes.size(); ++i)
    {
        const int id = i + 1;
        scope.addItem (nodes[(size_t) i].label.isNotEmpty() ? nodes[(size_t) i].label
                                                            : juce::String (drumKindName (nodes[(size_t) i].kind)),
                       id);
        if (nodes[(size_t) i].id == nodeId) selectId = id;
    }
    if (scope.getNumItems() == 0)
        scope.addItem ("(no modules)", 1);
    scope.setSelectedId (selectId > 0 ? selectId : 1, juce::dontSendNotification);
}

void ModMatrixComponent::RouteRow::setRoute (const ModRoute& route, const std::vector<DrumNode>& nodes,
                                             const std::vector<Wire>& wires)
{
    syncing = true;
    const auto n = juce::dontSendNotification;
    enable.setToggleState (route.enabled, n);
    source.setSelectedItemIndex (route.source, n);
    target.setSelectedItemIndex ((int) route.target, n);
    amount.setValue (route.amount, n);
    rebuildScope (route.target, nodes, wires, route.nodeId, route.wireId);
    syncing = false;
}

ModRoute ModMatrixComponent::RouteRow::getRoute() const
{
    ModRoute r;
    r.enabled = enable.getToggleState();
    r.source = juce::jmax (0, source.getSelectedItemIndex());
    r.target = (ModTarget) juce::jmax (0, target.getSelectedItemIndex());
    r.amount = (float) amount.getValue();

    const auto nodes = owner.engine.getNodes();
    const auto wires = owner.engine.getWires();
    if (modTargetNeedsWire (r.target))
    {
        const int idx = scope.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (idx, (int) wires.size()))
            r.wireId = wires[(size_t) idx].id;
    }
    else if (modTargetNeedsNode (r.target))
    {
        const int idx = scope.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (idx, (int) nodes.size()))
            r.nodeId = nodes[(size_t) idx].id;
    }
    return r;
}

void ModMatrixComponent::RouteRow::push()
{
    if (! syncing)
        owner.pushRoutes();
}

void ModMatrixComponent::RouteRow::resized()
{
    auto r = getLocalBounds().reduced (4, 2);
    enable.setBounds (r.removeFromLeft (28));
    source.setBounds (r.removeFromLeft (78).reduced (2, 2));
    target.setBounds (r.removeFromLeft (130).reduced (2, 2));
    scope.setBounds (r.removeFromLeft (150).reduced (2, 2));
    remove.setBounds (r.removeFromRight (34).reduced (2, 2));
    amount.setBounds (r.reduced (2, 2));
}

//==============================================================================
ModMatrixComponent::ModMatrixComponent (ChainEngine& e)
    : engine (e)
{
    for (int i = 0; i < numLfos; ++i)
    {
        cards[(size_t) i] = std::make_unique<LfoCard> (i, *this);
        addAndMakeVisible (*cards[(size_t) i]);
    }

    routesHeader.setText ("MAPPINGS", juce::dontSendNotification);
    routesHeader.setColour (juce::Label::textColourId, juce::Colour (accentCool));
    routesHeader.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    addAndMakeVisible (routesHeader);

    addButton.setColour (juce::TextButton::buttonColourId, juce::Colour (panel));
    addButton.setColour (juce::TextButton::textColourOffId, juce::Colour (accent));
    addButton.onClick = [this] { addRoute(); };
    addAndMakeVisible (addButton);

    viewport.setViewedComponent (&routeList, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    refresh();
    startTimerHz (24);
}

void ModMatrixComponent::timerCallback()
{
    if (! isShowing())
        return;
    const auto levels = engine.getLfoLevels();
    const auto lfos = engine.getLfos();
    for (int i = 0; i < numLfos; ++i)
    {
        float meter = levels[(size_t) i];
        if (lfos[(size_t) i].bipolar)
            meter = meter * 0.5f + 0.5f;
        cards[(size_t) i]->setLevel (meter);
    }
}

void ModMatrixComponent::refresh()
{
    syncing = true;
    const auto lfos = engine.getLfos();
    for (int i = 0; i < numLfos; ++i)
        cards[(size_t) i]->setLfo (lfos[(size_t) i]);
    syncing = false;
    rebuildRoutes();
}

void ModMatrixComponent::rebuildRoutes()
{
    const auto routes = engine.getModRoutes();
    const auto nodes = engine.getNodes();
    const auto wires = engine.getWires();

    while (rows.size() > (int) routes.size())
        rows.removeLast();
    while (rows.size() < (int) routes.size())
        rows.add (new RouteRow (*this));

    for (int i = 0; i < rows.size(); ++i)
    {
        rows[i]->setRowIndex (i);
        rows[i]->setRoute (routes[(size_t) i], nodes, wires);
        routeList.addAndMakeVisible (rows[i]);
    }

    resized();
    repaint();
}

void ModMatrixComponent::pushLfos()
{
    if (syncing) return;
    std::array<Lfo, numLfos> lfos {};
    for (int i = 0; i < numLfos; ++i)
        lfos[(size_t) i] = cards[(size_t) i]->getLfo();
    engine.setLfos (lfos);
    if (onPatchChanged) onPatchChanged();
}

void ModMatrixComponent::pushRoutes()
{
    if (syncing) return;
    std::vector<ModRoute> routes;
    routes.reserve ((size_t) rows.size());
    for (auto* row : rows)
        routes.push_back (row->getRoute());
    engine.setModRoutes (routes);
    if (onPatchChanged) onPatchChanged();
}

void ModMatrixComponent::addRoute()
{
    auto routes = engine.getModRoutes();
    ModRoute r;
    const auto nodes = engine.getNodes();
    if (! nodes.empty())
    {
        r.nodeId = nodes.front().id;
        r.target = ModTarget::decay;
    }
    else
    {
        r.target = ModTarget::chaos;
    }
    routes.push_back (r);
    engine.setModRoutes (routes);
    rebuildRoutes();
    if (onPatchChanged) onPatchChanged();
}

void ModMatrixComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (bg));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colour (stroke));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 10.0f, 1.0f);

    g.setColour (juce::Colour (textMuted));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("On   Source     Target              Scope                  Amount",
                viewport.getBounds().getX() + 8, routesHeader.getBottom() + 2, 640, 16,
                juce::Justification::centredLeft);
}

void ModMatrixComponent::resized()
{
    auto r = getLocalBounds().reduced (10, 8);
    auto lfoArea = r.removeFromTop (168);
    const int cardW = lfoArea.getWidth() / numLfos;
    for (int i = 0; i < numLfos; ++i)
        cards[(size_t) i]->setBounds (lfoArea.removeFromLeft (cardW).reduced (4, 0));

    r.removeFromTop (8);
    auto header = r.removeFromTop (24);
    routesHeader.setBounds (header.removeFromLeft (120));
    addButton.setBounds (header.removeFromRight (130));
    r.removeFromTop (18);
    viewport.setBounds (r);

    constexpr int rowH = 34;
    routeList.setSize (juce::jmax (200, viewport.getWidth() - 8), juce::jmax (viewport.getHeight(), rows.size() * rowH));
    auto list = routeList.getLocalBounds();
    for (auto* row : rows)
        row->setBounds (list.removeFromTop (rowH));
}
