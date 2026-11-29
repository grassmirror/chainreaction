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

void DrumSynth::setDamage (float amount01)
{
    drive = juce::jlimit (0.0f, 1.0f, amount01);
}

void DrumSynth::setTapeRate (float rate01)
{
    tapeRate.store (juce::jlimit (0.0f, 1.0f, rate01));
}

void DrumSynth::throwReverb (float amount)
{
    reverbAmt = juce::jmax (reverbAmt, juce::jlimit (0.0f, 1.0f, amount));
}

void DrumSynth::trigger (DrumKind kind, float velocity, float pitchSemis, float gain, RollMode roll, double /*timeInSamples*/)
{
    startVoice (kind, velocity, pitchSemis, gain, roll);
}

void DrumSynth::startVoice (DrumKind kind, float velocity, float pitch, float gain, RollMode roll)
{
    Voice* slot = nullptr;
    for (auto& v : voices)
    {
        if (! v.active)
        {
            slot = &v;
            break;
        }
    }
    if (slot == nullptr)
        slot = &voices[(size_t) (rng.nextInt ((int) voices.size()))];

    slot->active = true;
    slot->kind = kind;
    slot->roll = roll;
    slot->age = 0;
    slot->velocity = juce::jlimit (0.0f, 1.0f, velocity);
    slot->pitch = pitch;
    slot->gain = gain;
    slot->phase = 0.0f;
    slot->phase2 = 0.0f;
    slot->subHit = 0;
    slot->nextSubAt = 0;

    const float rate = juce::jmax (0.05f, tapeRate.load());
    const float pitchRatio = std::pow (2.0f, pitch / 12.0f) * rate;

    switch (kind)
    {
        case DrumKind::kick:    slot->freq = 150.0f * pitchRatio; slot->length = (int) (sr * 0.35); break;
        case DrumKind::snare:   slot->freq = 180.0f * pitchRatio; slot->length = (int) (sr * 0.22); break;
        case DrumKind::hat:     slot->freq = 8000.0f * pitchRatio; slot->length = (int) (sr * 0.07); break;
        case DrumKind::openhat: slot->freq = 7000.0f * pitchRatio; slot->length = (int) (sr * 0.40); break;
        case DrumKind::clap:    slot->freq = 1200.0f * pitchRatio; slot->length = (int) (sr * 0.25); break;
        case DrumKind::tom:     slot->freq = 220.0f * pitchRatio; slot->length = (int) (sr * 0.30); break;
        case DrumKind::rim:     slot->freq = 800.0f * pitchRatio; slot->length = (int) (sr * 0.06); break;
        case DrumKind::crash:   slot->freq = 5000.0f * pitchRatio; slot->length = (int) (sr * 1.20); break;
        case DrumKind::perc:
        default:                slot->freq = 440.0f * pitchRatio; slot->length = (int) (sr * 0.14); break;
    }

    switch (roll)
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
    if (drive < 0.001f)
        return x;
    const float k = 1.0f + drive * 18.0f;
    return ((float) juce::MathConstants<float>::pi + k) * x
         / ((float) juce::MathConstants<float>::pi + k * std::abs (x));
}

void DrumSynth::renderVoice (Voice& v, float* L, float* R, int n)
{
    for (int i = 0; i < n; ++i)
    {
        if (! v.active)
            break;

        if (v.age >= v.length)
        {
            // Schedule next sub-hit for rolls
            if (v.subHit + 1 < v.maxSubs)
            {
                ++v.subHit;
                v.age = 0;
                int gap = (int) (sr * 0.035);
                switch (v.roll)
                {
                    case RollMode::burst:    gap = (int) (sr * 0.018); break;
                    case RollMode::stutter:  gap = (int) (sr * 0.055); break;
                    case RollMode::speedup:  gap = (int) (sr * (0.06 - v.subHit * 0.009)); break;
                    case RollMode::slowdown: gap = (int) (sr * (0.04 + v.subHit * 0.025)); break;
                    default: break;
                }
                v.nextSubAt = gap;
                // absorb gap samples as silence by advancing a counter via length trick:
                // simpler: shrink velocity and continue immediately with short silence by skipping
                for (int s = 0; s < gap && i < n; ++s, ++i)
                { /* leave buffer alone during gap */ }
                if (i >= n)
                    break;
                v.velocity *= 0.88f;
            }
            else
            {
                v.active = false;
                break;
            }
        }

        const float t = (float) v.age / (float) juce::jmax (1, v.length);
        float sample = 0.0f;

        switch (v.kind)
        {
            case DrumKind::kick:
            {
                const float f = v.freq * std::exp (-3.5f * t);
                v.phase += f / (float) sr;
                sample = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-4.5f * t);
                break;
            }
            case DrumKind::snare:
            {
                v.phase += v.freq / (float) sr;
                const float tone = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-12.0f * t);
                sample = tone * 0.45f + noise() * std::exp (-8.0f * t);
                break;
            }
            case DrumKind::hat:
            case DrumKind::openhat:
            {
                sample = noise() * std::exp (-(v.kind == DrumKind::hat ? 35.0f : 6.0f) * t);
                // crude HP
                sample -= 0.85f * v.phase;
                v.phase = sample;
                break;
            }
            case DrumKind::clap:
            {
                const float env = std::exp (-10.0f * t);
                const float burst = (t < 0.04f || (t > 0.05f && t < 0.09f) || (t > 0.1f && t < 0.18f)) ? 1.0f : 0.2f;
                sample = noise() * env * burst;
                break;
            }
            case DrumKind::tom:
            {
                const float f = v.freq * std::exp (-1.8f * t);
                v.phase += f / (float) sr;
                sample = std::sin (v.phase * juce::MathConstants<float>::twoPi) * std::exp (-5.0f * t);
                break;
            }
            case DrumKind::rim:
            {
                v.phase += v.freq / (float) sr;
                sample = (v.phase - std::floor (v.phase + 0.5f)) * std::exp (-40.0f * t) * 0.6f;
                break;
            }
            case DrumKind::crash:
            {
                sample = noise() * std::exp (-2.2f * t);
                break;
            }
            case DrumKind::perc:
            default:
            {
                v.phase2 += 110.0f / (float) sr;
                const float mod = std::sin (v.phase2 * juce::MathConstants<float>::twoPi) * 4.0f;
                v.phase += (v.freq * (1.0f + mod)) / (float) sr;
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

    // Damage + reverb throw (feedback delay)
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

    reverbAmt *= std::pow (0.15f, (float) numSamples / (float) sr); // decay ~ over a second-ish
    if (reverbAmt < 0.001f)
        reverbAmt = 0.0f;

    // Tape stop: mute toward silence when rate is near 0
    const float tr = tapeRate.load();
    if (tr < 0.99f)
    {
        const float amp = 0.15f + 0.85f * tr;
        buffer.applyGain (startSample, numSamples, amp);
    }
}
