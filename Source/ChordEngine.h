// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: real-time chord generator and synth.
// Pure C++17 with no JUCE dependency. Allocation-free after reset()/prepare().
#pragma once

#include "ChordTheory.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace ccc
{
/** One note event produced for the synth and for MIDI out. offset = sample inside the current block. */
struct OutEvent { int offset; bool on; int note; float vel; int chordSize; };

/** One incoming event. type: 0 = note off, 1 = note on, 2 = all notes off. */
struct InEvent { int offset; int type; int note; float vel; };

struct GenConfig
{
    bool chordMode = true;   // true: each key plays a chord. false: notes pass through and get named.
    int quality = 0;
    bool fullStack = false;
    uint32_t extMask = 0;
    int transposeSemis = 0;  // transpose + 12 x octave
    int strumSamples = 0;    // delay between successive chord notes
    float humanize = 0.0f;   // 0..1: random timing (up to humanizeMaxSamples late) and velocity variation (up to +/-30%)
    int humanizeMaxSamples = 0;
    float velocitySens = 1.0f; // 0..1: 1 = played velocity, 0 = fixed velocity 0.8
};

/** SplitMix64: small, fast, seeded random numbers, so the same seed always gives the same playback. */
struct SplitMix64
{
    uint64_t state = 0;
    explicit SplitMix64 (uint64_t seed = 0) : state (seed) {}
    uint64_t next()
    {
        uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double uniform() { return (double) (next() >> 11) * (1.0 / 9007199254740992.0); }   // [0, 1)
};

/** Turns keys into chords with sample-accurate strum. Shared notes are reference-counted,
    so two overlapping chords never cut each other's notes off. */
class ChordGenerator
{
public:
    static constexpr int maxChord = 16;

    static constexpr uint64_t defaultSeed = 0xD3C0FFEE2026ull;

    ChordGenerator() { reset(); }

    void reset (uint64_t seed = defaultSeed)
    {
        rng = SplitMix64 (seed);
        noteOnCounter = 0;
        pending.reserve (2048);
        pending.clear();
        for (auto& r : refcount) r = 0;
        for (auto& h : held) { h.down = false; h.n = 0; }
        now = 0;
    }

    /** Processes one block. Events in `in` must be sorted by offset. `out` must have reserved capacity. */
    void process (const InEvent* in, int numIn, int numSamples, const GenConfig& cfg, std::vector<OutEvent>& out)
    {
        out.clear();
        for (int i = 0; i < numIn; ++i)
        {
            const auto& e = in[i];
            fireDue (now + e.offset, out);
            if (e.type == 1)      pressKey (e.note, e.vel, e.offset, cfg, out);
            else if (e.type == 0) releaseKey (e.note, e.offset, out);
            else                  for (int k = 0; k < 128; ++k) if (held[k].down) releaseKey (k, e.offset, out);
        }
        fireDue (now + numSamples - 1, out);
        now += numSamples;
    }

    bool isSounding (int note) const    { return note >= 0 && note < 128 && refcount[note] > 0; }
    bool isKeyDown (int key) const      { return key >= 0 && key < 128 && held[key].down; }
    int lastKey() const                 { return lastPressed; }
    uint32_t keyPressCount() const      { return noteOnCounter; }
    int64_t samplePosition() const      { return now; }
    size_t pendingCount() const         { return pending.size(); }

private:
    struct Held { bool down = false; int notes[maxChord] {}; int n = 0; };
    struct Pending { int64_t time; int key; int note; float vel; int chordSize; };

    int refcount[128] {};
    Held held[128];
    std::vector<Pending> pending;   // sorted by time
    int64_t now = 0;
    int lastPressed = -1;
    uint32_t noteOnCounter = 0;
    SplitMix64 rng;

    void noteOn (int offset, int key, int note, float vel, int chordSize, std::vector<OutEvent>& out)
    {
        auto& h = held[key];
        if (h.n < maxChord) h.notes[h.n++] = note;
        if (refcount[note]++ == 0 && out.size() < out.capacity())
            out.push_back ({ offset, true, note, vel, chordSize });
    }

    void noteOff (int offset, int note, std::vector<OutEvent>& out)
    {
        if (refcount[note] > 0 && --refcount[note] == 0 && out.size() < out.capacity())
            out.push_back ({ offset, false, note, 0.0f, 0 });
    }

    void fireDue (int64_t limitInclusive, std::vector<OutEvent>& out)
    {
        size_t i = 0;
        while (i < pending.size() && pending[i].time <= limitInclusive)
        {
            const auto& p = pending[i];
            noteOn ((int) (p.time - now), p.key, p.note, p.vel, p.chordSize, out);
            ++i;
        }
        if (i > 0) pending.erase (pending.begin(), pending.begin() + (std::ptrdiff_t) i);
    }

    void pressKey (int key, float vel, int offset, const GenConfig& cfg, std::vector<OutEvent>& out)
    {
        if (key < 0 || key > 127) return;
        if (held[key].down) releaseKey (key, offset, out);
        held[key].down = true;
        held[key].n = 0;
        lastPressed = key;
        ++noteOnCounter;

        const float baseVel = 0.8f + (std::clamp (vel, 0.0f, 1.0f) - 0.8f) * std::clamp (cfg.velocitySens, 0.0f, 1.0f);

        int semis[maxChord];
        int n = 1;
        semis[0] = 0;
        if (cfg.chordMode) n = chordSemitones (cfg.quality, cfg.fullStack, cfg.extMask, semis, maxChord);
        const int chordSize = cfg.chordMode ? n : 3;
        const int root = key + cfg.transposeSemis;
        const float hum = std::clamp (cfg.humanize, 0.0f, 1.0f);

        int step = 0;
        for (int i = 0; i < n; ++i)
        {
            const int note = root + semis[i];
            if (note < 0 || note > 127) continue;
            int64_t t = now + offset + (int64_t) step * cfg.strumSamples;
            float v = baseVel;
            if (hum > 0.0f)   // always draw both numbers, so the sequence never depends on other settings
            {
                const double uT = rng.uniform(), uV = rng.uniform();
                t += (int64_t) std::floor (uT * hum * (double) cfg.humanizeMaxSamples);
                v *= (float) (1.0 + (uV * 2.0 - 1.0) * 0.3 * hum);
            }
            v = std::clamp (v, 0.05f, 1.0f);
            ++step;
            if (t <= now + offset)
            {
                noteOn (offset, key, note, v, chordSize, out);
            }
            else if (pending.size() < pending.capacity())
            {
                auto it = pending.begin();
                while (it != pending.end() && it->time <= t) ++it;
                pending.insert (it, { t, key, note, v, chordSize });
            }
        }
    }

    void releaseKey (int key, int offset, std::vector<OutEvent>& out)
    {
        if (key < 0 || key > 127 || ! held[key].down) return;
        for (size_t i = pending.size(); i-- > 0;)
            if (pending[i].key == key) pending.erase (pending.begin() + (std::ptrdiff_t) i);
        auto& h = held[key];
        for (int i = 0; i < h.n; ++i) noteOff (offset, h.notes[i], out);
        h.n = 0;
        h.down = false;
    }
};

//==============================================================================
enum Wave { waveSine = 0, waveTriangle = 1, waveSaw = 2, waveSquare = 3 };

/** Simple polyphonic synth matching the web app's sound: one oscillator per note,
    linear attack, sustain while held, exponential release (time constant = release / 4). */
class Synth
{
public:
    static constexpr int numVoices = 64;

    void prepare (double newSampleRate) { sr = newSampleRate > 0 ? newSampleRate : 44100.0; reset(); }
    void reset() { for (auto& v : voices) v.active = false; }

    void setParams (int newWave, double newA4, double attackMs, double releaseMs)
    {
        wave = newWave;
        a4 = newA4;
        attackSamples = std::max (1.0, attackMs * 0.001 * sr);
        const double tau = std::max (1.0, releaseMs * 0.001 * sr / 4.0);
        releaseCoef = std::exp (-1.0 / tau);
        releaseMaxSamples = (int64_t) (releaseMs * 0.001 * sr * 1.6);
    }

    void noteOn (int note, float vel, int chordSize)
    {
        static constexpr double waveGain[4] = { 1.0, 0.9, 0.45, 0.38 };
        Voice* v = nullptr;
        for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (v == nullptr)   // steal the quietest releasing voice, otherwise the oldest
        {
            for (auto& x : voices) if (x.releasing && (v == nullptr || x.env < v->env)) v = &x;
            if (v == nullptr) for (auto& x : voices) if (v == nullptr || x.age < v->age) v = &x;
        }
        const double peak = 0.6 * waveGain[std::clamp (wave, 0, 3)] / std::max (1.0, std::sqrt ((double) std::max (1, chordSize)) * 1.3);
        v->active = true;
        v->releasing = false;
        v->note = note;
        v->phase = 0.0;
        v->env = 0.0;
        v->peak = peak * (0.25 + 0.75 * std::clamp ((double) vel, 0.0, 1.0));
        v->releaseCount = 0;
        v->age = ++ageCounter;
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.active && ! v.releasing && v.note == note) { v.releasing = true; v.releaseCount = 0; }
    }

    void allOff() { for (auto& v : voices) if (v.active) { v.releasing = true; v.releaseCount = 0; } }

    /** Adds `num` samples of output into L and R starting at `start`. */
    void render (float* L, float* R, int start, int num)
    {
        for (auto& v : voices)
        {
            if (! v.active) continue;
            const double dt = hz (v.note, a4) / sr;
            const double attackStep = v.peak / attackSamples;
            for (int i = start; i < start + num; ++i)
            {
                if (v.releasing)
                {
                    v.env *= releaseCoef;
                    if (++v.releaseCount > releaseMaxSamples || v.env < 1.0e-5) { v.active = false; break; }
                }
                else if (v.env < v.peak)
                {
                    v.env = std::min (v.peak, v.env + attackStep);
                }
                const float s = (float) (osc (v.phase, dt) * v.env);
                L[i] += s;
                if (R != nullptr && R != L) R[i] += s;
                v.phase += dt;
                if (v.phase >= 1.0) v.phase -= 1.0;
            }
        }
    }

    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active ? 1 : 0; return n; }

private:
    struct Voice
    {
        bool active = false, releasing = false;
        int note = 60;
        double phase = 0, env = 0, peak = 0;
        int64_t releaseCount = 0;
        uint64_t age = 0;
    };

    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }

    double osc (double p, double dt) const
    {
        switch (wave)
        {
            case waveSaw:      return 2.0 * p - 1.0 - polyBlep (p, dt);
            case waveSquare:   { double s = p < 0.5 ? 1.0 : -1.0; s += polyBlep (p, dt); s -= polyBlep (std::fmod (p + 0.5, 1.0), dt); return s; }
            case waveTriangle: return 1.0 - 4.0 * std::abs (p - 0.5);
            default:           return std::sin (6.283185307179586 * p);
        }
    }

    Voice voices[numVoices];
    double sr = 44100.0, a4 = 440.0, attackSamples = 1.0, releaseCoef = 0.999;
    int64_t releaseMaxSamples = 0;
    int wave = waveSine;
    uint64_t ageCounter = 0;
};

/** Gentle soft clip: unity below 0.8, smoothly limited to 1.0 above. */
inline float softClip (float x)
{
    const float a = std::abs (x);
    if (a <= 0.8f) return x;
    const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
    return x < 0 ? -y : y;
}
} // namespace ccc
