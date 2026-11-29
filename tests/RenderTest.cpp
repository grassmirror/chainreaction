// Offline smoke test: renders every factory preset (plus a Sample module and
// heavy per-module FX) through the real engine and checks the output is sane.
#include "ChainEngine.h"
#include "PatchIO.h"
#include "Presets.h"
#include <JuceHeader.h>
#include <cmath>

namespace
{
struct Stats
{
    float peak = 0.0f;
    double rms = 0.0;
    bool finite = true;
};

Stats render (ChainEngine& engine, double seconds, const juce::File& wavOut)
{
    constexpr double sr = 48000.0;
    constexpr int block = 512;
    engine.prepare (sr, block);
    engine.setPlaying (true);

    const int total = (int) (sr * seconds);
    juce::AudioBuffer<float> all (2, total);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double sumSq = 0.0;
    Stats st;

    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        engine.process (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
        {
            all.copyFrom (ch, pos, buf, ch, 0, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) st.finite = false;
                st.peak = juce::jmax (st.peak, std::abs (v));
                sumSq += (double) v * v;
            }
        }
    }
    st.rms = std::sqrt (sumSq / (2.0 * total));

    if (wavOut != juce::File{})
    {
        wavOut.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = std::unique_ptr<juce::FileOutputStream> (wavOut.createOutputStream()))
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0)))
            {
                stream.release();
                writer->writeFromAudioSampleBuffer (all, 0, total);
            }
    }
    return st;
}

juce::File makeTestSample (const juce::File& dir)
{
    // A short pitched "blip" with a noisy tail, written as a WAV for the sample loader.
    const auto f = dir.getChildFile ("blip.wav");
    constexpr double sr = 44100.0;
    juce::AudioBuffer<float> b (1, (int) (sr * 0.4));
    juce::Random r (7);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float t = (float) i / (float) sr;
        b.setSample (0, i, (std::sin (juce::MathConstants<float>::twoPi * 330.0f * t) * 0.7f
                            + (r.nextFloat() * 2.0f - 1.0f) * 0.2f) * std::exp (-t * 9.0f));
    }
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto stream = std::unique_ptr<juce::FileOutputStream> (f.createOutputStream());
    auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), sr, 1, 16, {}, 0));
    stream.release();
    writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return f;
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto outDir = juce::File (argc > 1 ? argv[1] : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;

    auto check = [&] (const juce::String& name, const Stats& st)
    {
        const bool ok = st.finite && st.peak > 0.01f && st.peak < 4.0f && st.rms > 0.002;
        std::printf ("%-28s peak %.3f  rms %.4f  %s\n", name.toRawUTF8(), st.peak, st.rms, ok ? "OK" : "FAIL");
        if (! ok) ++failures;
    };

    for (auto name : Presets::names())
    {
        ChainEngine engine;
        engine.setPatch (Presets::byName (name));
        check (name, render (engine, 8.0, outDir.getChildFile (name.replaceCharacter (' ', '_') + ".wav")));
    }

    {
        // Sample module dropped onto empty space, wired from a seeded kick, with every module FX engaged.
        ChainEngine engine;
        Patch p = Presets::dubTechnoDrift();
        engine.setPatch (p);
        const auto id = engine.addNode (DrumKind::sample, 300.0f, 300.0f);
        if (! engine.loadSampleOntoNode (id, makeTestSample (outDir)))
        {
            std::printf ("sample load FAILED\n");
            ++failures;
        }
        engine.addWire ("kick", id);
        for (auto n : engine.getNodes())
        {
            n.env.attackMs = 8.0f;
            n.env.holdMs = 20.0f;
            n.env.sustain = 0.4f;
            n.env.gateMs = 120.0f;
            n.env.releaseMs = 300.0f;
            n.env.pitchEnvSemis = 12.0f;
            n.fx.filterType = FilterType::bandpass;
            n.fx.cutoffHz = 1800.0f;
            n.fx.resonance = 0.9f;
            n.fx.drive = 0.8f;
            n.fx.crush = 0.6f;
            n.fx.pan = n.id == id ? -1.0f : 1.0f;
            n.fx.delaySend = 1.0f;
            n.fx.reverbSend = 1.0f;
            n.sampleReverse = true;
            engine.updateNode (n);
        }
        auto s = engine.getSettings();
        s.master.delayFeedback = 0.95f;
        s.master.filter = -0.6f;
        s.master.glue = 1.0f;
        engine.setSettings (s);
        check ("Stress: sample + all FX", render (engine, 10.0, outDir.getChildFile ("stress.wav")));

        // Round-trip the patch (incl. sample path, envelope, FX) through XML.
        Patch loaded;
        const bool rt = PatchIO::fromXml (*PatchIO::toXml (engine.getPatch()), loaded)
                        && loaded.nodes.size() == engine.getNodes().size()
                        && loaded.nodes.back().useSample
                        && std::abs (loaded.nodes.back().env.gateMs - 120.0f) < 0.01f
                        && loaded.nodes.back().fx.filterType == FilterType::bandpass
                        && std::abs (loaded.settings.master.filter + 0.6f) < 0.001f;
        std::printf ("%-28s %s\n", "Patch XML round-trip", rt ? "OK" : "FAIL");
        if (! rt) ++failures;
    }

    {
        // An empty Sample module must stay silent rather than crash.
        ChainEngine engine;
        Patch p;
        p.nodes.push_back ({});
        p.nodes[0].id = "s";
        p.nodes[0].kind = DrumKind::sample;
        p.nodes[0].seedEvery = 4;
        engine.setPatch (p);
        const auto st = render (engine, 2.0, {});
        const bool ok = st.finite && st.peak < 1.0e-4f;
        std::printf ("%-28s %s\n", "Empty Sample is silent", ok ? "OK" : "FAIL");
        if (! ok) ++failures;
    }

    std::printf (failures == 0 ? "\nAll render checks passed\n" : "\n%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
