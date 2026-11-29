#pragma once

#include <JuceHeader.h>
#include <vector>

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

/** Per-hit synth shaping (also used when a sample is loaded). */
struct DrumTone
{
    float decay = 0.5f;   // 0 short .. 1 long
    float tone = 0.5f;    // pitch body / filter
    float snap = 0.45f;   // transient / noise amount
    float color = 0.5f;   // brightness / character
};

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
    juce::String samplePath;
    juce::String sampleName;
    bool useSample = false;
    bool flashing = false;
};

struct Wire
{
    juce::String id;
    juce::String from;
    juce::String to;
    float chance = 0.7f; // 0..1 path weight / probability
    int delay = 1;       // 16ths
};

struct FxRates
{
    float dropout = 0.05f;
    float tapeStop = 0.02f;
    float reverbThrow = 0.04f;
    float halfTime = 0.03f;
};

struct MachineSettings
{
    float bpm = 140.0f;
    float chaos = 0.25f;
    float damage = 0.15f;
    float swing = 0.0f;
    bool locked = false;
    bool running = false;
    FxRates fx;
};

struct FireEvent
{
    juce::String nodeId;
    int step = 0;
    float velocity = 1.0f;
    RollMode rollMode = RollMode::none;
};

struct Patch
{
    juce::String name;
    std::vector<DrumNode> nodes;
    std::vector<Wire> wires;
    MachineSettings settings;
};
