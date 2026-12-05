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
    blip,
    texture,
    chord,   // dub techno sting / filtered chord stab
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
        case DrumKind::blip:    return "BLIP";
        case DrumKind::texture: return "TEXTURE";
        case DrumKind::chord:   return "STING";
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

/** Second synth voice stacked on a module; fires with every hit. Never a sample. */
struct LayerSlot
{
    bool on = false;
    DrumKind kind = DrumKind::texture;
    float level = 0.5f;   // relative to the main voice
    float pitch = 0.0f;   // semitones on top of module pitch
    float decay = 1.0f;   // scales the layer's own default envelope
};

/** Texture voice: chopped cloud. Ignored by other kinds. */
struct TextureCloud
{
    float grain = 0.4f;   // grain length — speckles ↔ smears
    float spray = 0.25f;  // pitch scatter between grains
    float freeze = 0.0f;  // hold and recirculate the cloud
};

/** Sub / bass sculpt — dubby sine baseline, then wobble + FM + OTT + grit. */
struct BassSculpt
{
    float sine = 1.0f;       // 1 = pure dubby sine, 0 = heavily shaped
    float wobble = 0.0f;     // LFO depth into amp / pitch / filter
    float wobbleRate = 0.35f; // 0 = ~1/2 note .. 1 = 1/16 tremors (tempo-synced)
    float wobbleShape = 0.0f; // 0 sine .. 1 square-ish
    float fmRatio = 2.0f;    // modulator / carrier (0.5 .. 4)
    float fmIndex = 0.0f;    // FM depth — 0 keeps the pure sine baseline
    float fmDecay = 0.55f;   // how fast the index falls off over the hit
    float ott = 0.0f;        // upward compression — brings up the quiet body
    float grit = 0.0f;       // soft saturation / harmonics for dirty flavors
    float filter = 0.45f;    // lowpass openness (filtered flavor)
    int flavor = 0;          // last dice result — cycles Randomize
};

/** Named bass flavors for the Randomize cycle. */
inline juce::StringArray bassFlavorNames()
{
    return { "Dubby sine", "Pressure", "Dirty", "Filtered", "Wobble", "Growl", "FM punch" };
}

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
        // Short technical pling: near-instant attack, chirpy pitch drop, tiny tail.
        case DrumKind::blip:    e = { 0.0f, 0.0f, 48.0f, 0.0f, 0.0f, 14.0f, 0.85f, 14.0f, 16.0f }; break;
        // Soft organic wash: short dusty puff, little sustain — variation lives in the synth.
        case DrumKind::texture: e = { 2.0f, 4.0f, 160.0f, 0.06f, 35.0f, 90.0f, 0.55f, 1.5f, 70.0f }; break;
        // Dub sting: soft attack, long filtered hang, gentle pitch settle.
        case DrumKind::chord:   e = { 8.0f, 20.0f, 1100.0f, 0.15f, 120.0f, 900.0f, 0.4f, -3.0f, 400.0f }; break;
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
    /** Mixer EQ shelves / mid, in dB (−12 .. +12). */
    float eqLow = 0.0f;
    float eqMid = 0.0f;
    float eqHigh = 0.0f;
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

/** Patch plays as reaction graph, step sequencer, or neural net — one at a time. */
enum class PatchMode
{
    reaction = 0,
    sequencer,
    neural
};

inline const char* patchModeName (PatchMode m)
{
    switch (m)
    {
        case PatchMode::reaction:  return "Reaction";
        case PatchMode::sequencer: return "Sequencer";
        case PatchMode::neural:    return "Neural";
        default:                   return "?";
    }
}

/** Controls for the Neural engine — sparse enough to groove, alive enough to move. */
struct NeuralSettings
{
    float learningRate = 0.08f; // how fast weights adapt
    float decay = 0.32f;        // activation fade per 16th
    float threshold = 0.48f;    // must clear this to fire spontaneously
    float refractory = 0.35f;   // post-hit silence (maps ~2–8 sixteenths)
    float inhibition = 0.38f;   // winners gently suppress rivals
    float density = 0.55f;      // 1–2 voices; higher opens a third
    float explore = 0.22f;      // noise / curiosity / off-grid sparks
    float toneDrift = 0.0f;     // Hebbian tone: firing pulls color/cutoff toward the sender
    float metric = 0.42f;       // favor downbeats for heavy drums
};

constexpr int numLfos = 4;

enum class LfoShape
{
    sine = 0,
    triangle,
    saw,
    square,
    sampleHold,
    count
};

