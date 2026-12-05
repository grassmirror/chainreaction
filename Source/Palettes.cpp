#include "Palettes.h"

namespace
{
void clearEq (ModuleFx& fx)
{
    fx.eqLow = 0.0f;
    fx.eqMid = 0.0f;
    fx.eqHigh = 0.0f;
}

void space (ModuleFx& fx, float delay, float reverb, float pan = 0.0f)
{
    fx.delaySend = delay;
    fx.reverbSend = reverb;
    fx.pan = pan;
}

void filter (ModuleFx& fx, FilterType type, float cutoff, float res = 0.25f)
{
    fx.filterType = type;
    fx.cutoffHz = cutoff;
    fx.resonance = res;
}

void tone (DrumNode& n, float t, float s, float c)
{
    n.tone = { t, s, c };
}

void envScale (DrumNode& n, float decayMul, float releaseMul = 1.0f)
{
    const auto base = defaultEnvelopeFor (n.useSample ? DrumKind::sample : n.kind);
    n.env = base;
    n.env.decayMs = juce::jmax (20.0f, base.decayMs * decayMul);
    n.env.releaseMs = juce::jmax (10.0f, base.releaseMs * releaseMul);
    n.env.gateMs = base.gateMs * juce::jlimit (0.3f, 1.8f, decayMul);
}

void paintSampleSoft (DrumNode& n, float delay, float reverb)
{
    space (n.fx, delay, reverb, n.fx.pan);
    n.fx.drive = juce::jmin (n.fx.drive, 0.2f);
    n.fx.crush = 0.0f;
    clearEq (n.fx);
}

//==============================================================================
void basicChannelFog (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.06f;
    s.damage = 0.04f;
    s.swing = 0.1f;
    s.swingGrid = 0;
    s.fx = { 0.015f, 0.0f, 0.22f, 0.0f };
    s.master.delayDivision = 2;
    s.master.delayFeedback = 0.7f;
    s.master.delayTone = 0.28f;
    s.master.delayDub = 0.85f;
    s.master.delayMix = 0.88f;
    s.master.reverbSize = 0.88f;
    s.master.reverbDamping = 0.62f;
    s.master.reverbMix = 0.9f;
    s.master.filter = -0.12f;
    s.master.glue = 0.38f;
    s.master.output = 0.6f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.55f, 0.45f); continue; }
        n.muted = false;
        n.rollChance *= 0.35f;
        clearEq (n.fx);
        n.fx.drive = 0.0f;
        n.fx.crush = 0.0f;

        switch (n.kind)
        {
            case DrumKind::kick:
            case DrumKind::sub:
                n.gain = 0.92f; n.pitch = -2.5f;
                tone (n, 0.2f, 0.16f, 0.22f);
                envScale (n, 1.35f, 1.2f);
                filter (n.fx, FilterType::lowpass, 2100.0f, 0.2f);
                space (n.fx, 0.05f, 0.08f);
                n.fx.eqLow = 1.5f; n.fx.eqHigh = -2.0f;
                break;
            case DrumKind::chord:
                n.gain = 0.46f; n.pitch = -6.0f;
                tone (n, 0.45f, 0.1f, 0.38f);
                envScale (n, 1.1f, 1.3f);
                filter (n.fx, FilterType::bandpass, 1150.0f, 0.42f);
                space (n.fx, 0.82f, 0.6f, 0.15f);
                n.fx.eqMid = -1.0f; n.fx.eqHigh = -1.5f;
                break;
            case DrumKind::rim:
            case DrumKind::perc:
                n.gain = 0.42f; n.pitch = -4.0f;
                tone (n, 0.35f, 0.2f, 0.28f);
                envScale (n, 0.85f);
                filter (n.fx, FilterType::bandpass, 1300.0f, 0.48f);
                space (n.fx, 0.72f, 0.38f, 0.35f);
                break;
            case DrumKind::openhat:
                n.gain = 0.48f;
                tone (n, 0.5f, 0.28f, 0.35f);
                envScale (n, 0.9f);
                filter (n.fx, FilterType::highpass, 6200.0f, 0.2f);
                space (n.fx, 0.2f, 0.3f, 0.2f);
                break;
            case DrumKind::hat:
                n.gain = 0.32f;
                tone (n, 0.55f, 0.25f, 0.3f);
                envScale (n, 0.7f);
                filter (n.fx, FilterType::highpass, 5500.0f, 0.15f);
                space (n.fx, 0.22f, 0.12f, -0.2f);
                break;
            case DrumKind::clap:
            case DrumKind::snare:
                n.gain = 0.38f;
                tone (n, 0.35f, 0.18f, 0.28f);
                envScale (n, 1.4f, 1.3f);
                filter (n.fx, FilterType::lowpass, 3400.0f, 0.2f);
                space (n.fx, 0.4f, 0.72f);
                n.fx.eqHigh = -2.5f;
                break;
            case DrumKind::texture:
                n.gain = 0.34f; n.pitch = -3.0f;
                tone (n, 0.32f, 0.12f, 0.3f);
                envScale (n, 1.0f);
                filter (n.fx, FilterType::lowpass, 1700.0f, 0.18f);
                space (n.fx, 0.55f, 0.65f, 0.2f);
                break;
            default:
                n.gain = juce::jlimit (0.3f, 0.7f, n.gain * 0.9f);
                space (n.fx, juce::jmax (n.fx.delaySend, 0.25f), juce::jmax (n.fx.reverbSend, 0.25f), n.fx.pan * 0.7f);
                filter (n.fx, FilterType::lowpass, 4000.0f, 0.2f);
                break;
        }
        n.pitchDrift = juce::jmin (n.pitchDrift, 0.25f);
        n.ghostChance *= 0.5f;
        n.flamChance *= 0.4f;
    }
}

