#include "DrumSynth.h"
#include <cmath>

void DrumSynth::prepare (double sampleRate, int /*samplesPerBlock*/)
{
    sr = sampleRate;
    const int delayLen = (int) std::round (sr * 0.45);
    delayL.assign ((size_t) delayLen, 0.0f);
    delayR.assign ((size_t) delayLen, 0.0f);
    delayPos = 0;
    reset();
}

void DrumSynth::reset()
{
    for (auto& v : voices)
        v.active = false;
    std::fill (delayL.begin(), delayL.end(), 0.0f);
    std::fill (delayR.begin(), delayR.end(), 0.0f);
    reverbAmt = 0.0f;
    tapeRate.store (1.0f);
}

void DrumSynth::setDamage (float amount01) { drive = juce::jlimit (0.0f, 1.0f, amount01); }
void DrumSynth::setTapeRate (float rate01) { tapeRate.store (juce::jlimit (0.0f, 1.0f, rate01)); }
void DrumSynth::throwReverb (float amount) { reverbAmt = juce::jmax (reverbAmt, juce::jlimit (0.0f, 1.0f, amount)); }

void DrumSynth::trigger (const VoiceTrigger& trig) { startVoice (trig); }

void DrumSynth::startVoice (const VoiceTrigger& trig)
{
    Voice* slot = nullptr;
    for (auto& v : voices)
        if (! v.active) { slot = &v; break; }
    if (slot == nullptr)
        slot = &voices[(size_t) rng.nextInt ((int) voices.size())];

    slot->active = true;
    slot->kind = trig.kind;
    slot->roll = trig.roll;
    slot->tone = trig.tone;
    slot->age = 0;
    slot->velocity = juce::jlimit (0.0f, 1.0f, trig.velocity);
    slot->pitch = trig.pitchSemis;
    slot->gain = trig.gain;
    slot->phase = 0.0f;
    slot->phase2 = 0.0f;
    slot->subHit = 0;
    slot->sample = nullptr;
    slot->isSample = false;
    slot->samplePos = 0.0f;

    const float rate = juce::jmax (0.05f, tapeRate.load());
    const float pitchRatio = std::pow (2.0f, trig.pitchSemis / 12.0f) * rate;
    const float decayScale = juce::jmap (trig.tone.decay, 0.35f, 1.8f);
    const float toneScale = juce::jmap (trig.tone.tone, 0.7f, 1.45f);

    if (trig.sample != nullptr && trig.sample->getNumSamples() > 0)
    {
        slot->isSample = true;
        slot->sample = trig.sample;
        slot->sampleInc = pitchRatio;
        slot->length = (int) std::ceil ((double) trig.sample->getNumSamples() / (double) juce::jmax (0.05f, slot->sampleInc));
        slot->length = (int) std::round ((float) slot->length * decayScale);
        slot->maxSubs = 1;
        switch (trig.roll)
        {
            case RollMode::roll:     slot->maxSubs = 4; break;
            case RollMode::burst:    slot->maxSubs = 6; break;
            case RollMode::stutter:  slot->maxSubs = 3; break;
            case RollMode::speedup:  slot->maxSubs = 5; break;
            case RollMode::slowdown: slot->maxSubs = 4; break;
            default: break;
        }
        return;
    }

    switch (trig.kind)
    {
        case DrumKind::kick:    slot->freq = 150.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.32f * decayScale); break;
        case DrumKind::snare:   slot->freq = 180.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.20f * decayScale); break;
        case DrumKind::hat:     slot->freq = 8000.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.06f * decayScale); break;
        case DrumKind::openhat: slot->freq = 7000.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.38f * decayScale); break;
        case DrumKind::clap:    slot->freq = 1200.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.22f * decayScale); break;
        case DrumKind::tom:     slot->freq = 220.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.28f * decayScale); break;
        case DrumKind::rim:     slot->freq = 800.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.05f * decayScale); break;
        case DrumKind::crash:   slot->freq = 5000.0f * pitchRatio * toneScale; slot->length = (int) (sr * 1.1f * decayScale); break;
        case DrumKind::perc:
        default:                slot->freq = 440.0f * pitchRatio * toneScale; slot->length = (int) (sr * 0.12f * decayScale); break;
    }

    switch (trig.roll)
    {
        case RollMode::roll:     slot->maxSubs = 4; break;
        case RollMode::burst:    slot->maxSubs = 6; break;
        case RollMode::stutter:  slot->maxSubs = 3; break;
        case RollMode::speedup:  slot->maxSubs = 5; break;
        case RollMode::slowdown: slot->maxSubs = 4; break;
        default:                 slot->maxSubs = 1; break;
    }
}

float DrumSynth::softClip (float x) const
{
    if (drive < 0.001f) return x;
    const float k = 1.0f + drive * 18.0f;
    return ((float) juce::MathConstants<float>::pi + k) * x
         / ((float) juce::MathConstants<float>::pi + k * std::abs (x));
}