inline const char* lfoShapeName (LfoShape s)
{
    switch (s)
    {
        case LfoShape::sine:       return "Sine";
        case LfoShape::triangle:   return "Triangle";
        case LfoShape::saw:        return "Saw";
        case LfoShape::square:     return "Square";
        case LfoShape::sampleHold: return "S&H";
        case LfoShape::count:
        default:                   return "?";
    }
}

/** Sync period choices for LFOs, in 16th notes. */
inline const std::array<int, 8>& lfoSyncSteps()
{
    static const std::array<int, 8> steps { 1, 2, 4, 8, 16, 32, 64, 128 };
    return steps;
}

inline juce::StringArray lfoSyncNames()
{
    return { "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars" };
}

/** Destinations an LFO can modulate. Node/wire fields require a matching id on the route. */
enum class ModTarget
{
    // Module
    gain = 0,
    pitch,
    decay,
    attack,
    hold,
    sustain,
    gate,
    release,
    rollChance,
    ghostChance,
    flamChance,
    tone,
    snap,
    color,
    cutoff,
    resonance,
    drive,
    crush,
    pan,
    delaySend,
    reverbSend,
    sampleStart,
    seqChance,
    seqVelocity,
    // Wire
    wireChance,
    wireDelay,
    // Global / machine
    chaos,
    swing,
    damage,
    masterFilter,
    delayMix,
    reverbMix,
    output,
    count
};

inline bool modTargetNeedsNode (ModTarget t)
{
    return t < ModTarget::wireChance;
}

inline bool modTargetNeedsWire (ModTarget t)
{
    return t == ModTarget::wireChance || t == ModTarget::wireDelay;
}

inline bool modTargetIsGlobal (ModTarget t)
{
    return t >= ModTarget::chaos;
}

inline const char* modTargetName (ModTarget t)
{
    switch (t)
    {
        case ModTarget::gain:         return "Gain";
        case ModTarget::pitch:        return "Pitch";
        case ModTarget::decay:        return "Decay";
        case ModTarget::attack:       return "Attack";
        case ModTarget::hold:         return "Hold";
        case ModTarget::sustain:      return "Sustain";
        case ModTarget::gate:         return "Gate";
        case ModTarget::release:      return "Release";
        case ModTarget::rollChance:   return "Roll chance";
        case ModTarget::ghostChance:  return "Ghost chance";
        case ModTarget::flamChance:   return "Flam chance";
        case ModTarget::tone:         return "Tone";
        case ModTarget::snap:         return "Snap";
        case ModTarget::color:        return "Color";
        case ModTarget::cutoff:       return "Cutoff";
        case ModTarget::resonance:    return "Resonance";
        case ModTarget::drive:        return "Drive";
        case ModTarget::crush:        return "Bitcrush";
        case ModTarget::pan:          return "Pan";
        case ModTarget::delaySend:    return "Delay send";
        case ModTarget::reverbSend:   return "Reverb send";
        case ModTarget::sampleStart:  return "Sample start";
        case ModTarget::seqChance:    return "Seq chance";
        case ModTarget::seqVelocity:  return "Seq velocity";
        case ModTarget::wireChance:   return "Wire chance";
        case ModTarget::wireDelay:    return "Wire delay";
        case ModTarget::chaos:        return "Chaos";
        case ModTarget::swing:        return "Swing";
        case ModTarget::damage:       return "Drive (master)";
        case ModTarget::masterFilter: return "Master filter";
        case ModTarget::delayMix:     return "Delay return";
        case ModTarget::reverbMix:    return "Reverb return";
        case ModTarget::output:       return "Output";
        case ModTarget::count:
        default:                      return "?";
    }
}

struct Lfo
{
    bool enabled = true;
    LfoShape shape = LfoShape::sine;
    bool sync = true;
    float rateHz = 0.5f;
    int syncDivision = 4; // index into lfoSyncSteps()
    float phaseOffset = 0.0f; // 0..1
    bool bipolar = true;
};

struct ModRoute
{
    bool enabled = true;
    int source = 0; // LFO index
    ModTarget target = ModTarget::decay;
    juce::String nodeId;
    juce::String wireId;
    float amount = 0.5f; // -1..1
};

/** One cell in a sequencer lane. Velocity 0 = off; chance is trigger probability. */
struct SeqStep
{
    float velocity = 0.0f; // 0 off .. 1 full
    float chance = 1.0f;   // 0..1
    LockSet locks;