void kWataLab (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.12f;
    s.damage = 0.08f;
    s.swing = 0.04f;
    s.fx = { 0.02f, 0.0f, 0.04f, 0.02f };
    s.master.delayDivision = 1;
    s.master.delayFeedback = 0.35f;
    s.master.delayTone = 0.55f;
    s.master.delayDub = 0.15f;
    s.master.delayMix = 0.45f;
    s.master.reverbSize = 0.35f;
    s.master.reverbDamping = 0.45f;
    s.master.reverbMix = 0.35f;
    s.master.filter = 0.05f;
    s.master.glue = 0.22f;
    s.master.output = 0.68f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.2f, 0.1f); n.fx.eqHigh = 1.5f; continue; }
        n.muted = false;
        clearEq (n.fx);
        n.fx.crush = 0.0f;
        n.fx.drive = 0.05f;

        switch (n.kind)
        {
            case DrumKind::blip:
                n.gain = 0.62f;
                tone (n, 0.55f, 0.78f, 0.7f);
                envScale (n, 0.85f, 0.7f);
                filter (n.fx, FilterType::highpass, 400.0f, 0.15f);
                space (n.fx, 0.35f, 0.12f, (n.fx.pan == 0.0f ? 0.35f : n.fx.pan));
                n.fx.eqHigh = 2.0f; n.fx.eqLow = -3.0f;
                n.rollChance = juce::jmax (n.rollChance, 0.35f);
                n.rollMode = RollMode::stutter;
                break;
            case DrumKind::hat:
            case DrumKind::rim:
                n.gain = 0.48f;
                tone (n, 0.6f, 0.7f, 0.55f);
                envScale (n, 0.55f, 0.5f);
                filter (n.fx, FilterType::highpass, 5000.0f, 0.2f);
                space (n.fx, 0.15f, 0.05f);
                n.fx.eqHigh = 1.5f;
                break;
            case DrumKind::kick:
                n.gain = 0.85f; n.pitch = 0.0f;
                tone (n, 0.4f, 0.45f, 0.35f);
                envScale (n, 0.7f);
                filter (n.fx, FilterType::lowpass, 5000.0f, 0.15f);
                space (n.fx, 0.0f, 0.05f);
                break;
            case DrumKind::texture:
                n.gain = 0.28f;
                tone (n, 0.4f, 0.35f, 0.5f);
                envScale (n, 0.6f);
                filter (n.fx, FilterType::highpass, 1200.0f, 0.2f);
                space (n.fx, 0.2f, 0.15f);
                break;
            case DrumKind::chord:
                n.gain = 0.3f;
                tone (n, 0.5f, 0.4f, 0.55f);
                envScale (n, 0.45f, 0.5f);
                filter (n.fx, FilterType::bandpass, 2200.0f, 0.35f);
                space (n.fx, 0.4f, 0.15f);
                break;
            default:
                n.gain = juce::jlimit (0.35f, 0.75f, n.gain);
                envScale (n, 0.75f, 0.7f);
                space (n.fx, 0.12f, 0.08f, n.fx.pan);
                n.fx.eqHigh = 1.0f;
                break;
        }
        n.ghostChance = (n.kind == DrumKind::hat || n.kind == DrumKind::blip) ? juce::jmax (n.ghostChance, 0.25f) : n.ghostChance * 0.5f;
    }
}

