#pragma once

#include <JuceHeader.h>
#include <vector>

/** Interactive sample region editor: waveform, start/end, fade-in/out. */
class SampleWaveform : public juce::Component
{
public:
    SampleWaveform();

    void setPeaks (std::vector<float> peaks, double lengthSeconds);
    void setRegion (float start, float end, float fadeIn, float fadeOut, bool reverse);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    std::function<void (float start, float end, float fadeIn, float fadeOut)> onChange;

private:
    enum class Handle { none, start, end, fadeIn, fadeOut, region };

    float xToNorm (float x) const;
    float normToX (float n) const;
    Handle hitHandle (juce::Point<float> p) const;
    void clampRegion();
    void notify();

    std::vector<float> peaks;
    double lengthSec = 0.0;
    float start = 0.0f;
    float end = 1.0f;
    float fadeIn = 0.02f;
    float fadeOut = 0.08f;
    bool reverse = false;

    Handle drag = Handle::none;
    float dragGrab = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleWaveform)
};
