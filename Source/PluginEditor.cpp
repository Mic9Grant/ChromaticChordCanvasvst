// © 2026 Danvion Michael Grant — all rights reserved
// Michael⁹ Grant's Chromatic Chord Canvas: plugin window.
// The Tunsicelody artwork is the skin. Controls and live readouts sit exactly on their painted
// counterparts, with no backing panels, so the artwork shows through everywhere.
#include "PluginEditor.h"
#include "BinaryData.h"
#include "CharacterLayout.h"

using namespace juce;

namespace
{
constexpr float artW = 1678.0f;
String u8 (const std::string& s) { return String::fromUTF8 (s.c_str()); }
Font bold (float h)  { return Font (FontOptions (h, Font::bold)); }
Colour col (uint32_t rgb) { return Colour ((uint32) (0xff000000u | (rgb & 0xffffffu))); }
float sc() { return (float) ChromaticChordCanvasEditor::W / artW; }
const String notice = String::fromUTF8 ("\xC2\xA9 2026 Danvion Michael Grant \xE2\x80\x94 all rights reserved");
} // namespace

Rectangle<int> ChromaticChordCanvasEditor::art (float x, float y, float w, float h)
{
    const float s = sc();
    return Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt();
}

//==============================================================================
namespace cccui
{
void shadowText (Graphics& g, const String& text, Rectangle<float> r, Font font, Colour colour,
                 Justification just, float shadowAlpha, Colour glow)
{
    GlyphArrangement ga;
    ga.addFittedText (font, text, r.getX(), r.getY(), r.getWidth(), r.getHeight(), just, 8, 0.6f);
    Path path;
    ga.createPath (path);
    DropShadow (Colours::black.withAlpha (shadowAlpha), 6, { 1, 2 }).drawForPath (g, path);
    if (! glow.isTransparent())
        DropShadow (glow, 12, { 0, 0 }).drawForPath (g, path);
    g.setColour (colour);
    g.fillPath (path);
}

LookAndFeel::LookAndFeel()
{
    setColour (Label::textColourId, cream);
    setColour (ComboBox::textColourId, cream);
    setColour (ComboBox::arrowColourId, gold);
    setColour (PopupMenu::backgroundColourId, Colour (0xf5100c08));
    setColour (PopupMenu::textColourId, cream);
    setColour (PopupMenu::headerTextColourId, gold);
    setColour (PopupMenu::highlightedBackgroundColourId, pink.withAlpha (0.85f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Slider::textBoxTextColourId, cream);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TextButton::textColourOffId, cream);
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (TooltipWindow::backgroundColourId, Colour (0xf5100c08));
    setColour (TooltipWindow::textColourId, cream);
    setColour (BubbleComponent::backgroundColourId, Colour (0xf5100c08));
    setColour (BubbleComponent::outlineColourId, gold);
}

Font LookAndFeel::getLabelFont (Label&)                 { return bold (15.0f); }
Font LookAndFeel::getComboBoxFont (ComboBox& b)         { return bold (b.getProperties()["boxed"] ? 15.0f : 18.0f); }
Font LookAndFeel::getTextButtonFont (TextButton& b, int){ return bold (b.getProperties().contains ("fontSize") ? (float) b.getProperties()["fontSize"] : 15.0f); }
Font LookAndFeel::getPopupMenuFont()                    { return bold (15.0f); }

void LookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
{
    // No backdrop: the painted dropdown is the box. Boxed combos (in the settings pop-up) get a thin gold outline.
    if (box.getProperties()["boxed"])
    {
        g.setColour (gold.withAlpha (0.6f));
        g.drawRoundedRectangle (Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f), 6.0f, 1.2f);
    }
    Path arrow;
    const float ax = (float) width - (box.getProperties()["boxed"] ? 14.0f : 22.0f), ay = (float) height * 0.5f;
    arrow.addTriangle (ax - 6, ay - 3.5f, ax + 6, ay - 3.5f, ax, ay + 4.5f);
    DropShadow (Colours::black, 4, { 0, 1 }).drawForPath (g, arrow);
    g.setColour (gold);
    g.fillPath (arrow);
}

void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (box.getProperties()["boxed"] ? 6 : 12, 1, box.getWidth() - 40, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int width, int height, float pos,
                                    float start, float end, Slider& s)
{
    // The painted knob supplies the ring; we draw a metal cap, a pointer and a glowing value dot.
    const auto bounds = Rectangle<int> (x, y, width, height).toFloat();
    const float half = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    const double capFrac = s.getProperties().getWithDefault ("cap", 0.58);
    const float capR = half * (float) capFrac;

    if (s.getProperties()["ring"])   // knobs without painted art (settings pop-up)
    {
        Path ring;
        ring.addCentredArc (c.x, c.y, half - 4, half - 4, 0.0f, start, end, true);
        g.setColour (Colour (0xff2a2216));
        g.strokePath (ring, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
        Path val;
        val.addCentredArc (c.x, c.y, half - 4, half - 4, 0.0f, start, angle, true);
        g.setColour (accent);
        g.strokePath (val, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const auto cap = Rectangle<float> (capR * 2, capR * 2).withCentre (c);
    ColourGradient metal (Colour (0xff4a4844), c.x - capR * 0.4f, c.y - capR * 0.6f,
                          Colour (0xff0a0a0a), c.x + capR * 0.5f, c.y + capR * 0.8f, true);
    g.setGradientFill (metal);
    g.fillEllipse (cap);
    g.setColour (Colour (0xffa88a4c));
    g.drawEllipse (cap.reduced (0.5f), 1.4f);

    const auto pt = [&] (float r) { return Point<float> (c.x + r * std::sin (angle), c.y - r * std::cos (angle)); };
    Path pointer;
    pointer.startNewSubPath (pt (capR * 0.2f));
    pointer.lineTo (pt (capR * 0.88f));
    Path stroked;
    PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath (stroked, pointer);
    DropShadow (accent.withAlpha (0.9f), 6, {}).drawForPath (g, stroked);
    g.setColour (cream);
    g.strokePath (pointer, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));

    const float dotR = half * 0.86f;
    const auto dot = Rectangle<float> (8, 8).withCentre (pt (dotR));
    Path dp;
    dp.addEllipse (dot);
    DropShadow (accent, 8, {}).drawForPath (g, dp);
    g.setColour (Colours::white);
    g.fillEllipse (dot.reduced (1.5f));
}

void LookAndFeel::drawLinearSlider (Graphics& g, int x, int, int width, int, float sliderPos, float, float,
                                    Slider::SliderStyle, Slider&)
{
    // The painted fader supplies the track; we draw the cap where the value is.
    const float w = (float) width * 0.62f, h = 15.0f;
    const auto r = Rectangle<float> (w, h).withCentre ({ (float) x + (float) width * 0.5f, sliderPos });
    DropShadow (Colours::black, 6, { 1, 2 }).drawForPath (g, [&] { Path p; p.addRoundedRectangle (r, 3.0f); return p; }());
    ColourGradient metal (Colour (0xff55524c), r.getX(), r.getY(), Colour (0xff111111), r.getX(), r.getBottom(), false);
    g.setGradientFill (metal);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Colour (0xffa88a4c));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setColour (gold);
    g.fillRect (r.reduced (3.0f, 0).withHeight (2.0f).withCentre (r.getCentre()));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    // No fills: painted buttons show through. Toggled-on buttons glow pink; outlined ones get a thin gold edge.
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    if (b.getToggleState())
    {
        g.setColour (pink.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 7.0f);
    }
    else if (b.getProperties()["outline"])
    {
        g.setColour (gold.withAlpha (over ? 0.95f : 0.6f));
        g.drawRoundedRectangle (r, 7.0f, 1.2f);
    }
    if (down || over)
    {
        g.setColour (Colours::white.withAlpha (down ? 0.18f : 0.08f));
        g.fillRoundedRectangle (r, 7.0f);
    }
}

void LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    shadowText (g, b.getButtonText(), b.getLocalBounds().toFloat().reduced (3, 1),
                getTextButtonFont (b, b.getHeight()), b.getToggleState() ? Colours::white : cream, Justification::centred);
}

