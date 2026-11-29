#pragma once

#include "Types.h"
#include <atomic>

class DrumSynth
{
public:
    void prepare (double sampleRate, int samplesPerBlock);
    void reset();

    void setDamage (float amount01);
    void setTapeRate (float rate01); // 1 = normal, ~0 = stopped
    void throwReverb (float amount = 0.55f);

    void trigger (DrumKind kind, float velocity, float pitchSemis, float gain, RollMode roll, double timeInSamples);

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    float getTapeRate() const { return tapeRate.load(); }

private:
    struct Voice
    {
        bool active = false;
        DrumKind kind = DrumKind::kick;
        RollMode roll = RollMode::none;
        int age = 0;
        int length = 0;
        float velocity = 1.0f;
        float pitch = 0.0f;
        float gain = 1.0f;
        float phase = 0.0f;
        float phase2 = 0.0f;
        float freq = 100.0f;
        int subHit = 0;
        int nextSubAt = 0;
        int maxSubs = 1;
    };

    void startVoice (DrumKind kind, float velocity, float pitch, float gain, RollMode roll);
    void renderVoice (Voice& v, float* L, float* R, int n);
    float noise() { return rng.nextFloat() * 2.0f - 1.0f; }

    double sr = 44100.0;
    std::array<Voice, 32> voices {};
    juce::Random rng { 0xC0FFEE };

    // Simple one-pole + feedback delay as "reverb throw"
    float reverbAmt = 0.0f;
    std::vector<float> delayL, delayR;
    int delayPos = 0;

    // Soft clipper amount
    float drive = 0.0f;
    std::atomic<float> tapeRate { 1.0f };

    float softClip (float x) const;
};
