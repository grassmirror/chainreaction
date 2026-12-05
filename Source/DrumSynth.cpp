#include "DrumSynth.h"
#include <cmath>

namespace
{
constexpr float twoPi = juce::MathConstants<float>::twoPi;

/** Transparent below 0.85, then bends smoothly so output never exceeds 1.0. */
float safetyLimit (float x)
{
    const float a = std::abs (x);
    if (a <= 0.85f) return x;
    const float limited = 0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f);
    return x < 0.0f ? -limited : limited;
}
}

//==============================================================================
void DrumSynth::Svf::setup (double sampleRate, float cutoffHz, float resonance01)
{
    const float fc = juce::jlimit (20.0f, (float) (sampleRate * 0.45), cutoffHz);
    const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate);
    k = 1.4f - 1.35f * juce::jlimit (0.0f, 1.0f, resonance01);
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

float DrumSynth::Svf::process (float x, float& ic1, float& ic2, FilterType type) const
{
    const float v3 = x - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.0f * v1 - ic1;
    ic2 = 2.0f * v2 - ic2;
    switch (type)
    {
        case FilterType::lowpass:  return v2;
        case FilterType::highpass: return x - k * v1 - v2;
        case FilterType::bandpass: return v1 * k;
        case FilterType::off:
        default:                   return x;
    }
}

//==============================================================================
float DrumSynth::envelopeLevel (const Envelope& e, float ms, bool& finished)
{
    finished = false;
    const float a = juce::jmax (0.0f, e.attackMs);
    const float h = juce::jmax (0.0f, e.holdMs);
    const float d = juce::jmax (1.0f, e.decayMs);
    const float s = juce::jlimit (0.0f, 1.0f, e.sustain);
    const float g = juce::jmax (0.0f, e.gateMs);
    const float r = juce::jmax (1.0f, e.releaseMs);
    const float power = 1.0f + juce::jlimit (0.0f, 1.0f, e.curve) * 5.0f;

    if (ms < a)
        return std::pow (ms / a, 1.0f / (1.0f + e.curve * 2.0f));
    ms -= a;
    if (ms < h)
        return 1.0f;
    ms -= h;
    if (ms < d)
        return s + (1.0f - s) * std::pow (1.0f - ms / d, power);
    ms -= d;
    if (s <= 0.0005f) { finished = true; return 0.0f; }
    if (ms < g)
        return s;
    ms -= g;
    if (ms < r)
        return s * std::pow (1.0f - ms / r, power);
    finished = true;
    return 0.0f;
}

//==============================================================================
void DrumSynth::prepare (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const auto delayLen = (size_t) std::ceil (sr * 4.5);
    delayL.assign (delayLen, 0.0f);
    delayR.assign (delayLen, 0.0f);
    reverb.setSampleRate (sr);
    ensureScratch (juce::jmax (512, samplesPerBlock));
    reset();
}

void DrumSynth::ensureScratch (int n)
{
    if (dryBus.getNumSamples() < n)
    {
        dryBus.setSize (2, n, false, false, true);
        delayBus.setSize (2, n, false, false, true);
        reverbBus.setSize (2, n, false, false, true);
    }
}

void DrumSynth::reset()
{
    for (auto& v : voices)
        v.active = false;
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    delayWrite = 0;
    delaySmoothed = 0.0f;
    dlyLpL = dlyLpR = dlyHpL = dlyHpR = 0.0f;
    dlyWowPhase = 0.0f;
    dlySpreadL = dlySpreadR = 0.0f;
    mfIc1L = mfIc2L = mfIc1R = mfIc2R = 0.0f;
    glueEnv = 0.0f;
    reverb.reset();
    throwAmt = 0.0f;
    tapeRate.store (1.0f);
}

void DrumSynth::setDamage (float amount01) { drive = juce::jlimit (0.0f, 1.0f, amount01); }
void DrumSynth::setTapeRate (float rate01) { tapeRate.store (juce::jlimit (0.0f, 1.0f, rate01)); }
void DrumSynth::throwReverb (float amount) { throwAmt = juce::jmax (throwAmt, juce::jlimit (0.0f, 1.0f, amount)); }

void DrumSynth::trigger (const VoiceTrigger& trig) { startVoice (trig); }