void LookAndFeel::drawCallOutBoxBackground (CallOutBox&, Graphics& g, const Path& path, Image&)
{
    g.setColour (Colour (0xf20d0a07));
    g.fillPath (path);
    g.setColour (gold.withAlpha (0.8f));
    g.strokePath (path, PathStrokeType (1.5f));
}
} // namespace cccui

//==============================================================================
namespace
{
using cccui::Model;

double waveVal (int type, double p)
{
    switch (type)
    {
        case ccc::waveSquare:   return p < 0.5 ? 1.0 : -1.0;
        case ccc::waveSaw:      return 2.0 * p - 1.0;
        case ccc::waveTriangle: return 1.0 - 4.0 * std::abs (p - 0.5);
        default:                return std::sin (MathConstants<double>::twoPi * p);
    }
}
double harmonicAmp (int type, int n)
{
    switch (type)
    {
        case ccc::waveSaw:      return 1.0 / n;
        case ccc::waveSquare:   return (n % 2) ? 1.0 / n : 0.0;
        case ccc::waveTriangle: return (n % 2) ? 1.0 / (n * n) : 0.0;
        default:                return n == 1 ? 1.0 : 0.0;
    }
}
double frac (double x) { return x - std::floor (x); }

/** A note chip in the chosen tile shape. */
void drawChip (Graphics& g, Rectangle<float> r, const ccc::Note& n, int shape, float fontSize, bool withOctave)
{
    const uint32_t c = ccc::PC_COLORS[n.pc];
    Path p;
    switch (shape)
    {
        case 1: p.addEllipse (r); break;
        case 2: p.addQuadrilateral (r.getCentreX(), r.getY() - 2, r.getRight() + 2, r.getCentreY(),
                                    r.getCentreX(), r.getBottom() + 2, r.getX() - 2, r.getCentreY()); break;
        case 3:
        {
            const float w = r.getWidth();
            p.startNewSubPath (r.getX() + w * 0.25f, r.getY());
            p.lineTo (r.getX() + w * 0.75f, r.getY());
            p.lineTo (r.getRight(), r.getCentreY());
            p.lineTo (r.getX() + w * 0.75f, r.getBottom());
            p.lineTo (r.getX() + w * 0.25f, r.getBottom());
            p.lineTo (r.getX(), r.getCentreY());
            p.closeSubPath();
            break;
        }
        default: p.addRoundedRectangle (r, r.getWidth() * 0.22f); break;
    }
    DropShadow (col (c).withAlpha (0.7f), 9, {}).drawForPath (g, p);
    g.setColour (col (c));
    g.fillPath (p);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.strokePath (p, PathStrokeType (1.0f));
    g.setColour (col (ccc::textOn (c)));
    g.setFont (bold (fontSize));
    g.drawFittedText (u8 (withOctave ? ccc::noteNameOct (n) : ccc::noteName (n)), r.toNearestInt().reduced (1), Justification::centred, 1, 0.5f);
}

void drawChipRow (Graphics& g, Rectangle<float> area, const std::vector<ccc::Note>& notes, int shape, float maxSize, bool withOctave)
{
    if (notes.empty()) return;
    const int n = (int) notes.size();
    const float gap = maxSize * 0.18f;
    const float s = jmin (maxSize, (area.getWidth() - gap * (float) (n - 1)) / (float) n, area.getHeight());
    float x = area.getCentreX() - (s * (float) n + gap * (float) (n - 1)) * 0.5f;
    for (auto& note : notes)
    {
        drawChip (g, { x, area.getCentreY() - s * 0.5f, s, s }, note, shape, s * (withOctave ? 0.36f : 0.5f), withOctave);
        x += s + gap;
    }
}

String formulaText (const ccc::ChordInfo& c)
{
    String f;
    for (auto& s : c.formula) f << (f.isEmpty() ? "" : " ") << u8 (s);
    return f;
}

//------------------------------------------------------------------------------
/** DISPLAY OUTPUT: the chord your KEY and QUALITY settings make. */
class DisplayView : public Component
{
public:
    explicit DisplayView (const Model& mm) : m (mm) { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        const auto& c = m.preview;
        auto r = getLocalBounds().toFloat().reduced (8, 4);
        if (! c.valid) return;
        cccui::shadowText (g, u8 (c.name), r.removeFromTop (r.getHeight() * 0.38f), bold (40.0f), Colour (0xfff7d986),
                           Justification::centred, 0.95f, Colour (0x99ffb43a));
        const auto d = ccc::describeColor (m.previewBlend);
        auto metrics = r.removeFromTop (34);
        auto colA = metrics.removeFromLeft (metrics.getWidth() / 3), colB = metrics.removeFromLeft (metrics.getWidth() / 2), colC = metrics;
        const auto metric = [&] (Rectangle<float> a, const String& top, const String& bottom)
        {
            cccui::shadowText (g, top, a.removeFromTop (15), bold (11.5f), cccui::gold, Justification::centred);
            cccui::shadowText (g, bottom, a, bold (11.5f), cccui::cream, Justification::centred);
        };
        metric (colA, "FORMULA", formulaText (c));
        metric (colB, "COLOR", u8 (ccc::hexStr (m.previewBlend)) + " " + u8 (d.title));
        metric (colC, "LOWEST", String (ccc::hz (c.notes.front().midi, m.a4), 2) + " Hz");
        drawChipRow (g, r.reduced (2, 4), c.notes, m.shape, 30.0f, false);
    }
private:
    const Model& m;
};

/** CURRENT: what you are playing now (or played last). */
class CurrentView : public Component
{
public:
    explicit CurrentView (const Model& mm) : m (mm) { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        const float s = sc();
        auto nameArea = ChromaticChordCanvasEditor::art (638 - 588, 0, 234, 114).toFloat();
        auto chipArea = ChromaticChordCanvasEditor::art (0, 841 - 726, 340, 56).toFloat().reduced (14 * s, 6 * s);
        if (! m.current.valid)
        {
            cccui::shadowText (g, String::fromUTF8 ("\xE2\x80\x94"), nameArea.reduced (4), bold (44.0f), Colour (0xfff7d986), Justification::centred);
            cccui::shadowText (g, m.chordMode ? "PLAY A KEY" : "HOLD A CHORD", chipArea, bold (14.0f), cccui::cream, Justification::centred);
            return;
        }
        cccui::shadowText (g, u8 (m.current.name), nameArea.reduced (2, 6), bold (46.0f), Colour (0xfff7d986),
                           Justification::centred, 0.95f, Colour (0xaaffb43a));
        drawChipRow (g, chipArea, m.current.notes, m.shape, 26.0f, false);
    }
private:
    const Model& m;
};

/** Live output meter in place of the painted level bars. */
class MeterView : public Component
{
public:
    explicit MeterView (const Model& mm) : m (mm) { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        static const uint32_t cols[6] = { 0x43A047, 0xC6E03A, 0xFFD600, 0xF9B401, 0xFF9100, 0xFF318E };
        const int n = 6;
        const float w = (float) getWidth() / (float) n;
        const float lvl = jlimit (0.0f, 1.0f, std::sqrt (m.meter) * 1.25f);
        for (int i = 0; i < n; ++i)
        {
            const float hFull = (float) getHeight() * (0.3f + 0.7f * (float) (i + 1) / (float) n);
            const bool lit = lvl * (float) n > (float) i + 0.05f;
            auto r = Rectangle<float> ((float) i * w + w * 0.18f, (float) getHeight() - hFull, w * 0.64f, hFull);
            g.setColour (col (cols[i]).withAlpha (lit ? 1.0f : 0.18f));
            if (lit) { Path p; p.addRoundedRectangle (r, 2.0f); DropShadow (col (cols[i]), 7, {}).drawForPath (g, p); }
            g.fillRoundedRectangle (r, 2.0f);
        }
    }
private:
    const Model& m;
};

/** RAINBOW strip: the 12 note colours (lit for the chord's notes) and the blend mode. Click to change the blend. */
class RainbowView : public Component, public SettableTooltipClient
{
public:
    RainbowView (const Model& mm, std::function<void()> onClick) : m (mm), clicked (std::move (onClick))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
        setTooltip ("Blend mode: click to switch Average / Additive / Subtractive");
    }
    void paint (Graphics& g) override
    {
        const float s = sc();
        auto bar = ChromaticChordCanvasEditor::art (0, 0, 227, 50).toFloat().reduced (8 * s, 9 * s);
        const auto& c = m.focus();
        const float w = bar.getWidth() / 12.0f;
        for (int pc = 0; pc < 12; ++pc)
        {
            const bool on = (c.pcMask >> pc) & 1u;
            auto r = Rectangle<float> (bar.getX() + (float) pc * w, bar.getY(), w, bar.getHeight());
            g.setColour (col (ccc::PC_COLORS[pc]).withAlpha (on ? 1.0f : 0.35f));
            g.fillRect (r);
            if (on) { g.setColour (Colours::white.withAlpha (0.9f)); g.fillRect (r.removeFromBottom (3)); }
        }
        g.setColour (col (m.focusBlend()));
        g.fillRect (bar.withY (bar.getBottom() + 2).withHeight (4));
        const char* names[3] = { "AVERAGE", "ADDITIVE", "SUBTRACTIVE" };
        cccui::shadowText (g, String ("BLEND: ") + names[jlimit (0, 2, m.blendMode)],
                           ChromaticChordCanvasEditor::art (0, 52, 227, 26).toFloat(), bold (13.0f), cccui::cream, Justification::centred);
    }
    void mouseUp (const MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) clicked(); }