void lowEndActivist (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.18f;
    s.damage = 0.28f;
    s.swing = 0.16f;
    s.fx = { 0.04f, 0.03f, 0.1f, 0.12f };
    s.master.delayDivision = 3;
    s.master.delayFeedback = 0.55f;
    s.master.delayTone = 0.25f;
    s.master.delayDub = 0.55f;
    s.master.delayMix = 0.7f;
    s.master.reverbSize = 0.7f;
    s.master.reverbDamping = 0.55f;
    s.master.reverbMix = 0.65f;
    s.master.filter = -0.18f;
    s.master.glue = 0.42f;
    s.master.output = 0.58f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.4f, 0.35f); n.fx.eqLow = 2.0f; continue; }
        clearEq (n.fx);
        n.fx.drive = juce::jmax (n.fx.drive, 0.15f);

        switch (n.kind)
        {
            case DrumKind::kick:
                n.gain = 0.95f; n.pitch = -3.0f;
                tone (n, 0.18f, 0.35f, 0.2f);
                envScale (n, 1.2f);
                filter (n.fx, FilterType::lowpass, 1800.0f, 0.25f);
                space (n.fx, 0.08f, 0.1f);
                n.fx.eqLow = 3.0f; n.fx.eqHigh = -3.0f;
                break;
            case DrumKind::sub:
                n.gain = 0.78f; n.pitch = -2.0f;
                tone (n, 0.25f, 0.1f, 0.28f);
                envScale (n, 1.5f, 1.4f);
                filter (n.fx, FilterType::lowpass, 400.0f, 0.15f);
                space (n.fx, 0.0f, 0.15f);
                n.fx.eqLow = 4.0f; n.fx.eqHigh = -6.0f;
                break;
            case DrumKind::snare:
            case DrumKind::clap:
                n.gain = 0.7f; n.pitch = -1.0f;
                tone (n, 0.35f, 0.55f, 0.3f);
                envScale (n, 1.1f);
                filter (n.fx, FilterType::bandpass, 1600.0f, 0.3f);
                space (n.fx, 0.35f, 0.4f);
                n.fx.crush = 0.15f;
                break;
            case DrumKind::hat:
            case DrumKind::openhat:
                n.gain = 0.4f;
                tone (n, 0.45f, 0.4f, 0.35f);
                envScale (n, 0.9f);
                filter (n.fx, FilterType::highpass, 4500.0f, 0.2f);
                space (n.fx, 0.25f, 0.2f);
                break;
            case DrumKind::texture:
            case DrumKind::chord:
                n.gain = 0.4f; n.pitch = -5.0f;
                tone (n, 0.3f, 0.2f, 0.28f);
                envScale (n, 1.3f, 1.2f);
                filter (n.fx, FilterType::lowpass, 1400.0f, 0.25f);
                space (n.fx, 0.5f, 0.55f);
                n.fx.eqLow = 1.5f;
                break;
            default:
                n.gain = juce::jlimit (0.4f, 0.85f, n.gain);
                filter (n.fx, n.fx.filterType == FilterType::off ? FilterType::lowpass : n.fx.filterType,
                        juce::jmin (n.fx.cutoffHz, 3500.0f), 0.25f);
                space (n.fx, juce::jmax (0.2f, n.fx.delaySend), juce::jmax (0.2f, n.fx.reverbSend));
                n.fx.eqLow = 1.0f;
                break;
        }
    }
}

