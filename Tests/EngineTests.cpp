// © 2026 Danvion Michael Grant — all rights reserved
// Unit tests for the Chromatic Chord Canvas theory core and engine (no JUCE).
#include "ChordTheory.h"
#include "ChordEngine.h"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_EQ(a, b) do { ++checks; auto _a = (a); auto _b = (b); if (! (_a == _b)) { ++failures; std::printf ("FAIL %s:%d  %s == %s\n", __FILE__, __LINE__, #a, #b); } } while (0)

static std::string asciiNotes (const ccc::ChordInfo& c)
{
    std::string s;
    for (auto& n : c.notes) s += (s.empty() ? "" : " ") + ccc::noteAscii (n) + std::to_string (n.octave);
    return s;
}
static int q (const char* id) { for (int i = 0; i < ccc::NUM_QUALITIES; ++i) if (std::string (ccc::QUALITIES[i].id) == id) return i; return -1; }
static uint32_t ext (const char* id) { for (int e = 0; e < ccc::NUM_EXTS; ++e) if (std::string (ccc::EXTS[e].id) == id) return 1u << e; return 0; }

int main()
{
    using namespace ccc;
    CHECK_EQ (NUM_QUALITIES, 66);   // same library as the web app
    CHECK_EQ (NUM_EXTS, 11);

    // Spelling follows scale degrees
    CHECK_EQ (asciiNotes (describeBuilderChord (63, 0, q ("maj"), false, 0)), std::string ("Eb4 G4 Bb4"));
    CHECK_EQ (asciiNotes (describeBuilderChord (61, 1, q ("maj"), false, 0)), std::string ("C#4 E#4 G#4"));
    CHECK_EQ (asciiNotes (describeBuilderChord (60, 0, q ("dim7"), false, 0)), std::string ("C4 Eb4 Gb4 Bbb4"));
    CHECK_EQ (describeBuilderChord (60, 0, q ("maj7"), false, 0).name, std::string ("Cmaj7"));
    CHECK_EQ (describeBuilderChord (66, 0, q ("7"), false, 0).name, std::string ("F" CCC_SHARP "7"));
    CHECK_EQ (asciiNotes (describeBuilderChord (66, 2, q ("7"), false, 0)), std::string ("Gb4 Bb4 Db5 Fb5"));

    // Conventional voicing omits; full stack keeps
    CHECK_EQ (asciiNotes (describeBuilderChord (60, 0, q ("13"), false, 0)), std::string ("C4 E4 G4 Bb4 D5 A5"));
    CHECK_EQ (asciiNotes (describeBuilderChord (60, 0, q ("13"), true, 0)), std::string ("C4 E4 G4 Bb4 D5 F5 A5"));
    CHECK_EQ (asciiNotes (describeBuilderChord (60, 0, q ("11"), false, 0)), std::string ("C4 G4 Bb4 D5 F5"));

    // Alterations
    {
        auto c = describeBuilderChord (60, 0, q ("7"), false, ext ("b9") | ext ("#5"));
        CHECK_EQ (c.name, std::string ("C7(" CCC_SHARP "5," CCC_FLAT "9)"));
        CHECK_EQ (asciiNotes (c), std::string ("C4 E4 G#4 Bb4 Db5"));
        auto d = describeBuilderChord (60, 0, q ("maj"), false, ext ("no5") | ext ("add9"));
        CHECK_EQ (asciiNotes (d), std::string ("C4 E4 D5"));
        auto e = describeBuilderChord (60, 0, q ("9"), false, ext ("add9"));
        CHECK_EQ (e.name, std::string ("C9"));   // ignored: already in the chord
        CHECK (! e.info.empty());
    }

    // Identification
    {
        auto c = describeNotes ({ 60, 64, 67, 69 }, 0);
        CHECK_EQ (c.name, std::string ("C6"));
        bool hasAm7 = false;
        for (auto& m : c.matches) hasAm7 = hasAm7 || m.name == "Am7/C";
        CHECK (hasAm7);
        auto d = describeNotes ({ 60, 61, 62 }, 0);
        CHECK_EQ (d.name, std::string ("C D" CCC_FLAT " D"));
        CHECK (d.matches.empty());
    }

    // Intervals and just ratios
    CHECK_EQ (intervalName (makeNote (0, 0, 4), makeNote (2, 0, 4)), std::string ("M3"));
    CHECK_EQ (intervalName (makeNote (0, 0, 4), makeNote (6, -1, 4)), std::string ("m7"));
    CHECK_EQ (intervalName (makeNote (0, 0, 4), makeNote (1, 0, 5)), std::string ("M9"));
    CHECK_EQ (intervalName (makeNote (0, 0, 4), makeNote (4, 1, 4)), std::string ("A5"));
    CHECK_EQ (justRatio (7).label, std::string ("3/2"));
    CHECK_EQ (justRatio (12).label, std::string ("2/1"));
    CHECK_EQ (justRatio (16).label, std::string ("5/2"));
    CHECK (std::abs (hz (69, 440.0) - 440.0) < 1e-9);
    CHECK (std::abs (hz (60, 440.0) - 261.6255653) < 1e-6);

    // Colors
    CHECK_EQ (blendPcs ((1u << 0) | (1u << 2), blendAverage), 0xF38823u);   // C #E63946 + D #FFD600, rounded like the web app
    CHECK_EQ (hexStr (0xF38823), std::string ("#F38823"));
    CHECK_EQ (blendPcs ((1u << 0) | (1u << 2), blendAdditive), rgb (255, 255, 70));
    CHECK_EQ (textOn (0xFFD600), 0x111111u);
    CHECK_EQ (textOn (0x222222), 0xFFFFFFu);
    CHECK_EQ (std::string (describeColor (0xE63946).fam->name), std::string ("Red"));
    CHECK_EQ (std::string (describeColor (0x1D6FE3).fam->name), std::string ("Azure / sky blue"));   // hue 215 degrees

    // Generator: strum timing at 48 kHz, 50 ms = 2400 samples, across 512-sample blocks
    {
        ChordGenerator gen;
        GenConfig cfg;
        cfg.quality = q ("maj7");
        cfg.strumSamples = 2400;
        std::vector<OutEvent> out;
        out.reserve (1024);
        std::vector<std::pair<long long, int>> ons;
        for (int block = 0; block < 30; ++block)
        {
            std::vector<InEvent> in;
            if (block == 0) in.push_back ({ 100, 1, 60, 0.8f });
            const long long base = (long long) block * 512;
            if (base <= 10000 && 10000 < base + 512) in.push_back ({ (int) (10000 - base), 0, 60, 0.0f });
            gen.process (in.data(), (int) in.size(), 512, cfg, out);
            for (auto& e : out) if (e.on) ons.push_back ({ base + e.offset, e.note });
        }
        CHECK_EQ ((int) ons.size(), 4);
        if (ons.size() == 4)
        {
            CHECK (ons[0] == std::make_pair (100LL, 60));
            CHECK (ons[1] == std::make_pair (2500LL, 64));
            CHECK (ons[2] == std::make_pair (4900LL, 67));
            CHECK (ons[3] == std::make_pair (7300LL, 71));
        }
        CHECK_EQ (gen.pendingCount(), (size_t) 0);
        for (int n = 0; n < 128; ++n) CHECK (! gen.isSounding (n));
    }

    // Synth output is finite and audible
    {
        Synth s;
        s.prepare (48000.0);
        s.setParams (waveSaw, 440.0, 20.0, 600.0);
        s.noteOn (60, 1.0f, 3); s.noteOn (64, 1.0f, 3); s.noteOn (67, 1.0f, 3);
        std::vector<float> L (48000, 0.0f), R (48000, 0.0f);
        s.render (L.data(), R.data(), 0, 48000);
        float peak = 0; bool finite = true;
        for (float v : L) { peak = std::max (peak, std::abs (v)); finite = finite && std::isfinite (v); }
        CHECK (finite);
        CHECK (peak > 0.1f);
        CHECK (peak < 1.5f);
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