private:
    const Model& m;
    std::function<void()> clicked;
};

/** CHROMATIC CLOCK: our chips sit exactly on the painted ones. Click to switch chromatic / fifths order. */
class ClockView : public Component, public SettableTooltipClient
{
public:
    ClockView (const Model& mm, std::function<void()> onClick) : m (mm), clicked (std::move (onClick))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
        setTooltip ("Click to switch between chromatic order and the circle of fifths");
    }
    void paint (Graphics& g) override
    {
        static constexpr int fifths[12] = { 0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5 };
        const float s = sc();
        const auto c = getLocalBounds().toFloat().getCentre();
        const float R = 110.0f * s, chipR = 19.5f * s;
        const auto& chord = m.focus();
        const ccc::Note* byPc[12] = {};
        for (auto& n : chord.notes) if (byPc[n.pc] == nullptr) byPc[n.pc] = &n;
        const auto pos = [&] (int i) { const double a = -MathConstants<double>::halfPi + i * MathConstants<double>::pi / 6.0;
                                       return Point<float> (c.x + R * (float) std::cos (a), c.y + R * (float) std::sin (a)); };
        const auto pcAt = [&] (int i) { return m.fifths ? fifths[i] : i; };

        Path poly;
        int count = 0;
        for (int i = 0; i < 12; ++i)
            if (byPc[pcAt (i)] != nullptr) { if (count++ == 0) poly.startNewSubPath (pos (i)); else poly.lineTo (pos (i)); }
        if (count > 1)
        {
            poly.closeSubPath();
            const auto bc = col (m.focusBlend());
            g.setColour (bc.withAlpha (0.16f));
            g.fillPath (poly);
            Path edge;
            PathStrokeType (3.0f).createStrokedPath (edge, poly);
            DropShadow (bc, 8, {}).drawForPath (g, edge);
            g.setColour (bc.brighter (0.2f));
            g.strokePath (poly, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        for (int i = 0; i < 12; ++i)
        {
            const int pc = pcAt (i);
            const auto* n = byPc[pc];
            const auto cc = col (ccc::PC_COLORS[pc]);
            const auto circle = Rectangle<float> (chipR * 2, chipR * 2).withCentre (pos (i));
            Path p;
            p.addEllipse (circle);
            if (n) DropShadow (cc, 10, {}).drawForPath (g, p);
            g.setColour (n ? cc : Colour (0xff070707));
            g.fillPath (p);
            g.setColour (pc == 3 ? Colours::white.withAlpha (0.6f) : (n ? Colours::white.withAlpha (0.8f) : cc));
            g.strokePath (p, PathStrokeType (2.0f));
            g.setColour (n ? col (ccc::textOn (ccc::PC_COLORS[pc])) : cc.brighter (0.4f));
            g.setFont (bold (n ? 11.5f : 10.0f));
            g.drawFittedText (n ? u8 (ccc::noteName (*n)) : u8 (ccc::noteName (ccc::spellMidi (60 + pc, m.spelling))),
                              circle.toNearestInt(), Justification::centred, 1, 0.5f);
        }
        cccui::shadowText (g, String (count), Rectangle<float> (40, 18).withCentre (c.translated (0, -4)), bold (16.0f), cccui::cream, Justification::centred);
        cccui::shadowText (g, m.fifths ? "5THS" : "CHROM", Rectangle<float> (40, 10).withCentre (c.translated (0, 9)), bold (8.0f), cccui::gold, Justification::centred);
    }
    void mouseUp (const MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) clicked(); }
private:
    const Model& m;
    std::function<void()> clicked;
};

