// © 2026 Danvion Michael Grant — all rights reserved
// Host test for Chromatic Chord Canvas: drives the real processor and editor the way a DAW does.
// Usage: CCCHostTest            run all checks
//        CCCHostTest --snapshot out.png   also render the window at 2x
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cstdio>

using namespace juce;

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

struct FakePlayHead : public AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0;
    bool playing = true;
    Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        info.setIsPlaying (playing);
        return info;
    }
};

struct Ev { long long t; bool on; int note; };

struct Host
{
    static constexpr double sr = 48000.0;
    static constexpr int block = 512;
    ChromaticChordCanvasProcessor proc;
    FakePlayHead head;
    long long pos = 0;
    std::vector<Ev> midiOut;
    std::vector<float> audioL, audioR;

    Host()
    {
        proc.setPlayHead (&head);
        proc.setPlayConfigDetails (0, 2, sr, block);
        proc.prepareToPlay (sr, block);
    }

    void set (const String& id, float plainValue)
    {
        auto* p = proc.apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
    }

    /** Runs until absolute sample `end`, injecting events (absolute time, on/off, note). */
    void run (long long end, std::vector<Ev> in = {})
    {
        while (pos < end)
        {
            AudioBuffer<float> buf (2, block);
            MidiBuffer mb;
            for (auto& e : in)
                if (e.t >= pos && e.t < pos + block)
                    mb.addEvent (e.on ? MidiMessage::noteOn (1, e.note, (uint8) 100) : MidiMessage::noteOff (1, e.note), (int) (e.t - pos));
            head.ppq = (double) pos / sr * head.bpm / 60.0;
            proc.processBlock (buf, mb);
            for (const auto meta : mb)
            {
                const auto m = meta.getMessage();
                if (m.isNoteOnOrOff()) midiOut.push_back ({ pos + meta.samplePosition, m.isNoteOn(), m.getNoteNumber() });
            }
            for (int i = 0; i < block; ++i) { audioL.push_back (buf.getSample (0, i)); audioR.push_back (buf.getSample (1, i)); }
            pos += block;
        }
    }

    std::vector<Ev> ons() const  { std::vector<Ev> v; for (auto& e : midiOut) if (e.on) v.push_back (e); return v; }
    std::vector<Ev> offs() const { std::vector<Ev> v; for (auto& e : midiOut) if (! e.on) v.push_back (e); return v; }
};

static int qualityIndex (const char* id)
{
    for (int i = 0; i < ccc::NUM_QUALITIES; ++i) if (String (ccc::QUALITIES[i].id) == id) return i;
    return -1;
}

static bool has (const std::vector<Ev>& v, long long t, int note)
{
    for (auto& e : v) if (e.t == t && e.note == note) return true;
    return false;
}

