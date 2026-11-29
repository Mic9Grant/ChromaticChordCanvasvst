// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: audio processor.
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

juce::AudioParameterFloatAttributes withText (std::function<juce::String (float)> fn)
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([fn] (float v, int) { return fn (v); });
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout ChromaticChordCanvasProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
                                                       StringArray { "Chord trigger", "Play-through" }, 0));
    StringArray q;
    for (int i = 0; i < ccc::NUM_QUALITIES; ++i) q.add (u8 (ccc::QUALITIES[i].label));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { qualityId, 1 }, "Quality", q, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "voicing", 1 }, "Voicing",
                                                       StringArray { "Conventional", "Full stack" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "spelling", 1 }, "Spelling",
                                                       StringArray { "Auto", "Sharps", "Flats" }, 0));
    for (int e = 0; e < ccc::NUM_EXTS; ++e)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ccc::EXTS[e].paramId, 1 },
                                                         "Alter " + u8 (ccc::EXTS[e].label), false));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
        StringArray { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" }, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "transpose", 1 }, "Transpose", -12, 12, 0,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "humanize", 1 }, "Humanizer",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, withText ([] (float v) { return String (roundToInt (v)) + "%"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "velocity", 1 }, "Velocity",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f, withText ([] (float v) { return String (roundToInt (v)) + "%"; })));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octave", -2, 2, 0,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " oct"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "strum", 1 }, "Strum",
        NormalisableRange<float> (0.0f, 300.0f, 1.0f), 0.0f, withText ([] (float v) { return String (roundToInt (v)) + " ms"; })));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Waveform",
                                                       StringArray { "Sine", "Triangle", "Sawtooth", "Square" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "a4", 1 }, "A4 tuning",
        NormalisableRange<float> (400.0f, 480.0f, 0.1f), 440.0f, withText ([] (float v) { return String (v, 1) + " Hz"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f, withText ([] (float v) { return String (roundToInt (v)) + "%"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack",
        NormalisableRange<float> (2.0f, 500.0f, 1.0f, 0.5f), 20.0f, withText ([] (float v) { return String (roundToInt (v)) + " ms"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
        NormalisableRange<float> (20.0f, 3000.0f, 1.0f, 0.5f), 600.0f,
        withText ([] (float v) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " s" : String (roundToInt (v)) + " ms"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "synth", 1 }, "Built-in sound", true));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "blend", 1 }, "Blend mode",
                                                       StringArray { "Average", "Additive", "Subtractive" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "shape", 1 }, "Tile shape",
                                                       StringArray { "Square", "Circle", "Diamond", "Hexagon" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "fifths", 1 }, "Clock in fifths", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "animate", 1 }, "Animate character", true));
    return layout;
}

ChromaticChordCanvasProcessor::ChromaticChordCanvasProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ChromaticChordCanvas", createLayout())
{
    (void) ccc::parsedQualities();   // build the chord table here, never on the audio thread

    p.mode     = apvts.getRawParameterValue ("mode");
    p.quality  = apvts.getRawParameterValue (qualityId);
    p.voicing  = apvts.getRawParameterValue ("voicing");
    p.spelling = apvts.getRawParameterValue ("spelling");
    p.octave   = apvts.getRawParameterValue ("octave");
    p.transpose = apvts.getRawParameterValue ("transpose");
    p.humanize = apvts.getRawParameterValue ("humanize");
    p.velocity = apvts.getRawParameterValue ("velocity");
    p.strum    = apvts.getRawParameterValue ("strum");
    p.wave     = apvts.getRawParameterValue ("wave");
    p.a4       = apvts.getRawParameterValue ("a4");
    p.volume   = apvts.getRawParameterValue ("volume");
    p.attack   = apvts.getRawParameterValue ("attack");
    p.release  = apvts.getRawParameterValue ("release");
    p.synthOn  = apvts.getRawParameterValue ("synth");
    for (int e = 0; e < ccc::NUM_EXTS; ++e) p.ext[(size_t) e] = apvts.getRawParameterValue (ccc::EXTS[e].paramId);

    for (auto& b : soundingBits) b = 0;
    for (auto& b : heldBits) b = 0;
}

ccc::GenConfig ChromaticChordCanvasProcessor::currentConfig() const
{
    ccc::GenConfig c;
    c.chordMode = p.mode->load() < 0.5f;
    c.quality = juce::jlimit (0, ccc::NUM_QUALITIES - 1, (int) std::lround (p.quality->load()));
    c.fullStack = p.voicing->load() > 0.5f;
    c.extMask = 0;
    for (int e = 0; e < ccc::NUM_EXTS; ++e) if (p.ext[(size_t) e]->load() > 0.5f) c.extMask |= 1u << e;
    c.transposeSemis = (int) std::lround (p.transpose->load()) + 12 * (int) std::lround (p.octave->load());
    c.strumSamples = (int) std::lround (p.strum->load() * 0.001 * sr);
    c.humanize = p.humanize->load() / 100.0f;
    c.humanizeMaxSamples = (int) std::lround (0.030 * sr);   // up to 30 ms late at 100%
    c.velocitySens = p.velocity->load() / 100.0f;
    return c;
}