/** WAVE: each note's wave and their sum (ideal waveforms at true time scale, slowed 200x). */
class ScopeView : public Component
{
public:
    explicit ScopeView (const Model& mm) : m (mm) { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        auto plot = getLocalBounds().toFloat().reduced (6, 6);
        const float w = plot.getWidth(), x0 = plot.getX(), cy = plot.getCentreY();
        g.setColour (Colours::white.withAlpha (0.07f));
        for (int i = 1; i < 10; ++i) g.drawVerticalLine ((int) (x0 + w * (float) i / 10.0f), plot.getY(), plot.getBottom());
        g.drawHorizontalLine ((int) cy, x0, plot.getRight());
        const auto& c = m.focus();
        if (! c.valid) return;
        const double windowSec = 0.010;
        const float amp = (plot.getHeight() / 2.0f - 2.0f) * (0.55f + 0.45f * m.level);
        const auto tAt = [&] (float px) { return m.tSignal + (double) (px / w) * windowSec; };
        for (auto& n : c.notes)
        {
            const double f = ccc::hz (n.midi, m.a4);
            Path p;
            bool first = true;
            for (float px = 0; px <= w; px += 1.0f)
            {
                const float y = cy - (float) waveVal (m.wave, frac (f * tAt (px))) * amp * 0.45f;
                if (first) { p.startNewSubPath (x0 + px, y); first = false; } else p.lineTo (x0 + px, y);
            }
            g.setColour (col (ccc::PC_COLORS[n.pc]).withAlpha (0.55f));
            g.strokePath (p, PathStrokeType (1.2f));
        }
        Path sum;
        bool first = true;
        for (float px = 0; px <= w; px += 1.0f)
        {
            double s = 0;
            for (auto& n : c.notes) s += waveVal (m.wave, frac (ccc::hz (n.midi, m.a4) * tAt (px)));
            const float y = cy - (float) (s / (double) c.notes.size()) * amp;
            if (first) { sum.startNewSubPath (x0 + px, y); first = false; } else sum.lineTo (x0 + px, y);
        }
        const auto lineCol = ccc::luminance (m.focusBlend()) < 0.06 ? Colour (0xffd98cff) : col (m.focusBlend()).brighter (0.3f);
        Path sumStroke;
        PathStrokeType (3.0f).createStrokedPath (sumStroke, sum);
        DropShadow (lineCol, 9, {}).drawForPath (g, sumStroke);
        g.setColour (lineCol);
        g.strokePath (sum, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (cccui::cream.withAlpha (0.6f));
        g.setFont (bold (9.0f));
        g.drawText (String::fromUTF8 ("10 ms \xC2\xB7 \xC3\xB7" "200"), getLocalBounds().reduced (6, 2), Justification::bottomRight);
    }
private:
    const Model& m;
};

/** SPECTRUM: the harmonic partials of each note for the chosen waveform (log frequency, 20 Hz to 20 kHz). */
class SpectrumView : public Component
{
public:
    explicit SpectrumView (const Model& mm) : m (mm) { setInterceptsMouseClicks (false, false); }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (8, 6);
        const float bot = r.getBottom() - 10, top = r.getY() + 2;
        const auto xOf = [&] (double f) { return r.getX() + r.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
        g.setFont (bold (8.5f));
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (Colours::white.withAlpha (0.08f));
            g.drawVerticalLine ((int) xOf (f), top, bot);
            g.setColour (cccui::cream.withAlpha (0.55f));
            g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), Rectangle<float> (xOf (f) - 15, bot + 1, 30, 10), Justification::centred);
        }
        const auto& c = m.focus();
        if (! c.valid) return;
        for (auto& n : c.notes)
        {
            const double f0 = ccc::hz (n.midi, m.a4);
            const auto cc = col (ccc::PC_COLORS[n.pc]);
            for (int k = 1; k <= 40 && f0 * k <= 20000.0; ++k)
            {
                const double a = harmonicAmp (m.wave, k);
                if (a <= 0.0) continue;
                const double db = jmax (-48.0, 20.0 * std::log10 (a));
                const float y = bot - (float) ((db + 48.0) / 48.0) * (bot - top) * (0.6f + 0.4f * m.level);
                const float x = xOf (f0 * k);
                Path p;
                p.addRectangle (x - 1.6f, y, 3.2f, bot - y);
                if (k == 1) DropShadow (cc, 6, {}).drawForPath (g, p);
                g.setColour (cc.withAlpha (k == 1 ? 1.0f : 0.7f));
                g.fillPath (p);
            }
        }
    }
private:
    const Model& m;
};

/** CHORD HISTORY: your recent chords. Click one to load its key, quality and alterations. */
class HistoryView : public Component
{
public:
    HistoryView (ChromaticChordCanvasProcessor& p, std::function<void (int)> onPick) : proc (p), picked (std::move (onPick)) {}
    void paint (Graphics& g) override
    {
        pills.clear();
        auto r = getLocalBounds().toFloat().reduced (10, 6);
        const auto f = bold (12.0f);
        float x = r.getX();
        if (proc.history.empty())
        {
            cccui::shadowText (g, "Chords you play appear here", r, bold (12.5f), cccui::cream.withAlpha (0.75f), Justification::centred);
            return;
        }
        for (size_t i = 0; i < proc.history.size(); ++i)
        {
            const auto& h = proc.history[i];
            const auto t = u8 (h.name);
            const float w = GlyphArrangement::getStringWidth (f, t) + 18.0f;
            if (x + w > r.getRight()) break;
            Rectangle<float> pill (x, r.getY(), w, r.getHeight());
            Path p;
            p.addRoundedRectangle (pill, pill.getHeight() * 0.5f);
            DropShadow (col (h.color).withAlpha (0.8f), 8, {}).drawForPath (g, p);
            g.setColour (col (h.color));
            g.fillPath (p);
            g.setColour (Colours::white.withAlpha (i == 0 ? 0.95f : 0.35f));
            g.strokePath (p, PathStrokeType (i == 0 ? 1.8f : 1.0f));
            g.setColour (col (ccc::textOn (h.color)));
            g.setFont (f);
            g.drawText (t, pill, Justification::centred);
            pills.push_back (pill);
            x += w + 6;
        }
    }
    void mouseUp (const MouseEvent& e) override
    {
        for (size_t i = 0; i < pills.size(); ++i)
            if (pills[i].contains (e.position)) { picked ((int) i); return; }
    }
private:
    ChromaticChordCanvasProcessor& proc;
    std::function<void (int)> picked;
    std::vector<Rectangle<float>> pills;
};

/** Piano C3 to C6, coloured with your note colours; click to play. */
class PianoView : public Component
{
public:
    PianoView (const Model& mm, MidiKeyboardState& kb) : m (mm), keyboard (kb) {}
    ~PianoView() override { if (held >= 0) keyboard.noteOff (1, held, 0.0f); }

    static constexpr int lo = 48, hi = 84;
    static constexpr int whites = 22;

