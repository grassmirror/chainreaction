#pragma once

#include "ChainEngine.h"
#include "LockEditor.h"
#include <JuceHeader.h>

/** Opal-style step grid: one lane per module, velocity cells, chance + locks. */
class SequencerComponent : public juce::Component,
                           private juce::Timer
{
public:
    explicit SequencerComponent (ChainEngine& engine);
    ~SequencerComponent() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    void selectNode (const juce::String& id);
    void clearSelection();
    void refresh();
    juce::String getSelectedNodeId() const { return selectedNodeId; }
    int getSelectedStep() const { return selectedStep; }

    std::function<void (const DrumNode&)> onNodeSelected;
    std::function<void()> onPatchChanged;

private:
    void timerCallback() override;
    void refreshFromEngine();
    void pushSelectedStep();
    void syncDetailControls (bool notify);
    DrumNode* findSelected (std::vector<DrumNode>& nodes);
    juce::Rectangle<int> laneBounds (int index) const;
    juce::Rectangle<int> stepCell (int laneIndex, int step) const;
    juce::Rectangle<int> lengthHit (int laneIndex) const;
    int hitLane (juce::Point<int> p) const;
    int hitStep (int laneIndex, juce::Point<int> p) const;
    void setVelocityAt (int laneIndex, int step, float velocity);
    void layoutDetail();

    ChainEngine& engine;
    std::vector<DrumNode> nodes;
    juce::String selectedNodeId;
    int selectedStep = 0;
    int scrollY = 0;
    int playheadStep = 0;

    bool draggingVelocity = false;
    bool stepWasActiveOnDown = false;
    int dragLane = -1;
    int dragStep = -1;

    juce::Label chanceLabel;
    juce::Slider chanceSlider;
    juce::Label lengthLabel;
    juce::Slider lengthSlider;
    juce::Label lockHint;
    LockEditor lockEditor;
    juce::TextButton clearStepButton { "Clear step" };
    juce::TextButton clearLaneButton { "Clear lane" };

    // Pattern generator toolbar
    void rollPattern (bool laneOnly);
    void showFavouritesMenu();
    void patternChanged (const juce::String& status);
    juce::ComboBox styleBox;
    juce::Label variationLabel;
    juce::Slider variationSlider;
    juce::TextButton rollButton { "Roll pattern" };
    juce::TextButton rollLaneButton { "Roll lane" };
    juce::TextButton varyButton { "Vary" };
    juce::TextButton likeButton { "Like" };
    juce::TextButton favouritesButton { "Favourites" };
    juce::Label patternStatus;
    std::vector<Patterns::Favourite> favourites;
    Patterns::Style lastStyle = Patterns::Style::any;

    bool syncing = false;

    static constexpr int labelW = 92;
    static constexpr int lengthW = 52;
    static constexpr int laneH = 52;
    static constexpr int laneGap = 6;
    static constexpr int detailH = 220;
    static constexpr int headerH = 28;
    static constexpr int toolbarH = 40;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SequencerComponent)
};
