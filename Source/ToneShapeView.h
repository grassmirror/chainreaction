#pragma once

#include "Types.h"
#include <JuceHeader.h>

/** Visual tone/snap/color editor with a live synth-shape sketch. */
class ToneShapeView : public juce::Component
{
public:
    ToneShapeView();

    void setTone (const DrumTone& t);
    void setKind (DrumKind k);
    DrumTone getTone() const { return tone; }

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    std::function<void (DrumTone)> onChange;

private:
    juce::Rectangle<float> padBounds() const;
    juce::Rectangle<float> sketchBounds() const;
    void applyFromPad (juce::Point<float> p);
    void notify();

    DrumTone tone;
    DrumKind kind = DrumKind::kick;
    bool dragging = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToneShapeView)
};