    void paint (Graphics& g) override
    {
        const float ww = (float) getWidth() / (float) whites, h = (float) getHeight();
        std::array<const ccc::Note*, 128> inChord {};
        for (auto& n : m.focus().notes) if (n.midi >= 0 && n.midi < 128) inChord[(size_t) n.midi] = &n;

        int wi = 0;
        for (int midi = lo; midi <= hi; ++midi)
        {
            if (isBlack (midi)) continue;
            Rectangle<float> r ((float) wi * ww, 0, ww, h);
            const auto kc = col (ccc::PC_COLORS[midi % 12]);
            const auto* n = inChord[(size_t) midi];
            const bool on = m.sounding[(size_t) midi] || midi == held;
            ColourGradient grad (n ? kc.brighter (0.35f) : Colour (0xfff4f1ea), r.getX(), r.getY(),
                                 n ? kc : Colour (0xffd9d4ca).interpolatedWith (kc, 0.12f), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r.reduced (0.8f, 0).withTrimmedTop (-4), 3.0f);
            if (on) { g.setColour (Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (r.reduced (0.8f, 0), 3.0f); }
            g.setColour (Colours::black.withAlpha (0.45f));
            g.drawRoundedRectangle (r.reduced (0.8f, 0).withTrimmedTop (-4), 3.0f, 1.0f);
            if (m.sounding[(size_t) midi]) { g.setColour (cccui::cyan); g.fillRect (r.reduced (3.0f, 0).removeFromBottom (4)); }
            const String label = n ? u8 (ccc::noteName (*n)) : (midi % 12 == 0 ? "C" + String (midi / 12 - 1) : String());
            if (label.isNotEmpty())
            {
                g.setColour (n ? col (ccc::textOn (ccc::PC_COLORS[midi % 12])) : Colour (0xff555047));
                g.setFont (bold (n ? 11.0f : 9.5f));
                g.drawFittedText (label, r.withTrimmedBottom (6).removeFromBottom (14).toNearestInt(), Justification::centred, 1, 0.5f);
            }
            ++wi;
        }
        for (int midi = lo; midi <= hi; ++midi)
        {
            if (! isBlack (midi)) continue;
            const auto r = blackRect (midi);
            const auto kc = col (ccc::PC_COLORS[midi % 12]);
            const auto* n = inChord[(size_t) midi];
            Path p;
            p.addRoundedRectangle (r, 2.5f);
            if (n) DropShadow (kc, 8, {}).drawForPath (g, p);
            ColourGradient grad (n ? kc.brighter (0.2f) : Colour (0xff3a3a3a), r.getX(), r.getY(),
                                 n ? kc.darker (0.2f) : Colour (0xff0a0a0a), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillPath (p);
            if (m.sounding[(size_t) midi] || midi == held) { g.setColour (Colours::white.withAlpha (0.3f)); g.fillPath (p); }
            g.setColour (n ? Colours::white : Colours::black);
            g.strokePath (p, PathStrokeType (n ? 1.4f : 1.0f));
            if (n)
            {
                g.setColour (col (ccc::textOn (ccc::PC_COLORS[midi % 12])));
                g.setFont (bold (9.0f));
                g.drawFittedText (u8 (ccc::noteName (*n)), r.withTrimmedBottom (4).removeFromBottom (13).toNearestInt(), Justification::centred, 1, 0.4f);
            }
        }
    }

    void mouseDown (const MouseEvent& e) override { press (keyAt (e.position)); }
    void mouseDrag (const MouseEvent& e) override { const int k = keyAt (e.position); if (k != held) press (k); }
    void mouseUp (const MouseEvent&) override     { press (-1); }

private:
    static bool isBlack (int midi) { const int pc = midi % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    static int whiteIndex (int midi) { int i = 0; for (int k = lo; k < midi; ++k) if (! isBlack (k)) ++i; return i; }

    Rectangle<float> blackRect (int midi) const
    {
        const float ww = (float) getWidth() / (float) whites, bw = ww * 0.6f;
        return { (float) whiteIndex (midi) * ww - bw * 0.5f, 0, bw, (float) getHeight() * 0.6f };
    }

    int keyAt (Point<float> p) const
    {
        if (! getLocalBounds().toFloat().contains (p)) return -1;
        for (int midi = lo; midi <= hi; ++midi) if (isBlack (midi) && blackRect (midi).contains (p)) return midi;
        const int wi = jlimit (0, whites - 1, (int) (p.x / ((float) getWidth() / (float) whites)));
        int i = 0;
        for (int midi = lo; midi <= hi; ++midi) if (! isBlack (midi) && i++ == wi) return midi;
        return -1;
    }

    void press (int key)
    {
        if (held >= 0) keyboard.noteOff (1, held, 0.0f);
        held = key;
        if (held >= 0) keyboard.noteOn (1, held, 0.8f);
        repaint();
    }

    const Model& m;
    MidiKeyboardState& keyboard;
    int held = -1;
};

//------------------------------------------------------------------------------
/** The painted character: his head nods and his brush hand lifts. The layers were cut from the artwork,
    and the canvas draws a copy of the artwork with the area behind them filled in. */
class CharacterView : public Component
{
public:
    // Where each layer sits in the artwork (artwork pixels), and the pivots it moves around.
    static constexpr float headX = cccart::headX, headY = cccart::headY, brushX = cccart::brushX, brushY = cccart::brushY;
    static constexpr float neckX = 780.0f, neckY = 342.0f, wristX = 650.0f, wristY = 600.0f;
    static constexpr float assetScale = 2240.0f / 1678.0f;   // layer images are stored at 2x the window

    CharacterView (const Model& mm, const Image& headImg, const Image& brushImg) : m (mm), head (headImg), brush (brushImg)
    {
        setInterceptsMouseClicks (false, false);
    }

    void paint (Graphics& g) override
    {
        if (! m.animate) return;   // the canvas shows the untouched artwork instead
        const float s = sc();
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        const auto place = [&] (const Image& img, float ax, float ay, AffineTransform anim)
        {
            const float k = s / assetScale;
            g.drawImageTransformed (img, AffineTransform::scale (k).translated (ax * s, ay * s)
                                             .followedBy (anim).translated ((float) -getX(), (float) -getY()));
        };
        // Brush: rotate the hand and brush around the wrist, lifting the tip (up to about 10 degrees).
        place (brush, brushX, brushY, AffineTransform::rotation (-0.17f * m.brush, wristX * s, wristY * s));
        // Head: a nod, the face dipping toward the chin (pivot at the neck, so the beard and ruff stay put).
        const float px = neckX * s, py = neckY * s;
        place (head, headX, headY, AffineTransform::translation (-px, -py)
                                       .scaled (1.0f, 1.0f - 0.045f * m.nod)
                                       .rotated (0.012f * m.nod)
                                       .translated (px, py));
    }

private:
    const Model& m;
    const Image& head;
    const Image& brush;
};

//------------------------------------------------------------------------------
/** SETTINGS pop-up: the sound and mode controls that have no painted spot. */
class SettingsPanel : public Component
{
public:
    SettingsPanel (ChromaticChordCanvasProcessor& p, float currentScale, std::function<void (float)> onSize)
        : proc (p), sizeChanged (std::move (onSize))
    {
        size.getProperties().set ("boxed", true);
        for (int i = 0; i < 7; ++i) size.addItem (String (sizes[i]) + "%", i + 1);
        int best = 0;
        for (int i = 0; i < 7; ++i) if (std::abs (sizes[i] - currentScale * 100.0f) < std::abs (sizes[best] - currentScale * 100.0f)) best = i;
        size.setSelectedItemIndex (best, dontSendNotification);
        size.onChange = [this] { if (sizeChanged) sizeChanged ((float) sizes[jmax (0, size.getSelectedItemIndex())] / 100.0f); };
        addAndMakeVisible (size);
        using APVTS = AudioProcessorValueTreeState;
        const auto combo = [this] (ComboBox& b, const StringArray& items, const String& id)
        {
            b.getProperties().set ("boxed", true);
            b.addItemList (items, 1);
            addAndMakeVisible (b);
            combos.add (new APVTS::ComboBoxAttachment (proc.apvts, id, b));
        };
        combo (mode, { "Chord trigger", "Play-through" }, "mode");
        combo (wave, { "Sine", "Triangle", "Sawtooth", "Square" }, "wave");
        combo (voicing, { "Conventional", "Full stack" }, "voicing");
        combo (blend, { "Average", "Additive (clamped)", "Subtractive (multiply)" }, "blend");
        combo (shape, { "Square", "Circle", "Diamond", "Hexagon" }, "shape");
        combo (spelling, { "Auto", "Sharps", "Flats" }, "spelling");
        for (auto* b : { &synth, &fifths, &animate })
        {
            b->setClickingTogglesState (true);
            b->getProperties().set ("outline", true);
            addAndMakeVisible (b);
        }
        buttons.add (new APVTS::ButtonAttachment (proc.apvts, "synth", synth));
        buttons.add (new APVTS::ButtonAttachment (proc.apvts, "fifths", fifths));
        buttons.add (new APVTS::ButtonAttachment (proc.apvts, "animate", animate));
        animate.setTooltip ("Animate the character: he nods on the beat and lifts his brush when you play");
        random.getProperties().set ("outline", true);
        random.onClick = [this]
        {
            if (auto* q = proc.apvts.getParameter (ChromaticChordCanvasProcessor::qualityId))
            {
                q->beginChangeGesture();
                q->setValueNotifyingHost (q->convertTo0to1 ((float) Random::getSystemRandom().nextInt (ccc::NUM_QUALITIES)));
                q->endChangeGesture();
            }
        };
        addAndMakeVisible (random);
        const auto knob = [this] (Slider& s, const String& id, Colour c)
        {
            s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
            s.getProperties().set ("ring", true);
            s.getProperties().set ("cap", 0.5);
            s.setColour (Slider::rotarySliderFillColourId, c);
            addAndMakeVisible (s);
            sliders.add (new APVTS::SliderAttachment (proc.apvts, id, s));
        };
        knob (attack, "attack", cccui::purple);
        knob (release, "release", cccui::blue);
        knob (a4, "a4", cccui::gold);
        setSize (420, 348);
    }

    void paint (Graphics& g) override
    {
        const auto label = [&] (Component& c, const String& t)
        {
            g.setColour (cccui::gold);
            g.setFont (bold (12.5f));
            g.drawText (t, c.getBounds().translated (0, -17).withHeight (16), Justification::centredLeft);
        };
        g.setColour (cccui::gold);
        g.setFont (bold (16.0f));
        g.drawText ("SETTINGS", 14, 6, 200, 22, Justification::centredLeft);
        label (mode, "MODE"); label (wave, "WAVEFORM"); label (voicing, "VOICING");
        label (blend, "BLEND"); label (shape, "TILE SHAPE"); label (spelling, "SPELLING");
        label (size, "WINDOW SIZE (or drag the corner)");
        for (auto* s : { &attack, &release, &a4 })
        {
            g.setColour (cccui::gold);
            g.setFont (bold (12.5f));
            g.drawText (s == &attack ? "ATTACK" : s == &release ? "RELEASE" : "A4 TUNE", s->getBounds().withHeight (16).translated (0, -16), Justification::centred);
        }
    }

    void resized() override
    {
        const int cw = 190;
        mode.setBounds (14, 48, cw, 26);     wave.setBounds (216, 48, cw, 26);
        voicing.setBounds (14, 96, cw, 26);  blend.setBounds (216, 96, cw, 26);
        shape.setBounds (14, 144, cw, 26);   spelling.setBounds (216, 144, cw, 26);
        size.setBounds (14, 192, cw, 26);
        attack.setBounds (14, 244, 90, 90);  release.setBounds (110, 244, 90, 90);  a4.setBounds (206, 244, 90, 90);
        synth.setBounds (306, 210, 100, 28); fifths.setBounds (306, 242, 100, 28);
        animate.setBounds (306, 274, 100, 28); random.setBounds (306, 306, 100, 28);
    }

private:
    static constexpr int sizes[7] = { 50, 75, 100, 125, 150, 175, 200 };
    ChromaticChordCanvasProcessor& proc;
    std::function<void (float)> sizeChanged;
    ComboBox mode, wave, voicing, blend, shape, spelling, size;
    TextButton synth { "Built-in sound" }, fifths { "Fifths clock" }, animate { "Animate" }, random { "Random chord" };
    Slider attack, release, a4;
    OwnedArray<AudioProcessorValueTreeState::ComboBoxAttachment> combos;
    OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> buttons;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sliders;
};
} // namespace

//==============================================================================
ChromaticChordCanvasEditor::ChromaticChordCanvasEditor (ChromaticChordCanvasProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    background = ImageCache::getFromMemory (BinaryData::background_jpg, BinaryData::background_jpgSize);
    backgroundBase = ImageCache::getFromMemory (BinaryData::background_base_jpg, BinaryData::background_base_jpgSize);
    headImage = ImageCache::getFromMemory (BinaryData::head_png, BinaryData::head_pngSize);
    brushImage = ImageCache::getFromMemory (BinaryData::brush_png, BinaryData::brush_pngSize);
    characterView = std::make_unique<CharacterView> (model, headImage, brushImage);
    canvas.addAndMakeVisible (*characterView);

    // CATEGORY dropdown = chord quality, grouped by family
    {
        String fam;
        for (int i = 0; i < ccc::NUM_QUALITIES; ++i)
        {
            if (fam != ccc::QUALITIES[i].family) { fam = ccc::QUALITIES[i].family; qualityBox.addSectionHeading (fam); }
            qualityBox.addItem (String::fromUTF8 (ccc::QUALITIES[i].label), i + 1);
        }
    }
    canvas.addAndMakeVisible (qualityBox);
    qualityAttachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, ChromaticChordCanvasProcessor::qualityId, qualityBox);

    setupKnob (keyKnob, "key", col (ccc::PC_COLORS[0]), 0.56);
    setupKnob (qualityKnob, ChromaticChordCanvasProcessor::qualityId, cccui::orange, 0.56);
    setupKnob (strumKnob, "strum", cccui::purple, 0.62);
    setupKnob (volumeKnob, "volume", cccui::blue, 0.62);
    setupKnob (humanizeKnob, "humanize", cccui::purple, 0.62);
    setupKnob (velocityKnob, "velocity", cccui::blue, 0.62);
    keyKnob.setTooltip ("KEY: root of the DISPLAY OUTPUT chord. Hold the key-name button to hear it.");
    qualityKnob.setTooltip ("QUALITY: sweep through all 66 chord qualities");
    strumKnob.setTooltip ("STRUM: delay between chord notes (0-300 ms)");
    volumeKnob.setTooltip ("VOLUME of the built-in sound");
    humanizeKnob.setTooltip ("HUMANIZER: random timing (up to 30 ms late) and velocity variation, seeded so playback repeats exactly");
    velocityKnob.setTooltip ("VELOCITY: 100% follows how hard you play, 0% plays every note at a fixed velocity");
    setupFader (transposeSlider, "transpose");
    setupFader (octaveSlider, "octave");
    transposeSlider.setTooltip ("TRANSPOSE: -12 to +12 semitones");
    octaveSlider.setTooltip ("OCTAVE: -2 to +2 octaves");

    keyButton.getProperties().set ("fontSize", 17.0f);
    keyButton.setTooltip ("Hold to hear the DISPLAY OUTPUT chord");
    keyButton.onStateChange = [this]
    {
        const bool down = keyButton.isDown();
        if (down && ! auditioning)
        {
            auditioning = true;
            auditionNote = 60 + model.keyPc;
            proc.keyboardState.noteOn (1, auditionNote, 0.8f);
        }
        else if (! down && auditioning)
        {
            auditioning = false;
            proc.keyboardState.noteOff (1, auditionNote, 0.0f);
        }
    };
    spellButton.getProperties().set ("fontSize", 17.0f);
    spellButton.setTooltip ("Spelling: Auto, Sharps or Flats (click to switch)");
    spellButton.onClick = [this] { setParam ("spelling", (float) ((model.spelling + 1) % 3)); };

    alterButton.getProperties().set ("outline", true);
    alterButton.getProperties().set ("fontSize", 13.0f);
    alterButton.setTooltip ("Alterations: add or change chord tones");
    alterButton.onClick = [this] { showAlterations(); };
    fullButton.getProperties().set ("outline", true);
    fullButton.getProperties().set ("fontSize", 13.0f);
    fullButton.setClickingTogglesState (true);
    fullButton.setTooltip ("Full stack: keep every stacked third in 11th and 13th chords");
    fullAttachment = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, "voicing", fullButton);
    settingsButton.setButtonText (String::fromUTF8 ("SETTINGS \xE2\x96\xBE"));
    settingsButton.getProperties().set ("outline", true);
    settingsButton.getProperties().set ("fontSize", 13.0f);
    settingsButton.setTooltip ("Mode, waveform, envelope, tuning and display options");
    settingsButton.onClick = [this] { showSettings(); };
    for (auto* b : { &keyButton, &spellButton, &alterButton, &fullButton, &settingsButton }) canvas.addAndMakeVisible (b);

