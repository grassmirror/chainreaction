#pragma once

#include "Types.h"
#include <atomic>
#include <unordered_map>

struct VoiceTrigger
{
    DrumKind kind = DrumKind::kick;
    float velocity = 1.0f;
    float pitchSemis = 0.0f;
    float gain = 0.9f;
    RollMode roll = RollMode::none;
    DrumTone tone;
    const juce::AudioBuffer<float>* sample = nullptr;
};

class DrumSynth
{
public:
    void prepare (double sampleRate, int samplesPerBlock);
    void reset();

    void setDamage (float amount01);
    void setTapeRate (float rate01);
    void throwReverb (float amount = 0.55f);

    void trigger (const VoiceTrigger& trig);

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    float getTapeRate() const { return tapeRate.load(); }

private:
    struct Voice
    {
        bool active = false;
        bool isSample = false;
        DrumKind kind = DrumKind::kick;
        RollMode roll = RollMode::none;
        DrumTone tone;
        int age = 0;
        int length = 0;
        float velocity = 1.0f;
        float pitch = 0.0f;
        float gain = 1.0f;
        float phase = 0.0f;
        float phase2 = 0.0f;
        float freq = 100.0f;
        float samplePos = 0.0f;
        float sampleInc = 1.0f;
        const juce::AudioBuffer<float>* sample = nullptr;
        int subHit = 0;
        int maxSubs = 1;
    };

    void startVoice (const VoiceTrigger& trig);
    void renderVoice (Voice& v, float* L, float* R, int n);
    float noise() { return rng.nextFloat() * 2.0f - 1.0f; }
    float softClip (float x) const;

    double sr = 44100.0;
    std::array<Voice, 32> voices {};
    juce::Random rng { 0xC0FFEE };

    float reverbAmt = 0.0f;
    std::vector<float> delayL, delayR;
    int delayPos = 0;
    float drive = 0.0f;
    std::atomic<float> tapeRate { 1.0f };
};