    bool active() const { return velocity > 0.001f; }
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
    TextureCloud cloud;
    BassSculpt bass;
    LayerSlot layer;
    Envelope env;
    ModuleFx fx;
    juce::String samplePath;
    juce::String sampleName;
    bool useSample = false;
    float sampleStart = 0.0f;   // 0..1 file position
    float sampleEnd = 1.0f;     // 0..1, must stay above start
    float sampleFadeIn = 0.02f; // 0..0.5 of the trimmed region
    float sampleFadeOut = 0.08f;
    bool sampleReverse = false;

    float ghostChance = 0.0f;  // odds a hit plays as a soft ghost note
    float ghostLevel = 0.35f;  // ghost velocity relative to a normal hit
    float flamChance = 0.0f;   // odds of a grace hit just before the main hit
    float flamMs = 22.0f;

    float pitchDrift = 0.0f;    // semitones of slow wander
    float velocityDrift = 0.0f; // 0..1
    float chanceDrift = 0.0f;   // 0..1, wanders outgoing connection odds
    float driftRate = 0.3f;     // 0 = over 8 bars .. 1 = every beat

    bool muted = false;
    bool solo = false;

    /** Reaction-mode: lock overrides keyed to the global 16th when a pulse fires. */
    std::array<LockSet, lockSteps> stepLocks {};

    /** Sequencer-mode lane: length 1..16, independent of other lanes. */
    int seqLength = 16;
    std::array<SeqStep, lockSteps> seqSteps {};

    bool flashing = false;
};

struct Wire
{
    juce::String id;
    juce::String from;
    juce::String to;
    float chance = 0.7f; // 0..1 path weight / probability (Reaction)
    int delay = 1;       // 16ths
    LockSet locks;       // applied to hits that arrive through this connection
    /** Neural synapse strength. < 0 means “mirror chance” until first learn/init. */
    float neuralWeight = -1.0f;

    float effectiveNeuralWeight() const
    {
        return neuralWeight >= 0.0f ? juce::jlimit (0.0f, 1.0f, neuralWeight)
                                    : juce::jlimit (0.0f, 1.0f, chance);
    }
};

struct FxRates
{
    float dropout = 0.03f;
    float tapeStop = 0.01f;
    float reverbThrow = 0.12f;
    float halfTime = 0.02f;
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
    float delayFeedback = 0.58f;
    float delayTone = 0.36f;   // feedback brightness (dark ↔ open)
    float delayDub = 0.55f;    // dub character: wow, smear, darker repeats, more space
    float delayMix = 0.82f;
    float reverbSize = 0.82f;
    float reverbDamping = 0.58f;
    float reverbWidth = 1.0f;
    float reverbMix = 0.86f;
    float filter = -0.06f; // slight lowpass warmth (Dub Techno Drift–adjacent)
    float glue = 0.32f;
    float output = 0.64f;
    float tape = 0.0f; // wow, soft saturation, dropouts, azimuth
};

struct MachineSettings
{
    float bpm = 124.0f;
    float chaos = 0.12f;
    float damage = 0.08f;
    float swing = 0.1f;     // 0 = straight (50%) .. 1 = 75%
    int swingGrid = 0;      // 0 = 16ths, 1 = 8ths
    bool locked = false;
    bool running = false;
    PatchMode mode = PatchMode::reaction;
    FxRates fx;
    MasterFx master;
    NeuralSettings neural;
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

/** Sound DNA: mutate around the current sound, biased toward a family. */
enum class SoundDnaFamily
{
    nudge = 0,  // keep the character, small variations
    muted,      // darker, softer, shorter
    delayed,    // more delay/reverb, hanging tails
    lowChaos,   // calm machine, steady pitch
    technical,  // bright, tight, clicky
    count
};

inline juce::StringArray soundDnaFamilyNames()
{
    return { "Nudge (keep character)", "Muted", "Delayed", "Low chaos", "Technical" };
}

/** Which groups Randomize should touch. */
struct RandomizeOptions
{
    bool pattern = true;   // wires / sequencer steps / seeds
    bool sound = true;     // tone, pitch, gain
    bool envelope = true;
    bool moduleFx = true;
    bool feel = true;      // ghost, flam, drift
    bool rolls = true;
    bool machine = true;   // chaos, swing, damage
    bool master = false;
    bool lfos = false;
    bool modRoutes = false;