    displayView  = std::make_unique<DisplayView> (model);
    currentView  = std::make_unique<CurrentView> (model);
    meterView    = std::make_unique<MeterView> (model);
    rainbowView  = std::make_unique<RainbowView> (model, [this] { setParam ("blend", (float) ((model.blendMode + 1) % 3)); });
    clockView    = std::make_unique<ClockView> (model, [this] { setParam ("fifths", model.fifths ? 0.0f : 1.0f); });
    scopeView    = std::make_unique<ScopeView> (model);
    spectrumView = std::make_unique<SpectrumView> (model);
    historyView  = std::make_unique<HistoryView> (proc, [this] (int i)
    {
        if (i < 0 || i >= (int) proc.history.size()) return;
        const auto h = proc.history[(size_t) i];
        if (! h.builder) return;
        setParam ("key", (float) h.keyPc);
        setParam (ChromaticChordCanvasProcessor::qualityId, (float) h.quality);
        setParam ("voicing", h.full ? 1.0f : 0.0f);
        for (int e = 0; e < ccc::NUM_EXTS; ++e) setParam (ccc::EXTS[e].paramId, (h.ext >> e) & 1u ? 1.0f : 0.0f);
    });
    pianoView    = std::make_unique<PianoView> (model, proc.keyboardState);
    for (auto* c : { displayView.get(), currentView.get(), meterView.get(), rainbowView.get(), clockView.get(),
                     scopeView.get(), spectrumView.get(), historyView.get(), pianoView.get() })
        canvas.addAndMakeVisible (c);

