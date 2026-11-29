#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

/** JUCE treats bare char* literals as ASCII; route UTF-8 UI text through this. */
inline juce::String ui (const char* utf8) { return juce::String::fromUTF8 (utf8); }

enum class DrumKind
{
    kick = 0,
    snare,
    hat,
    openhat,
    clap,
    tom,
    rim,
    perc,
    crash,
    sample,
    sub,
    ghostSnare,
    count
};

enum class RollMode
{
    none = 0,
    roll,
    burst,
    stutter,
    speedup,
    slowdown
};

enum class FilterType
{
    off = 0,
    lowpass,
    highpass,
    bandpass
};

inline const char* drumKindName (DrumKind k)
{
    switch (k)
    {
        case DrumKind::kick:    return "KICK";
        case DrumKind::snare:   return "SNARE";
        case DrumKind::hat:     return "HAT";
        case DrumKind::openhat: return "OPEN";
        case DrumKind::clap:    return "CLAP";
        case DrumKind::tom:     return "TOM";
        case DrumKind::rim:     return "RIM";
        case DrumKind::perc:    return "PERC";
        case DrumKind::crash:   return "CRASH";
        case DrumKind::sample:  return "SAMPLE";
        case DrumKind::sub:     return "SUB";
        case DrumKind::ghostSnare: return "GHOST SN";
        case DrumKind::count:
        default:                return "?";
    }
}

inline const char* rollModeName (RollMode m)
{
    switch (m)
    {
        case RollMode::none:     return "Off";
        case RollMode::roll:     return "Roll";
        case RollMode::burst:    return "Burst";
        case RollMode::stutter:  return "Stutter";
        case RollMode::speedup:  return "Speed up";
        case RollMode::slowdown: return "Slow down";
        default:                 return "?";
    }
}

/** Timbre controls for the built-in synth voices. */
struct DrumTone
{
    float tone = 0.5f;    // pitch body / filter
    float snap = 0.45f;   // transient / noise amount
    float color = 0.5f;   // brightness / character
};

/** One-shot AHDSR: sustain is held for `gateMs`, then released. */
struct Envelope
{
    float attackMs = 0.5f;
    float holdMs = 0.0f;
    float decayMs = 250.0f;
    float sustain = 0.0f;
    float gateMs = 0.0f;
    float releaseMs = 40.0f;
    float curve = 0.6f;          // 0 linear .. 1 punchy/exponential
    float pitchEnvSemis = 0.0f;  // start offset, decays to 0
    float pitchEnvMs = 30.0f;
};

inline Envelope defaultEnvelopeFor (DrumKind k)
{
    Envelope e;
    switch (k)
    {
        case DrumKind::kick:    e = { 0.5f, 5.0f, 380.0f, 0.0f, 0.0f, 40.0f, 0.7f, 0.0f, 30.0f }; break;
        case DrumKind::snare:   e = { 0.3f, 0.0f, 200.0f, 0.0f, 0.0f, 30.0f, 0.6f, 0.0f, 30.0f }; break;
        case DrumKind::hat:     e = { 0.1f, 0.0f, 60.0f, 0.0f, 0.0f, 15.0f, 0.7f, 0.0f, 30.0f }; break;
        case DrumKind::openhat: e = { 0.3f, 0.0f, 420.0f, 0.0f, 0.0f, 60.0f, 0.5f, 0.0f, 30.0f }; break;
        case DrumKind::clap:    e = { 0.3f, 0.0f, 240.0f, 0.0f, 0.0f, 40.0f, 0.6f, 0.0f, 30.0f }; break;
        case DrumKind::tom:     e = { 0.5f, 0.0f, 320.0f, 0.0f, 0.0f, 40.0f, 0.55f, 0.0f, 30.0f }; break;
        case DrumKind::rim:     e = { 0.0f, 0.0f, 45.0f, 0.0f, 0.0f, 10.0f, 0.8f, 0.0f, 30.0f }; break;
        case DrumKind::crash:   e = { 1.0f, 0.0f, 1300.0f, 0.0f, 0.0f, 200.0f, 0.4f, 0.0f, 30.0f }; break;
        case DrumKind::perc:    e = { 0.3f, 0.0f, 150.0f, 0.0f, 0.0f, 25.0f, 0.65f, 0.0f, 30.0f }; break;
        case DrumKind::sample:  e = { 1.0f, 0.0f, 50.0f, 1.0f, 4000.0f, 60.0f, 0.3f, 0.0f, 30.0f }; break;
        case DrumKind::sub:     e = { 2.0f, 30.0f, 900.0f, 0.0f, 0.0f, 150.0f, 0.35f, 0.0f, 30.0f }; break;
        case DrumKind::ghostSnare: e = { 0.5f, 0.0f, 110.0f, 0.0f, 0.0f, 25.0f, 0.6f, 0.0f, 30.0f }; break;
        case DrumKind::count:
        default: break;
    }
    return e;
}