static void runChecks()
{
    // 1. Strummed Cmaj7: 50 ms at 48 kHz = 2400 samples between notes, crossing block boundaries.
    {
        Host h;
        h.set ("quality", (float) qualityIndex ("maj7"));
        h.set ("strum", 50.0f);
        h.set ("wave", 2.0f);                             // sawtooth: non-zero on its very first sample
        h.run (20000, { { 100, true, 60 }, { 10000, false, 60 } });
        const auto on = h.ons(), off = h.offs();
        CHECK (on.size() == 4);
        CHECK (has (on, 100, 60) && has (on, 2500, 64) && has (on, 4900, 67) && has (on, 7300, 71));
        CHECK (off.size() == 4);
        for (int n : { 60, 64, 67, 71 }) CHECK (has (off, 10000, n));
        // audio starts on the exact sample of each note
        bool silentBefore = true;
        for (int i = 0; i < 100; ++i) silentBefore = silentBefore && ! (std::abs (h.audioL[(size_t) i]) > 0.0f);
        CHECK (silentBefore);                                // nothing before the note's sample
        CHECK (std::abs (h.audioL[101]) > 0.0f);             // the anti-aliased saw is 0 on its first sample, sound from the next
    }
    // 2. Releasing before the strum finishes cancels the remaining notes.
    {
        Host h;
        h.set ("quality", (float) qualityIndex ("maj7"));
        h.set ("strum", 100.0f);                          // 4800 samples
        h.run (12000, { { 0, true, 60 }, { 3000, false, 60 } });
        CHECK (h.ons().size() == 1 && has (h.ons(), 0, 60));
        CHECK (h.offs().size() == 1 && has (h.offs(), 3000, 60));
    }
    // 3. Dominant 13: conventional leaves out the 11 (F), full stack keeps it.
    {
        Host h;
        h.set ("quality", (float) qualityIndex ("13"));
        h.run (2048, { { 0, true, 60 }, { 1000, false, 60 } });
        std::vector<int> notes;
        for (auto& e : h.ons()) notes.push_back (e.note);
        CHECK ((notes == std::vector<int> { 60, 64, 67, 70, 74, 81 }));
        Host f;
        f.set ("quality", (float) qualityIndex ("13"));
        f.set ("voicing", 1.0f);
        f.run (2048, { { 0, true, 60 }, { 1000, false, 60 } });
        CHECK (f.ons().size() == 7 && has (f.ons(), 0, 77));
    }
    // 4. Overlapping chords share notes without cutting each other off (C major + E major share E).
    {
        Host h;
        h.run (8192, { { 0, true, 60 }, { 1000, true, 64 }, { 3000, false, 60 }, { 6000, false, 64 } });
        CHECK (h.ons().size() == 5);                       // 60 64 67, then 68 71 (64 already sounding)
        CHECK (has (h.offs(), 3000, 60) && has (h.offs(), 3000, 67) && ! has (h.offs(), 3000, 64));
        CHECK (has (h.offs(), 6000, 64) && has (h.offs(), 6000, 68) && has (h.offs(), 6000, 71));
    }
    // 5. Play-through with +1 octave and alterations.
    {
        Host h;
        h.set ("mode", 1.0f);
        h.set ("octave", 1.0f);
        h.run (2048, { { 10, true, 60 }, { 500, false, 60 } });
        CHECK (h.ons().size() == 1 && has (h.ons(), 10, 72));
        Host a;
        a.set ("quality", (float) qualityIndex ("7"));
        a.set ("ext_b9", 1.0f);
        a.run (2048, { { 0, true, 62 }, { 500, false, 62 } });
        std::vector<int> notes;
        for (auto& e : a.ons()) notes.push_back (e.note);
        CHECK ((notes == std::vector<int> { 62, 66, 69, 72, 75 }));   // D F# A C Eb
    }
    // 5b. Transpose, velocity and humanizer.
    {
        Host h;
        h.set ("transpose", 2.0f);
        h.set ("octave", -1.0f);
        h.run (2048, { { 0, true, 60 }, { 500, false, 60 } });
        CHECK (h.ons().size() == 3 && has (h.ons(), 0, 50) && has (h.ons(), 0, 54) && has (h.ons(), 0, 57));   // D3 major

        Host v;
        v.set ("velocity", 0.0f);                          // fixed velocity 0.8 -> 102
        AudioBuffer<float> buf (2, 512);
        MidiBuffer mb;
        mb.addEvent (MidiMessage::noteOn (1, 60, (uint8) 20), 0);
        v.proc.processBlock (buf, mb);
        bool allFixed = true;
        for (const auto meta : mb) if (meta.getMessage().isNoteOn()) allFixed = allFixed && meta.getMessage().getVelocity() == 102;
        CHECK (allFixed);

        // Humanizer at 100%: every note lands 0-30 ms (0-1440 samples) late, not all at the same time,
        // and the same seed gives the same result.
        std::vector<long long> times[2];
        for (int run = 0; run < 2; ++run)
        {
            Host hz;
            hz.set ("humanize", 100.0f);
            hz.set ("quality", (float) qualityIndex ("13"));
            hz.run (8192, { { 1000, true, 48 } });
            for (auto& e : hz.ons()) times[run].push_back (e.t);
        }
        CHECK (times[0].size() == 6);
        bool inRange = true, allSame = true;
        for (auto t : times[0]) { inRange = inRange && t >= 1000 && t < 1000 + 1440; allSame = allSame && t == times[0][0]; }
        CHECK (inRange);
        CHECK (! allSame);
        CHECK (times[0] == times[1]);
    }
    // 6. Audio is finite, audible, under full scale and decays to silence after release.
    for (int wave = 0; wave < 4; ++wave)
    {
        Host h;
        h.set ("wave", (float) wave);
        h.set ("quality", (float) qualityIndex ("m13"));
        h.run ((long long) (3.0 * Host::sr), { { 0, true, 48 }, { 48000, false, 48 } });
        float peak = 0.0f, tail = 0.0f;
        bool finite = true;
        for (size_t i = 0; i < h.audioL.size(); ++i)
        {
            finite = finite && std::isfinite (h.audioL[i]) && std::isfinite (h.audioR[i]);
            if (i < 48000) peak = std::max (peak, std::abs (h.audioL[i]));
            if (i > 48000 + 60000) tail = std::max (tail, std::abs (h.audioL[i]));
        }
        CHECK (finite);
        CHECK (peak > 0.05f);
        CHECK (peak <= 1.0f);
        CHECK (tail < 1.0e-3f);
        std::printf ("wave %d: peak %.3f, tail %.6f\n", wave, peak, tail);
    }
    // 7. Built-in sound off: MIDI still flows, audio is silent.
    {
        Host h;
        h.set ("synth", 0.0f);
        h.run (4096, { { 0, true, 60 } });
        float peak = 0.0f;
        for (float v : h.audioL) peak = std::max (peak, std::abs (v));
        CHECK (! (peak > 0.0f));
        CHECK (h.ons().size() == 3);
    }
    // 8. Same input gives identical output.
    {
        Host a, b;
        for (auto* h : { &a, &b }) { h->set ("wave", 2.0f); h->set ("strum", 23.0f); h->set ("quality", (float) qualityIndex ("9")); }
        const std::vector<Ev> seq { { 7, true, 55 }, { 9000, true, 59 }, { 20000, false, 55 }, { 30000, false, 59 } };
        a.run (60000, seq);
        b.run (60000, seq);
        CHECK (a.audioL == b.audioL && a.audioR == b.audioR);
        CHECK (a.midiOut.size() == b.midiOut.size());
    }
    // 9. State save and restore.
    {
        Host a;
        a.set ("quality", (float) qualityIndex ("maj9#11"));
        a.set ("strum", 37.0f);
        a.set ("ext_b9", 1.0f);
        a.set ("spelling", 2.0f);
        a.set ("a4", 432.0f);
        a.run (1024, { { 0, true, 65 } });
        MemoryBlock mb;
        a.proc.getStateInformation (mb);
        Host b;
        b.proc.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto v = [&] (Host& h, const char* id) { return h.proc.apvts.getRawParameterValue (id)->load(); };
        CHECK (std::lround (v (b, "quality")) == qualityIndex ("maj9#11"));
        CHECK (std::abs (v (b, "strum") - 37.0f) < 0.01f);
        CHECK (v (b, "ext_b9") > 0.5f);
        CHECK (std::lround (v (b, "spelling")) == 2);
        CHECK (std::abs (v (b, "a4") - 432.0f) < 0.01f);
        CHECK (b.proc.lastKey() == 65);
        Host fresh;
        CHECK (fresh.proc.lastKey() == -1);
    }
    // 10. All-notes-off (CC 123) releases everything.
    {
        Host h;
        h.run (512, { { 0, true, 60 }, { 0, true, 67 } });
        AudioBuffer<float> buf (2, 512);
        MidiBuffer mb;
        mb.addEvent (MidiMessage::allNotesOff (1), 50);
        h.proc.processBlock (buf, mb);
        int offs = 0;
        for (const auto meta : mb) if (meta.getMessage().isNoteOff()) ++offs;
        CHECK (offs == 5);   // C E G + G B D, with G shared once
        for (int n = 0; n < 128; ++n) CHECK (! h.proc.isNoteSounding (n));
    }
    // 11. Clicking the window's piano plays through the same path.
    {
        Host h;
        h.proc.keyboardState.noteOn (1, 57, 0.8f);
        h.run (1024);
        CHECK (h.ons().size() == 3 && has (h.ons(), 0, 57) && has (h.ons(), 0, 61) && has (h.ons(), 0, 64));
        h.proc.keyboardState.noteOff (1, 57, 0.0f);
        h.run (2048);
        CHECK (h.offs().size() == 3);
    }
}

