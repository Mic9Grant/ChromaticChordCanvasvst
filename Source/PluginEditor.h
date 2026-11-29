// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: plugin window.
// The Tunsicelody artwork is the skin: every control and readout sits on its painted counterpart.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace cccui
{
const juce::Colour gold    { 0xffe8c66e };
const juce::Colour cream   { 0xfff6e7c4 };
const juce::Colour pink    { 0xffff3d8e };
const juce::Colour cyan    { 0xff1fe6f5 };
const juce::Colour purple  { 0xffb35cff };
const juce::Colour blue    { 0xff3fb8ff };
const juce::Colour orange  { 0xffffa53a };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minPos,
                           float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 8; }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isMouseOver, bool isButtonDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isMouseOver, bool isButtonDown) override;
    void drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics&, const juce::Path&, juce::Image&) override;
};

/** Everything the readouts need, rebuilt by the editor's timer. */
struct Model
{
    ccc::ChordInfo preview, current;           // DISPLAY OUTPUT (key + quality) and CURRENT (what you play)
    uint32_t previewBlend = 0x7C4DFF, currentBlend = 0x7C4DFF;
    const ccc::ChordInfo& focus() const { return current.valid ? current : preview; }
    uint32_t focusBlend() const          { return current.valid ? currentBlend : previewBlend; }
    int blendMode = 0, wave = 0, shape = 0, keyPc = 0, spelling = 0;
    bool fifths = false, chordMode = true, live = false;
    double a4 = 440.0;
    float level = 0.4f, meter = 0.0f;
    bool animate = true, held = false;
    float nod = 0.0f, brush = 0.0f;          // character animation, 0 = at rest
    double tSignal = 0.0, clock = 0.0;
    std::array<bool, 128> sounding {};
};

/** Text with the black drop shadow (radius 6, offset 1,2) used across the window; optional coloured glow. */
void shadowText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Font, juce::Colour,
                 juce::Justification, float shadowAlpha = 0.95f, juce::Colour glow = juce::Colours::transparentBlack);
} // namespace cccui

class ChromaticChordCanvasEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChromaticChordCanvasEditor (ChromaticChordCanvasProcessor&);
    ~ChromaticChordCanvasEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Updates the display immediately (used by the snapshot test). */
    void refreshNow() { timerCallback(); }
    /** Advances the display by a fixed time step (used by tests, so animation is repeatable). */
    void advanceForTest (double seconds) { tick (seconds); }
    float nodAmount() const   { return model.nod; }
    float brushAmount() const { return model.brush; }

    /** Window size: 1.0 = 1120 x 626. Drag the corner or pick a size in SETTINGS (50% to 200%). */
    void setScale (float scale);
    float currentScale() const;

    static constexpr int W = 1120, H = 626;          // the artwork is 1678 x 937
    static juce::Rectangle<int> art (float x, float y, float w, float h);   // artwork pixels -> window

private:
    void timerCallback() override;
    void tick (double dt);
    void updateAnimation (double dt);
    void paintCanvas (juce::Graphics&);
    void layoutCanvas();
    void rebuildModel();
    void updateHistory();
    void showSettings();
    void showAlterations();
    void setParam (const juce::String& id, float plainValue);
    juce::String keyName() const;

    using APVTS = juce::AudioProcessorValueTreeState;

    ChromaticChordCanvasProcessor& proc;
    cccui::LookAndFeel lnf;
    juce::Image background, backgroundBase, headImage, brushImage;   // base = artwork with the head and brush hand filled in behind

    struct Canvas : public juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    } canvas;
    cccui::Model model;
    juce::String previewKey, currentKey;
    ccc::ChordInfo lastThruChord;
    double lastTick = 0.0, envelope = 0.4, historyEditUntil = 0.0;
    uint32_t lastPressCount = 0, lastNodCount = 0;
    double nodTime = 10.0, brushRaw = 0.0, brushKick = 0.0;
    bool wasAnimating = true;
    bool auditioning = false;
    bool sizeReady = false;
    int auditionNote = -1;

    juce::ComboBox qualityBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> qualityAttachment;

    juce::Slider keyKnob, qualityKnob, strumKnob, volumeKnob, humanizeKnob, velocityKnob, transposeSlider, octaveSlider;
    juce::OwnedArray<APVTS::SliderAttachment> sliderAttachments;

    juce::TextButton keyButton, spellButton, alterButton, fullButton { "FULL" }, settingsButton;
    std::unique_ptr<APVTS::ButtonAttachment> fullAttachment;

    std::unique_ptr<juce::Component> characterView, displayView, currentView, clockView, scopeView, spectrumView,
                                     historyView, pianoView, meterView, rainbowView;

    void setupKnob (juce::Slider&, const juce::String& paramId, juce::Colour accent, double capFraction);
    void setupFader (juce::Slider&, const juce::String& paramId);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaticChordCanvasEditor)
};