void paperclipMinimiser (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.1f;
    s.damage = 0.18f;
    s.swing = 0.14f;
    s.fx = { 0.05f, 0.04f, 0.16f, 0.02f };
    s.master.delayDivision = 2;
    s.master.delayFeedback = 0.58f;
    s.master.delayTone = 0.32f;
    s.master.delayDub = 0.65f;
    s.master.delayMix = 0.8f;
    s.master.reverbSize = 0.82f;
    s.master.reverbDamping = 0.7f;
    s.master.reverbMix = 0.82f;
    s.master.filter = -0.1f;
    s.master.glue = 0.36f;
    s.master.output = 0.6f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.45f, 0.5f); n.fx.drive = 0.2f; continue; }
        clearEq (n.fx);
        n.fx.drive = 0.22f;
        n.fx.crush = n.kind == DrumKind::rim ? 0.2f : 0.05f;
        n.pitchDrift = juce::jmax (n.pitchDrift, 0.35f);
        n.driftRate = 0.15f;

        switch (n.kind)
        {
            case DrumKind::kick:
                n.gain = 0.88f; n.pitch = -1.5f;
                tone (n, 0.28f, 0.22f, 0.3f);
                envScale (n, 1.15f);
                filter (n.fx, FilterType::lowpass, 2600.0f, 0.22f);
                space (n.fx, 0.12f, 0.2f);
                n.fx.eqHigh = -1.5f;
                break;
            case DrumKind::texture:
                n.gain = 0.42f;
                tone (n, 0.36f, 0.2f, 0.4f);
                envScale (n, 1.2f, 1.1f);
                filter (n.fx, FilterType::lowpass, 1900.0f, 0.2f);
                space (n.fx, 0.5f, 0.7f, 0.25f);
                n.fx.eqMid = -1.0f;
                break;
            case DrumKind::chord:
                n.gain = 0.4f; n.pitch = -4.0f;
                tone (n, 0.5f, 0.15f, 0.45f);
                envScale (n, 1.25f, 1.4f);
                filter (n.fx, FilterType::bandpass, 1000.0f, 0.35f);
                space (n.fx, 0.7f, 0.65f);
                break;
            case DrumKind::hat:
            case DrumKind::openhat:
            case DrumKind::rim:
                n.gain = 0.38f;
                tone (n, 0.4f, 0.3f, 0.35f);
                envScale (n, 1.05f);
                filter (n.fx, FilterType::bandpass, 2800.0f, 0.28f);
                space (n.fx, 0.4f, 0.35f);
                break;
            case DrumKind::blip:
                n.gain = 0.35f;
                tone (n, 0.4f, 0.45f, 0.4f);
                envScale (n, 1.1f);
                space (n.fx, 0.45f, 0.4f);
                break;
            default:
                n.gain = juce::jlimit (0.35f, 0.75f, n.gain * 0.95f);
                space (n.fx, 0.35f, 0.4f, n.fx.pan * 0.8f);
                filter (n.fx, FilterType::lowpass, 3200.0f, 0.22f);
                break;
        }
    }
}