// 12. Window scaling: sizes keep the artwork's proportions, are limited to 50-200%, and are saved.
static void scalingChecks()
{
    Host h;
    std::unique_ptr<AudioProcessorEditor> ed (h.proc.createEditor());
    auto* editor = dynamic_cast<ChromaticChordCanvasEditor*> (ed.get());
    CHECK (ed->getWidth() == 1120 && ed->getHeight() == 626);
    editor->setScale (0.5f);
    CHECK (ed->getWidth() == 560 && ed->getHeight() == 313);
    editor->setScale (1.5f);
    CHECK (ed->getWidth() == 1680 && ed->getHeight() == 939);
    editor->setScale (5.0f);
    CHECK (ed->getWidth() == 2240);
    editor->setScale (0.75f);
    MemoryBlock mb;
    h.proc.getStateInformation (mb);
    ed.reset();
    Host b;
    b.proc.setStateInformation (mb.getData(), (int) mb.getSize());
    std::unique_ptr<AudioProcessorEditor> ed2 (b.proc.createEditor());
    CHECK (ed2->getWidth() == 840 && ed2->getHeight() == 470);
    auto img = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f);
    CHECK (img.getWidth() == 840);

    // At every size the window must look like the 100% window shrunk or enlarged: artwork and controls stay aligned.
    auto* editor2 = dynamic_cast<ChromaticChordCanvasEditor*> (ed2.get());
    editor2->setScale (1.0f);
    const auto ref = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f).rescaled (280, 156, Graphics::highResamplingQuality);
    for (float sc : { 0.5f, 0.75f, 1.25f, 1.5f, 2.0f })
    {
        editor2->setScale (sc);
        const auto shot = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f)
                              .rescaled (280, 156, Graphics::highResamplingQuality);
        double diff = 0.0;
        int n = 0;
        for (int y = 1; y < ref.getHeight() - 1; ++y)
            for (int x = 1; x < ref.getWidth() - 1; ++x)
            {
                const auto pa = ref.getPixelAt (x, y), pb = shot.getPixelAt (x, y);
                diff += std::abs ((int) pa.getRed() - (int) pb.getRed()) + std::abs ((int) pa.getGreen() - (int) pb.getGreen())
                      + std::abs ((int) pa.getBlue() - (int) pb.getBlue());
                ++n;
            }
        diff /= (3.0 * n);
        std::printf ("scale %.2f: mean difference from 100%% = %.2f / 255\n", sc, diff);
        CHECK (diff < 12.0);
    }
}

