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
    std::vector<int> noteOnPositions;
    std::vector<int> noteOnVelocities;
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
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn())
            {
                st.noteOnPositions.push_back (pos + m.samplePosition);
                st.noteOnVelocities.push_back (msg.getVelocity());
            }
        }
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
        Patch p = Presets::byName ("Dub Techno Drift");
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

    auto expect = [&] (const char* name, bool ok)
    {
        std::printf ("%-28s %s\n", name, ok ? "OK" : "FAIL");
        if (! ok) ++failures;
    };

    auto singleNodePatch = [] (DrumKind kind, int seedEvery)
    {
        Patch p;
        DrumNode n;
        n.id = "x";
        n.kind = kind;
        n.env = defaultEnvelopeFor (kind);
        n.seedEvery = seedEvery;
        n.rollChance = 0.0f;
        p.nodes.push_back (n);
        p.settings.bpm = 120.0f;
        p.settings.chaos = 0.0f;
        return p;
    };

    for (auto kind : { DrumKind::sub, DrumKind::ghostSnare })
    {
        ChainEngine engine;
        engine.setPatch (singleNodePatch (kind, 4));
        check (juce::String ("Kind: ") + drumKindName (kind), render (engine, 3.0, outDir.getChildFile (juce::String (drumKindName (kind)).removeCharacters (" ") + ".wav")));
    }

    {
        // Swing must not change tempo: a quarter-note seed lands 2 beats/s at 120 BPM either way.
        auto countAt = [&] (float swing, int grid)
        {
            ChainEngine engine;
            auto p = singleNodePatch (DrumKind::kick, 4);
            p.settings.swing = swing;
            p.settings.swingGrid = grid;
            engine.setPatch (p);
            return (int) render (engine, 8.0, {}).noteOnPositions.size();
        };
        const int straight = countAt (0.0f, 0), swung = countAt (1.0f, 0), swung8 = countAt (1.0f, 1);
        std::printf ("  hits straight %d, swung %d, swung 8ths %d\n", straight, swung, swung8);
        expect ("Swing keeps tempo", straight == 16 && swung == 16 && swung8 == 16);

        // At full 16th swing, the on-beat 16th is 3x the off-beat one (75 / 25).
        ChainEngine engine;
        auto p = singleNodePatch (DrumKind::hat, 1);
        p.settings.swing = 1.0f;
        engine.setPatch (p);
        const auto st = render (engine, 1.0, {});
        bool ratioOk = st.noteOnPositions.size() > 3;
        if (ratioOk)
        {
            const double a = st.noteOnPositions[1] - st.noteOnPositions[0];
            const double b = st.noteOnPositions[2] - st.noteOnPositions[1];
            std::printf ("  first gaps %.0f / %.0f samples\n", a, b);
            ratioOk = std::abs (a / b - 3.0) < 0.05;
        }
        expect ("Swing ratio 75/25", ratioOk);
    }

    {
        auto meanVelocity = [&] (float ghostChance)
        {
            ChainEngine engine;
            auto p = singleNodePatch (DrumKind::snare, 2);
            p.nodes[0].ghostChance = ghostChance;
            p.nodes[0].ghostLevel = 0.3f;
            engine.setPatch (p);
            const auto st = render (engine, 4.0, {});
            double sum = 0.0;
            for (auto v : st.noteOnVelocities) sum += v;
            return st.noteOnVelocities.empty() ? 0.0 : sum / (double) st.noteOnVelocities.size();
        };
        const double normal = meanVelocity (0.0f), ghosts = meanVelocity (1.0f);
        std::printf ("  velocity normal %.1f, ghosts %.1f\n", normal, ghosts);
        expect ("Ghost notes are softer", ghosts > 1.0 && ghosts < normal * 0.45);
    }

    {
        ChainEngine engine;
        auto p = singleNodePatch (DrumKind::snare, 4);
        p.nodes[0].flamChance = 1.0f;
        p.nodes[0].flamMs = 30.0f;
        p.nodes[0].pitchDrift = 2.0f;
        p.nodes[0].velocityDrift = 1.0f;
        p.nodes[0].driftRate = 1.0f;
        p.nodes[0].stepLocks[4].delayOn = true;
        p.nodes[0].stepLocks[4].delaySend = 1.0f;
        p.nodes[0].stepLocks[8].filterOn = true;
        p.nodes[0].stepLocks[8].cutoffHz = 400.0f;
        engine.setPatch (p);
        check ("Flam + drift + step locks", render (engine, 4.0, outDir.getChildFile ("flam.wav")));
    }

    {
        Patch loaded;
        const auto original = Presets::byName ("Slow-Mo Space");
        const bool parsed = PatchIO::fromXml (*PatchIO::toXml (original), loaded);
        auto findNode = [&] (const char* id) -> const DrumNode*
        {
            for (auto& n : loaded.nodes) if (n.id == id) return &n;
            return nullptr;
        };
        const DrumNode* hat = findNode ("hat");
        const DrumNode* ghost = findNode ("ghost");
        const DrumNode* sub = findNode ("sub");
        bool wireLocksOk = false;
        for (auto& w : loaded.wires)
            if (w.id == "throw")
                wireLocksOk = w.locks.delayOn && std::abs (w.locks.delaySend - 0.85f) < 0.001f && w.locks.reverbOn;
        expect ("Locks/ghost/flam round-trip",
                parsed && hat != nullptr && ghost != nullptr && sub != nullptr
                && hat->stepLocks[14].delayOn && ! hat->stepLocks[13].any()
                && ghost->kind == DrumKind::ghostSnare && std::abs (ghost->flamChance - 0.3f) < 0.001f
                && std::abs (ghost->ghostLevel - 0.3f) < 0.001f
                && sub->kind == DrumKind::sub && std::abs (sub->pitchDrift - 0.25f) < 0.001f
                && wireLocksOk && std::abs (loaded.settings.swing - 0.22f) < 0.001f);
    }

    std::printf (failures == 0 ? "\nAll render checks passed\n" : "\n%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