void topdownDialectic (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.05f;
    s.damage = 0.06f;
    s.swing = 0.08f;
    s.fx = { 0.01f, 0.0f, 0.18f, 0.0f };
    s.master.delayDivision = 4;
    s.master.delayFeedback = 0.62f;
    s.master.delayTone = 0.4f;
    s.master.delayDub = 0.5f;
    s.master.delayMix = 0.75f;
    s.master.reverbSize = 0.95f;
    s.master.reverbDamping = 0.5f;
    s.master.reverbWidth = 1.0f;
    s.master.reverbMix = 0.95f;
    s.master.filter = -0.05f;
    s.master.glue = 0.28f;
    s.master.output = 0.55f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.5f, 0.75f); continue; }
        clearEq (n.fx);
        n.fx.drive = 0.0f;
        n.fx.crush = 0.0f;
        n.pitchDrift = juce::jmax (n.pitchDrift, 0.5f);
        n.velocityDrift = juce::jmax (n.velocityDrift, 0.2f);
        n.driftRate = 0.12f;
        n.rollChance *= 0.25f;

        switch (n.kind)
        {
            case DrumKind::texture:
                n.gain = 0.5f; n.pitch = -6.0f;
                tone (n, 0.4f, 0.12f, 0.45f);
                envScale (n, 1.8f, 1.6f);
                filter (n.fx, FilterType::lowpass, 1500.0f, 0.2f);
                space (n.fx, 0.55f, 0.85f);
                n.fx.eqHigh = -2.0f;
                break;
            case DrumKind::chord:
                n.gain = 0.48f; n.pitch = -8.0f;
                tone (n, 0.55f, 0.08f, 0.5f);
                envScale (n, 1.6f, 1.8f);
                filter (n.fx, FilterType::lowpass, 1800.0f, 0.28f);
                space (n.fx, 0.65f, 0.8f);
                break;
            case DrumKind::kick:
            case DrumKind::sub:
                n.gain = 0.7f; n.pitch = -4.0f;
                tone (n, 0.25f, 0.15f, 0.25f);
                envScale (n, 1.6f, 1.4f);
                filter (n.fx, FilterType::lowpass, 1600.0f, 0.18f);
                space (n.fx, 0.15f, 0.35f);
                n.fx.eqLow = 2.0f; n.fx.eqHigh = -4.0f;
                break;
            case DrumKind::hat:
            case DrumKind::blip:
            case DrumKind::rim:
                n.gain = 0.28f;
                tone (n, 0.45f, 0.25f, 0.4f);
                envScale (n, 1.3f, 1.2f);
                filter (n.fx, FilterType::highpass, 3000.0f, 0.15f);
                space (n.fx, 0.4f, 0.55f);
                break;
            default:
                n.gain = juce::jlimit (0.28f, 0.65f, n.gain * 0.85f);
                envScale (n, 1.35f, 1.3f);
                space (n.fx, 0.45f, 0.65f, n.fx.pan * 0.6f);
                filter (n.fx, FilterType::lowpass, 2800.0f, 0.2f);
                break;
        }
    }
}

void dryBooth (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.08f;
    s.damage = 0.1f;
    s.swing = 0.06f;
    s.fx = { 0.02f, 0.0f, 0.03f, 0.0f };
    s.master.delayFeedback = 0.25f;
    s.master.delayTone = 0.5f;
    s.master.delayDub = 0.08f;
    s.master.delayMix = 0.25f;
    s.master.reverbSize = 0.35f;
    s.master.reverbDamping = 0.5f;
    s.master.reverbMix = 0.22f;
    s.master.filter = 0.0f;
    s.master.glue = 0.25f;
    s.master.output = 0.7f;

    for (auto& n : p.nodes)
    {
        clearEq (n.fx);
        n.fx.delaySend *= 0.25f;
        n.fx.reverbSend *= 0.2f;
        n.fx.drive = juce::jmin (n.fx.drive, 0.15f);
        n.fx.crush = 0.0f;
        if (! n.useSample)
        {
            envScale (n, 0.85f, 0.8f);
            if (n.fx.filterType == FilterType::off)
                filter (n.fx, FilterType::lowpass, 8000.0f, 0.15f);
        }
        n.fx.eqMid = 0.5f;
    }
}