    // Everything is laid out once on a fixed 1120 x 626 canvas, which is then scaled as a whole,
    // so text, knobs and artwork stay sharp and in proportion at any size.
    canvas.painter = [this] (Graphics& g) { paintCanvas (g); };
    canvas.setSize (W, H);
    addAndMakeVisible (canvas);
    layoutCanvas();

    const float startScale = jlimit (0.5f, 2.0f, proc.uiScale.load());   // read before the limits below resize the window
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);

    lastPressCount = proc.keyPressCount();
    lastNodCount = lastPressCount;
    setSize (roundToInt ((float) W * startScale), roundToInt ((float) H * startScale));
    sizeReady = true;
    rebuildModel();
    startTimerHz (30);
}

ChromaticChordCanvasEditor::~ChromaticChordCanvasEditor()
{
    stopTimer();
    if (auditioning) proc.keyboardState.noteOff (1, auditionNote, 0.0f);
    for (auto* s : { &keyKnob, &qualityKnob, &strumKnob, &volumeKnob, &humanizeKnob, &velocityKnob, &transposeSlider, &octaveSlider })
        s->setComponentEffect (nullptr);
    setLookAndFeel (nullptr);
}

void ChromaticChordCanvasEditor::setupKnob (Slider& s, const String& paramId, Colour accent, double capFraction)
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    s.setColour (Slider::rotarySliderFillColourId, accent);
    s.getProperties().set ("cap", capFraction);
    canvas.addAndMakeVisible (s);
    sliderAttachments.add (new APVTS::SliderAttachment (proc.apvts, paramId, s));
}

void ChromaticChordCanvasEditor::setupFader (Slider& s, const String& paramId)
{
    s.setSliderStyle (Slider::LinearVertical);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    canvas.addAndMakeVisible (s);
    sliderAttachments.add (new APVTS::SliderAttachment (proc.apvts, paramId, s));
}

void ChromaticChordCanvasEditor::setParam (const String& id, float plainValue)
{
    if (auto* prm = proc.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
        prm->endChangeGesture();
    }
}

String ChromaticChordCanvasEditor::keyName() const
{
    return u8 (ccc::noteName (ccc::spellMidi (60 + model.keyPc, model.spelling)));
}

void ChromaticChordCanvasEditor::showSettings()
{
    SafePointer<ChromaticChordCanvasEditor> safe (this);
    CallOutBox::launchAsynchronously (std::make_unique<SettingsPanel> (proc, currentScale(), [safe] (float sc)
                                      { if (safe != nullptr) safe->setScale (sc); }),
                                      getLocalArea (&settingsButton, settingsButton.getLocalBounds()), this);
}

void ChromaticChordCanvasEditor::showAlterations()
{
    PopupMenu menu;
    menu.addSectionHeader ("ALTERATIONS");
    for (int e = 0; e < ccc::NUM_EXTS; ++e)
    {
        const bool on = proc.apvts.getRawParameterValue (ccc::EXTS[e].paramId)->load() > 0.5f;
        menu.addItem (e + 1, String::fromUTF8 (ccc::EXTS[e].label), true, on);
    }
    menu.addSeparator();
    menu.addItem (100, "Clear all");
    SafePointer<ChromaticChordCanvasEditor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&alterButton).withParentComponent (this),
                        [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 100) { for (int e = 0; e < ccc::NUM_EXTS; ++e) safe->setParam (ccc::EXTS[e].paramId, 0.0f); return; }
        const char* id = ccc::EXTS[r - 1].paramId;
        safe->setParam (id, safe->proc.apvts.getRawParameterValue (id)->load() > 0.5f ? 0.0f : 1.0f);
        safe->showAlterations();   // stay open so several can be toggled
    });
}

//==============================================================================
void ChromaticChordCanvasEditor::paint (Graphics& g)
{
    g.fillAll (Colours::black);
}

float ChromaticChordCanvasEditor::currentScale() const { return (float) getWidth() / (float) W; }

void ChromaticChordCanvasEditor::setScale (float newScale)
{
    newScale = jlimit (0.5f, 2.0f, newScale);
    setSize (roundToInt ((float) W * newScale), roundToInt ((float) H * newScale));
}

void ChromaticChordCanvasEditor::resized()
{
    const float sc = currentScale();
    canvas.setTransform (AffineTransform::scale (sc));
    if (sizeReady) proc.uiScale.store (sc);
}

void ChromaticChordCanvasEditor::paintCanvas (Graphics& g)
{
    g.fillAll (Colours::black);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);   // same quality as the character layers
    g.drawImage (model.animate ? backgroundBase : background, canvas.getLocalBounds().toFloat(), RectanglePlacement::fillDestination);

    const auto label = [&] (const String& t, Rectangle<int> r) { cccui::shadowText (g, t, r.toFloat(), bold (15.0f), cccui::gold, Justification::centred); };
    label ("STRUM", art (288, 628, 94, 24));
    label ("VOLUME", art (413, 628, 94, 24));
    cccui::shadowText (g, notice, art (78, 897, 720, 28).toFloat(), bold (12.0f), cccui::cream, Justification::centredLeft);
}

void ChromaticChordCanvasEditor::layoutCanvas()
{
    characterView->setBounds (art (456, 0, 536, 680));
    qualityBox.setBounds (art (45, 270, 365, 45));
    settingsButton.setBounds (art (262, 230, 148, 32));

    keyKnob.setBounds (art (42, 357, 116, 116));
    keyButton.setBounds (art (172, 380, 56, 38));
    spellButton.setBounds (art (172, 432, 56, 38));
    qualityKnob.setBounds (art (267, 357, 116, 116));
    meterView->setBounds (art (386, 402, 90, 76));

    alterButton.setBounds (art (48, 526, 122, 46));
    fullButton.setBounds (art (176, 526, 64, 46));
    rainbowView->setBounds (art (262, 521, 227, 79));

    // Faders: travel from the painted top tick (+) to the bottom tick (-); 8 px is the thumb radius.
    const float s = (float) W / 1678.0f;
    const auto fader = [s] (float cx) { return Rectangle<float> (cx * s - 22, 675 * s - 8, 44, (815 - 675) * s + 16).toNearestInt(); };
    transposeSlider.setBounds (fader (90));
    octaveSlider.setBounds (fader (205));

    strumKnob.setBounds (art (287, 652, 96, 96));
    volumeKnob.setBounds (art (412, 652, 96, 96));
    humanizeKnob.setBounds (art (287, 752, 96, 96));
    velocityKnob.setBounds (art (412, 752, 96, 96));

    currentView->setBounds (art (588, 726, 340, 170));
    displayView->setBounds (art (1066, 248, 322, 214));
    clockView->setBounds (art (1398, 238, 268, 268));
    scopeView->setBounds (art (1100, 532, 270, 118));
    spectrumView->setBounds (art (1384, 530, 264, 127));
    historyView->setBounds (art (1106, 698, 542, 47));
    pianoView->setBounds (art (1000, 774, 635, 122));
}