void DrumSynth::startVoice (const VoiceTrigger& trig)
{
    const bool hasSample = trig.sample != nullptr && trig.sample->getNumSamples() > 1;
    if (trig.kind == DrumKind::sample && ! hasSample)
        return;

    Voice* slot = nullptr;
    for (auto& v : voices)
        if (! v.active) { slot = &v; break; }
    if (slot == nullptr)
        slot = &voices[(size_t) rng.nextInt ((int) voices.size())];

    auto& v = *slot;
    v = Voice{};
    v.active = true;
    v.nodeId = trig.nodeId;
    v.kind = trig.kind;
    v.roll = trig.roll;
    v.tone = trig.tone;
    v.env = trig.env;
    v.fx = trig.fx;
    v.velocity = juce::jlimit (0.0f, 1.0f, trig.velocity);
    v.gain = trig.gain;
    v.delayLeft = juce::jmax (0, trig.startDelay);

    const float rate = juce::jmax (0.05f, tapeRate.load());
    v.pitchRatio = std::pow (2.0f, trig.pitchSemis / 12.0f) * rate;
    const float toneScale = juce::jmap (trig.tone.tone, 0.7f, 1.45f);

    if (hasSample)
    {
        v.isSample = true;
        v.sample = trig.sample;
        v.reverse = trig.sampleReverse;
        v.sampleInc = (double) v.pitchRatio * trig.sampleRate / sr;
        const double len = (double) juce::jmax (2, trig.sample->getNumSamples());
        float startN = juce::jlimit (0.0f, 0.99f, trig.sampleStart);
        float endN = juce::jlimit (0.01f, 1.0f, trig.sampleEnd);
        if (endN <= startN + 0.002f)
            endN = juce::jmin (1.0f, startN + 0.002f);
        const double a = startN * (len - 1.0);
        const double b = endN * (len - 1.0);
        const double region = juce::jmax (2.0, b - a);
        const float fadeInN = juce::jlimit (0.0f, 0.49f, trig.sampleFadeIn);
        const float fadeOutN = juce::jlimit (0.0f, 0.49f, trig.sampleFadeOut);
        v.sampleFadeInSamples = region * (double) fadeInN;
        v.sampleFadeOutSamples = region * (double) fadeOutN;
        if (v.reverse)
        {
            v.sampleStartPos = b;
            v.sampleEndPos = a;
        }
        else
        {
            v.sampleStartPos = a;
            v.sampleEndPos = b;
        }
    }

    float base = 440.0f;
    switch (trig.kind)
    {
        case DrumKind::kick:    base = 150.0f; break;
        case DrumKind::snare:   base = 180.0f; break;
        case DrumKind::hat:     base = 8000.0f; break;
        case DrumKind::openhat: base = 7000.0f; break;
        case DrumKind::clap:    base = 1200.0f; break;
        case DrumKind::tom:     base = 220.0f; break;
        case DrumKind::rim:     base = 800.0f; break;
        case DrumKind::crash:   base = 5000.0f; break;
        case DrumKind::perc:    base = 440.0f; break;
        case DrumKind::ghostSnare: base = 220.0f; break;
        case DrumKind::sub:     base = 48.0f; break;
        case DrumKind::blip:    base = 980.0f; break;
        case DrumKind::texture: base = 160.0f; break;
        case DrumKind::chord:   base = 110.0f; break;
        case DrumKind::sample:
        case DrumKind::count:
        default:                break;
    }
    // Sub keeps its pitch put; tone shapes its harmonics instead.
    v.freq = base * v.pitchRatio * (trig.kind == DrumKind::sub ? 1.0f : toneScale);

    if (v.fx.filterType != FilterType::off)
        v.filter.setup (sr, v.fx.cutoffHz, v.fx.resonance);

    if (trig.kind == DrumKind::sub)
    {
        v.bass = trig.bass;
        v.bass.sine = juce::jlimit (0.0f, 1.0f, v.bass.sine);
        v.bass.wobble = juce::jlimit (0.0f, 1.0f, v.bass.wobble);
        v.bass.wobbleRate = juce::jlimit (0.0f, 1.0f, v.bass.wobbleRate);
        v.bass.wobbleShape = juce::jlimit (0.0f, 1.0f, v.bass.wobbleShape);
        v.bass.fmRatio = juce::jlimit (0.5f, 4.0f, v.bass.fmRatio);
        v.bass.fmIndex = juce::jlimit (0.0f, 1.0f, v.bass.fmIndex);
        v.bass.fmDecay = juce::jlimit (0.0f, 1.0f, v.bass.fmDecay);
        v.bass.ott = juce::jlimit (0.0f, 1.0f, v.bass.ott);
        v.bass.grit = juce::jlimit (0.0f, 1.0f, v.bass.grit);
        v.bass.filter = juce::jlimit (0.0f, 1.0f, v.bass.filter);
        v.bassLfoPhase = rng.nextFloat();
        v.bassOttEnv = 0.0f;
        v.phase2 = 0.0f;
        v.phase3 = 0.0f;
        v.texLpZ = 0.0f;
    }

    if (trig.kind == DrumKind::texture)
    {
        // Per-hit fingerprint so repeated fires don't feel identical.
        v.texMorph = juce::jlimit (0.0f, 1.0f, 0.15f + rng.nextFloat() * 0.7f
                                   + (trig.velocity - 0.5f) * 0.25f);
        v.texBright = juce::jlimit (0.12f, 0.75f,
                                    trig.tone.color * 0.45f + trig.tone.tone * 0.2f + rng.nextFloat() * 0.35f);
        v.texLpZ = 0.0f;
        v.cloudGrain = juce::jlimit (0.0f, 1.0f, trig.cloudGrain);
        v.cloudSpray = juce::jlimit (0.0f, 1.0f, trig.cloudSpray);
        v.cloudFreeze = juce::jlimit (0.0f, 1.0f, trig.cloudFreeze);
        v.grainPos = 0.0f;
        v.grainRatio = 1.0f;
        v.freezeZ = 0.0f;
        v.freq *= (0.75f + v.texMorph * 0.55f + rng.nextFloat() * 0.2f);
        if (v.cloudFreeze > 0.02f)
        {
            v.env.sustain = juce::jmax (v.env.sustain, v.cloudFreeze * 0.4f);
            v.env.gateMs *= 1.0f + v.cloudFreeze * 2.2f;
            v.env.releaseMs *= 1.0f + v.cloudFreeze * 3.0f;
        }
    }
    if (trig.kind == DrumKind::chord)
    {
        // 0 = open fifth, ~0.5 = minor, ~1 = minor add9 / denser hang.
        v.texMorph = juce::jlimit (0.0f, 1.0f, trig.tone.tone * 0.55f + trig.tone.color * 0.45f);
        v.texBright = juce::jlimit (0.15f, 0.9f, trig.tone.color);
        v.texLpZ = 0.0f;
        v.phase3 = 0.0f;
        v.freq *= (0.85f + rng.nextFloat() * 0.08f);
        if (v.fx.filterType == FilterType::off)
        {
            v.fx.filterType = FilterType::bandpass;
            v.fx.cutoffHz = 900.0f + v.texBright * 1400.0f;
            v.fx.resonance = 0.35f + trig.tone.snap * 0.25f;
            v.filter.setup (sr, v.fx.cutoffHz, v.fx.resonance);
        }
    }

    const float angle = (juce::jlimit (-1.0f, 1.0f, v.fx.pan) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    v.panL = std::cos (angle) * juce::MathConstants<float>::sqrt2;
    v.panR = std::sin (angle) * juce::MathConstants<float>::sqrt2;

    auto ms = [this] (float m) { return (int) (sr * m * 0.001); };
    switch (trig.roll)
    {
        case RollMode::roll:     v.maxSubs = 4; v.subInterval = ms (70.0f);  break;
        case RollMode::burst:    v.maxSubs = 6; v.subInterval = ms (40.0f);  break;
        case RollMode::stutter:  v.maxSubs = 3; v.subInterval = ms (110.0f); break;
        case RollMode::speedup:  v.maxSubs = 5; v.subInterval = ms (120.0f); break;
        case RollMode::slowdown: v.maxSubs = 4; v.subInterval = ms (45.0f);  break;
        case RollMode::none:
        default:                 v.maxSubs = 1; v.subInterval = 0;           break;
    }

    restartSubHit (v);
}

void DrumSynth::restartSubHit (Voice& v)
{
    v.age = 0;
    v.envDone = false;
    v.phase = 0.0f;
    v.phase2 = 0.0f;
    v.phase3 = 0.0f;
    v.hpz = 0.0f;
    v.texLpZ = 0.0f;
    v.samplePos = v.sampleStartPos;
}

float DrumSynth::softClip (float x) const
{
    if (drive < 0.001f) return x;
    const float k = 1.0f + drive * 18.0f;
    return (juce::MathConstants<float>::pi + k) * x
         / (juce::MathConstants<float>::pi + k * std::abs (x));
}

float DrumSynth::renderSynthSource (Voice& v, float t, float pitchMul)
{
    const float snap = v.tone.snap;
    const float color = v.tone.color;
    const float f = v.freq * pitchMul;
    const float fs = (float) sr;

    switch (v.kind)
    {
        case DrumKind::kick:
        {
            const float sweep = f * (0.33f + 0.67f * std::exp (-t * (18.0f + color * 20.0f)));
            v.phase += sweep / fs;
            return std::sin (v.phase * twoPi) + noise() * snap * 0.3f * std::exp (-t * 120.0f);
        }
        case DrumKind::snare:
        {
            v.phase += f / fs;
            const float body = std::sin (v.phase * twoPi) * std::exp (-t * 30.0f) * juce::jmap (v.tone.tone, 0.25f, 0.8f);
            v.hpz += (noise() - v.hpz) * (0.2f + color * 0.8f);
            return body + v.hpz * juce::jmap (snap, 0.35f, 1.0f);
        }
        case DrumKind::hat:
        case DrumKind::openhat:
        {
            const float n = noise();
            v.hpz += (n - v.hpz) * 0.35f;
            v.phase += f / fs;
            const float metal = std::sin (v.phase * twoPi) > 0.0f ? 1.0f : -1.0f;
            return ((n - v.hpz) * 0.85f + metal * 0.12f * snap) * juce::jmap (color, 0.55f, 1.2f);
        }
        case DrumKind::clap:
        {
            const float ms = t * 1000.0f;
            const float burst = (ms < 9.0f || (ms > 11.0f && ms < 20.0f) || (ms > 22.0f && ms < 40.0f)) ? 1.0f : 0.45f;
            v.hpz += (noise() - v.hpz) * (0.25f + color * 0.6f);
            return v.hpz * 1.6f * burst * juce::jmap (snap, 0.6f, 1.2f);
        }
        case DrumKind::tom:
        {
            const float sweep = f * (0.6f + 0.4f * std::exp (-t * (5.0f + color * 10.0f)));
            v.phase += sweep / fs;
            return std::sin (v.phase * twoPi);
        }
        case DrumKind::rim:
        {
            v.phase += f / fs;
            return (v.phase - std::floor (v.phase + 0.5f)) * juce::jmap (snap, 0.8f, 1.8f);
        }
        case DrumKind::crash:
        {
            const float n = noise();
            v.hpz += (n - v.hpz) * 0.5f;
            return (n - v.hpz * (1.0f - color * 0.5f)) * juce::jmap (color, 0.6f, 1.1f);
        }
        case DrumKind::perc:
        {
            v.phase2 += f * (1.4f + color) / fs;
            const float index = snap * 3.0f * std::exp (-t * 20.0f);
            v.phase += f / fs;
            return std::sin (v.phase * twoPi + index * std::sin (v.phase2 * twoPi));
        }
        case DrumKind::sub:
        {
            // Dubby sine baseline; wobble LFO, grit, filter and OTT sculpt on top.
            const auto& b = v.bass;
            const float beatHz = (float) (tempo / 60.0);
            // Rate 0 → half-note, 1 → 16th tremors.
            const float syncDiv = std::pow (2.0f, juce::jmap (b.wobbleRate, 1.0f, 4.0f));
            const float lfoHz = juce::jmax (0.05f, beatHz * syncDiv * 0.25f);
            v.bassLfoPhase += lfoHz / fs;
            if (v.bassLfoPhase >= 1.0f) v.bassLfoPhase -= std::floor (v.bassLfoPhase);
            const float sineLfo = std::sin (v.bassLfoPhase * twoPi);
            const float squareLfo = sineLfo >= 0.0f ? 1.0f : -1.0f;
            const float lfo = sineLfo * (1.0f - b.wobbleShape) + squareLfo * b.wobbleShape;

            const float drop = 1.0f + color * 0.55f * std::exp (-t * 22.0f);
            const float wobPitch = 1.0f + b.wobble * lfo * 0.06f;
            const float carrierHz = f * drop * wobPitch;
            const float ratio = juce::jlimit (0.5f, 4.0f, b.fmRatio);
            v.phase2 += carrierHz * ratio / fs;
            v.phase += carrierHz / fs;

            // Index falls off over the hit — classic bass FM punch that settles to sine.
            const float indexEnv = std::exp (-t * (1.5f + b.fmDecay * 18.0f));
            const float index = b.fmIndex * (2.0f + color * 4.0f + snap * 2.0f) * indexEnv;
            const float pure = std::sin (v.phase * twoPi + index * std::sin (v.phase2 * twoPi));

            const float shape = 1.0f + v.tone.tone * (1.0f - b.sine) * 4.0f + b.grit * 2.5f;
            float body = pure * b.sine
                       + (std::tanh (pure * shape) / std::tanh (juce::jmax (1.0f, shape))) * (1.0f - b.sine);
            if (b.grit > 0.001f)
            {
                v.phase3 += carrierHz * 2.0f / fs;
                body += std::sin (v.phase3 * twoPi) * b.grit * 0.22f * (0.55f + 0.45f * color);
                body = std::tanh (body * (1.0f + b.grit * 1.8f));
            }

            const float click = noise() * snap * 0.18f * (1.0f - b.sine * 0.7f) * std::exp (-t * 350.0f);
            const float amp = (1.0f - b.wobble * 0.4f) + b.wobble * (0.35f + 0.65f * (0.5f + 0.5f * lfo));
            float x = (body + click) * amp;

            // Soft lowpass for the filtered flavor; wobble opens and closes it.
            const float open = juce::jlimit (0.05f, 1.0f, b.filter + b.wobble * lfo * 0.25f);
            const float lpA = 1.0f - std::exp (-twoPi * (55.0f * std::pow (40.0f, open)) / fs);
            v.texLpZ += (x - v.texLpZ) * lpA;
            x = v.texLpZ;

            // OTT-style upward compression: lift the quiet body without slamming peaks.
            if (b.ott > 0.001f)
            {
                const float level = std::abs (x) + 1.0e-5f;
                v.bassOttEnv += (level - v.bassOttEnv) * (level > v.bassOttEnv ? 0.35f : 0.02f);
                const float quiet = 1.0f - juce::jlimit (0.0f, 1.0f, v.bassOttEnv * 3.5f);
                const float boost = 1.0f + b.ott * quiet * 2.2f;
                const float ceiling = 1.0f / (1.0f + b.ott * 0.35f);
                x = std::tanh (x * boost) * ceiling;
            }

            return x * 0.62f;
        }
        case DrumKind::ghostSnare:
        {
            // Brushy and soft: smoothed noise with only a hint of drum body.
            v.hpz += (noise() - v.hpz) * (0.12f + color * 0.5f);
            v.phase += f / fs;
            const float body = std::sin (v.phase * twoPi) * std::exp (-t * 60.0f) * v.tone.tone * 0.35f;
            return (v.hpz * juce::jmap (snap, 0.6f, 1.3f) + body) * 0.8f;
        }
        case DrumKind::blip:
        {
            // K Wata–adjacent technical pling: chirped FM body, octave ping, click transient.
            const float chirp = std::exp (-t * (48.0f + color * 90.0f));
            const float fNow = f * (1.0f + (0.55f + color * 0.9f) * chirp);
            v.phase += fNow / fs;
            v.phase2 += fNow * (2.0f + color * 2.5f) / fs;

            const float modIndex = (0.8f + snap * 2.2f + color * 1.8f) * std::exp (-t * 65.0f);
            const float carrier = std::sin (v.phase * twoPi + modIndex * std::sin (v.phase2 * twoPi));
            const float octave = std::sin (v.phase * twoPi * 2.0f) * color * 0.4f * std::exp (-t * 85.0f);
            const float fifth = std::sin (v.phase * twoPi * 1.5f) * (1.0f - color) * 0.22f * std::exp (-t * 95.0f);

            const float clickEnv = std::exp (-t * (200.0f + snap * 280.0f));
            v.hpz += (noise() - v.hpz) * (0.5f + color * 0.35f);
            const float tick = ((noise() > 0.0f ? 1.0f : -1.0f) * 0.55f * snap + v.hpz) * clickEnv;

            return (carrier * 0.58f + octave + fifth + tick * juce::jmap (snap, 0.45f, 1.15f)) * 0.85f;
        }
        case DrumKind::texture:
        {
            // Granular cloud: filtered dust chopped into grains, spray detunes each one,
            // freeze recirculates the cloud instead of letting it die.
            const float morph = v.texMorph;
            const float bright = v.texBright;
            const float raw = noise();

            const float lpAmt = 0.035f + bright * 0.14f + color * 0.08f;
            v.texLpZ += (raw - v.texLpZ) * lpAmt;
            v.hpz += (v.texLpZ - v.hpz) * (0.06f + (1.0f - bright) * 0.22f);
            const float soft = v.hpz;
            const float mid = (v.texLpZ - v.hpz) * 1.6f;

            const float grainSamples = juce::jmap (v.cloudGrain, 28.0f, 0.22f * fs);
            if (v.grainPos <= 0.0f || v.grainPos >= grainSamples)
            {
                v.grainPos = 0.0f;
                const float semis = noise() * v.cloudSpray * 14.0f;
                v.grainRatio = std::pow (2.0f, semis / 12.0f);
            }
            const float ph = v.grainPos / juce::jmax (1.0f, grainSamples);
            const float window = 0.5f - 0.5f * std::cos (twoPi * juce::jlimit (0.0f, 1.0f, ph));
            v.grainPos += 1.0f;

            const float crackThresh = 0.978f - snap * 0.06f;
            const float crackle = (std::abs (raw) > crackThresh ? soft : 0.0f)
                               * snap * 0.28f * std::exp (-t * (14.0f + (1.0f - color) * 22.0f));

            const float flutter = 1.0f + 0.035f * std::sin (t * (0.55f + morph * 1.8f + color) * twoPi);
            const float ratio = v.grainRatio;
            v.phase += f * (0.22f + morph * 0.4f) * flutter * ratio / fs;
            v.phase2 += f * (0.5f + v.tone.tone * 0.55f) * flutter * ratio / fs;
            const float body = std::tanh (std::sin (v.phase * twoPi) * 1.35f) * (0.22f + morph * 0.38f)
                             + std::sin (v.phase2 * twoPi) * v.tone.tone * 0.16f * (1.0f - morph * 0.35f);

            const float air = soft * (1.0f - morph * 0.5f) * juce::jmap (color, 0.18f, 0.55f);
            const float scrape = mid * morph * juce::jmap (bright, 0.2f, 0.55f) * std::exp (-t * (2.8f + morph * 2.0f));
            const float speck = mid * (1.0f - morph) * snap * 0.22f * std::exp (-t * 8.0f);

            const float live = (body * 0.5f + air * 0.55f + scrape * 0.38f + speck + crackle) * 0.52f;
            const float chop = juce::jmap (v.cloudGrain, 0.2f, 1.0f);
            const float grained = live * ((1.0f - chop) + chop * window);

            const float hold = v.cloudFreeze;
            v.freezeZ += (grained - v.freezeZ) * (0.003f + (1.0f - hold) * 0.09f);
            return grained * (1.0f - hold * 0.85f) + v.freezeZ * (0.2f + hold * 0.95f);
        }
        case DrumKind::chord:
        {
            // Dub sting: stacked partials, soft fold, closing filter hang.
            const float morph = v.texMorph;
            const float bright = v.texBright;
            // Voicing: fifth always; minor third fades in with morph; add9 / 7th at the top.
            const float r5 = 1.5f;
            const float r3 = std::pow (2.0f, 3.0f / 12.0f);
            const float r9 = std::pow (2.0f, 14.0f / 12.0f);
            const float thirdAmt = juce::jlimit (0.0f, 1.0f, (morph - 0.12f) * 1.4f);
            const float ninthAmt = juce::jlimit (0.0f, 1.0f, (morph - 0.45f) * 1.6f);

            v.phase += f / fs;
            v.phase2 += f * r5 / fs;
            v.phase3 += f * (thirdAmt > 0.01f ? r3 : r9) / fs;

            const float root = std::sin (v.phase * twoPi);
            const float fifth = std::sin (v.phase2 * twoPi) * (0.55f + v.tone.tone * 0.35f);
            const float colorTone = std::sin (v.phase3 * twoPi) * (thirdAmt * 0.55f + ninthAmt * 0.4f);
            float body = root * 0.55f + fifth * 0.45f + colorTone;
            body = std::tanh (body * (1.15f + snap * 0.55f));

            // Closing lowpass = the classic sting fog.
            const float open = std::exp (-t * (0.55f + (1.0f - bright) * 1.8f + (1.0f - morph) * 0.4f));
            const float lpAmt = 0.012f + open * (0.05f + bright * 0.12f);
            v.texLpZ += (body - v.texLpZ) * lpAmt;

            const float tick = noise() * snap * 0.22f * std::exp (-t * (70.0f + snap * 80.0f));
            return (v.texLpZ * 0.72f + tick) * 0.62f;
        }
        case DrumKind::sample:
        case DrumKind::count:
        default:
            return 0.0f;
    }
}

void DrumSynth::renderVoice (Voice& v, int n)
{
    auto* dL = dryBus.getWritePointer (0);
    auto* dR = dryBus.getWritePointer (1);
    auto* yL = delayBus.getWritePointer (0);
    auto* yR = delayBus.getWritePointer (1);
    auto* rL = reverbBus.getWritePointer (0);
    auto* rR = reverbBus.getWritePointer (1);

    const auto& fx = v.fx;
    const float driveGain = 1.0f + fx.drive * 10.0f;
    const float driveNorm = (1.0f - 0.4f * fx.drive) / std::tanh (driveGain);
    const int crushHold = 1 + (int) (fx.crush * fx.crush * 24.0f);
    const float crushSteps = std::pow (2.0f, 15.0f - fx.crush * 12.0f);

    for (int i = 0; i < n; ++i)
    {
        if (v.delayLeft > 0)
        {
            --v.delayLeft;
            continue;
        }

        if (v.subHit + 1 < v.maxSubs && v.age >= v.subInterval)
        {
            ++v.subHit;
            v.velocity *= 0.86f;
            if (v.roll == RollMode::speedup)
                v.subInterval = juce::jmax ((int) (sr * 0.012), (int) ((float) v.subInterval * 0.72f));
            else if (v.roll == RollMode::slowdown)
                v.subInterval = (int) ((float) v.subInterval * 1.45f);
            restartSubHit (v);
        }

        if (v.envDone)
        {
            if (v.subHit + 1 >= v.maxSubs) { v.active = false; return; }
            ++v.age;
            continue;
        }

        const float t = (float) v.age / (float) sr;
        const float ms = t * 1000.0f;
        bool finished = false;
        const float env = envelopeLevel (v.env, ms, finished);
        if (finished) { v.envDone = true; ++v.age; continue; }

        float pitchMul = 1.0f;
        if (std::abs (v.env.pitchEnvSemis) > 0.01f)
            pitchMul = std::pow (2.0f, v.env.pitchEnvSemis * std::exp (-ms / juce::jmax (1.0f, v.env.pitchEnvMs)) / 12.0f);

        float l = 0.0f, r = 0.0f;
        if (v.isSample)
        {
            const int len = v.sample->getNumSamples();
            const bool pastEnd = v.reverse ? (v.samplePos <= v.sampleEndPos)
                                           : (v.samplePos >= v.sampleEndPos);
            if (v.samplePos < 0.0 || v.samplePos >= (double) (len - 1) || pastEnd)
            {
                v.envDone = true;
                ++v.age;
                continue;
            }
            const int idx = (int) v.samplePos;
            const float frac = (float) (v.samplePos - idx);
            const float* sL = v.sample->getReadPointer (0);
            const float* sR = v.sample->getNumChannels() > 1 ? v.sample->getReadPointer (1) : sL;
            l = sL[idx] + (sL[idx + 1] - sL[idx]) * frac;
            r = sR[idx] + (sR[idx + 1] - sR[idx]) * frac;

            // Region fades (independent of the amp envelope).
            const double traveled = v.reverse ? (v.sampleStartPos - v.samplePos)
                                              : (v.samplePos - v.sampleStartPos);
            const double remaining = v.reverse ? (v.samplePos - v.sampleEndPos)
                                               : (v.sampleEndPos - v.samplePos);
            float fadeGain = 1.0f;
            if (v.sampleFadeInSamples > 1.0 && traveled < v.sampleFadeInSamples)
                fadeGain = (float) (traveled / v.sampleFadeInSamples);
            if (v.sampleFadeOutSamples > 1.0 && remaining < v.sampleFadeOutSamples)
                fadeGain = juce::jmin (fadeGain, (float) (remaining / v.sampleFadeOutSamples));
            fadeGain = juce::jlimit (0.0f, 1.0f, fadeGain);
            l *= fadeGain;
            r *= fadeGain;

            const float bright = (l - v.hpz) * juce::jmap (v.tone.color, 0.0f, 1.2f);
            v.hpz = l;
            l += bright * 0.25f;
            r += bright * 0.25f;
            if (ms < 12.0f)
            {
                const float punch = 1.0f + v.tone.snap * 0.8f * (1.0f - ms / 12.0f);
                l *= punch;
                r *= punch;
            }
            v.samplePos += (v.reverse ? -1.0 : 1.0) * v.sampleInc * (double) pitchMul;
        }
        else
        {
            l = r = renderSynthSource (v, t, pitchMul);
        }

        if (fx.drive > 0.001f)
        {
            l = std::tanh (l * driveGain) * driveNorm;
            r = std::tanh (r * driveGain) * driveNorm;
        }

        if (fx.crush > 0.001f)
        {
            if (v.crushCounter++ % crushHold == 0)
            {
                v.crushL = std::round (l * crushSteps) / crushSteps;
                v.crushR = std::round (r * crushSteps) / crushSteps;
            }
            l = v.crushL;
            r = v.crushR;
        }

        if (fx.filterType != FilterType::off)
        {
            l = v.filter.process (l, v.ic1L, v.ic2L, fx.filterType);
            r = v.filter.process (r, v.ic1R, v.ic2R, fx.filterType);
        }

        if (std::abs (fx.eqLow) > 0.05f || std::abs (fx.eqMid) > 0.05f || std::abs (fx.eqHigh) > 0.05f)
        {
            l = applyModuleEq (l, v, v.eqLowZ, v.eqHighZ);
            r = applyModuleEq (r, v, v.eqLowZR, v.eqHighZR);
        }

        const float amp = env * v.velocity * v.gain * 0.85f;
        l *= amp * v.panL;
        r *= amp * v.panR;

        notePeak (v.nodeId, 0.5f * (std::abs (l) + std::abs (r)));

        dL[i] += l;
        dR[i] += r;
        yL[i] += l * fx.delaySend;
        yR[i] += r * fx.delaySend;
        rL[i] += l * fx.reverbSend;
        rR[i] += r * fx.reverbSend;
        ++v.age;
    }
}

float DrumSynth::applyModuleEq (float x, Voice& v, float& lowZ, float& highZ) const
{
    // Low ~220 Hz, high split ~4.5 kHz — mid is the rest.
    const float lowA = 1.0f - std::exp (-twoPi * 220.0f / (float) sr);
    const float highA = 1.0f - std::exp (-twoPi * 4500.0f / (float) sr);
    lowZ += (x - lowZ) * lowA;
    highZ += (x - highZ) * highA;
    const float low = lowZ;
    const float high = x - highZ;
    const float mid = highZ - lowZ;
    const float gL = std::pow (10.0f, juce::jlimit (-12.0f, 12.0f, v.fx.eqLow) / 20.0f);
    const float gM = std::pow (10.0f, juce::jlimit (-12.0f, 12.0f, v.fx.eqMid) / 20.0f);
    const float gH = std::pow (10.0f, juce::jlimit (-12.0f, 12.0f, v.fx.eqHigh) / 20.0f);
    return low * gL + mid * gM + high * gH;
}

void DrumSynth::notePeak (const juce::String& nodeId, float level)
{
    if (nodeId.isEmpty() || level < 0.0001f)
        return;
    const juce::ScopedLock sl (peakLock);
    auto& p = nodePeaks[nodeId.toStdString()];
    p = juce::jmax (p, juce::jlimit (0.0f, 1.5f, level));
}

std::unordered_map<std::string, float> DrumSynth::consumeNodePeaks()
{
    const juce::ScopedLock sl (peakLock);
    auto out = nodePeaks;
    for (auto& kv : nodePeaks)
        kv.second *= 0.72f;
    return out;
}

void DrumSynth::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    ensureScratch (numSamples);
    dryBus.clear (0, numSamples);
    delayBus.clear (0, numSamples);
    reverbBus.clear (0, numSamples);

    for (auto& v : voices)
        if (v.active)
            renderVoice (v, numSamples);

    auto* dL = dryBus.getWritePointer (0);
    auto* dR = dryBus.getWritePointer (1);
    auto* yL = delayBus.getWritePointer (0);
    auto* yR = delayBus.getWritePointer (1);
    auto* rL = reverbBus.getWritePointer (0);
    auto* rR = reverbBus.getWritePointer (1);

    if (throwAmt > 0.0f)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            rL[i] += dL[i] * throwAmt;
            rR[i] += dR[i] * throwAmt;
        }
    }

    // Ping-pong tempo delay: tone = brightness, dub = wow / smear / darker repeats / space.
    const int dLen = (int) delayL.size();
    if (dLen > 4)
    {
        const int steps = delayDivisionSteps()[(size_t) juce::jlimit (0, (int) delayDivisionSteps().size() - 1, master.delayDivision)];
        const float target = juce::jlimit (16.0f, (float) (dLen - 4),
                                           (float) (steps * (60.0 / tempo / 4.0) * sr));
        if (delaySmoothed <= 0.0f)
            delaySmoothed = target;

        const float dub = juce::jlimit (0.0f, 1.0f, master.delayDub);
        const float tone = juce::jlimit (0.0f, 1.0f, master.delayTone);
        // Dub pulls tone darker and feedback a touch higher for hanging repeats.
        const float toneEff = tone * (1.0f - dub * 0.55f);
        const float fb = juce::jlimit (0.0f, 0.97f, master.delayFeedback * (1.0f + dub * 0.12f));
        const float lpFc = 420.0f * std::pow (28.0f, toneEff);
        const float lpA = 1.0f - std::exp (-twoPi * lpFc / (float) sr);
        const float hpFc = 80.0f + (1.0f - dub) * 80.0f;
        const float hpA = 1.0f - std::exp (-twoPi * hpFc / (float) sr);
        const float mix = master.delayMix;
        const float wowHz = 0.12f + dub * 0.35f;
        const float wowDepth = dub * dub * 14.0f; // samples of read modulation
        const float smear = dub * 0.35f;
        const float space = 0.18f + dub * 0.35f; // delay → reverb spill

        for (int i = 0; i < numSamples; ++i)
        {
            delaySmoothed += (target - delaySmoothed) * 0.0008f;
            dlyWowPhase += wowHz / (float) sr;
            if (dlyWowPhase > 1.0f) dlyWowPhase -= 1.0f;
            const float wow = std::sin (dlyWowPhase * twoPi) * wowDepth;

            float readPos = (float) delayWrite - delaySmoothed - wow;
            while (readPos < 0.0f) readPos += (float) dLen;
            while (readPos >= (float) dLen) readPos -= (float) dLen;
            const int i0 = (int) readPos;
            const int i1 = (i0 + 1) % dLen;
            const float fr = readPos - (float) i0;
            float outL = delayL[(size_t) i0] + (delayL[(size_t) i1] - delayL[(size_t) i0]) * fr;
            float outR = delayR[(size_t) i0] + (delayR[(size_t) i1] - delayR[(size_t) i0]) * fr;

            // Soft smear / diffusion in the feedback path.
            dlySpreadL += (outL - dlySpreadL) * (0.08f + smear * 0.25f);
            dlySpreadR += (outR - dlySpreadR) * (0.08f + smear * 0.25f);
            outL = outL * (1.0f - smear) + dlySpreadL * smear;
            outR = outR * (1.0f - smear) + dlySpreadR * smear;

            dlyLpL += (outL - dlyLpL) * lpA;
            dlyLpR += (outR - dlyLpR) * lpA;
            dlyHpL += (dlyLpL - dlyHpL) * hpA;
            dlyHpR += (dlyLpR - dlyHpR) * hpA;
            const float wetL = dlyLpL - dlyHpL;
            const float wetR = dlyLpR - dlyHpR;

            const float in = (yL[i] + yR[i]) * 0.5f;
            // Cross-feed grows with dub for wider ping-pong fog.
            const float cross = 0.85f + dub * 0.15f;
            delayL[(size_t) delayWrite] = in + wetR * fb * cross;
            delayR[(size_t) delayWrite] = wetL * fb;
            delayWrite = (delayWrite + 1) % dLen;

            dL[i] += wetL * mix;
            dR[i] += wetR * mix;
            rL[i] += wetL * space;
            rR[i] += wetR * space;
        }
    }

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.3f + master.reverbSize * 0.68f;
    rp.damping = master.reverbDamping;
    rp.wetLevel = 0.33f;
    rp.dryLevel = 0.0f;
    rp.width = master.reverbWidth;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (rL, rR, numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        dL[i] += rL[i] * master.reverbMix;
        dR[i] += rR[i] * master.reverbMix;
    }

    throwAmt *= std::pow (0.15f, (float) numSamples / (float) sr);
    if (throwAmt < 0.001f) throwAmt = 0.0f;

    const float mf = master.filter;
    const bool useMasterFilter = std::abs (mf) > 0.02f;
    const FilterType mfType = mf < 0.0f ? FilterType::lowpass : FilterType::highpass;
    if (useMasterFilter)
        masterFilter.setup (sr, mf < 0.0f ? 20000.0f * std::pow (0.0075f, -mf) : 20.0f * std::pow (250.0f, mf), 0.3f);

    const float glue = juce::jlimit (0.0f, 1.0f, master.glue);
    const float thrDb = -4.0f - glue * 20.0f;
    const float ratio = 1.0f + glue * 5.0f;
    const float makeupDb = glue * 6.0f;
    const float atk = std::exp (-1.0f / (0.005f * (float) sr));
    const float rel = std::exp (-1.0f / (0.12f * (float) sr));
    const float outGain = master.output * 1.25f;
    const float tr = tapeRate.load();
    const float tapeGain = tr < 0.99f ? (0.15f + 0.85f * tr) : 1.0f;

    auto* L = buffer.getWritePointer (0, startSample);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, startSample) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = dL[i], r = dR[i];

        const float grit = juce::jlimit (0.0f, 1.0f, master.tape);
        if (grit > 0.001f)
        {
            tapeRingL[(size_t) tapeRingPos] = l;
            tapeRingR[(size_t) tapeRingPos] = r;
            tapeWowPhase += (0.18f + grit * 1.15f) / (float) sr;
            if (tapeWowPhase > 1.0f) tapeWowPhase -= 1.0f;
            const float wow = 0.5f + 0.5f * std::sin (tapeWowPhase * twoPi);
            const auto readRing = [] (const std::array<float, 128>& ring, int writePos, float delaySamps)
            {
                float pos = (float) writePos - delaySamps;
                while (pos < 0.0f) pos += 128.0f;
                const int i0 = ((int) pos) & 127;
                const int i1 = (i0 + 1) & 127;
                const float fr = pos - std::floor (pos);
                return ring[(size_t) i0] + (ring[(size_t) i1] - ring[(size_t) i0]) * fr;
            };
            const float baseDelay = 2.0f + grit * 24.0f * wow;
            l = readRing (tapeRingL, tapeRingPos, baseDelay);
            r = readRing (tapeRingR, tapeRingPos, baseDelay + grit * 10.0f);
            tapeRingPos = (tapeRingPos + 1) & 127;

            const float sat = 1.0f + grit * 2.8f;
            const float norm = 1.0f / std::tanh (sat);
            l = std::tanh (l * sat) * norm;
            r = std::tanh (r * sat) * norm;

            if (tapeDropLeft <= 0)
            {
                tapeDropLeft = (int) (sr * (0.28 + (1.0 - (double) grit) * 1.5));
                if (rng.nextFloat() < 0.25f + grit * 0.55f)
                    tapeDropGain = 1.0f - grit * grit * (0.2f + 0.7f * rng.nextFloat());
            }
            else
                --tapeDropLeft;
            tapeDropGain += (1.0f - tapeDropGain) * (0.0012f + (1.0f - grit) * 0.005f);
            l *= tapeDropGain;
            r *= tapeDropGain;
        }

        if (useMasterFilter)
        {
            l = masterFilter.process (l, mfIc1L, mfIc2L, mfType);
            r = masterFilter.process (r, mfIc1R, mfIc2R, mfType);
        }
        l = softClip (l);
        r = softClip (r);

        if (glue > 0.001f)
        {
            const float peak = juce::jmax (std::abs (l), std::abs (r));
            glueEnv = peak > glueEnv ? atk * glueEnv + (1.0f - atk) * peak
                                     : rel * glueEnv + (1.0f - rel) * peak;
            const float over = juce::Decibels::gainToDecibels (glueEnv, -100.0f) - thrDb;
            const float gr = over > 0.0f ? over * (1.0f - 1.0f / ratio) : 0.0f;
            const float g = juce::Decibels::decibelsToGain (makeupDb - gr);
            l *= g;
            r *= g;
        }

        const float gain = outGain * tapeGain;
        l = safetyLimit (l * gain);
        r = safetyLimit (r * gain);

        if (R != nullptr) { L[i] = l; R[i] = r; }
        else              { L[i] = 0.5f * (l + r); }
    }
}