void shedFloor (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.1f;
    s.damage = 0.22f;
    s.swing = 0.02f;
    s.fx = { 0.03f, 0.02f, 0.06f, 0.0f };
    s.master.delayDivision = 1;
    s.master.delayFeedback = 0.28f;
    s.master.delayTone = 0.35f;
    s.master.delayDub = 0.12f;
    s.master.delayMix = 0.32f;
    s.master.reverbSize = 0.28f;
    s.master.reverbDamping = 0.4f;
    s.master.reverbMix = 0.22f;
    s.master.filter = 0.08f;
    s.master.glue = 0.48f;
    s.master.output = 0.66f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.12f, 0.08f); n.fx.eqMid = -1.5f; continue; }
        clearEq (n.fx);
        n.fx.drive = 0.22f;
        n.fx.crush = 0.08f;
        n.rollChance *= 0.4f;
        switch (n.kind)
        {
            case DrumKind::kick:
                n.gain = 0.94f; n.pitch = 1.0f;
                tone (n, 0.55f, 0.62f, 0.4f);
                envScale (n, 0.55f, 0.5f);
                filter (n.fx, FilterType::lowpass, 4200.0f, 0.18f);
                space (n.fx, 0.0f, 0.04f);
                n.fx.eqLow = 1.0f; n.fx.eqMid = -2.5f; n.fx.eqHigh = 1.5f;
                break;
            case DrumKind::hat:
            case DrumKind::rim:
            case DrumKind::blip:
                n.gain = 0.52f;
                tone (n, 0.7f, 0.8f, 0.62f);
                envScale (n, 0.4f, 0.35f);
                filter (n.fx, FilterType::highpass, 6500.0f, 0.22f);
                space (n.fx, 0.18f, 0.05f);
                n.fx.eqHigh = 2.5f; n.fx.eqMid = -1.0f;
                break;
            case DrumKind::chord:
                n.gain = 0.28f;
                tone (n, 0.4f, 0.35f, 0.3f);
                envScale (n, 0.5f, 0.45f);
                filter (n.fx, FilterType::bandpass, 1800.0f, 0.4f);
                space (n.fx, 0.35f, 0.12f);
                break;
            default:
                envScale (n, 0.65f, 0.55f);
                n.gain = juce::jlimit (0.3f, 0.7f, n.gain);
                space (n.fx, 0.08f, 0.05f, n.fx.pan);
                n.fx.eqMid = -1.5f;
                break;
        }
    }
}

void rhythmAndSound (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.04f;
    s.damage = 0.05f;
    s.swing = 0.14f;
    s.fx = { 0.01f, 0.0f, 0.28f, 0.0f };
    s.master.delayDivision = 3;
    s.master.delayFeedback = 0.72f;
    s.master.delayTone = 0.18f;
    s.master.delayDub = 0.7f;
    s.master.delayMix = 0.8f;
    s.master.reverbSize = 0.92f;
    s.master.reverbDamping = 0.7f;
    s.master.reverbMix = 0.85f;
    s.master.filter = -0.22f;
    s.master.glue = 0.3f;
    s.master.output = 0.56f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.6f, 0.55f); continue; }
        clearEq (n.fx);
        n.fx.drive = 0.0f;
        n.rollChance *= 0.2f;
        n.ghostChance *= 0.3f;
        switch (n.kind)
        {
            case DrumKind::kick:
            case DrumKind::sub:
                n.gain = 0.86f; n.pitch = -4.0f;
                tone (n, 0.12f, 0.08f, 0.18f);
                envScale (n, 1.6f, 1.5f);
                filter (n.fx, FilterType::lowpass, 900.0f, 0.12f);
                space (n.fx, 0.08f, 0.2f);
                n.fx.eqLow = 2.5f; n.fx.eqHigh = -5.0f;
                break;
            case DrumKind::chord:
                n.gain = 0.5f; n.pitch = -7.0f;
                tone (n, 0.35f, 0.06f, 0.32f);
                envScale (n, 1.8f, 2.0f);
                filter (n.fx, FilterType::lowpass, 700.0f, 0.22f);
                space (n.fx, 0.85f, 0.75f);
                break;
            case DrumKind::hat:
            case DrumKind::openhat:
            case DrumKind::blip:
                n.gain = 0.16f;
                tone (n, 0.3f, 0.15f, 0.25f);
                envScale (n, 1.2f);
                filter (n.fx, FilterType::lowpass, 2500.0f, 0.15f);
                space (n.fx, 0.5f, 0.6f);
                n.fx.eqHigh = -3.0f;
                break;
            default:
                n.gain = juce::jmin (n.gain, 0.4f);
                envScale (n, 1.4f, 1.4f);
                filter (n.fx, FilterType::lowpass, 1600.0f, 0.18f);
                space (n.fx, 0.55f, 0.6f, n.fx.pan * 0.4f);
                break;
        }
    }
}