    static RandomizeOptions everything()
    {
        RandomizeOptions o;
        o.pattern = o.sound = o.envelope = o.moduleFx = o.feel = o.rolls = true;
        o.machine = o.master = o.lfos = o.modRoutes = true;
        return o;
    }
};

struct Patch
{
    juce::String name;
    std::vector<DrumNode> nodes;
    std::vector<Wire> wires;
    MachineSettings settings;
    std::array<Lfo, numLfos> lfos {};
    std::vector<ModRoute> modRoutes;
};

/** Cycle Sub modules through named bass flavors. Returns the flavor name. */
inline juce::String applyBassFlavor (DrumNode& n, int flavorIndex)
{
    const auto names = bassFlavorNames();
    const int i = ((flavorIndex % names.size()) + names.size()) % names.size();
    n.bass.flavor = i;
    n.kind = DrumKind::sub;
    n.env = defaultEnvelopeFor (DrumKind::sub);
    n.tone = { 0.35f, 0.1f, 0.35f };
    n.fx.drive = 0.0f;
    n.fx.crush = 0.0f;

    auto setBass = [&] (float sine, float wobble, float rate, float shape,
                        float fmRatio, float fmIndex, float fmDecay,
                        float ott, float grit, float filter)
    {
        n.bass.sine = sine;
        n.bass.wobble = wobble;
        n.bass.wobbleRate = rate;
        n.bass.wobbleShape = shape;
        n.bass.fmRatio = fmRatio;
        n.bass.fmIndex = fmIndex;
        n.bass.fmDecay = fmDecay;
        n.bass.ott = ott;
        n.bass.grit = grit;
        n.bass.filter = filter;
        n.bass.flavor = i;
    };

    switch (i)
    {
        case 0: // Dubby sine
            setBass (1.0f, 0.0f, 0.25f, 0.0f, 2.0f, 0.0f, 0.55f, 0.1f, 0.0f, 0.4f);
            n.pitch = -2.0f;
            n.gain = 0.88f;
            n.env.decayMs = 1100.0f;
            n.env.releaseMs = 220.0f;
            break;
        case 1: // Pressure
            setBass (0.9f, 0.08f, 0.2f, 0.0f, 2.0f, 0.08f, 0.7f, 0.55f, 0.05f, 0.32f);
            n.pitch = -4.0f;
            n.gain = 0.95f;
            n.env.decayMs = 1400.0f;
            n.env.sustain = 0.12f;
            n.env.gateMs = 180.0f;
            n.env.releaseMs = 400.0f;
            n.fx.eqLow = 3.0f;
            break;
        case 2: // Dirty
            setBass (0.35f, 0.12f, 0.4f, 0.35f, 2.5f, 0.35f, 0.45f, 0.25f, 0.7f, 0.55f);
            n.pitch = -1.0f;
            n.gain = 0.82f;
            n.tone = { 0.55f, 0.25f, 0.45f };
            n.env.decayMs = 700.0f;
            n.fx.drive = 0.35f;
            break;
        case 3: // Filtered
            setBass (0.85f, 0.05f, 0.3f, 0.0f, 1.5f, 0.12f, 0.65f, 0.2f, 0.0f, 0.18f);
            n.pitch = -3.0f;
            n.gain = 0.8f;
            n.env.decayMs = 900.0f;
            n.env.pitchEnvSemis = -5.0f;
            n.env.pitchEnvMs = 280.0f;
            break;
        case 4: // Wobble
            setBass (0.7f, 0.75f, 0.55f, 0.15f, 2.0f, 0.2f, 0.4f, 0.3f, 0.15f, 0.5f);
            n.pitch = -2.0f;
            n.gain = 0.86f;
            n.env.decayMs = 1200.0f;
            n.env.sustain = 0.2f;
            n.env.gateMs = 240.0f;
            n.env.releaseMs = 350.0f;
            break;
        case 5: // Growl
            setBass (0.25f, 0.45f, 0.7f, 0.55f, 3.0f, 0.55f, 0.35f, 0.4f, 0.55f, 0.62f);
            n.pitch = 0.0f;
            n.gain = 0.84f;
            n.tone = { 0.65f, 0.2f, 0.55f };
            n.env.decayMs = 650.0f;
            n.fx.drive = 0.22f;
            n.fx.eqMid = 1.5f;
            break;
        case 6: // FM punch
        default:
            setBass (0.55f, 0.1f, 0.35f, 0.0f, 2.0f, 0.85f, 0.72f, 0.28f, 0.2f, 0.48f);
            n.pitch = -1.0f;
            n.gain = 0.9f;
            n.tone = { 0.4f, 0.15f, 0.4f };
            n.env.decayMs = 780.0f;
            n.env.pitchEnvSemis = -4.0f;
            n.env.pitchEnvMs = 120.0f;
            break;
    }
    return names[i];
}