int ChromaticChordCanvasProcessor::spelling() const { return (int) std::lround (p.spelling->load()); }

bool ChromaticChordCanvasProcessor::isNoteSounding (int n) const
{
    return n >= 0 && n < 128 && ((soundingBits[(size_t) (n >> 6)].load() >> (n & 63)) & 1u);
}
bool ChromaticChordCanvasProcessor::isKeyHeld (int n) const
{
    return n >= 0 && n < 128 && ((heldBits[(size_t) (n >> 6)].load() >> (n & 63)) & 1u);
}

void ChromaticChordCanvasProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    generator.reset();
    synth.prepare (sampleRate);
    inEvents.reserve (4096);
    outEvents.reserve (8192);
    passThrough.ensureSize (8192);
    juce::ignoreUnused (samplesPerBlock);
    keyboardState.reset();
}

bool ChromaticChordCanvasProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void ChromaticChordCanvasProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (numSamples <= 0) return;

    // Host transport, so the character can nod in time.
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying.store (pos->getIsPlaying());
            if (auto ppq = pos->getPpqPosition()) hostPpq.store (*ppq);
            if (auto bpm = pos->getBpm()) hostBpm.store (*bpm);
        }

    // Clicks on the window's piano arrive here as MIDI.
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    inEvents.clear();
    passThrough.clear();
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int off = juce::jlimit (0, numSamples - 1, meta.samplePosition);
        if (inEvents.size() >= inEvents.capacity()) break;
        if (msg.isNoteOn())                                   inEvents.push_back ({ off, 1, msg.getNoteNumber(), msg.getFloatVelocity() });
        else if (msg.isNoteOff())                             inEvents.push_back ({ off, 0, msg.getNoteNumber(), 0.0f });
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())  inEvents.push_back ({ off, 2, 0, 0.0f });
        else                                                  passThrough.addEvent (msg, off);
    }

    const auto cfg = currentConfig();
    generator.process (inEvents.data(), (int) inEvents.size(), numSamples, cfg, outEvents);

    const bool synthOn = p.synthOn->load() > 0.5f;
    if (! synthOn && wasSynthOn) synth.allOff();
    wasSynthOn = synthOn;
    synth.setParams ((int) std::lround (p.wave->load()), p.a4->load(), p.attack->load(), p.release->load());

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    // Render audio in segments between events, so every note starts on its exact sample.
    int pos = 0;
    for (const auto& e : outEvents)
    {
        if (e.offset > pos) { synth.render (L, R, pos, e.offset - pos); pos = e.offset; }
        if (e.on) { if (synthOn) synth.noteOn (e.note, e.vel, e.chordSize); }
        else      synth.noteOff (e.note);
    }
    if (pos < numSamples) synth.render (L, R, pos, numSamples - pos);

    const float vol = p.volume->load() / 100.0f;
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            d[i] = ccc::softClip (d[i] * vol);
            peak = std::max (peak, std::abs (d[i]));
        }
    }
    levelAtomic.store (std::max (peak, levelAtomic.load() * 0.85f));

    // MIDI out: the generated chord notes, plus anything that was not a note.
    midi.swapWith (passThrough);
    for (const auto& e : outEvents)
    {
        const auto vel = (juce::uint8) juce::jlimit (1, 127, (int) std::lround (e.vel * 127.0f));
        midi.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, vel) : juce::MidiMessage::noteOff (1, e.note), e.offset);
    }

    uint64_t s[2] = { 0, 0 }, h[2] = { 0, 0 };
    for (int n = 0; n < 128; ++n)
    {
        if (generator.isSounding (n)) s[n >> 6] |= (uint64_t) 1 << (n & 63);
        if (generator.isKeyDown (n))  h[n >> 6] |= (uint64_t) 1 << (n & 63);
    }
    for (size_t i = 0; i < 2; ++i) { soundingBits[i].store (s[i]); heldBits[i].store (h[i]); }
    if (generator.lastKey() >= 0) lastKeyAtomic.store (generator.lastKey());
    keyPressAtomic.store (generator.keyPressCount());
}

void ChromaticChordCanvasProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("lastKey", lastKeyAtomic.load(), nullptr);
    state.setProperty ("uiScale", uiScale.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void ChromaticChordCanvasProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            lastKeyAtomic.store ((int) tree.getProperty ("lastKey", -1));
            uiScale.store (juce::jlimit (0.5f, 2.0f, (float) tree.getProperty ("uiScale", 1.0f)));
            if (auto* ed = dynamic_cast<ChromaticChordCanvasEditor*> (getActiveEditor()))
                juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<ChromaticChordCanvasEditor> (ed), sc = uiScale.load()]
                                                 { if (safe != nullptr) safe->setScale (sc); });
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* ChromaticChordCanvasProcessor::createEditor()
{
    return new ChromaticChordCanvasEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChromaticChordCanvasProcessor();
}
