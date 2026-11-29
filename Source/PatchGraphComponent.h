#pragma once

#include "ChainEngine.h"
#include <JuceHeader.h>

class PatchGraphComponent : public juce::Component,
                            private juce::Timer
{
public:
    explicit PatchGraphComponent (ChainEngine& engine);
    ~PatchGraphComponent() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override {}
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    bool keyPressed (const juce::KeyPress& key) override;

    std::function<void (const DrumNode&)> onNodeSelected;
    std::function<void (const Wire&)> onWireSelected;

private:
    void timerCallback() override;
    juce::Rectangle<float> nodeBounds (const DrumNode& n) const;
    void drawWire (juce::Graphics& g, const Wire& w, const DrumNode* a, const DrumNode* b, bool selected);

    ChainEngine& engine;
    juce::String selectedNode;
    juce::String selectedWire;
    juce::String dragNode;
    juce::String wireFrom;
    juce::Point<float> wireDragPos;
    bool wiring = false;
    juce::StringArray flashIds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PatchGraphComponent)
};
