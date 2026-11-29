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
        const double len = (double) trig.sample->getNumSamples();
        const double start = juce::jlimit (0.0, 0.95, (double) trig.sampleStart) * len;
        v.sampleStartPos = v.reverse ? (len - 2.0 - start) : start;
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
        case DrumKind::sample:
        case DrumKind::count:
        default:                break;
    }
    // Sub keeps its pitch put; tone shapes its harmonics instead.
    v.freq = base * v.pitchRatio * (trig.kind == DrumKind::sub ? 1.0f : toneScale);

    if (v.fx.filterType != FilterType::off)
        v.filter.setup (sr, v.fx.cutoffHz, v.fx.resonance);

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
    v.hpz = 0.0f;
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
            const float drop = 1.0f + color * 0.8f * std::exp (-t * 22.0f);
            v.phase += f * drop / fs;
            const float shape = 1.0f + v.tone.tone * 3.0f;
            const float body = std::tanh (std::sin (v.phase * twoPi) * shape) / std::tanh (shape);
            return (body + noise() * snap * 0.25f * std::exp (-t * 350.0f)) * 0.6f;
        }
        case DrumKind::ghostSnare:
        {
            // Brushy and soft: smoothed noise with only a hint of drum body.
            v.hpz += (noise() - v.hpz) * (0.12f + color * 0.5f);
            v.phase += f / fs;
            const float body = std::sin (v.phase * twoPi) * std::exp (-t * 60.0f) * v.tone.tone * 0.35f;
            return (v.hpz * juce::jmap (snap, 0.6f, 1.3f) + body) * 0.8f;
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
            if (v.samplePos < 0.0 || v.samplePos >= (double) (len - 1))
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

        const float amp = env * v.velocity * v.gain * 0.85f;
        l *= amp * v.panL;
        r *= amp * v.panR;

        dL[i] += l;
        dR[i] += r;
        yL[i] += l * fx.delaySend;
        yR[i] += r * fx.delaySend;
        rL[i] += l * fx.reverbSend;
        rR[i] += r * fx.reverbSend;
        ++v.age;
    }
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

    // Ping-pong tempo delay with a darkening, thinning feedback path.
    const int dLen = (int) delayL.size();
    if (dLen > 4)
    {
        const int steps = delayDivisionSteps()[(size_t) juce::jlimit (0, (int) delayDivisionSteps().size() - 1, master.delayDivision)];
        const float target = juce::jlimit (16.0f, (float) (dLen - 4),
                                           (float) (steps * (60.0 / tempo / 4.0) * sr));
        if (delaySmoothed <= 0.0f)
            delaySmoothed = target;

        const float fb = juce::jlimit (0.0f, 0.95f, master.delayFeedback);
        const float lpFc = 600.0f * std::pow (25.0f, juce::jlimit (0.0f, 1.0f, master.delayTone));
        const float lpA = 1.0f - std::exp (-twoPi * lpFc / (float) sr);
        const float hpA = 1.0f - std::exp (-twoPi * 120.0f / (float) sr);
        const float mix = master.delayMix;

        for (int i = 0; i < numSamples; ++i)
        {
            delaySmoothed += (target - delaySmoothed) * 0.0008f;
            float readPos = (float) delayWrite - delaySmoothed;
            while (readPos < 0.0f) readPos += (float) dLen;
            const int i0 = (int) readPos;
            const int i1 = (i0 + 1) % dLen;
            const float fr = readPos - (float) i0;
            const float outL = delayL[(size_t) i0] + (delayL[(size_t) i1] - delayL[(size_t) i0]) * fr;
            const float outR = delayR[(size_t) i0] + (delayR[(size_t) i1] - delayR[(size_t) i0]) * fr;

            dlyLpL += (outL - dlyLpL) * lpA;
            dlyLpR += (outR - dlyLpR) * lpA;
            dlyHpL += (dlyLpL - dlyHpL) * hpA;
            dlyHpR += (dlyLpR - dlyHpR) * hpA;
            const float wetL = dlyLpL - dlyHpL;
            const float wetR = dlyLpR - dlyHpR;

            const float in = (yL[i] + yR[i]) * 0.5f;
            delayL[(size_t) delayWrite] = in + wetR * fb;
            delayR[(size_t) delayWrite] = wetL * fb;
            delayWrite = (delayWrite + 1) % dLen;

            dL[i] += wetL * mix;
            dR[i] += wetR * mix;
            rL[i] += wetL * 0.2f;
            rR[i] += wetR * 0.2f;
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