void DrumSynth::renderVoice (Voice& v, float* L, float* R, int n)
{
    for (int i = 0; i < n; ++i)
    {
        if (! v.active) break;

        if (v.age >= v.length)
        {
            if (v.subHit + 1 < v.maxSubs)
            {
                ++v.subHit;
                v.age = 0;
                v.samplePos = 0.0f;
                v.velocity *= 0.88f;
                int gap = (int) (sr * 0.035);
                switch (v.roll)
                {
                    case RollMode::burst:    gap = (int) (sr * 0.018); break;
                    case RollMode::stutter:  gap = (int) (sr * 0.055); break;
                    case RollMode::speedup:  gap = (int) (sr * juce::jmax (0.012f, 0.06f - v.subHit * 0.009f)); break;
                    case RollMode::slowdown: gap = (int) (sr * (0.04f + v.subHit * 0.025f)); break;
                    default: break;
                }
                i += juce::jmin (gap, n - i - 1);
                if (i >= n) break;
            }
            else
            {
                v.active = false;
                break;
            }
        }

        const float t = (float) v.age / (float) juce::jmax (1, v.length);
        float sample = 0.0f;
        const float snap = v.tone.snap;
        const float color = v.tone.color;

        if (v.isSample && v.sample != nullptr)
        {
            const int idx = (int) v.samplePos;
            if (idx >= v.sample->getNumSamples())
            {
                v.active = false;
                break;
            }
            const float* sL = v.sample->getReadPointer (0);
            const float* sR = v.sample->getNumChannels() > 1 ? v.sample->getReadPointer (1) : sL;
            const float env = std::exp (-3.0f * t * juce::jmap (1.0f - v.tone.decay, 0.4f, 2.5f));
            float l = sL[idx] * env;
            float r = sR[idx] * env;
            // brighten with color
            const float bright = (l - v.phase) * juce::jmap (color, 0.0f, 1.2f);
            v.phase = l;
            l += bright * 0.25f;
            r += bright * 0.25f;
            const float amp = v.velocity * v.gain * (0.75f + snap * 0.35f);
            L[i] += l * amp;
            R[i] += r * amp;
            v.samplePos += v.sampleInc;
            ++v.age;
            continue;
        }

        switch (v.kind)
        {
            case DrumKind::kick:
            {
                const float f = v.freq * std::exp (-(2.8f + color) * t);
                v.phase += f / (float) sr;
                sample = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-(3.5f + (1.0f - v.tone.decay) * 4.0f) * t);
                sample += noise() * snap * 0.15f * std::exp (-40.0f * t);
                break;
            }
            case DrumKind::snare:
            {
                v.phase += v.freq / (float) sr;
                const float tone = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-12.0f * t) * juce::jmap (v.tone.tone, 0.25f, 0.8f);
                sample = tone + noise() * juce::jmap (snap, 0.35f, 1.0f) * std::exp (-(6.0f + color * 4.0f) * t);
                break;
            }
            case DrumKind::hat:
            case DrumKind::openhat:
            {
                sample = noise() * std::exp (-((v.kind == DrumKind::hat ? 28.0f : 5.0f) + (1.0f - v.tone.decay) * 20.0f) * t);
                sample = (sample - 0.85f * v.phase);
                v.phase = sample;
                sample *= juce::jmap (color, 0.55f, 1.2f);
                break;
            }
            case DrumKind::clap:
            {
                const float env = std::exp (-10.0f * t);
                const float burst = (t < 0.04f || (t > 0.05f && t < 0.09f) || (t > 0.1f && t < 0.18f)) ? 1.0f : 0.2f;
                sample = noise() * env * burst * juce::jmap (snap, 0.6f, 1.2f);
                break;
            }
            case DrumKind::tom:
            {
                const float f = v.freq * std::exp (-(1.4f + color) * t);
                v.phase += f / (float) sr;
                sample = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-5.0f * t);
                break;
            }
            case DrumKind::rim:
            {
                v.phase += v.freq / (float) sr;
                sample = (v.phase - std::floor (v.phase + 0.5f)) * std::exp (-40.0f * t) * juce::jmap (snap, 0.4f, 0.9f);
                break;
            }
            case DrumKind::crash:
            {
                sample = noise() * std::exp (-(1.6f + (1.0f - v.tone.decay)) * t) * juce::jmap (color, 0.6f, 1.1f);
                break;
            }
            case DrumKind::perc:
            default:
            {
                v.phase2 += (90.0f + color * 40.0f) / (float) sr;
                const float mod = std::sin (v.phase2 * juce::MathConstants<float>::twoPi) * (2.0f + snap * 4.0f);
                v.phase += (v.freq * (1.0f + mod * 0.02f)) / (float) sr;
                sample = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-14.0f * t);
                break;
            }
        }

        sample *= v.velocity * v.gain * 0.85f;
        L[i] += sample;
        R[i] += sample;
        ++v.age;
    }
}

void DrumSynth::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    auto* L = buffer.getWritePointer (0, startSample);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, startSample) : L;

    for (auto& v : voices)
        if (v.active)
            renderVoice (v, L, R, numSamples);

    const int dLen = (int) delayL.size();
    if (dLen > 0)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            float inL = softClip (L[i]);
            float inR = softClip (R[i]);
            const float delayedL = delayL[(size_t) delayPos];
            const float delayedR = delayR[(size_t) delayPos];
            const float wet = reverbAmt;
            L[i] = inL + delayedL * wet;
            R[i] = inR + delayedR * wet;
            delayL[(size_t) delayPos] = inL + delayedR * 0.55f;
            delayR[(size_t) delayPos] = inR + delayedL * 0.55f;
            delayPos = (delayPos + 1) % dLen;
        }
    }
    else
    {
        for (int i = 0; i < numSamples; ++i)
        {
            L[i] = softClip (L[i]);
            R[i] = softClip (R[i]);
        }
    }

    reverbAmt *= std::pow (0.15f, (float) numSamples / (float) sr);
    if (reverbAmt < 0.001f) reverbAmt = 0.0f;

    const float tr = tapeRate.load();
    if (tr < 0.99f)
        buffer.applyGain (startSample, numSamples, 0.15f + 0.85f * tr);
}