// 13. Character animation: nods per chord and on the beat, lifts the brush while keys are held, settles at rest.
static double regionDiff (const Image& a, const Image& b, Rectangle<int> r)
{
    double d = 0.0;
    int n = 0;
    for (int y = r.getY(); y < r.getBottom(); y += 2)
        for (int x = r.getX(); x < r.getRight(); x += 2)
        {
            const auto pa = a.getPixelAt (x, y), pb = b.getPixelAt (x, y);
            d += std::abs ((int) pa.getRed() - (int) pb.getRed()) + std::abs ((int) pa.getGreen() - (int) pb.getGreen())
               + std::abs ((int) pa.getBlue() - (int) pb.getBlue());
            ++n;
        }
    return d / (3.0 * jmax (1, n));
}

static void animationChecks()
{
    Host h;
    h.head.playing = false;
    std::unique_ptr<AudioProcessorEditor> ed (h.proc.createEditor());
    auto* editor = dynamic_cast<ChromaticChordCanvasEditor*> (ed.get());
    const auto shot = [&] { return ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); };
    const auto artR = [] (int x, int y, int w, int ww, int hh) { juce::ignoreUnused (ww); return ChromaticChordCanvasEditor::art ((float) x, (float) y, (float) w, (float) hh); };
    const auto brushTip = artR (840, 560, 100, 0, 80), head = artR (640, 20, 260, 0, 200), logo = artR (40, 30, 440, 0, 150);

    for (int i = 0; i < 30; ++i) editor->advanceForTest (1.0 / 30.0);
    CHECK (editor->nodAmount() < 1.0e-4f && editor->brushAmount() < 1.0e-4f);
    const auto rest = shot();

    h.run (h.pos + 1024, { { h.pos, true, 60 } });             // hold a chord
    for (int i = 0; i < 6; ++i) editor->advanceForTest (1.0 / 30.0);
    CHECK (editor->nodAmount() > 0.5f);                          // nodding
    CHECK (editor->brushAmount() > 0.8f);                        // brush up
    const auto raised = shot();
    const double tipMoved = regionDiff (rest, raised, brushTip), headMoved = regionDiff (rest, raised, head), logoSame = regionDiff (rest, raised, logo);
    std::printf ("animation: brush tip region %.1f, head region %.1f, logo region %.2f\n", tipMoved, headMoved, logoSame);
    CHECK (tipMoved > 8.0);
    CHECK (headMoved > 3.0);
    CHECK (logoSame < 0.5);

    for (int i = 0; i < 30; ++i) editor->advanceForTest (1.0 / 30.0);
    CHECK (editor->nodAmount() < 1.0e-4f);                       // one nod per chord
    CHECK (editor->brushAmount() > 0.8f);                        // still held: brush stays up

    h.run (h.pos + 1024, { { h.pos, false, 60 } });            // let go
    for (int i = 0; i < 30; ++i) editor->advanceForTest (1.0 / 30.0);
    CHECK (editor->brushAmount() < 1.0e-4f);
    const auto back = shot();
    CHECK (regionDiff (rest, back, brushTip) < 1.0);
    CHECK (regionDiff (rest, back, head) < 1.0);

    // At rest, the cut-out layers over the filled-in background look like the untouched artwork.
    h.set ("animate", 0.0f);
    editor->advanceForTest (1.0 / 30.0);
    const auto off = shot();
    // (The small remaining difference is JPEG noise: the layers are lossless, the background is a JPEG.)
    const double headSeam = regionDiff (rest, off, head), handSeam = regionDiff (rest, off, artR (500, 380, 420, 0, 250));
    std::printf ("animation: at rest vs animation off: head %.2f, brush hand %.2f\n", headSeam, handSeam);
    CHECK (headSeam < 3.5);   // JPEG error alone is about 2.8 (head) and 3.2 (hand) here
    CHECK (handSeam < 3.5);

    // Animation off: pressing keys moves nothing.
    h.run (h.pos + 1024, { { h.pos, true, 62 } });
    for (int i = 0; i < 6; ++i) editor->advanceForTest (1.0 / 30.0);
    CHECK (! (editor->nodAmount() > 0.0f) && ! (editor->brushAmount() > 0.0f));
    h.run (h.pos + 1024, { { h.pos, false, 62 } });

    // Transport running: he nods on every beat.
    h.set ("animate", 1.0f);
    h.head.playing = true;
    h.head.ppq = 0.0;
    float peak = 0.0f;
    for (int beat = 0; beat < 2; ++beat)
        for (int i = 0; i < 20; ++i)
        {
            h.proc.hostPpq.store (beat + i / 20.0);
            h.proc.hostPlaying.store (true);
            editor->advanceForTest (1.0 / 30.0);
            peak = jmax (peak, editor->nodAmount());
        }
    CHECK (peak > 0.95f);
}

