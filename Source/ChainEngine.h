#pragma once

#include "DrumSynth.h"
#include "Types.h"
#include <deque>
#include <memory>
#include <unordered_map>

class ChainEngine
{
public:
    void setPatch (const Patch& patch);
    Patch getPatch() const;

    void setSettings (const MachineSettings& s);
    MachineSettings getSettings() const { return settings; }

    void prepare (double sampleRate, int samplesPerBlock);
    void reset();
    void setPlaying (bool shouldPlay);
    bool isPlaying() const { return settings.running; }

    void setHostTempo (double bpm);
    void setHostPlaying (bool hostIsPlaying);

    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiOut);

    std::vector<DrumNode> getNodes() const;
    std::vector<Wire> getWires() const;
    void updateNodePosition (const juce::String& id, float x, float y);
    void updateNode (const DrumNode& node);
    void updateWire (const Wire& wire);
    juce::String addNode (DrumKind kind, float x, float y);
    void removeNode (const juce::String& id);
    bool addWire (const juce::String& from, const juce::String& to);
    void removeWire (const juce::String& id);
    juce::StringArray consumeFlashes();

    bool loadSampleOntoNode (const juce::String& nodeId, const juce::File& file);
    void clearSampleOnNode (const juce::String& nodeId);

    /** Randomize wire chances/delays and light node variation — keeps graph topology. */
    void randomizePattern();

    bool savePatchToFile (const juce::File& file) const;
    bool loadPatchFromFile (const juce::File& file);

    DrumSynth& getSynth() { return synth; }

private:
    struct Pulse
    {
        juce::String nodeId;
        int step = 0;
        float velocity = 1.0f;
        juce::String wireId; // connection the pulse travelled along (empty for seeds)
    };

    struct Hit
    {
        float velocity = 1.0f;
        RollMode mode = RollMode::none;
        bool ghost = false;
        bool flam = false;
        float pitchOffset = 0.0f;
        juce::String wireId;
    };

    void advanceStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void fireNode (const Pulse& pulse, int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void triggerNodeSound (const DrumNode& node, const Hit& hit, int stepIndex, int sampleOffset, juce::MidiBuffer& midiOut);
    /** Smooth value-noise in -1..1 that wanders at the node's drift rate. */
    float driftValue (const DrumNode& node, int channel) const;
    float effectiveChance (const Wire& w, const DrumNode& from) const;
    const Wire* findWire (const juce::String& id) const;
    DrumNode* findNode (const juce::String& id);
    const DrumNode* findNode (const juce::String& id) const;
    int midiNoteFor (DrumKind k) const;

    Patch patch;
    MachineSettings settings;
    DrumSynth synth;

    double sr = 44100.0;
    double samplesPerSixteenth = 5512.5;
    double sampleCounter = 0.0;
    int globalStep = 0;
    bool halfTime = false;
    int tapeStopSamplesLeft = 0;
    int dropoutSamplesLeft = 0;

    std::deque<Pulse> pending;
    std::vector<FireEvent> lockedPattern;
    bool recordingLock = false;

    juce::StringArray recentFires;
    juce::CriticalSection lock;
    juce::Random rng { 0xBADC0DE };

    double hostBpm = 0.0;
    bool followHostTransport = false;

    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
    };

    juce::AudioFormatManager formatManager;
    std::unordered_map<std::string, SampleData> samples;

    bool decodeSample (const juce::File& file, SampleData& out);
};
