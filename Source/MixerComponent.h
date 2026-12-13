#pragma once

#include "ChainEngine.h"
#include <JuceHeader.h>
#include <unordered_map>
#include <vector>

/** Per-module mixer: level, pan, mute/solo, 3-band EQ, peak meters. */
class MixerComponent : public juce::Component,
                       private juce::Timer
{
public:
    explicit MixerComponent (ChainEngine& engine);
    ~MixerComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    void refresh();
    void selectNode (const juce::String& id);

    std::function<void (const DrumNode&)> onNodeSelected;
    std::function<void()> onPatchChanged;

private:
    class Strip : public juce::Component
    {
    public:
        Strip (MixerComponent& owner, const juce::String& nodeId);

        void setNode (const DrumNode& n);
        void setMeter (float level01);
        juce::String getNodeId() const { return nodeId; }

        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override;

    private:
        void pushToEngine();

        MixerComponent& owner;
        juce::String nodeId;
        juce::Label name;
        juce::TextButton mute { "MUTE" }, solo { "SOLO" };
        juce::Slider fader, pan, eqLow, eqMid, eqHigh;
        float meter = 0.0f;
        float meterSmooth = 0.0f;
        bool syncing = false;
    };

    void timerCallback() override;
    void rebuildStrips();

    ChainEngine& engine;
    juce::OwnedArray<Strip> strips;
    juce::String selectedId;
    juce::Viewport viewport;
    juce::Component stripRow;
    std::unordered_map<std::string, float> meters;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixerComponent)
};