static void snapshot (const File& out)
{
    Host h;
    h.set ("wave", 1.0f);
    h.set ("key", 0.0f);
    std::unique_ptr<AudioProcessorEditor> ed (h.proc.createEditor());
    auto* editor = dynamic_cast<ChromaticChordCanvasEditor*> (ed.get());
    // play a few chords so CHORD HISTORY fills in, ending on a held Ebmaj9(#11)
    const std::pair<const char*, int> seq[] = { { "m7", 57 }, { "7", 62 }, { "maj7", 55 }, { "m9", 64 }, { "13", 59 } };
    for (auto& [q, key] : seq)
    {
        h.set ("quality", (float) qualityIndex (q));
        h.run (h.pos + 2048, { { h.pos, true, key }, { h.pos + 1024, false, key } });
        editor->refreshNow();
    }
    h.set ("quality", (float) qualityIndex ("maj9"));
    h.set ("ext_s11", 1.0f);
    h.run (h.pos + 4096, { { h.pos, true, 63 } });        // hold Eb4 so the display is live
    for (int i = 0; i < 6; ++i) editor->refreshNow();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    out.deleteFile();
    FileOutputStream os (out);
    PNGImageFormat().writeImageToStream (img, os);
    std::printf ("snapshot %dx%d -> %s\n", img.getWidth(), img.getHeight(), out.getFullPathName().toRawUTF8());

    // also a 75% window, to check scaling by eye
    editor->setScale (0.75f);
    editor->refreshNow();
    auto small = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    const auto smallFile = out.getSiblingFile (out.getFileNameWithoutExtension() + "-75.png");
    smallFile.deleteFile();
    FileOutputStream os2 (smallFile);
    PNGImageFormat().writeImageToStream (small, os2);
}

