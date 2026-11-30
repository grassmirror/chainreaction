#pragma once

#include "ChainEngine.h"
#include <JuceHeader.h>

/** Four LFOs + a scrollable list of every modulation route. */
class ModMatrixComponent : public juce::Component,
                           private juce::Timer
{
public:
    explicit ModMatrixComponent (ChainEngine& engine);
    ~ModMatrixComponent() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;

    void refresh();
    std::function<void()> onPatchChanged;

private:
    class LfoCard : public juce::Component
    {
    public:
        LfoCard (int index, ModMatrixComponent& owner);
        void resized() override;
        void paint (juce::Graphics& g) override;
        void setLfo (const Lfo& lfo);
        Lfo getLfo() const;
        void setLevel (float level01);

    private:
        ModMatrixComponent& owner;
        juce::Label title;
        juce::ToggleButton enable { "On" };
        juce::ComboBox shape;
        juce::ToggleButton sync { "Sync" };
        juce::Slider rate;
        juce::ComboBox syncDiv;
        juce::Slider phase;
        juce::ToggleButton bipolar { "Bipolar" };
        float level = 0.0f;
        bool syncing = false;
        void push();
    };

    class RouteRow : public juce::Component
    {
    public:
        RouteRow (ModMatrixComponent& owner);
        void resized() override;
        void setRoute (const ModRoute& route, const std::vector<DrumNode>& nodes, const std::vector<Wire>& wires);
        ModRoute getRoute() const;
        void setRowIndex (int i) { rowIndex = i; }

    private:
        ModMatrixComponent& owner;
        int rowIndex = 0;
        juce::ToggleButton enable;
        juce::ComboBox source;
        juce::ComboBox target;
        juce::ComboBox scope;
        juce::Slider amount;
        juce::TextButton remove { "×" };
        bool syncing = false;
        void rebuildScope (ModTarget t, const std::vector<DrumNode>& nodes, const std::vector<Wire>& wires,
                           const juce::String& nodeId, const juce::String& wireId);
        void push();
    };

    void timerCallback() override;
    void rebuildRoutes();
    void pushLfos();
    void pushRoutes();
    void addRoute();

    ChainEngine& engine;
    std::array<std::unique_ptr<LfoCard>, numLfos> cards;
    juce::Viewport viewport;
    juce::Component routeList;
    juce::OwnedArray<RouteRow> rows;
    juce::TextButton addButton { "+ Add mapping" };
    juce::Label routesHeader;
    bool syncing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModMatrixComponent)
};
