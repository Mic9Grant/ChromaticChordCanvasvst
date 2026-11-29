// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: music-theory and color core.
// Pure C++17 with no JUCE dependency, so it can be unit-tested on its own.
// Ported from the Chromatic Chord Canvas web app.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// UTF-8 sharp and flat signs, written as escapes so every compiler reads them the same way.
#define CCC_SHARP "\xE2\x99\xAF"
#define CCC_FLAT  "\xE2\x99\xAD"

namespace ccc
{
inline int mod (int n, int m) { return ((n % m) + m) % m; }
inline int floorDiv (int a, int b) { return (int) std::floor ((double) a / (double) b); }

static constexpr char LETTERS[7]   = { 'C', 'D', 'E', 'F', 'G', 'A', 'B' };
static constexpr int  LETTER_PC[7] = { 0, 2, 4, 5, 7, 9, 11 };

//==============================================================================
// Chord tones: scale degree (sets the letter) + semitones above the root (sets the accidental).
// Listed in ascending semitone order, so iterating a bitmask gives a sorted chord.
struct Token { const char* id; int deg; int semi; };
static constexpr Token TOKENS[] = {
    { "1", 1, 0 },   { "2", 2, 2 },    { "b3", 3, 3 },   { "3", 3, 4 },   { "4", 4, 5 },
    { "b5", 5, 6 },  { "5", 5, 7 },    { "#5", 5, 8 },   { "6", 6, 9 },   { "bb7", 7, 9 },
    { "b7", 7, 10 }, { "7", 7, 11 },   { "b9", 9, 13 },  { "9", 9, 14 },  { "#9", 9, 15 },
    { "11", 11, 17 },{ "#11", 11, 18 },{ "b13", 13, 20 },{ "13", 13, 21 }
};
static constexpr int NUM_TOKENS = (int) (sizeof (TOKENS) / sizeof (TOKENS[0]));

inline int tokenIndex (const std::string& id)
{
    for (int i = 0; i < NUM_TOKENS; ++i)
        if (id == TOKENS[i].id) return i;
    return -1;
}

inline std::string tokenLabel (int t)
{
    std::string s;
    for (const char* p = TOKENS[t].id; *p; ++p)
    {
        if (*p == 'b')      s += CCC_FLAT;
        else if (*p == '#') s += CCC_SHARP;
        else                s += *p;
    }
    return s;
}

//==============================================================================
struct Quality
{
    const char* id;
    const char* suffix;
    const char* label;
    const char* family;
    const char* tones;
    const char* omit;
    const char* note;
};

static const Quality QUALITIES[] = {
    { "maj", "", "Major", "Triads & basics", "1 3 5", "", "" },
    { "min", "m", "Minor", "Triads & basics", "1 b3 5", "", "" },
    { "dim", "dim", "Diminished (m" CCC_FLAT "5)", "Triads & basics", "1 b3 b5", "", "" },
    { "aug", "aug", "Augmented", "Triads & basics", "1 3 #5", "", "" },
    { "sus2", "sus2", "sus2", "Triads & basics", "1 2 5", "", "" },
    { "sus4", "sus4", "sus4", "Triads & basics", "1 4 5", "", "" },
    { "sus4#5", "sus4" CCC_SHARP "5", "Aug sus4 (sus4" CCC_SHARP "5)", "Triads & basics", "1 4 #5", "", "" },
    { "5", "5", "Power chord (5)", "Triads & basics", "1 5", "", "" },

    { "6", "6", "6", "Sixths & added tones", "1 3 5 6", "", "" },
    { "69", "6/9", "6/9 (6add9)", "Sixths & added tones", "1 3 5 6 9", "", "" },
    { "6sus4", "6sus4", "6sus4", "Sixths & added tones", "1 4 5 6", "", "" },
    { "add9", "add9", "add9", "Sixths & added tones", "1 3 5 9", "", "" },
    { "m6", "m6", "m6", "Sixths & added tones", "1 b3 5 6", "", "" },
    { "m69", "m6/9", "m6/9 (m6add9)", "Sixths & added tones", "1 b3 5 6 9", "", "" },
    { "madd9", "m(add9)", "m(add9)", "Sixths & added tones", "1 b3 5 9", "", "" },

    { "maj7", "maj7", "Maj7", "Major 7th family", "1 3 5 7", "", "" },
    { "maj7b5", "maj7" CCC_FLAT "5", "Maj7" CCC_FLAT "5", "Major 7th family", "1 3 b5 7", "", "" },
    { "maj7#5", "maj7" CCC_SHARP "5", "Maj7" CCC_SHARP "5", "Major 7th family", "1 3 #5 7", "", "" },
    { "maj7#11", "maj7" CCC_SHARP "11", "Maj7" CCC_SHARP "11", "Major 7th family", "1 3 5 7 #11", "", "" },
    { "maj7add13", "maj7(13)", "Maj7 add13", "Major 7th family", "1 3 5 7 13", "", "" },
    { "maj9", "maj9", "Maj9", "Major 7th family", "1 3 5 7 9", "", "" },
    { "maj9#5", "maj9" CCC_SHARP "5", "Maj9" CCC_SHARP "5", "Major 7th family", "1 3 #5 7 9", "", "" },
    { "maj9#11", "maj9" CCC_SHARP "11", "Maj9" CCC_SHARP "11", "Major 7th family", "1 3 5 7 9 #11", "", "" },
    { "maj9sus4", "maj9sus4", "Maj9sus4", "Major 7th family", "1 4 5 7 9", "", "" },
    { "maj11", "maj11", "Maj11", "Major 7th family", "1 3 5 7 9 11", "",
      "The natural 11 is a minor 9th above the 3rd, which clashes. Many players use maj9" CCC_SHARP "11 instead." },
    { "maj13", "maj13", "Maj13", "Major 7th family", "1 3 5 7 9 11 13", "11", "Conventional voicing leaves out the natural 11." },

    { "7", "7", "Dominant 7", "Dominant family", "1 3 5 b7", "", "" },
    { "7b5", "7" CCC_FLAT "5", "7" CCC_FLAT "5", "Dominant family", "1 3 b5 b7", "", "" },
    { "7#5", "7" CCC_SHARP "5", "7" CCC_SHARP "5 (aug7)", "Dominant family", "1 3 #5 b7", "", "" },
    { "7b9", "7" CCC_FLAT "9", "7" CCC_FLAT "9", "Dominant family", "1 3 5 b7 b9", "", "" },
    { "7#9", "7" CCC_SHARP "9", "7" CCC_SHARP "9", "Dominant family", "1 3 5 b7 #9", "", "" },
    { "7#11", "7" CCC_SHARP "11", "7" CCC_SHARP "11", "Dominant family", "1 3 5 b7 #11", "", "" },
    { "7b13", "7" CCC_FLAT "13", "7" CCC_FLAT "13", "Dominant family", "1 3 5 b7 b13", "", "" },
    { "7#5b9", "7" CCC_SHARP "5" CCC_FLAT "9", "7" CCC_SHARP "5" CCC_FLAT "9", "Dominant family", "1 3 #5 b7 b9", "", "" },
    { "7#5#9", "7" CCC_SHARP "5" CCC_SHARP "9", "7" CCC_SHARP "5" CCC_SHARP "9", "Dominant family", "1 3 #5 b7 #9", "", "" },
    { "7add11", "7(add11)", "7 add11", "Dominant family", "1 3 5 b7 11", "", "" },
    { "7add13", "7(add13)", "7 add13", "Dominant family", "1 3 5 b7 13", "", "" },
    { "7sus4", "7sus4", "7sus4", "Dominant family", "1 4 5 b7", "", "" },
    { "7sus4b9", "7sus4" CCC_FLAT "9", "7sus4" CCC_FLAT "9", "Dominant family", "1 4 5 b7 b9", "", "" },
    { "9", "9", "9", "Dominant family", "1 3 5 b7 9", "", "" },
    { "9b5", "9" CCC_FLAT "5", "9" CCC_FLAT "5", "Dominant family", "1 3 b5 b7 9", "", "" },
    { "9#5", "9" CCC_SHARP "5", "9" CCC_SHARP "5", "Dominant family", "1 3 #5 b7 9", "", "" },
    { "9#11", "9" CCC_SHARP "11", "9" CCC_SHARP "11", "Dominant family", "1 3 5 b7 9 #11", "", "" },
    { "9b13", "9" CCC_FLAT "13", "9" CCC_FLAT "13", "Dominant family", "1 3 5 b7 9 b13", "", "" },
    { "9sus4", "9sus4", "9sus4", "Dominant family", "1 4 5 b7 9", "", "" },
    { "11", "11", "11", "Dominant family", "1 3 5 b7 9 11", "3", "Conventional voicing leaves out the 3rd, which clashes with the 11." },
    { "11b9", "11" CCC_FLAT "9", "11" CCC_FLAT "9", "Dominant family", "1 3 5 b7 b9 11", "3", "Conventional voicing leaves out the 3rd, which clashes with the 11." },
    { "13", "13", "13", "Dominant family", "1 3 5 b7 9 11 13", "11", "Conventional voicing leaves out the natural 11, which clashes with the 3rd." },
    { "13b9", "13" CCC_FLAT "9", "13" CCC_FLAT "9", "Dominant family", "1 3 5 b7 b9 11 13", "11", "Conventional voicing leaves out the natural 11." },
    { "13#9", "13" CCC_SHARP "9", "13" CCC_SHARP "9", "Dominant family", "1 3 5 b7 #9 11 13", "11", "Conventional voicing leaves out the natural 11." },
    { "13#11", "13" CCC_SHARP "11", "13" CCC_SHARP "11", "Dominant family", "1 3 5 b7 9 #11 13", "", "" },
    { "13b5b9", "13" CCC_FLAT "5" CCC_FLAT "9", "13" CCC_FLAT "5" CCC_FLAT "9", "Dominant family", "1 3 b5 b7 b9 11 13", "11", "Conventional voicing leaves out the natural 11." },

    { "m7", "m7", "m7", "Minor 7th family", "1 b3 5 b7", "", "" },
    { "m7b5", "m7" CCC_FLAT "5", "m7" CCC_FLAT "5 (half-diminished)", "Minor 7th family", "1 b3 b5 b7", "", "" },
    { "dim7", "dim7", "dim7", "Minor 7th family", "1 b3 b5 bb7", "", "" },
    { "m7add11", "m7(add11)", "m7 add11", "Minor 7th family", "1 b3 5 b7 11", "", "" },
    { "m7add13", "m7(add13)", "m7 add13", "Minor 7th family", "1 b3 5 b7 13", "", "" },
    { "m9", "m9", "m9", "Minor 7th family", "1 b3 5 b7 9", "", "" },
    { "m9b5", "m9" CCC_FLAT "5", "m9" CCC_FLAT "5", "Minor 7th family", "1 b3 b5 b7 9", "", "" },
    { "m11", "m11", "m11", "Minor 7th family", "1 b3 5 b7 9 11", "", "" },
    { "m13", "m13", "m13", "Minor 7th family", "1 b3 5 b7 9 11 13", "", "" },

    { "mMaj7", "m(maj7)", "m(maj7)", "Minor-major family", "1 b3 5 7", "", "" },
    { "mMaj7add11", "m(maj7)(add11)", "m(maj7) add11", "Minor-major family", "1 b3 5 7 11", "", "" },
    { "mMaj9", "m(maj9)", "m(maj9)", "Minor-major family", "1 b3 5 7 9", "", "" },
    { "mMaj11", "m(maj11)", "m(maj11)", "Minor-major family", "1 b3 5 7 9 11", "", "" },
    { "mMaj13", "m(maj13)", "m(maj13)", "Minor-major family", "1 b3 5 7 9 11 13", "", "" },
};
static constexpr int NUM_QUALITIES = (int) (sizeof (QUALITIES) / sizeof (QUALITIES[0]));

/** Bitmask of token indices for each quality (all tones, and the conventionally omitted ones). */
struct ParsedQuality { uint32_t tones = 0, omit = 0; int toneCount = 0; };

inline uint32_t parseTokenList (const char* s, int* count = nullptr)
{
    uint32_t mask = 0;
    int n = 0;
    std::string cur;
    for (const char* p = s;; ++p)
    {
        if (*p == ' ' || *p == 0)
        {
            if (! cur.empty())
            {
                const int t = tokenIndex (cur);
                if (t >= 0) { mask |= (1u << t); ++n; }
                cur.clear();
            }
            if (*p == 0) break;
        }
        else cur += *p;
    }
    if (count) *count = n;
    return mask;
}

/** Built once. Call parsedQualities() from a non-audio thread first (the processor does this in its constructor). */
inline const std::array<ParsedQuality, NUM_QUALITIES>& parsedQualities()
{
    static const std::array<ParsedQuality, NUM_QUALITIES> table = []
    {
        std::array<ParsedQuality, NUM_QUALITIES> t {};
        for (int i = 0; i < NUM_QUALITIES; ++i)
        {
            t[(size_t) i].tones = parseTokenList (QUALITIES[i].tones, &t[(size_t) i].toneCount);
            t[(size_t) i].omit  = parseTokenList (QUALITIES[i].omit);
        }
        return t;
    }();
    return table;
}

//==============================================================================
// Alterations / additions that modify the chosen quality (the chips in the web app).
struct Ext { const char* id; const char* paramId; const char* label; const char* add; const char* remove1; const char* remove2; };
static const Ext EXTS[] = {
    { "b5", "ext_b5", CCC_FLAT "5", "b5", "5", "" },
    { "#5", "ext_s5", CCC_SHARP "5", "#5", "5", "" },
    { "b9", "ext_b9", CCC_FLAT "9", "b9", "9", "" },
    { "add9", "ext_add9", "add9", "9", "", "" },
    { "#9", "ext_s9", CCC_SHARP "9", "#9", "9", "" },
    { "add11", "ext_add11", "add11", "11", "", "" },
    { "#11", "ext_s11", CCC_SHARP "11", "#11", "11", "" },
    { "b13", "ext_b13", CCC_FLAT "13", "b13", "13", "" },
    { "add13", "ext_add13", "add13", "13", "", "" },
    { "no3", "ext_no3", "no3", "", "3", "b3" },
    { "no5", "ext_no5", "no5", "", "5", "" },
};
static constexpr int NUM_EXTS = (int) (sizeof (EXTS) / sizeof (EXTS[0]));

/** Chord tones as a token bitmask, after voicing and alterations. Allocation-free (safe on the audio thread). */
inline uint32_t chordTokens (int quality, bool fullStack, uint32_t extMask,
                             uint32_t* appliedExts = nullptr, uint32_t* ignoredExts = nullptr)
{
    static const auto& pq = parsedQualities();
    const auto& q = pq[(size_t) std::clamp (quality, 0, NUM_QUALITIES - 1)];
    uint32_t toks = fullStack ? q.tones : (q.tones & ~q.omit);
    uint32_t applied = 0, ignored = 0;

    for (int e = 0; e < NUM_EXTS; ++e)
    {
        if (! (extMask & (1u << e))) continue;
        const uint32_t before = toks;
        const auto rm = [&] (const char* id) { if (*id) { const int t = tokenIndex (id); if (t >= 0) toks &= ~(1u << t); } };
        rm (EXTS[e].remove1);
        rm (EXTS[e].remove2);
        if (*EXTS[e].add) { const int t = tokenIndex (EXTS[e].add); if (t >= 0) toks |= (1u << t); }
        if (toks != before) applied |= (1u << e); else ignored |= (1u << e);
    }
    if (appliedExts) *appliedExts = applied;
    if (ignoredExts) *ignoredExts = ignored;
    return toks;
}

/** Semitone offsets of a chord (ascending). Returns the count. Allocation-free. */
inline int chordSemitones (int quality, bool fullStack, uint32_t extMask, int* out, int maxOut)
{
    const uint32_t toks = chordTokens (quality, fullStack, extMask);
    int n = 0;
    for (int t = 0; t < NUM_TOKENS && n < maxOut; ++t)
        if (toks & (1u << t)) out[n++] = TOKENS[t].semi;
    return n;
}

//==============================================================================
struct Note
{
    int letter = 0, acc = 0, octave = 4, midi = 60, pc = 0;
    int token = -1;   // chord degree token, or -1
};

inline Note makeNote (int letter, int acc, int octave)
{
    Note n;
    n.letter = letter; n.acc = acc; n.octave = octave;
    n.midi = (octave + 1) * 12 + LETTER_PC[letter] + acc;
    n.pc = mod (n.midi, 12);
    return n;
}

inline std::string accStr (int a)
{
    std::string s;
    for (int i = 0; i < std::abs (a); ++i) s += (a > 0 ? CCC_SHARP : CCC_FLAT);
    return s;
}
inline std::string accAscii (int a) { return a == 0 ? "" : std::string ((size_t) std::abs (a), a > 0 ? '#' : 'b'); }
inline std::string noteName (const Note& n)   { return std::string (1, LETTERS[n.letter]) + accStr (n.acc); }
inline std::string noteAscii (const Note& n)  { return std::string (1, LETTERS[n.letter]) + accAscii (n.acc); }
inline std::string noteNameOct (const Note& n){ return noteName (n) + std::to_string (n.octave); }

// Root spellings: 0 = Auto (C Db D Eb E F F# G Ab A Bb B), 1 = Sharps, 2 = Flats. [letter, accidental]
static constexpr int SPELL[3][12][2] = {
    { {0,0},{1,-1},{1,0},{2,-1},{2,0},{3,0},{3,1},{4,0},{5,-1},{5,0},{6,-1},{6,0} },
    { {0,0},{0,1},{1,0},{1,1},{2,0},{3,0},{3,1},{4,0},{4,1},{5,0},{5,1},{6,0} },
    { {0,0},{1,-1},{1,0},{2,-1},{2,0},{3,0},{4,-1},{4,0},{5,-1},{5,0},{6,-1},{6,0} },
};

inline Note spellMidi (int midi, int spelling)
{
    const int pc = mod (midi, 12);
    const int s = std::clamp (spelling, 0, 2);
    const int letter = SPELL[s][pc][0], acc = SPELL[s][pc][1];
    const int octave = floorDiv (midi - LETTER_PC[letter] - acc, 12) - 1;
    return makeNote (letter, acc, octave);
}

/** Spells a chord tone from its scale degree so the letter name is correct. */
inline Note spellFromRoot (const Note& root, int token)
{
    const auto& tk = TOKENS[token];
    const int li = root.letter + (tk.deg - 1);
    const int letter = li % 7;
    const int octave = root.octave + li / 7;
    const int naturalMidi = (octave + 1) * 12 + LETTER_PC[letter];
    Note n = makeNote (letter, root.midi + tk.semi - naturalMidi, octave);
    n.token = token;
    return n;
}

/** Interval name between two spelled notes (e.g. M3, P5, m9, A11, d7). */
inline std::string intervalName (const Note& a, const Note& b)
{
    const int steps = (b.octave * 7 + b.letter) - (a.octave * 7 + a.letter);
    const int semis = b.midi - a.midi;
    if (steps < 0) return "-";
    const int simple = steps % 7, oct = steps / 7;
    const int diff = semis - (LETTER_PC[simple] + 12 * oct);
    const bool perfect = simple == 0 || simple == 3 || simple == 4;
    const char* q = nullptr;
    if (perfect) { switch (diff) { case -2: q = "dd"; break; case -1: q = "d"; break; case 0: q = "P"; break; case 1: q = "A"; break; case 2: q = "AA"; break; default: break; } }
    else         { switch (diff) { case -3: q = "dd"; break; case -2: q = "d"; break; case -1: q = "m"; break; case 0: q = "M"; break; case 1: q = "A"; break; case 2: q = "AA"; break; default: break; } }
    return q ? std::string (q) + std::to_string (steps + 1) : "?";
}

struct JustRatio { std::string label; double value; double cents; };
inline JustRatio justRatio (int semis)
{
    static constexpr int JI[12][2] = { {1,1},{16,15},{9,8},{6,5},{5,4},{4,3},{45,32},{3,2},{8,5},{5,3},{9,5},{15,8} };
    const int i = mod (semis, 12);
    long long n = JI[i][0], d = JI[i][1];
    const int octs = floorDiv (semis, 12);
    if (octs >= 0) n <<= octs; else d <<= -octs;
    long long a = n, b = d;
    while (b) { const long long t = a % b; a = b; b = t; }
    const double v = (double) n / (double) d;
    return { std::to_string (n / a) + "/" + std::to_string (d / a), v, 1200.0 * std::log2 (v) };
}

inline double hz (int midi, double a4) { return a4 * std::pow (2.0, (midi - 69) / 12.0); }

//==============================================================================
// Colors: your note-to-color map, indexed by pitch class (0 = C … 11 = B).
static constexpr uint32_t PC_COLORS[12] = { 0xE63946, 0x1D6FE3, 0xFFD600, 0x222222, 0x43A047, 0xFF318E,
                                            0xBFC9CA, 0xF9B401, 0x7C4DFF, 0xFF9100, 0x64D8FF, 0x8D5524 };

inline int rC (uint32_t c) { return (int) ((c >> 16) & 255); }
inline int gC (uint32_t c) { return (int) ((c >> 8) & 255); }
inline int bC (uint32_t c) { return (int) (c & 255); }
inline uint32_t rgb (double r, double g, double b)
{
    const auto q = [] (double x) { return (uint32_t) std::lround (std::clamp (x, 0.0, 255.0)); };
    return (q (r) << 16) | (q (g) << 8) | q (b);
}
inline std::string hexStr (uint32_t c)
{
    char buf[8];
    std::snprintf (buf, sizeof (buf), "#%06X", (unsigned) (c & 0xFFFFFF));
    return buf;
}

enum BlendMode { blendAverage = 0, blendAdditive = 1, blendSubtractive = 2 };
static const char* const BLEND_LABELS[3] = { "Average", "Additive (clamped)", "Subtractive (multiply)" };

/** Blends the colors of a set of pitch classes (each distinct pitch class once). */
inline uint32_t blendPcs (uint32_t pcMask, int mode)
{
    std::vector<uint32_t> cols;
    for (int pc = 0; pc < 12; ++pc) if (pcMask & (1u << pc)) cols.push_back (PC_COLORS[pc]);
    if (cols.empty()) return 0;
    double r = 0, g = 0, b = 0;
    if (mode == blendAdditive)
    {
        for (auto c : cols) { r += rC (c); g += gC (c); b += bC (c); }
        return rgb (std::min (255.0, r), std::min (255.0, g), std::min (255.0, b));
    }
    if (mode == blendSubtractive)
    {
        r = g = b = 255.0;
        for (auto c : cols) { r = r * rC (c) / 255.0; g = g * gC (c) / 255.0; b = b * bC (c) / 255.0; }
        return rgb (r, g, b);
    }
    for (auto c : cols) { r += rC (c); g += gC (c); b += bC (c); }
    const double n = (double) cols.size();
    return rgb (r / n, g / n, b / n);
}

inline double luminance (uint32_t c)
{
    const auto f = [] (int v) { const double x = v / 255.0; return x <= 0.03928 ? x / 12.92 : std::pow ((x + 0.055) / 1.055, 2.4); };
    return 0.2126 * f (rC (c)) + 0.7152 * f (gC (c)) + 0.0722 * f (bC (c));
}
/** White or near-black text, whichever has more contrast. */
inline uint32_t textOn (uint32_t c)
{
    const double L = luminance (c);
    return (1.05 / (L + 0.05)) >= ((L + 0.05) / 0.0556) ? 0xFFFFFF : 0x111111;
}

struct Hsl { double h, s, l; };
inline Hsl rgbToHsl (uint32_t c)
{
    const int ri = rC (c), gi = gC (c), bi = bC (c);
    const int mxi = std::max ({ ri, gi, bi }), mni = std::min ({ ri, gi, bi });
    const double r = ri / 255.0, g = gi / 255.0, b = bi / 255.0;
    const double mx = mxi / 255.0, mn = mni / 255.0, d = mx - mn, l = (mx + mn) / 2;
    const double s = mxi == mni ? 0 : d / (1 - std::abs (2 * l - 1));
    double h = 0;
    if (mxi != mni)
    {
        if (mxi == ri)      h = 60 * std::fmod (std::fmod ((g - b) / d, 6.0) + 6.0, 6.0);
        else if (mxi == gi) h = 60 * ((b - r) / d + 2);
        else                h = 60 * ((r - g) / d + 4);
    }
    return { h, s * 100, l * 100 };
}

struct ColorFamily { const char* key; const char* name; const char* assoc[6]; };
static const ColorFamily COLOR_FAMILIES[] = {
    { "red", "Red", { "energy", "passion", "love", "urgency", "danger / warning", "strength" } },
    { "orange", "Orange", { "enthusiasm", "warmth", "creativity", "playfulness", "affordability", "autumn" } },
    { "yellow", "Yellow", { "optimism", "happiness", "attention", "caution", "intellect", "sunshine" } },
    { "chartreuse", "Yellow-green (chartreuse)", { "freshness", "youth", "vitality", "new growth", "zest", nullptr } },
    { "green", "Green", { "nature", "growth", "health", "balance", "safety / go", "money" } },
    { "spring", "Spring green", { "renewal", "freshness", "healing", "calm energy", nullptr, nullptr } },
    { "cyan", "Cyan / aqua", { "clarity", "water", "coolness", "refreshment", "technology", nullptr } },
    { "azure", "Azure / sky blue", { "openness", "sky", "communication", "freedom", "serenity", nullptr } },
    { "blue", "Blue", { "trust", "stability", "calm", "professionalism", "loyalty", "sadness" } },
    { "violet", "Violet / indigo", { "imagination", "spirituality", "mystery", "wisdom", "introspection", nullptr } },
    { "purple", "Purple / magenta", { "royalty", "luxury", "creativity", "ambition", "nonconformity", nullptr } },
    { "rose", "Rose", { "romance", "passion", "playfulness", "compassion", "boldness", nullptr } },
    { "pink", "Pink", { "tenderness", "romance", "sweetness", "care", "playfulness", nullptr } },
    { "brown", "Brown", { "earthiness", "reliability", "comfort", "warmth", "tradition", nullptr } },
    { "white", "White", { "purity", "simplicity", "cleanliness", "space", "peace", nullptr } },
    { "black", "Black", { "power", "elegance", "formality", "mystery", "authority", nullptr } },
    { "gray", "Gray", { "neutrality", "balance", "practicality", "maturity", "restraint", nullptr } },
};

struct ColorDesc { std::string title; const ColorFamily* fam = nullptr; std::string temp; };

inline ColorDesc describeColor (uint32_t c)
{
    const auto hsl = rgbToHsl (c);
    const double h = hsl.h, s = hsl.s, l = hsl.l;
    int key;   // index into COLOR_FAMILIES
    if (l <= 8 || (s < 10 && l < 20))                    key = 15;
    else if (l >= 95 || (s < 10 && l > 90))              key = 14;
    else if (s < 10)                                     key = 16;
    else if (h >= 10 && h < 50 && l < 40)                key = 13;
    else if ((h >= 300 || h < 15) && l >= 70 && s >= 25) key = 12;
    else key = (int) (std::fmod (h + 15.0, 360.0) / 30.0) % 12;

    ColorDesc d;
    d.fam = &COLOR_FAMILIES[key];
    const bool neutral = key >= 14;
    const double chroma = (std::max ({ rC (c), gC (c), bC (c) }) - std::min ({ rC (c), gC (c), bC (c) })) / 2.55;
    if (neutral)
    {
        d.title = key == 16 ? (l < 35 ? "Dark gray" : l > 70 ? "Light gray" : "Mid gray") : d.fam->name;
        d.temp = "Neutral";
    }
    else
    {
        const char* lightWord = l < 25 ? "Dark" : l < 40 ? "Deep" : l < 60 ? "" : l < 80 ? "Light" : "Pale";
        const char* satWord = chroma < 15 ? "muted" : chroma < 45 ? "soft" : chroma < 80 ? "" : "vivid";
        std::string fam = d.fam->name;
        std::transform (fam.begin(), fam.end(), fam.begin(), [] (unsigned char ch) { return (char) std::tolower (ch); });
        std::string t;
        for (const std::string& part : { std::string (lightWord), std::string (satWord), fam })
            if (! part.empty()) t += (t.empty() ? "" : " ") + part;
        if (! t.empty()) t[0] = (char) std::toupper ((unsigned char) t[0]);
        d.title = t;
        d.temp = (h < 75 || h >= 330) ? "Warm" : (h >= 135 && h < 255) ? "Cool" : "In-between";
    }
    return d;
}

//==============================================================================
struct Match { std::string name; bool full = false; bool inversion = false; int toneCount = 0; };

/** Finds every chord in the library whose pitch classes exactly match (notes sorted low to high). */
inline std::vector<Match> identify (const std::vector<Note>& notes)
{
    std::vector<Match> out;
    if (notes.empty()) return out;
    uint32_t target = 0;
    for (auto& n : notes) target |= 1u << n.pc;
    const auto& pq = parsedQualities();
    std::vector<int> roots;
    for (auto& n : notes) if (std::find (roots.begin(), roots.end(), n.pc) == roots.end()) roots.push_back (n.pc);
    std::vector<std::pair<int, int>> seen;
    for (int rootPc : roots)
    {
        const Note* rootNote = nullptr;
        for (auto& n : notes) if (n.pc == rootPc) { rootNote = &n; break; }
        for (int qi = 0; qi < NUM_QUALITIES; ++qi)
        {
            for (int mode = 0; mode < 2; ++mode)
            {
                if (mode == 1 && ! pq[(size_t) qi].omit) continue;
                const uint32_t toks = mode == 1 ? pq[(size_t) qi].tones : (pq[(size_t) qi].tones & ~pq[(size_t) qi].omit);
                uint32_t m = 0;
                for (int t = 0; t < NUM_TOKENS; ++t) if (toks & (1u << t)) m |= 1u << mod (rootPc + TOKENS[t].semi, 12);
                if (m != target) continue;
                if (std::find (seen.begin(), seen.end(), std::make_pair (rootPc, qi)) != seen.end()) continue;
                seen.push_back ({ rootPc, qi });
                const bool inv = notes[0].pc != rootPc;
                out.push_back ({ noteName (*rootNote) + QUALITIES[qi].suffix + (inv ? "/" + noteName (notes[0]) : ""),
                                 mode == 1, inv, pq[(size_t) qi].toneCount });
            }
        }
    }
    std::stable_sort (out.begin(), out.end(), [] (const Match& a, const Match& b)
    {
        if (a.inversion != b.inversion) return ! a.inversion;
        return a.toneCount < b.toneCount;
    });
    return out;
}

//==============================================================================
/** Everything the window shows about one chord. */
struct ChordInfo
{
    bool valid = false;
    bool fromBuilder = false;
    std::string name;
    std::vector<Note> notes;            // low to high
    std::vector<std::string> formula;   // builder only
    std::vector<std::string> info;      // explanations
    std::vector<Match> matches;         // other names for the same pitch classes
    uint32_t pcMask = 0;
};

/** The chord the plugin plays when you press rootMidi (chord-trigger mode), fully spelled. */
inline ChordInfo describeBuilderChord (int rootMidi, int spelling, int quality, bool fullStack, uint32_t extMask)
{
    ChordInfo c;
    c.fromBuilder = true;
    quality = std::clamp (quality, 0, NUM_QUALITIES - 1);
    const auto& q = QUALITIES[quality];
    const auto& pq = parsedQualities()[(size_t) quality];
    uint32_t applied = 0, ignored = 0;
    const uint32_t toks = chordTokens (quality, fullStack, extMask, &applied, &ignored);
    const Note root = spellMidi (rootMidi, spelling);

    for (int t = 0; t < NUM_TOKENS; ++t)
        if (toks & (1u << t))
        {
            const Note n = spellFromRoot (root, t);
            if (n.midi < 0 || n.midi > 127) continue;
            c.notes.push_back (n);
            c.formula.push_back (tokenLabel (t));
            c.pcMask |= 1u << n.pc;
        }

    std::string appliedStr, ignoredStr;
    for (int e = 0; e < NUM_EXTS; ++e)
    {
        if (applied & (1u << e)) appliedStr += (appliedStr.empty() ? "" : ",") + std::string (EXTS[e].label);
        if (ignored & (1u << e)) ignoredStr += (ignoredStr.empty() ? "" : ", ") + std::string (EXTS[e].label);
    }
    c.name = noteName (root) + q.suffix + (appliedStr.empty() ? "" : "(" + appliedStr + ")");

    if (*q.note) c.info.push_back (noteName (root) + q.suffix + ": " + q.note);
    if (pq.omit && ! fullStack)
    {
        std::string om;
        for (int t = 0; t < NUM_TOKENS; ++t) if (pq.omit & (1u << t)) om += (om.empty() ? "" : ", ") + tokenLabel (t);
        c.info.push_back ("Left out (conventional voicing): " + om + ". Choose Full stack to include it.");
    }
    if (! ignoredStr.empty()) c.info.push_back ("No change from " + ignoredStr + ": already in the chord or nothing to remove.");
    for (auto& n : c.notes)
        if (std::abs (n.acc) >= 2) { c.info.push_back ("Uses double accidentals. That is correct: each letter matches its scale degree."); break; }

    c.valid = ! c.notes.empty();
    for (auto& m : identify (c.notes)) if (m.name != c.name) c.matches.push_back (m);
    return c;
}

/** Names whatever notes are sounding (play-through mode). */
inline ChordInfo describeNotes (std::vector<int> midis, int spelling)
{
    ChordInfo c;
    std::sort (midis.begin(), midis.end());
    midis.erase (std::unique (midis.begin(), midis.end()), midis.end());
    for (int m : midis) { c.notes.push_back (spellMidi (m, spelling)); c.pcMask |= 1u << mod (m, 12); }
    if (c.notes.empty()) return c;
    c.valid = true;
    c.matches = identify (c.notes);
    if (! c.matches.empty())
    {
        c.name = c.matches.front().name;
        c.matches.erase (c.matches.begin());
    }
    else
    {
        for (auto& n : c.notes) c.name += (c.name.empty() ? "" : " ") + noteName (n);
        if (c.notes.size() > 1) c.info.push_back ("These pitch classes do not exactly match any chord in the library.");
    }
    return c;
}
} // namespace ccc