/** Renders a short sequence (press, hold, release) as numbered PNG frames, for a preview animation. */
static void frames (const File& dir)
{
    dir.createDirectory();
    Host h;
    h.head.playing = false;
    h.set ("quality", (float) qualityIndex ("maj9"));
    std::unique_ptr<AudioProcessorEditor> ed (h.proc.createEditor());
    auto* editor = dynamic_cast<ChromaticChordCanvasEditor*> (ed.get());
    editor->setScale (0.75f);
    for (int i = 0; i < 10; ++i) editor->advanceForTest (1.0 / 20.0);
    int n = 0;
    const auto save = [&]
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        FileOutputStream os (dir.getChildFile (String (n++).paddedLeft ('0', 3) + ".png"));
        PNGImageFormat().writeImageToStream (img, os);
    };
    for (int i = 0; i < 4; ++i) { editor->advanceForTest (1.0 / 20.0); save(); }
    h.run (h.pos + 512, { { h.pos, true, 63 } });                 // play Ebmaj9
    for (int i = 0; i < 24; ++i) { editor->advanceForTest (1.0 / 20.0); save(); }
    h.run (h.pos + 512, { { h.pos, false, 63 } });                // let go
    for (int i = 0; i < 12; ++i) { editor->advanceForTest (1.0 / 20.0); save(); }
    std::printf ("%d frames -> %s\n", n, dir.getFullPathName().toRawUTF8());
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    runChecks();
    scalingChecks();
    animationChecks();
    for (int i = 1; i + 1 < argc; ++i)
        if (String (argv[i]) == "--frames")
            frames (File::getCurrentWorkingDirectory().getChildFile (argv[i + 1]));
        else if (String (argv[i]) == "--snapshot")
            snapshot (File::getCurrentWorkingDirectory().getChildFile (argv[i + 1]));
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
