#pragma once

#include "DrumSynth.h"
#include "Patterns.h"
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
    int getGlobalStep() const;
    void updateNodePosition (const juce::String& id, float x, float y);
    void updateNode (const DrumNode& node);
    void updateWire (const Wire& wire);
    juce::String addNode (DrumKind kind, float x, float y);
    void removeNode (const juce::String& id);
    bool addWire (const juce::String& from, const juce::String& to);
    /** For sequencer-only patches opened in Reaction/Neural: if there are no wires, add a starter loop
        (first kick, or first module, feeds the rest) and make sure something seeds. Returns true if changed. */
    bool ensureStarterWires();
    void removeWire (const juce::String& id);
    juce::StringArray consumeFlashes();

    std::array<Lfo, numLfos> getLfos() const;
    void setLfos (const std::array<Lfo, numLfos>& lfos);
    std::vector<ModRoute> getModRoutes() const;
    void setModRoutes (const std::vector<ModRoute>& routes);
    /** Current LFO outputs in -1..1 (bipolar) or 0..1 (unipolar), for meters / UI. */
    std::array<float, numLfos> getLfoLevels() const;

    /** Per-node neural activation 0..1 for graph glow (empty if not in neural mode). */
    std::unordered_map<std::string, float> getNeuralActivations() const;
    void resetNeuralState();

    /** Live peak meters 0..~1 per node for the mixer. */
    std::unordered_map<std::string, float> getNodeMeters();

    bool loadSampleOntoNode (const juce::String& nodeId, const juce::File& file);
    void clearSampleOnNode (const juce::String& nodeId);
    /** Downsampled absolute peaks for waveform UI (empty / zeros if no sample). */
    std::vector<float> getSamplePeaks (const juce::String& nodeId, int numBins) const;
    double getSampleLengthSeconds (const juce::String& nodeId) const;

    /** Randomize selected groups — keeps graph topology / module count. */
    void randomizePattern (const RandomizeOptions& options = {});

    /** Apply a sound/FX/master palette pack — keeps graph, steps, samples, mode. */
    bool applyPalette (const juce::String& name);

    /** Mutate sounds around their current values, biased toward a family.
        Empty `onlyNodeId` = every module. */
    void mutateSoundDna (SoundDnaFamily family, float amount, const juce::String& onlyNodeId = {});

    /** Sequencer steps only — sounds, FX and machine stay as they are. Empty onlyNodeId = every lane. */
    Patterns::Style generatePattern (Patterns::Style style, float variation, const juce::String& onlyNodeId = {},
                          const std::vector<Patterns::Favourite>& favourites = {});
    void varyPattern (float amount, const juce::String& onlyNodeId = {});
    void applyPatternFavourite (const Patterns::Favourite& fav, const juce::String& onlyNodeId = {});
    Patterns::Favourite capturePattern (Patterns::Style style, const juce::String& name) const;

    /** Preview one module on the next audio block. Does not propagate the graph. */
    void auditionNode (const juce::String& id);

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
        bool fromSequencer = false;
        int seqStepIndex = 0;
    };

    void advanceStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void advanceSequencerStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void advanceNeuralStep (int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void fireNode (const Pulse& pulse, int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset);
    void fireNeuralNode (const juce::String& nodeId, float velocity, const juce::String& wireId,
                         int stepIndex, juce::MidiBuffer& midiOut, int sampleOffset,
                         bool applyInhibition = true);
    void neuralInhibitOthers (const juce::String& exceptId);
    void ensureNeuralWeights();
    int neuralRefractorySteps (const DrumNode& node) const;
    float neuralMetricBias (const DrumNode& node, int stepIndex) const;
    int neuralMaxFires() const;
    bool neuralIsRefractory (const juce::String& nodeId, int stepIndex) const;
    void triggerNodeSound (const DrumNode& node, const Hit& hit, int stepIndex, int sampleOffset, juce::MidiBuffer& midiOut);
    void playAudition (DrumNode& node, juce::MidiBuffer& midiOut);
    void triggerLayer (const DrumNode& node, const VoiceTrigger& main);
    void driftNeuralTone (DrumNode& node, const juce::String& wireId);
    void recordLockEvent (const juce::String& nodeId, const Hit& hit, int stepIndex, float velocity);
    /** Smooth value-noise in -1..1 that wanders at the node's drift rate. */
    float driftValue (const DrumNode& node, int channel) const;
    float effectiveChance (const Wire& w, const DrumNode& from) const;
    void advanceLfos (int numSamples);
    float lfoOutput (int index) const;
    float modDepth (ModTarget target, const juce::String& nodeId = {}, const juce::String& wireId = {}) const;
    static float modulate01 (float base, float depth);
    static float modulateMs (float base, float depth);
    static float modulateHz (float base, float depth);
    MachineSettings modulatedSettings() const;
    void applyNodeModulation (VoiceTrigger& trig, const DrumNode& node) const;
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
    juce::String pendingAudition;

    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
    };

    juce::AudioFormatManager formatManager;
    std::unordered_map<std::string, SampleData> samples;

    std::array<float, numLfos> lfoPhase {};
    std::array<float, numLfos> lfoHeld {};
    mutable std::array<float, numLfos> lfoLevels {};

    std::unordered_map<std::string, float> neuralAct;
    std::unordered_map<std::string, int> neuralRefractoryUntil;
    struct ToneHome { float color = 0.5f; float cutoffHz = 8000.0f; };
    std::unordered_map<std::string, ToneHome> toneHome; // where tone drift started
    int neuralSilence = 0;

    bool decodeSample (const juce::File& file, SampleData& out);
};
