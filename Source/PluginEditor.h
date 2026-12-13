#pragma once

#include "ChainLookAndFeel.h"
#include "LockEditor.h"
#include "MixerComponent.h"
#include "ModMatrixComponent.h"
#include "PatchGraphComponent.h"
#include "PluginProcessor.h"
#include "SampleWaveform.h"
#include "SequencerComponent.h"
#include "ToneShapeView.h"

enum class EditorView
{
    reaction = 0,
    sequencer,
    neural,
    mixer,
    modMatrix
};

/** Caption + pill slider. The value appears only while hovering or dragging;
    double-click it to type an exact value. */
class LabeledSlider : public juce::Component,
                      private juce::Slider::Listener
{
public:
    explicit LabeledSlider (const juce::String& labelText);
    ~LabeledSlider() override;

    void resized() override;
    juce::Slider& getSlider() { return slider; }
    void setEnabled (bool shouldBeEnabled);
    /** Keep the value visible and make it click-to-type (for values you type often, like BPM). */
    void setValueAlwaysVisible (bool shouldShow);

    void mouseEnter (const juce::MouseEvent&) override { updateValueVisibility(); }
    void mouseExit (const juce::MouseEvent&) override { updateValueVisibility(); }

private:
    void sliderValueChanged (juce::Slider*) override;
    void sliderDragStarted (juce::Slider*) override { updateValueVisibility(); }
    void sliderDragEnded (juce::Slider*) override { updateValueVisibility(); }
    void updateValueVisibility();

    juce::Label label, valueLabel;
    juce::Slider slider;
    bool alwaysShowValue = false;
};

class LabeledCombo : public juce::Component
{
public:
    explicit LabeledCombo (const juce::String& labelText);

    void resized() override;
    juce::ComboBox& getCombo() { return combo; }
    void setEnabled (bool shouldBeEnabled);

private:
    juce::Label label;
    juce::ComboBox combo;
};

class SegmentedTabs : public juce::Component
{
public:
    explicit SegmentedTabs (const juce::StringArray& names);

    void paint (juce::Graphics& g) override;
    void resized() override;
    int getSelected() const { return selected; }
    void setSelected (int index);

    std::function<void (int)> onChange;

private:
    juce::OwnedArray<juce::TextButton> buttons;
    int selected = 0;
};

class EnvelopeView : public juce::Component
{
public:
    void setEnvelope (const Envelope& e) { env = e; repaint(); }
    void paint (juce::Graphics& g) override;

private:
    Envelope env;
};

/** 16 cells, one per 16th in the bar. Cells with locks are lit; click to edit. */
class StepStrip : public juce::Component
{
public:
    void setState (int selectedStep, const std::array<bool, lockSteps>& locked);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

    std::function<void (int)> onSelect;

private:
    int selected = 0;
    std::array<bool, lockSteps> hasLock {};
};

class ChainReactionAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit ChainReactionAudioProcessorEditor (ChainReactionAudioProcessor&);
    ~ChainReactionAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void syncFromEngine();
    void pushSettings();
    void showNodeInspector (const DrumNode& n);
    void showWireInspector (const Wire& w);
    void clearInspector();
    void refreshInspectorFromEngine();
    void updateInspectorVisibility();
    void updateBottomVisibility();
    void layoutInspector (juce::Rectangle<int> area);
    void applyNodeFromUi();
    void applyWireFromUi();
    void applyStepLockFromUi();
    void refreshStepStrip (const DrumNode& n);
    void loadSampleIntoSelected();
    void refreshSampleWaveform (const DrumNode& node);
    void saveUserPreset();
    void loadUserPreset();
    void styleCombo (juce::ComboBox& box);
    void styleButton (juce::TextButton& button, juce::Colour accent);
    void setEditorView (EditorView view, bool pushPlaybackMode);
    void updateViewVisibility();
    void showRandomizeMenu();
    void showPaletteMenu();
    void applyRandomize (const RandomizeOptions& options);

    juce::Rectangle<int> inspectorBounds() const;
    juce::Rectangle<int> bottomBounds() const;
    juce::Rectangle<int> bodyBounds() const;

    // Declared first so it outlives every child that uses it.
    juce::SharedResourcePointer<ChainLookAndFeel> lookAndFeel;

    ChainReactionAudioProcessor& proc;
    PatchGraphComponent graph;
    SequencerComponent sequencer;
    MixerComponent mixer;
    ModMatrixComponent modMatrix;
    SegmentedTabs viewTabs { { "Reaction", "Sequencer", "Neural", "Mixer", "Mod" } };
    EditorView editorView = EditorView::reaction;
    EditorView lastPlayView = EditorView::reaction;
    int bottomHeightNow() const;

    juce::Label brandLabel, subtitleLabel;
    juce::Label sectionMachine;
    juce::Label inspectorTitle, inspectorHint;
    juce::TextButton auditionButton { "Hear" };

    juce::TextButton playButton { "Play" };
    juce::TextButton lockButton { "Lock" };
    juce::TextButton randomizeButton { "Randomize" };
    juce::TextButton paletteButton { "Palette" };
    juce::TextButton saveButton { "Save" };
    juce::TextButton loadButton { "Load" };
    juce::TextButton deleteButton { "Delete" };
    juce::ComboBox presetBox;
    juce::ComboBox addKindBox;

    // Global: machine (always visible)
    LabeledSlider bpmSlider { "BPM" };
    LabeledSlider chaosSlider { "Chaos" };
    LabeledSlider swingSlider { "Swing" };
    LabeledCombo swingGridCombo { "Swing on" };

    // Neural engine (visible in Neural view)
    juce::Label sectionNeural;
    LabeledSlider neuralLearnSlider { "Learn rate" };
    LabeledSlider neuralDecaySlider { "Decay" };
    LabeledSlider neuralThreshSlider { "Threshold" };
    LabeledSlider neuralRefractorySlider { "Refractory" };
    LabeledSlider neuralInhibitSlider { "Inhibition" };
    LabeledSlider neuralDensitySlider { "Density" };
    LabeledSlider neuralExploreSlider { "Explore" };
    LabeledSlider neuralMetricSlider { "Metric feel" };
    LabeledSlider neuralToneDriftSlider { "Tone drift" };
    juce::TextButton resetNeuralButton { "Reset memory" };

    // Global: tabbed effects
    SegmentedTabs globalTabs { { "Chaos FX", "Delay", "Reverb", "Master" } };
    LabeledSlider dropoutSlider { "Dropout odds" };
    LabeledSlider tapeSlider { "Tape stop odds" };
    LabeledSlider throwSlider { "Reverb throw odds" };
    LabeledSlider halfSlider { "Half-time odds" };
    LabeledCombo delayTimeCombo { "Delay time" };
    LabeledSlider delayFeedbackSlider { "Feedback" };
    LabeledSlider delayToneSlider { "Tone" };
    LabeledSlider delayDubSlider { "Dub character" };
    LabeledSlider delayMixSlider { "Return level" };
    LabeledSlider reverbSizeSlider { "Size" };
    LabeledSlider reverbDampSlider { "Damping" };
    LabeledSlider reverbWidthSlider { "Width" };
    LabeledSlider reverbMixSlider { "Return level" };
    LabeledSlider masterFilterSlider { "Filter (LP / HP)" };
    LabeledSlider damageSlider { "Drive" };
    LabeledSlider glueSlider { "Glue comp" };
    LabeledSlider tapeGritSlider { "Tape grit" };
    LabeledSlider outputSlider { "Output" };

    // Inspector: module
    SegmentedTabs moduleTabs { { "Sound", "Env", "FX", "Feel", "Locks", "Layer" } };

    LabeledCombo layerKindCombo { "Layer voice" };
    LabeledSlider layerLevelSlider { "Layer level" };
    LabeledSlider layerPitchSlider { "Layer pitch" };
    LabeledSlider layerDecaySlider { "Layer decay" };
    juce::Label layerHint;

    LabeledCombo kindCombo { "Type" };
    LabeledCombo rollModeCombo { "Roll mode" };
    LabeledSlider gainSlider { "Gain" };
    LabeledSlider pitchSlider { "Pitch" };
    LabeledSlider rollSlider { "Roll chance" };
    LabeledSlider seedSlider { "Seed every (16ths)" };
    LabeledSlider toneSlider { "Tone" };
    LabeledSlider snapSlider { "Snap" };
    LabeledSlider colorSlider { "Color" };
    LabeledSlider grainSlider { "Grain" };
    LabeledSlider spraySlider { "Spray" };
    LabeledSlider freezeSlider { "Freeze" };
    LabeledSlider bassSineSlider { "Sine" };
    LabeledSlider bassWobbleSlider { "Wobble" };
    LabeledSlider bassRateSlider { "LFO rate" };
    LabeledSlider bassShapeSlider { "LFO shape" };
    LabeledSlider bassFmRatioSlider { "FM ratio" };
    LabeledSlider bassFmIndexSlider { "FM index" };
    LabeledSlider bassFmDecaySlider { "FM decay" };
    LabeledSlider bassOttSlider { "OTT" };
    LabeledSlider bassGritSlider { "Grit" };
    LabeledSlider bassFilterSlider { "Filter" };
    juce::TextButton randomizeBassButton { "Dice bass" };
    juce::Label bassHint;
    ToneShapeView toneShape;
    SampleWaveform sampleWave;
    LabeledSlider sampleStartSlider { "Start" };
    LabeledSlider sampleEndSlider { "End" };
    LabeledSlider sampleFadeInSlider { "Fade in" };
    LabeledSlider sampleFadeOutSlider { "Fade out" };
    juce::ToggleButton reverseToggle { "Reverse sample" };
    juce::TextButton loadSampleButton { "Load sample..." };
    juce::TextButton clearSampleButton { "Clear sample" };

    EnvelopeView envView;
    LabeledSlider attackSlider { "Attack" };
    LabeledSlider holdSlider { "Hold" };
    LabeledSlider decaySlider { "Decay" };
    LabeledSlider sustainSlider { "Sustain" };
    LabeledSlider gateSlider { "Gate (sustain time)" };
    LabeledSlider releaseSlider { "Release" };
    LabeledSlider curveSlider { "Curve" };
    juce::TextButton resetEnvButton { "Reset to default" };
    LabeledSlider pitchEnvSlider { "Pitch env amount" };
    LabeledSlider pitchEnvTimeSlider { "Pitch env time" };

    LabeledCombo filterTypeCombo { "Filter" };
    LabeledSlider cutoffSlider { "Cutoff" };
    LabeledSlider resonanceSlider { "Resonance" };
    LabeledSlider driveSlider { "Drive" };
    LabeledSlider crushSlider { "Bitcrush" };
    LabeledSlider panSlider { "Pan" };
    LabeledSlider delaySendSlider { "Delay send" };
    LabeledSlider reverbSendSlider { "Reverb send" };

    LabeledSlider ghostChanceSlider { "Ghost chance" };
    LabeledSlider ghostLevelSlider { "Ghost level" };
    LabeledSlider flamChanceSlider { "Flam chance" };
    LabeledSlider flamGapSlider { "Flam gap" };
    LabeledSlider pitchDriftSlider { "Pitch drift" };
    LabeledSlider velocityDriftSlider { "Velocity drift" };
    LabeledSlider chanceDriftSlider { "Chance drift" };
    LabeledSlider driftRateSlider { "Drift speed" };
    juce::Label feelHint;

    StepStrip stepStrip;
    juce::Label stepLockHint;
    LockEditor stepLockEditor;
    juce::TextButton clearStepLockButton { "Clear step" };
    juce::TextButton clearAllStepLocksButton { "Clear all steps" };
    int lockStep = 0;

    // Inspector: wire
    LabeledSlider chanceSlider { "Connection %" };
    LabeledSlider wireDelaySlider { "Delay (16ths)" };
    juce::Label wireLockHint;
    LockEditor wireLockEditor;
    juce::TextButton clearWireLocksButton { "Clear locks" };

    juce::String inspectNodeId;
    juce::String inspectWireId;
    juce::String lastPalette;
    int auditionTick = 0;
    bool syncing = false;
    RandomizeOptions randomizeOptions;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChainReactionAudioProcessorEditor)
};