//==============================================================================
void ChromaticChordCanvasEditor::rebuildModel()
{
    const auto cfg = proc.currentConfig();
    const auto& ap = proc.apvts;
    model.spelling = proc.spelling();
    model.chordMode = cfg.chordMode;
    model.keyPc = (int) std::lround (ap.getRawParameterValue ("key")->load());
    model.blendMode = (int) std::lround (ap.getRawParameterValue ("blend")->load());
    model.wave = (int) std::lround (ap.getRawParameterValue ("wave")->load());
    model.shape = (int) std::lround (ap.getRawParameterValue ("shape")->load());
    model.fifths = ap.getRawParameterValue ("fifths")->load() > 0.5f;
    model.a4 = ap.getRawParameterValue ("a4")->load();
    model.meter = proc.outputLevel();

    bool anySounding = false, anyHeld = false;
    String soundingKey;
    for (int n = 0; n < 128; ++n)
    {
        model.sounding[(size_t) n] = proc.isNoteSounding (n);
        if (model.sounding[(size_t) n]) { anySounding = true; soundingKey << n << ","; }
        anyHeld = anyHeld || proc.isKeyHeld (n);
    }
    model.live = anyHeld || model.meter > 0.01f;
    model.held = anyHeld;
    model.animate = ap.getRawParameterValue ("animate")->load() > 0.5f;

    const String common = String (cfg.quality) + "|" + String ((int) cfg.fullStack) + "|" + String ((int) cfg.extMask) + "|"
                        + String (model.spelling) + "|" + String (model.blendMode);
    const String pk = common + "|" + String (model.keyPc);
    if (pk != previewKey)
    {
        previewKey = pk;
        model.preview = ccc::describeBuilderChord (60 + model.keyPc, model.spelling, cfg.quality, cfg.fullStack, cfg.extMask);
        model.previewBlend = ccc::blendPcs (model.preview.pcMask, model.blendMode);
    }

    const int last = proc.lastKey();
    const String ck = common + "|" + String ((int) cfg.chordMode) + "|" + (cfg.chordMode ? String (last) + "/" + String (cfg.transposeSemis) : soundingKey);
    if (ck != currentKey)
    {
        currentKey = ck;
        if (cfg.chordMode)
            model.current = last >= 0 ? ccc::describeBuilderChord (jlimit (0, 127, last + cfg.transposeSemis), model.spelling,
                                                                   cfg.quality, cfg.fullStack, cfg.extMask)
                                      : ccc::ChordInfo {};
        else
        {
            if (anySounding)
            {
                std::vector<int> midis;
                for (int n = 0; n < 128; ++n) if (model.sounding[(size_t) n]) midis.push_back (n);
                lastThruChord = ccc::describeNotes (midis, model.spelling);
            }
            model.current = lastThruChord;
        }
        model.currentBlend = ccc::blendPcs (model.current.pcMask, model.blendMode);
    }

    // Button captions and the KEY knob's colour follow the settings.
    keyButton.setButtonText (keyName());
    spellButton.setButtonText (model.spelling == 0 ? "A" : model.spelling == 1 ? String::fromUTF8 (CCC_SHARP) : String::fromUTF8 (CCC_FLAT));
    keyKnob.setColour (Slider::rotarySliderFillColourId, col (ccc::PC_COLORS[model.keyPc]));
    String alt;
    for (int e = 0; e < ccc::NUM_EXTS; ++e) if ((cfg.extMask >> e) & 1u) alt << (alt.isEmpty() ? "" : " ") << String::fromUTF8 (ccc::EXTS[e].label);
    alterButton.setButtonText ((alt.isEmpty() ? String ("ALTER") : alt) + String::fromUTF8 (" \xE2\x96\xBE"));
}

void ChromaticChordCanvasEditor::updateHistory()
{
    const double now = Time::getMillisecondCounterHiRes();
    const auto make = [this]
    {
        ChromaticChordCanvasProcessor::HistoryItem h;
        h.name = model.current.name;
        h.color = model.currentBlend;
        h.builder = model.current.fromBuilder;
        if (h.builder)
        {
            const auto cfg = proc.currentConfig();
            h.keyPc = model.current.notes.empty() ? 0 : model.current.notes.front().pc;
            h.quality = cfg.quality;
            h.ext = cfg.extMask;
            h.full = cfg.fullStack;
        }
        return h;
    };
    auto& hist = proc.history;
    const uint32_t count = proc.keyPressCount();
    if (count != lastPressCount)
    {
        lastPressCount = count;
        if (model.current.valid)
        {
            if (hist.empty() || hist.front().name != model.current.name) hist.insert (hist.begin(), make());
            if (hist.size() > 12) hist.resize (12);
        }
        historyEditUntil = now + 300.0;   // notes of a rolled chord keep updating the newest entry briefly
    }
    else if (now < historyEditUntil && model.current.valid && ! hist.empty() && hist.front().name != model.current.name)
    {
        hist.front() = make();
    }
}

void ChromaticChordCanvasEditor::timerCallback()
{
    const double nowMs = Time::getMillisecondCounterHiRes();
    const double dt = lastTick > 0 ? jlimit (0.0, 0.1, (nowMs - lastTick) / 1000.0) : 1.0 / 30.0;
    lastTick = nowMs;
    tick (dt);
}

namespace
{
/** A nod: dips quickly (first 20%), then eases back up. u runs 0..1. */
float nodShape (double u)
{
    if (u <= 0.0 || u >= 1.0) return 0.0f;
    if (u < 0.2) return (float) std::sin (u / 0.2 * MathConstants<double>::halfPi);
    return (float) (0.5 * (1.0 + std::cos ((u - 0.2) / 0.8 * MathConstants<double>::pi)));
}
} // namespace

void ChromaticChordCanvasEditor::updateAnimation (double dt)
{
    const float oldNod = model.nod, oldBrush = model.brush;
    if (! model.animate)
    {
        model.nod = model.brush = 0.0f;
        brushRaw = 0.0;
        lastNodCount = proc.keyPressCount();
    }
    else
    {
        // Each chord you play: one nod, and the brush lifts.
        const uint32_t presses = proc.keyPressCount();
        if (presses != lastNodCount) { lastNodCount = presses; nodTime = 0.0; brushKick = 0.25; }
        nodTime += dt;
        brushKick -= dt;
        float nod = nodShape (nodTime / 0.5);
        // While FL plays, he also nods on every beat.
        if (proc.hostPlaying.load()) nod = jmax (nod, nodShape (proc.hostPpq.load() - std::floor (proc.hostPpq.load())));
        model.nod = nod;

        // The brush stays up while you hold keys, and settles back down when you let go.
        const bool up = model.held || brushKick > 0.0;
        brushRaw = up ? jmin (1.0, brushRaw + dt / 0.12) : jmax (0.0, brushRaw - dt / 0.35);
        const double eased = brushRaw * brushRaw * (3.0 - 2.0 * brushRaw);
        const double wobble = model.held ? 0.07 * std::sin (MathConstants<double>::twoPi * 1.3 * model.clock) * eased : 0.0;
        model.brush = (float) (eased + wobble);
    }
    if (model.animate != wasAnimating) { wasAnimating = model.animate; canvas.repaint(); }
    if (std::abs (model.nod - oldNod) > 1.0e-4f || std::abs (model.brush - oldBrush) > 1.0e-4f)
        characterView->repaint();   // only while he is moving
}

void ChromaticChordCanvasEditor::tick (double dt)
{
    rebuildModel();
    updateHistory();
    envelope += ((model.live ? 1.0 : 0.4) - envelope) * jmin (1.0, dt * 8.0);
    model.level = (float) envelope;
    model.tSignal += dt / 200.0;
    model.clock += dt;
    updateAnimation (dt);

    for (auto* c : { displayView.get(), currentView.get(), meterView.get(), rainbowView.get(), clockView.get(),
                     scopeView.get(), spectrumView.get(), historyView.get(), pianoView.get() })
        c->repaint();
}
