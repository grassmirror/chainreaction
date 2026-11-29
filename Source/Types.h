#pragma once

#include <JuceHeader.h>
#include <array>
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
        case DrumKind::snare:   return "SNAR";
        case DrumKind::hat:     return "HH";
        case DrumKind::openhat: return "OH";
        case DrumKind::clap:    return "CLAP";
        case DrumKind::tom:     return "TOM";
        case DrumKind::rim:     return "RIM";
        case DrumKind::perc:    return "PERC";
        case DrumKind::crash:   return "CRSH";
        default:                return "?";
    }
}

inline const char* rollModeName (RollMode m)
{
    switch (m)
    {
        case RollMode::none:     return "OFF";
        case RollMode::roll:     return "ROLL";
        case RollMode::burst:    return "BRST";
        case RollMode::stutter:  return "STUT";
        case RollMode::speedup:  return "FAST";
        case RollMode::slowdown: return "SLOW";
        default:                 return "?";
    }
}

struct DrumNode
{
    juce::String id;
    juce::String label;
    DrumKind kind = DrumKind::kick;
    float x = 0.0f;
    float y = 0.0f;
    float rollChance = 0.15f;   // 0..1
    RollMode rollMode = RollMode::roll;
    float gain = 0.9f;
    float pitch = 0.0f;         // semitones
    int seedEvery = 0;          // 16ths; 0 = never
    bool flashing = false;
};

struct Wire
{
    juce::String id;
    juce::String from;
    juce::String to;
    float chance = 0.7f;        // relative weight 0..1
    int delay = 1;              // 16ths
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