/** Per-module insert effects and send levels. */
struct ModuleFx
{
    FilterType filterType = FilterType::off;
    float cutoffHz = 8000.0f;
    float resonance = 0.2f;
    float drive = 0.0f;
    float crush = 0.0f;
    float pan = 0.0f;         // -1 .. 1
    float delaySend = 0.0f;
    float reverbSend = 0.0f;
};

/** Values a single hit can override. Each value only applies when its flag is on. */
struct LockSet
{
    bool delayOn = false;   float delaySend = 0.6f;
    bool reverbOn = false;  float reverbSend = 0.6f;
    bool filterOn = false;  float cutoffHz = 1200.0f;
    bool pitchOn = false;   float pitchSemis = 0.0f;   // added to module pitch
    bool decayOn = false;   float decayScale = 1.0f;   // multiplies decay, gate, release
    bool levelOn = false;   float level = 1.0f;        // multiplies module gain

    bool any() const { return delayOn || reverbOn || filterOn || pitchOn || decayOn || levelOn; }
};

constexpr int lockSteps = 16;

struct DrumNode
{
    juce::String id;
    juce::String label;
    DrumKind kind = DrumKind::kick;
    float x = 0.0f;
    float y = 0.0f;
    float rollChance = 0.15f;
    RollMode rollMode = RollMode::roll;
    float gain = 0.9f;
    float pitch = 0.0f;
    int seedEvery = 0;
    DrumTone tone;
    Envelope env;
    ModuleFx fx;
    juce::String samplePath;
    juce::String sampleName;
    bool useSample = false;
    float sampleStart = 0.0f; // 0 .. 0.95 of the file
    bool sampleReverse = false;

    float ghostChance = 0.0f;  // odds a hit plays as a soft ghost note
    float ghostLevel = 0.35f;  // ghost velocity relative to a normal hit
    float flamChance = 0.0f;   // odds of a grace hit just before the main hit
    float flamMs = 22.0f;

    float pitchDrift = 0.0f;    // semitones of slow wander
    float velocityDrift = 0.0f; // 0..1
    float chanceDrift = 0.0f;   // 0..1, wanders outgoing connection odds
    float driftRate = 0.3f;     // 0 = over 8 bars .. 1 = every beat

    std::array<LockSet, lockSteps> stepLocks {};
    bool flashing = false;
};

struct Wire
{
    juce::String id;
    juce::String from;
    juce::String to;
    float chance = 0.7f; // 0..1 path weight / probability
    int delay = 1;       // 16ths
    LockSet locks;       // applied to hits that arrive through this connection
};

struct FxRates
{
    float dropout = 0.05f;
    float tapeStop = 0.02f;
    float reverbThrow = 0.04f;
    float halfTime = 0.03f;
};

/** Delay time choices, in 16th notes. */
inline const std::array<int, 6>& delayDivisionSteps()
{
    static const std::array<int, 6> steps { 1, 2, 3, 4, 6, 8 };
    return steps;
}

inline juce::StringArray delayDivisionNames()
{
    return { "1/16", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2" };
}

struct MasterFx
{
    int delayDivision = 2;
    float delayFeedback = 0.45f;
    float delayTone = 0.5f;
    float delayMix = 0.8f;
    float reverbSize = 0.65f;
    float reverbDamping = 0.45f;
    float reverbWidth = 1.0f;
    float reverbMix = 0.8f;
    float filter = 0.0f;   // -1 lowpass .. 0 off .. +1 highpass
    float glue = 0.2f;
    float output = 0.8f;
};

struct MachineSettings
{
    float bpm = 140.0f;
    float chaos = 0.25f;
    float damage = 0.15f;
    float swing = 0.0f;     // 0 = straight (50%) .. 1 = 75%
    int swingGrid = 0;      // 0 = 16ths, 1 = 8ths
    bool locked = false;
    bool running = false;
    FxRates fx;
    MasterFx master;
};

struct FireEvent
{
    juce::String nodeId;
    juce::String wireId;
    int step = 0;
    float velocity = 1.0f;
    RollMode rollMode = RollMode::none;
    bool ghost = false;
    bool flam = false;
};

struct Patch
{
    juce::String name;
    std::vector<DrumNode> nodes;
    std::vector<Wire> wires;
    MachineSettings settings;
};
