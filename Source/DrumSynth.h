#pragma once

#include "Types.h"
#include <atomic>
#include <unordered_map>

struct VoiceTrigger
{
    juce::String nodeId;
    DrumKind kind = DrumKind::kick;
    float velocity = 1.0f;
    float pitchSemis = 0.0f;
    float gain = 0.9f;
    RollMode roll = RollMode::none;
    DrumTone tone;
    float cloudGrain = 0.4f;
    float cloudSpray = 0.25f;
    float cloudFreeze = 0.0f;
    BassSculpt bass;
    Envelope env;
    ModuleFx fx;
    const juce::AudioBuffer<float>* sample = nullptr;
    double sampleRate = 44100.0;
    float sampleStart = 0.0f;
    float sampleEnd = 1.0f;
    float sampleFadeIn = 0.02f;
    float sampleFadeOut = 0.08f;
    bool sampleReverse = false;
    int startDelay = 0; // samples to wait before sounding (block offset, flam grace)
};

class DrumSynth
{
public:
    void prepare (double sampleRate, int samplesPerBlock);
    void reset();

    void setDamage (float amount01);
    void setTapeRate (float rate01);
    void throwReverb (float amount = 0.55f);
    void setMaster (const MasterFx& m) { master = m; }
    void setTempo (double bpm) { tempo = juce::jmax (20.0, bpm); }

    void trigger (const VoiceTrigger& trig);

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    float getTapeRate() const { return tapeRate.load(); }

    /** Peak levels 0..1 per node id since last call (decays held peaks). */
    std::unordered_map<std::string, float> consumeNodePeaks();

    /** Envelope level at `ms` after the hit; sets `finished` once fully released. */
    static float envelopeLevel (const Envelope& e, float ms, bool& finished);

private:
    struct Svf
    {
        float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 2.0f;
        void setup (double sr, float cutoffHz, float resonance01);
        float process (float x, float& ic1, float& ic2, FilterType type) const;
    };

    struct Voice
    {
        bool active = false;
        bool isSample = false;
        juce::String nodeId;
        DrumKind kind = DrumKind::kick;
        RollMode roll = RollMode::none;
        DrumTone tone;
        Envelope env;
        ModuleFx fx;
        float eqLowZ = 0.0f, eqHighZ = 0.0f;
        float eqLowZR = 0.0f, eqHighZR = 0.0f;
        int age = 0;
        int delayLeft = 0;
        float velocity = 1.0f;
        float gain = 1.0f;
        float phase = 0.0f;
        float phase2 = 0.0f;
        float phase3 = 0.0f;
        float hpz = 0.0f;
        float texMorph = 0.5f;   // per-hit: dust ↔ clay ↔ scrape (also chord voicing seed)
        float texBright = 0.4f;  // per-hit filter openness
        float texLpZ = 0.0f;     // softener / sting filter state
        float cloudGrain = 0.4f;
        float cloudSpray = 0.25f;
        float cloudFreeze = 0.0f;
        float grainPos = 0.0f;
        float grainRatio = 1.0f;
        float freezeZ = 0.0f;
        BassSculpt bass;
        float bassLfoPhase = 0.0f;
        float bassOttEnv = 0.0f;
        float freq = 100.0f;
        float pitchRatio = 1.0f;
        double samplePos = 0.0;
        double sampleStartPos = 0.0;
        double sampleEndPos = 0.0;
        double sampleFadeInSamples = 0.0;
        double sampleFadeOutSamples = 0.0;
        double sampleInc = 1.0;
        bool reverse = false;
        const juce::AudioBuffer<float>* sample = nullptr;
        bool envDone = false;
        int subHit = 0;
        int maxSubs = 1;
        int subInterval = 0;
        Svf filter;
        float ic1L = 0.0f, ic2L = 0.0f, ic1R = 0.0f, ic2R = 0.0f;
        int crushCounter = 0;
        float crushL = 0.0f, crushR = 0.0f;
        float panL = 1.0f, panR = 1.0f;
    };

    void startVoice (const VoiceTrigger& trig);
    void restartSubHit (Voice& v);
    float renderSynthSource (Voice& v, float tSec, float pitchMul);
    void renderVoice (Voice& v, int n);
    float applyModuleEq (float x, Voice& v, float& lowZ, float& highZ) const;
    float noise() { return rng.nextFloat() * 2.0f - 1.0f; }
    float softClip (float x) const;
    void ensureScratch (int n);
    void notePeak (const juce::String& nodeId, float level);

    double sr = 44100.0;
    std::array<Voice, 32> voices {};
    juce::Random rng { 0xC0FFEE };

    juce::AudioBuffer<float> dryBus, delayBus, reverbBus;

    MasterFx master;
    double tempo = 120.0;
    float throwAmt = 0.0f;
    float drive = 0.0f;
    std::atomic<float> tapeRate { 1.0f };

    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    float delaySmoothed = 0.0f;
    float dlyLpL = 0.0f, dlyLpR = 0.0f, dlyHpL = 0.0f, dlyHpR = 0.0f;
    float dlyWowPhase = 0.0f;
    float dlySpreadL = 0.0f, dlySpreadR = 0.0f;

    juce::Reverb reverb;

    Svf masterFilter;
    float mfIc1L = 0.0f, mfIc2L = 0.0f, mfIc1R = 0.0f, mfIc2R = 0.0f;
    float glueEnv = 0.0f;

    std::array<float, 128> tapeRingL {}, tapeRingR {};
    int tapeRingPos = 0;
    float tapeWowPhase = 0.0f;
    float tapeDropGain = 1.0f;
    int tapeDropLeft = 0;

    std::unordered_map<std::string, float> nodePeaks;
    juce::CriticalSection peakLock;
};
