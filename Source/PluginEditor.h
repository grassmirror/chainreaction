#pragma once

#include "PatchGraphComponent.h"
#include "PluginProcessor.h"

/** Compact labeled slider used throughout the editor. */
class LabeledSlider : public juce::Component
{
public:
    LabeledSlider (const juce::String& labelText, juce::Slider::SliderStyle style = juce::Slider::LinearHorizontal);

    void resized() override;
    juce::Slider& getSlider() { return slider; }
    void setEnabled (bool shouldBeEnabled);

private:
    juce::Label label;
    juce::Slider slider;
};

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
    void clearInspector();
    void applyNodeFromUi();
    void applyWireFromUi();
    void saveUserPreset();
    void loadUserPreset();
    void styleCombo (juce::ComboBox& box);
    void styleButton (juce::TextButton& button, juce::Colour accent);

    ChainReactionAudioProcessor& proc;
    PatchGraphComponent graph;

    juce::Label brandLabel;
    juce::Label subtitleLabel;
    juce::Label sectionMachine;
    juce::Label sectionFx;
    juce::Label inspectorTitle;
    juce::Label inspectorHint;

    juce::TextButton playButton { "Play" };
    juce::TextButton lockButton { "Lock" };
    juce::TextButton randomizeButton { "Randomize" };
    juce::TextButton saveButton { "Save" };
    juce::TextButton loadButton { "Load" };
    juce::TextButton deleteButton { "Delete" };
    juce::TextButton clearSampleButton { "Clear sample" };

    juce::ComboBox presetBox;
    juce::ComboBox addKindBox;
    juce::ComboBox kindBox;
    juce::ComboBox rollModeBox;

    LabeledSlider bpmSlider { "BPM" };
    LabeledSlider chaosSlider { "Chaos" };
    LabeledSlider damageSlider { "Damage" };
    LabeledSlider swingSlider { "Swing" };
    LabeledSlider dropoutSlider { "Dropout %" };
    LabeledSlider tapeSlider { "Tape stop %" };
    LabeledSlider reverbSlider { "Reverb throw %" };
    LabeledSlider halfSlider { "Half-time %" };

    LabeledSlider rollSlider { "Roll chance" };
    LabeledSlider gainSlider { "Gain" };
    LabeledSlider pitchSlider { "Pitch (st)" };
    LabeledSlider seedSlider { "Seed every" };
    LabeledSlider decaySlider { "Decay" };
    LabeledSlider toneSlider { "Tone" };
    LabeledSlider snapSlider { "Snap" };
    LabeledSlider colorSlider { "Color" };
    LabeledSlider chanceSlider { "Connection %" };
    LabeledSlider delaySlider { "Delay (16ths)" };

    juce::String inspectNodeId;
    juce::String inspectWireId;
    bool syncing = false;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChainReactionAudioProcessorEditor)
};