void poleClick (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.06f;
    s.damage = 0.04f;
    s.swing = 0.0f;
    s.fx = { 0.01f, 0.0f, 0.12f, 0.0f };
    s.master.delayDivision = 2;
    s.master.delayFeedback = 0.48f;
    s.master.delayTone = 0.62f;
    s.master.delayDub = 0.2f;
    s.master.delayMix = 0.55f;
    s.master.reverbSize = 0.84f;
    s.master.reverbDamping = 0.35f;
    s.master.reverbMix = 0.78f;
    s.master.filter = 0.12f;
    s.master.glue = 0.16f;
    s.master.output = 0.64f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.35f, 0.5f); n.fx.eqLow = -4.0f; continue; }
        clearEq (n.fx);
        n.fx.drive = 0.0f;
        n.fx.crush = 0.0f;
        switch (n.kind)
        {
            case DrumKind::kick:
            case DrumKind::sub:
                n.gain = 0.42f; n.pitch = 2.0f;
                tone (n, 0.65f, 0.2f, 0.45f);
                envScale (n, 0.35f, 0.3f);
                filter (n.fx, FilterType::highpass, 180.0f, 0.1f);
                space (n.fx, 0.15f, 0.35f);
                n.fx.eqLow = -4.0f; n.fx.eqHigh = 1.0f;
                break;
            case DrumKind::rim:
            case DrumKind::hat:
            case DrumKind::blip:
            case DrumKind::perc:
                n.gain = 0.58f;
                tone (n, 0.72f, 0.85f, 0.7f);
                envScale (n, 0.3f, 0.25f);
                filter (n.fx, FilterType::highpass, 4000.0f, 0.18f);
                space (n.fx, 0.45f, 0.4f, n.kind == DrumKind::hat ? -0.4f : 0.35f);
                n.fx.eqHigh = 3.0f; n.fx.eqLow = -6.0f;
                break;
            case DrumKind::texture:
                n.gain = 0.22f;
                tone (n, 0.5f, 0.2f, 0.55f);
                envScale (n, 1.4f, 1.5f);
                filter (n.fx, FilterType::bandpass, 2400.0f, 0.3f);
                space (n.fx, 0.4f, 0.8f);
                break;
            default:
                n.gain = juce::jmin (n.gain, 0.36f);
                envScale (n, 0.5f, 0.6f);
                filter (n.fx, FilterType::highpass, 800.0f, 0.12f);
                space (n.fx, 0.3f, 0.55f, n.fx.pan);
                n.fx.eqLow = -3.0f;
                break;
        }
    }
}

