#pragma once

#include "PatchGraphComponent.h"
#include "PluginProcessor.h"

class ChainReactionAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit ChainReactionAudioProcessorEditor (ChainReactionAudioProcessor&);
    ~ChainReactionAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void syncFromEngine();
    void pushSettings();
    void showNodeInspector (const DrumNode& n);
    void showWireInspector (const Wire& w);

    ChainReactionAudioProcessor& proc;
    PatchGraphComponent graph;

    juce::TextButton playButton { "PLAY" };
    juce::TextButton lockButton { "LOCK" };
    juce::ComboBox presetBox;
    juce::ComboBox addKindBox;

    juce::Slider bpmSlider, chaosSlider, damageSlider, swingSlider;
    juce::Slider dropoutSlider, tapeSlider, reverbSlider, halfSlider;

    juce::Label titleLabel, inspectorLabel;
    juce::Slider rollSlider, chanceSlider, delaySlider, gainSlider, pitchSlider, seedSlider;
    juce::ComboBox rollModeBox, kindBox;
    juce::TextButton deleteButton { "DELETE" };

    juce::String inspectNodeId;
    juce::String inspectWireId;
    bool syncing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChainReactionAudioProcessorEditor)
};
