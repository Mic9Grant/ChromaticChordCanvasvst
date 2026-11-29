// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: audio processor.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "ChordEngine.h"

#include <array>
#include <atomic>

class ChromaticChordCanvasProcessor : public juce::AudioProcessor
{
public:
    ChromaticChordCanvasProcessor();
    ~ChromaticChordCanvasProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chromatic Chord Canvas"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;    // the clickable piano in the window feeds this
    std::atomic<float> uiScale { 1.0f };      // window size, saved with the project
    std::atomic<bool> hostPlaying { false };  // host transport, for the character's nod
    std::atomic<double> hostPpq { 0.0 }, hostBpm { 120.0 };

    // Shared with the window (read on the message thread).
    bool isNoteSounding (int note) const;
    bool isKeyHeld (int key) const;
    int lastKey() const          { return lastKeyAtomic.load(); }   // last key played (-1 = none yet)
    uint32_t keyPressCount() const { return keyPressAtomic.load(); }

    /** Recent chords, shown in the CHORD HISTORY strip. Message thread only. */
    struct HistoryItem { std::string name; uint32_t color = 0; bool builder = false; int keyPc = 0, quality = 0; uint32_t ext = 0; bool full = false; };
    std::vector<HistoryItem> history;
    float outputLevel() const    { return levelAtomic.load(); }
    ccc::GenConfig currentConfig() const;
    int spelling() const;

    static constexpr const char* qualityId = "quality";

private:
    struct Params
    {
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* quality = nullptr;
        std::atomic<float>* voicing = nullptr;
        std::atomic<float>* spelling = nullptr;
        std::atomic<float>* octave = nullptr;
        std::atomic<float>* transpose = nullptr;
        std::atomic<float>* humanize = nullptr;
        std::atomic<float>* velocity = nullptr;
        std::atomic<float>* strum = nullptr;
        std::atomic<float>* wave = nullptr;
        std::atomic<float>* a4 = nullptr;
        std::atomic<float>* volume = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* synthOn = nullptr;
        std::array<std::atomic<float>*, ccc::NUM_EXTS> ext {};
    } p;

    ccc::ChordGenerator generator;
    ccc::Synth synth;
    std::vector<ccc::InEvent> inEvents;
    std::vector<ccc::OutEvent> outEvents;
    juce::MidiBuffer passThrough;
    double sr = 44100.0;
    bool wasSynthOn = true;

    std::array<std::atomic<uint64_t>, 2> soundingBits {}, heldBits {};
    std::atomic<int> lastKeyAtomic { -1 };
    std::atomic<uint32_t> keyPressAtomic { 0 };
    std::atomic<float> levelAtomic { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaticChordCanvasProcessor)
};