void regisPressure (Patch& p)
{
    auto& s = p.settings;
    s.chaos = 0.16f;
    s.damage = 0.42f;
    s.swing = 0.06f;
    s.fx = { 0.06f, 0.04f, 0.08f, 0.05f };
    s.master.delayDivision = 1;
    s.master.delayFeedback = 0.4f;
    s.master.delayTone = 0.22f;
    s.master.delayDub = 0.35f;
    s.master.delayMix = 0.4f;
    s.master.reverbSize = 0.4f;
    s.master.reverbDamping = 0.48f;
    s.master.reverbMix = 0.32f;
    s.master.filter = -0.08f;
    s.master.glue = 0.55f;
    s.master.output = 0.52f;

    for (auto& n : p.nodes)
    {
        if (n.useSample) { paintSampleSoft (n, 0.2f, 0.15f); n.fx.drive = 0.35f; continue; }
        clearEq (n.fx);
        n.fx.drive = 0.38f;
        n.fx.crush = 0.18f;
        switch (n.kind)
        {
            case DrumKind::kick:
                n.gain = 1.0f; n.pitch = -1.0f;
                tone (n, 0.22f, 0.7f, 0.25f);
                envScale (n, 0.8f, 0.6f);
                filter (n.fx, FilterType::lowpass, 2400.0f, 0.35f);
                space (n.fx, 0.05f, 0.06f);
                n.fx.eqLow = 3.5f; n.fx.eqHigh = -1.0f;
                n.fx.drive = 0.5f;
                break;
            case DrumKind::snare:
            case DrumKind::clap:
                n.gain = 0.72f;
                tone (n, 0.4f, 0.65f, 0.35f);
                envScale (n, 0.7f, 0.55f);
                filter (n.fx, FilterType::bandpass, 1400.0f, 0.4f);
                space (n.fx, 0.22f, 0.18f);
                n.fx.crush = 0.28f;
                break;
            case DrumKind::hat:
            case DrumKind::openhat:
                n.gain = 0.36f;
                tone (n, 0.55f, 0.5f, 0.4f);
                envScale (n, 0.45f);
                filter (n.fx, FilterType::highpass, 7000.0f, 0.25f);
                space (n.fx, 0.12f, 0.08f);
                break;
            case DrumKind::chord:
                n.gain = 0.32f; n.pitch = -5.0f;
                tone (n, 0.3f, 0.25f, 0.22f);
                envScale (n, 0.7f, 0.6f);
                filter (n.fx, FilterType::lowpass, 1400.0f, 0.4f);
                space (n.fx, 0.4f, 0.2f);
                n.fx.drive = 0.45f;
                break;
            default:
                n.gain = juce::jlimit (0.3f, 0.75f, n.gain);
                envScale (n, 0.7f, 0.6f);
                space (n.fx, 0.15f, 0.1f, n.fx.pan);
                n.fx.eqMid = 1.5f;
                break;
        }
    }
}

struct Entry
{
    const char* name;
    const char* desc;
    void (*fn) (Patch&);
};

const Entry catalog[] = {
    { "Basic Channel Fog", "Muted kick, delay fog, soft stings — classic dub techno room", basicChannelFog },
    { "K Wata Lab", "Dry, technical, blip-forward — short decays, bright edges", kWataLab },
    { "Low End Activist", "Sub pressure, grit, half-time air — heavy and broken", lowEndActivist },
    { "Paperclip Minimiser", "Warm tape haze, soft drive, misty delay", paperclipMinimiser },
    { "Topdown Dialectic", "Glacial hangs, huge reverb, drifting texture fields", topdownDialectic },
    { "Dry Booth", "Strip the room — tight, present, for redesigning space", dryBooth },
    { "Shed Floor", "Tight industrial room — scooped mids, short clicks, hard glue", shedFloor },
    { "Rhythm & Sound", "Dusk dub — lowpassed hangs, hats almost gone", rhythmAndSound },
    { "Pole Click", "Microscopic percussion in a long bright tail", poleClick },
    { "Regis Pressure", "Distorted kicks, short room, heavy damage", regisPressure },
};
}

juce::StringArray Palettes::names()
{
    juce::StringArray out;
    for (const auto& e : catalog)
        out.add (e.name);
    return out;
}

juce::String Palettes::description (const juce::String& name)
{
    for (const auto& e : catalog)
        if (name == e.name)
            return e.desc;
    return {};
}

bool Palettes::apply (Patch& patch, const juce::String& name)
{
    for (const auto& e : catalog)
    {
        if (name == e.name)
        {
            e.fn (patch);
            return true;
        }
    }
    return false;
}
