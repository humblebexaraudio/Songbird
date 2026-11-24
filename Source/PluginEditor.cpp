// Songbird faceplate: brushed metal or polished enamel drawn in code, eight finishes, machined knobs,
// LED push buttons, Phillips screws, pitch screen, tuner readout and meters.
#include "PluginEditor.h"
#include "BexarLogo.h"

using namespace juce;

//==============================================================================
namespace ui
{
    const Colour amber   { 0xffffb43c };
    const Colour ledRed  { 0xffff3b30 };
    const Colour ledGreen{ 0xff39ff7a };
    const Colour ledBlue { 0xff3aa8ff };
    const Colour glass   { 0xff0b0d10 };

    struct Palette
    {
        Colour base, text, cap, swatch;
        bool darkPlate = false, patina = false, enamel = false;
    };

    inline Palette palette (Finish f)
    {
        switch (f)
        {
            case Finish::GunmetalBlue: return { Colour (64, 78, 98),   Colour (236, 240, 245), Colour (96, 112, 134),  Colour (64, 78, 98),   true,  false };
            case Finish::BurntOrange:  return { Colour (184, 92, 38),  Colour (250, 245, 238), Colour (178, 130, 80),  Colour (184, 92, 38),  true,  false };
            case Finish::Vintage:      return { Colour (190, 166, 118), Colour (62, 42, 22),   Colour (204, 174, 108), Colour (190, 166, 118), false, true };
            case Finish::GlacierBlue:  return { Colour (168, 196, 216), Colour (20, 36, 56),   Colour (206, 220, 232), Colour (168, 196, 216), false, false };
            case Finish::Pecan:        return { Colour (122, 80, 50),   Colour (246, 234, 212), Colour (184, 132, 86),  Colour (122, 80, 50),   true,  false };
            case Finish::EnamelCream:  return { Colour (238, 228, 204), Colour (44, 34, 24),   Colour (226, 229, 233), Colour (238, 228, 204), false, false, true };
            case Finish::EnamelBlack:  return { Colour (16, 16, 18),    Colour (238, 232, 216), Colour (214, 218, 223), Colour (16, 16, 18),    true,  false, true };
            case Finish::Silver:
            default:                   return { Colour (200, 202, 204), Colour (22, 22, 24),   Colour (216, 218, 220), Colour (200, 202, 204), false, false };
        }
    }

    inline Font font (float h, bool bold = true, float kern = 0.0f)
    {
        Font f (FontOptions (h, bold ? Font::bold : Font::plain));
        return kern != 0.0f ? f.withExtraKerningFactor (kern) : f;
    }

    /** Horizontal brushed-metal texture: row-to-row variation, long streaks and a soft sheen. */
    inline Image makeBrushedMetal (int w, int h, const Palette& p, uint32 seed)
    {
        Image img (Image::RGB, w, h, false);
        Random rng ((int64) seed);
        std::vector<float> row ((size_t) h);
        float prev = 0.0f;
        for (int y = 0; y < h; ++y)
        {
            prev = 0.55f * prev + 0.45f * (rng.nextFloat() - 0.5f);
            row[(size_t) y] = prev;
        }
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        const float r0 = p.base.getFloatRed(), g0 = p.base.getFloatGreen(), b0 = p.base.getFloatBlue();

        if (p.enamel)
        {
            // Polished enamel: no brushing, just a deep, even colour with soft studio light falling across it.
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const float vx = (float) x / (float) w, vy = (float) y / (float) h;
                    const float light = 0.045f * (0.55f - vy) + 0.025f * std::cos ((vx - 0.3f) * MathConstants<float>::pi)
                                      + 0.003f * (rng.nextFloat() - 0.5f);
                    const float mul = 1.0f + 1.4f * light;
                    bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, r0 * mul + light), jlimit (0.0f, 1.0f, g0 * mul + light),
                                                                    jlimit (0.0f, 1.0f, b0 * mul + light), 1.0f));
                }
            return img;
        }

        for (int y = 0; y < h; ++y)
        {
            float streak = 0.0f;
            const float vy = (float) y / (float) h;
            for (int x = 0; x < w; ++x)
            {
                streak = 0.93f * streak + 0.07f * (rng.nextFloat() - 0.5f);
                const float vx = (float) x / (float) w;
                const float sheen = 0.055f * std::cos ((vx * 1.4f - 0.35f) * MathConstants<float>::twoPi * 0.5f)
                                  - 0.05f * vy;
                float k = 1.0f + 0.05f * row[(size_t) y] + 0.55f * streak + 0.012f * (rng.nextFloat() - 0.5f) + sheen;
                if (p.patina)
                {
                    const float ex = jmin (vx, 1.0f - vx) * 6.0f, ey = jmin (vy, 1.0f - vy) * 9.0f;
                    k *= 0.80f + 0.20f * jlimit (0.0f, 1.0f, jmin (ex, ey));
                }
                bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, r0 * k), jlimit (0.0f, 1.0f, g0 * k),
                                                                jlimit (0.0f, 1.0f, b0 * k), 1.0f));
            }
        }
        return img;
    }

    inline void engraved (Graphics& g, const Palette& p, const String& text, Rectangle<float> r, const Font& f,
                          Justification j = Justification::centred)
    {
        g.setFont (f);
        g.setColour (p.darkPlate ? Colours::black.withAlpha (0.45f) : Colours::white.withAlpha (0.55f));
        g.drawText (text, r.translated (0.0f, 1.0f), j, false);
        g.setColour (p.text);
        g.drawText (text, r, j, false);
    }

    inline void engravedLine (Graphics& g, const Palette& p, float x1, float x2, float y)
    {
        g.setColour (Colours::black.withAlpha (p.darkPlate ? 0.45f : 0.28f));
        g.fillRect (x1, y, x2 - x1, 1.0f);
        g.setColour (Colours::white.withAlpha (p.darkPlate ? 0.12f : 0.5f));
        g.fillRect (x1, y + 1.0f, x2 - x1, 1.0f);
    }

    /** A recessed window cut into the plate. */
    inline void recess (Graphics& g, Rectangle<float> r, float corner = 6.0f)
    {
        g.setColour (Colours::white.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f).expanded (1.5f), corner + 1.5f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.expanded (1.5f), corner + 1.5f);
        ColourGradient cg (Colour (0xff15181c), r.getX(), r.getY(), glass, r.getX(), r.getBottom(), false);
        g.setGradientFill (cg);
        g.fillRoundedRectangle (r, corner);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    }

    inline void screw (Graphics& g, Point<float> c, float r, float angle)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r - 1.0f, c.y - r + 0.5f, 2.0f * r + 2.0f, 2.0f * r + 2.0f);
        ColourGradient cg (Colour (0xfff2f3f4), c.x - r * 0.5f, c.y - r * 0.7f, Colour (0xff7d8186), c.x + r * 0.6f, c.y + r, true);
        g.setGradientFill (cg);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.8f);
        // Phillips cross
        for (int k = 0; k < 2; ++k)
        {
            const float a = angle + (float) k * MathConstants<float>::halfPi;
            const Point<float> d (std::cos (a) * r * 0.62f, std::sin (a) * r * 0.62f);
            Path slot;
            slot.startNewSubPath (c - d);
            slot.lineTo (c + d);
            g.setColour (Colours::white.withAlpha (0.45f));
            g.strokePath (slot, PathStrokeType (r * 0.32f, PathStrokeType::curved, PathStrokeType::rounded),
                          AffineTransform::translation (0.4f, 0.8f));
            g.setColour (Colour (0xff2a2c30));
            g.strokePath (slot, PathStrokeType (r * 0.28f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }

    inline void led (Graphics& g, Point<float> c, float r, Colour col, bool on)
    {
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillEllipse (c.x - r - 1.5f, c.y - r - 1.5f, 2 * r + 3, 2 * r + 3);
        if (on)
        {
            ColourGradient glow (col.withAlpha (0.45f), c.x, c.y, col.withAlpha (0.0f), c.x + r * 3.2f, c.y, true);
            g.setGradientFill (glow);
            g.fillEllipse (c.x - r * 3.2f, c.y - r * 3.2f, r * 6.4f, r * 6.4f);
        }
        ColourGradient body (on ? col.brighter (0.8f) : col.darker (2.2f), c.x - r * 0.3f, c.y - r * 0.4f,
                             on ? col : col.darker (3.2f), c.x + r, c.y + r, true);
        g.setGradientFill (body);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.25f));
        g.fillEllipse (c.x - r * 0.5f, c.y - r * 0.65f, r * 0.6f, r * 0.45f);
    }

    /** Small original songbird mark for the logo. */
    inline Path birdMark (Rectangle<float> r)
    {
        Path p;
        p.startNewSubPath (0.05f, 0.62f);
        p.cubicTo (0.25f, 0.42f, 0.42f, 0.40f, 0.55f, 0.46f);     // back
        p.cubicTo (0.62f, 0.30f, 0.74f, 0.22f, 0.86f, 0.26f);     // head
        p.lineTo (1.0f, 0.30f);                                     // beak
        p.lineTo (0.88f, 0.36f);
        p.cubicTo (0.84f, 0.56f, 0.70f, 0.72f, 0.46f, 0.76f);     // breast
        p.cubicTo (0.32f, 0.78f, 0.18f, 0.74f, 0.05f, 0.62f);
        p.closeSubPath();
        Path wing;
        wing.startNewSubPath (0.36f, 0.50f);
        wing.cubicTo (0.30f, 0.20f, 0.42f, 0.02f, 0.60f, 0.0f);
        wing.cubicTo (0.56f, 0.20f, 0.58f, 0.36f, 0.54f, 0.50f);
        wing.closeSubPath();
        p.addPath (wing);
        p.applyTransform (AffineTransform::scale (r.getWidth(), r.getHeight()).translated (r.getX(), r.getY()));
        return p;
    }
}

//==============================================================================
class KnobLookAndFeel : public LookAndFeel_V4
{
public:
    ui::Palette pal = ui::palette (Finish::Silver);

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override
    {
        const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const auto c = area.getCentre();
        const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f - 9.0f;
        const float ang = a0 + pos * (a1 - a0);

        // printed scale
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (float) i / 10.0f * (a1 - a0);
            const float r1 = R + 3.0f, r2 = R + ((i % 5) == 0 ? 8.5f : 6.0f);
            Path t;
            t.startNewSubPath (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1);
            t.lineTo (c.x + std::sin (a) * r2, c.y - std::cos (a) * r2);
            g.setColour (pal.text.withAlpha (0.85f));
            g.strokePath (t, PathStrokeType ((i % 5) == 0 ? 1.6f : 1.0f));
        }

        // shadow
        Path disc;
        disc.addEllipse (c.x - R, c.y - R, 2 * R, 2 * R);
        DropShadow (Colours::black.withAlpha (0.55f), 9, { 2, 4 }).drawForPath (g, disc);

        // black knurled skirt
        ColourGradient sk (Colour (0xff3a3d42), c.x, c.y - R, Colour (0xff0c0d0f), c.x, c.y + R, false);
        g.setGradientFill (sk);
        g.fillPath (disc);
        const int ridges = 48;
        for (int i = 0; i < ridges; ++i)
        {
            const float a = ang + (float) i * MathConstants<float>::twoPi / ridges;
            Path rl;
            rl.startNewSubPath (c.x + std::sin (a) * R * 0.80f, c.y - std::cos (a) * R * 0.80f);
            rl.lineTo (c.x + std::sin (a) * R * 0.985f, c.y - std::cos (a) * R * 0.985f);
            const float light = 0.5f + 0.5f * std::cos (a + 0.6f);
            g.setColour (Colours::white.withAlpha (0.05f + 0.16f * light));
            g.strokePath (rl, PathStrokeType (1.1f));
        }
        // white index dot on the skirt
        g.setColour (Colour (0xfff4f1ea));
        const float dr = R * 0.09f;
        g.fillEllipse (c.x + std::sin (ang) * R * 0.89f - dr, c.y - std::cos (ang) * R * 0.89f - dr, 2 * dr, 2 * dr);

        // machined cap: spun-metal facets with a light that stays put
        const float cr = R * 0.70f;
        const int seg = 48;
        for (int i = 0; i < seg; ++i)
        {
            const float s0 = (float) i * MathConstants<float>::twoPi / seg, s1 = s0 + MathConstants<float>::twoPi / seg + 0.01f;
            Path pie;
            pie.addPieSegment (c.x - cr, c.y - cr, 2 * cr, 2 * cr, s0, s1, 0.0f);
            const float k = 0.82f + 0.20f * std::cos (2.0f * s0 - 0.9f) + 0.06f * std::cos (6.0f * s0);
            g.setColour (pal.cap.withMultipliedBrightness (k));
            g.fillPath (pie);
        }
        ColourGradient bev (Colours::white.withAlpha (0.8f), c.x, c.y - cr, Colours::black.withAlpha (0.55f), c.x, c.y + cr, false);
        g.setGradientFill (bev);
        g.drawEllipse (c.x - cr, c.y - cr, 2 * cr, 2 * cr, 1.4f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - cr - 1.0f, c.y - cr - 1.0f, 2 * cr + 2.0f, 2 * cr + 2.0f, 0.8f);

        // pointer engraved in the cap
        Path ptr;
        ptr.startNewSubPath (c.x + std::sin (ang) * cr * 0.18f, c.y - std::cos (ang) * cr * 0.18f);
        ptr.lineTo (c.x + std::sin (ang) * cr * 0.92f, c.y - std::cos (ang) * cr * 0.92f);
        g.setColour (Colours::white.withAlpha (0.5f));
        g.strokePath (ptr, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (0.0f, 0.8f));
        g.setColour (Colour (0xff1a1b1d));
        g.strokePath (ptr, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    void fillTextEditorBackground (Graphics& g, int w, int h, TextEditor&) override
    {
        g.fillAll (Colour (0xff050607));
        g.setColour (ui::amber.withAlpha (0.6f));
        g.drawRect (0, 0, w, h);
    }
};

//==============================================================================
class Knob : public Component
{
public:
    Knob (AudioProcessorValueTreeState& s, const String& id, const String& title, KnobLookAndFeel& lnf) : name (title)
    {
        slider.setSliderStyle (Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (220);
        slider.setLookAndFeel (&lnf);
        addAndMakeVisible (slider);
        att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
        if (auto* p = s.getParameter (id))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

        readout.setJustificationType (Justification::centred);
        readout.setFont (ui::font (13.0f, true));
        readout.setColour (Label::textColourId, ui::amber);
        readout.setColour (Label::textWhenEditingColourId, ui::amber);
        readout.setColour (Label::backgroundWhenEditingColourId, Colour (0xff050607));
        readout.setColour (TextEditor::highlightColourId, ui::amber.withAlpha (0.35f));
        readout.setEditable (true, true, false);
        readout.setLookAndFeel (&lnf);
        readout.onTextChange = [this] {
            slider.setValue (slider.getValueFromText (readout.getText()), sendNotificationSync);
            update();
        };
        addAndMakeVisible (readout);
        slider.onValueChange = [this] { update(); };
        update();
    }

    ~Knob() override { slider.setLookAndFeel (nullptr); readout.setLookAndFeel (nullptr); }

    void update() { readout.setText (slider.getTextFromValue (slider.getValue()), dontSendNotification); }

    void setPalette (const ui::Palette& p) { pal = p; repaint(); }

    void paint (Graphics& g) override
    {
        const bool longName = name.length() > 8;
        ui::engraved (g, pal, name, { -6.0f, 0.0f, (float) getWidth() + 12.0f, 16.0f },
                      ui::font (longName ? 11.0f : 12.0f, true, longName ? 0.06f : 0.14f));
        ui::recess (g, readout.getBounds().toFloat(), 3.0f);
    }

    void resized() override
    {
        slider.setBounds (4, 18, getWidth() - 8, 86);
        readout.setBounds (10, 108, getWidth() - 20, 20);
    }

private:
    String name;
    ui::Palette pal = ui::palette (Finish::Silver);
    Slider slider;
    Label readout;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
};

//==============================================================================
/** Metal push button with a built-in LED. */
class LedButton : public Button
{
public:
    LedButton (const String& buttonText, Colour ledColour) : Button (buttonText), led (ledColour) {}

    bool ledOverride = false, useOverride = false;
    String caption;

    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
        ColourGradient face (Colour (0xffe9eaec).withMultipliedBrightness (down ? 0.85f : (over ? 1.03f : 1.0f)), r.getX(), r.getY(),
                             Colour (0xff9ea2a8).withMultipliedBrightness (down ? 0.85f : 1.0f), r.getX(), r.getBottom(), false);
        g.setGradientFill (face);
        g.fillRoundedRectangle (r.translated (0.0f, down ? 1.0f : 0.0f), 4.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (r.translated (0.0f, down ? 1.0f : 0.0f), 4.0f, 1.0f);
        g.setColour (Colours::white.withAlpha (0.7f));
        g.drawLine (r.getX() + 4, r.getY() + 1.5f, r.getRight() - 4, r.getY() + 1.5f, 1.0f);

        const bool on = useOverride ? ledOverride : getToggleState();
        const float lr = jmin (5.0f, r.getHeight() * 0.18f);
        ui::led (g, { r.getX() + 12.0f, r.getCentreY() + (down ? 1.0f : 0.0f) }, lr, led, on);
        g.setColour (Colour (0xff1c1d20));
        g.setFont (ui::font (r.getHeight() > 36 ? 15.0f : 12.0f, true, 0.12f));
        g.drawText (caption.isNotEmpty() ? caption : getButtonText(), r.withTrimmedLeft (22.0f).translated (0.0f, down ? 1.0f : 0.0f),
                    Justification::centred, false);
    }

private:
    Colour led;
};

//==============================================================================
/** A choice parameter shown in a recessed window with step arrows; click the name for a menu. */
class ChoiceSelector : public Component
{
public:
    ChoiceSelector (RangedAudioParameter& p, const String& title) : param (p), caption (title),
        attachment (p, [this] (float v) { index = roundToInt (v); repaint(); }, nullptr)
    {
        attachment.sendInitialUpdate();
    }

    std::function<String (int)> displayName;

    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        ui::recess (g, r, 5.0f);
        g.setColour (ui::amber.withAlpha (0.55f));
        g.setFont (ui::font (9.5f, true, 0.2f));
        g.drawText (caption, r.withHeight (16.0f).translated (0.0f, 3.0f), Justification::centred);
        g.setColour (ui::amber);
        g.setFont (ui::font (17.0f, true, 0.06f));
        g.drawText (displayName ? displayName (index) : String (index), r.withTrimmedTop (14.0f), Justification::centred);
        for (int side = 0; side < 2; ++side)
        {
            const float cx = side == 0 ? r.getX() + 14.0f : r.getRight() - 14.0f, cy = r.getCentreY() + 6.0f;
            Path tri;
            if (side == 0) tri.addTriangle (cx + 4, cy - 6, cx + 4, cy + 6, cx - 5, cy);
            else           tri.addTriangle (cx - 4, cy - 6, cx - 4, cy + 6, cx + 5, cy);
            g.setColour (ui::amber.withAlpha (hoverSide == side ? 1.0f : 0.55f));
            g.fillPath (tri);
        }
    }

    void mouseMove (const MouseEvent& e) override
    {
        const int s = e.x < 28 ? 0 : (e.x > getWidth() - 28 ? 1 : -1);
        if (s != hoverSide) { hoverSide = s; repaint(); }
    }
    void mouseExit (const MouseEvent&) override { hoverSide = -1; repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        const int count = param.getNumSteps();
        if (e.x < 28)                    set ((index + count - 1) % count);
        else if (e.x > getWidth() - 28)  set ((index + 1) % count);
        else
        {
            PopupMenu m;
            for (int i = 0; i < count; ++i)
                m.addItem (i + 1, displayName ? displayName (i) : String (i), true, i == index);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (this),
                             [safe = SafePointer<ChoiceSelector> (this)] (int r) { if (safe != nullptr && r > 0) safe->set (r - 1); });
        }
    }

private:
    void set (int i) { attachment.setValueAsCompleteGesture ((float) i); }

    RangedAudioParameter& param;
    String caption;
    ParameterAttachment attachment;
    int index = 0, hoverSide = -1;
};

//==============================================================================
class SegmentMeter : public Component
{
public:
    float value = 0.0f, maxValue = 12.0f;
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        ui::recess (g, r, 2.0f);
        const int n = 12;
        const float w = (r.getWidth() - 6.0f) / n;
        for (int i = 0; i < n; ++i)
        {
            const bool lit = value >= (float) (i + 0.5f) * maxValue / n;
            const Colour c = i < 7 ? ui::amber : (i < 10 ? Colour (0xffff7a1a) : ui::ledRed);
            g.setColour (lit ? c : c.darker (2.6f).withAlpha (0.6f));
            g.fillRoundedRectangle (r.getX() + 3.0f + (float) i * w + 1.0f, r.getY() + 3.0f, w - 2.0f, r.getHeight() - 6.0f, 1.0f);
        }
    }
};

//==============================================================================
/** Black glass screen with the last 6 s of pitch: grey = what was sung, amber = what comes out. */
class PitchScreen : public Component
{
public:
    static constexpr int N = 750;  // 6 s at 125 frames/s

    void push (const songbird::DisplayFrame& f)
    {
        hist[(size_t) head] = f;
        head = (head + 1) % N;
        if (f.voiced)
        {
            centre += (f.outMidi - centre) * 0.02f;
            if (std::abs (f.outMidi - centre) > 9.0f) centre = f.outMidi;
        }
    }

    uint16_t mask = 0xFFF;
    int root = 0;
    String status;
    Colour statusColour = ui::ledGreen;

    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        ui::recess (g, r, 8.0f);
        auto plot = r.reduced (10.0f, 10.0f).withTrimmedBottom (18.0f).withTrimmedLeft (30.0f);
        const float span = 6.5f, lo = std::round (centre) - span, hi = std::round (centre) + span;
        auto yOf = [&] (float m) { return plot.getBottom() - (m - lo) / (hi - lo) * plot.getHeight(); };

        g.saveState();
        g.reduceClipRegion (r.reduced (3.0f).toNearestInt());
        for (int n = (int) lo; n <= (int) hi; ++n)
        {
            const float y = yOf ((float) n);
            const bool allowed = songbird::noteAllowed (n, mask), isRoot = ((n - root) % 12 + 12) % 12 == 0 && mask != 0xFFF;
            g.setColour (isRoot ? ui::amber.withAlpha (0.35f) : Colours::white.withAlpha (allowed ? 0.13f : 0.04f));
            g.fillRect (plot.getX(), y, plot.getWidth(), 1.0f);
            if (allowed)
            {
                g.setColour (isRoot ? ui::amber.withAlpha (0.8f) : Colours::white.withAlpha (0.45f));
                g.setFont (ui::font (9.0f, true));
                g.drawText (String (songbird::noteName (n)) + String (n / 12 - 1), Rectangle<float> (r.getX() + 6.0f, y - 6.0f, 30.0f, 12.0f),
                            Justification::centredLeft);
            }
        }

        for (int pass = 0; pass < 2; ++pass)
        {
            Path p;
            bool down = false;
            for (int i = 0; i < N; ++i)
            {
                const auto& f = hist[(size_t) ((head + i) % N)];
                const float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1);
                const float m = pass == 0 ? f.inMidi : f.outMidi;
                if (! f.voiced || m < lo - 2 || m > hi + 2) { down = false; continue; }
                if (! down) { p.startNewSubPath (x, yOf (m)); down = true; }
                else p.lineTo (x, yOf (m));
            }
            g.setColour (pass == 0 ? Colour (0xff8d939b).withAlpha (0.75f) : ui::amber);
            g.strokePath (p, PathStrokeType (pass == 0 ? 1.5f : 2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.restoreState();

        g.setFont (ui::font (9.5f, true, 0.12f));
        g.setColour (Colour (0xff8d939b));
        g.drawText ("SUNG", Rectangle<float> (r.getRight() - 120.0f, r.getY() + 8.0f, 50.0f, 12.0f), Justification::centredRight);
        g.setColour (ui::amber);
        g.drawText ("OUT", Rectangle<float> (r.getRight() - 60.0f, r.getY() + 8.0f, 46.0f, 12.0f), Justification::centredRight);
        g.setColour (statusColour);
        g.setFont (ui::font (10.5f, true, 0.1f));
        g.drawText (status, r.reduced (14.0f, 6.0f).removeFromBottom (14.0f), Justification::centredLeft);
    }

private:
    std::array<songbird::DisplayFrame, N> hist {};
    int head = 0;
    float centre = 57.0f;
};

//==============================================================================
/** Note readout: the note it's tuning to, how far off the singing was, and a tuning meter. */
class TunerReadout : public Component
{
public:
    songbird::DisplayFrame last;
    float heldCents = 0.0f, activity = 0.0f;

    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        ui::recess (g, r, 8.0f);
        const bool live = activity > 0.01f;
        const Colour a = ui::amber.withAlpha (0.25f + 0.75f * activity);

        g.setColour (ui::amber.withAlpha (0.55f));
        g.setFont (ui::font (9.5f, true, 0.2f));
        g.drawText ("NOTE", Rectangle<float> (r.getX() + 14, r.getY() + 8, 80, 12), Justification::centredLeft);
        g.drawText ("SUNG", Rectangle<float> (r.getRight() - 110, r.getY() + 8, 96, 12), Justification::centredRight);

        g.setColour (a);
        g.setFont (ui::font (42.0f, true));
        const String note = last.target >= 0 ? String (songbird::noteName (last.target)) + String (last.target / 12 - 1) : String ("--");
        g.drawText (live ? note : String ("--"), Rectangle<float> (r.getX() + 12, r.getY() + 18, 150, 48), Justification::centredLeft);

        g.setFont (ui::font (24.0f, true));
        const int c = roundToInt (heldCents);
        g.drawText (live ? ((c > 0 ? "+" : "") + String (c) + String (CharPointer_UTF8 ("\xc2\xa2"))) : String (""),
                    Rectangle<float> (r.getRight() - 130, r.getY() + 24, 116, 36), Justification::centredRight);

        // 21-segment tuning meter, 5 cents per segment
        const int n = 21;
        auto mr = Rectangle<float> (r.getX() + 14, r.getBottom() - 30, r.getWidth() - 28, 14);
        const float w = mr.getWidth() / n;
        const int lit = jlimit (0, n - 1, 10 + roundToInt (heldCents / 5.0f));
        for (int i = 0; i < n; ++i)
        {
            const int d = std::abs (i - 10);
            const Colour col = d <= 1 ? ui::ledGreen : (d <= 5 ? ui::amber : ui::ledRed);
            const bool on = live && (i == lit || (i == 10 && d == 0 && std::abs (heldCents) < 2.5f));
            g.setColour (on ? col : col.darker (2.8f).withAlpha (0.55f));
            g.fillRoundedRectangle (mr.getX() + i * w + 1.0f, mr.getY(), w - 2.0f, mr.getHeight(), 1.5f);
        }
        g.setColour (ui::amber.withAlpha (0.45f));
        g.setFont (ui::font (8.0f, true));
        g.drawText ("FLAT", Rectangle<float> (mr.getX(), mr.getBottom() + 1, 40, 10), Justification::centredLeft);
        g.drawText ("SHARP", Rectangle<float> (mr.getRight() - 40, mr.getBottom() + 1, 40, 10), Justification::centredRight);
    }
};

//==============================================================================
class FinishSwatches : public Component
{
public:
    std::function<void (Finish)> onPick;
    Finish current = Finish::Silver;
    ui::Palette pal = ui::palette (Finish::Silver);

    void paint (Graphics& g) override
    {
        ui::engraved (g, pal, "FINISH", { 0.0f, 0.0f, 56.0f, (float) getHeight() }, ui::font (11.0f, true, 0.18f),
                      Justification::centredLeft);
        for (int i = 0; i < kNumFinishes; ++i)
        {
            auto r = swatch (i);
            const auto sp = ui::palette ((Finish) i);
            if ((int) current == i)
            {
                g.setColour (ui::amber);
                g.drawEllipse (r.expanded (3.0f), 2.0f);
            }
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillEllipse (r.translated (0.0f, 1.2f));
            ColourGradient cg (sp.swatch.brighter (sp.enamel ? 0.15f : 0.35f), r.getX(), r.getY(),
                               sp.swatch.darker (0.35f), r.getRight(), r.getBottom(), false);
            g.setGradientFill (cg);
            g.fillEllipse (r);
            if (sp.enamel)
            {
                g.setColour (Colours::white.withAlpha (0.55f));
                g.fillEllipse (r.getX() + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.14f, r.getWidth() * 0.34f, r.getHeight() * 0.22f);
            }
            g.setColour (pal.darkPlate ? Colours::white.withAlpha (0.35f) : Colours::black.withAlpha (0.55f));
            g.drawEllipse (r, 0.8f);
        }
        ui::engraved (g, pal, SongbirdProcessor::finishName (current),
                      { swatch (kNumFinishes - 1).getRight() + 12.0f, 0.0f, 220.0f, (float) getHeight() },
                      ui::font (11.0f, true, 0.14f), Justification::centredLeft);
    }

    void mouseDown (const MouseEvent& e) override
    {
        for (int i = 0; i < kNumFinishes; ++i)
            if (swatch (i).expanded (3.0f).contains (e.position) && onPick)
                onPick ((Finish) i);
    }

private:
    Rectangle<float> swatch (int i) const { return { 64.0f + (float) i * 22.0f, (float) getHeight() * 0.5f - 8.0f, 16.0f, 16.0f }; }
};

//==============================================================================
class Instructions : public Component
{
public:
    void paint (Graphics& g) override
    {
        g.fillAll (Colours::black.withAlpha (0.55f));
        auto r = getLocalBounds().toFloat().reduced (110.0f, 85.0f);
        g.setColour (Colour (0xff101215));
        g.fillRoundedRectangle (r, 12.0f);
        g.setColour (ui::amber.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 12.0f, 1.5f);
        auto t = r.reduced (34.0f, 26.0f);
        g.setColour (ui::amber);
        g.setFont (ui::font (20.0f, true, 0.12f));
        g.drawText ("SONGBIRD QUICK START", t.removeFromTop (30.0f), Justification::centredLeft);
        g.setFont (ui::font (13.0f, false));
        g.setColour (Colour (0xffe8e6e1));
        const char* lines[] = {
            "1.  Put Songbird first on the lead vocal track (before other effects).",
            "2.  Set KEY and SCALE to the song, or press LEARN, play 10-30 s of singing, then STOP.",
            "     Not sure of the key? Leave SCALE on CHROMATIC: it snaps to the nearest note.",
            "3.  CORRECTION: 40-60 % sounds natural, 80-100 % is the hard, robotic effect.",
            "4.  HUMANIZE keeps the natural movement in long notes. VIBRATO adds a trained wobble.",
            "5.  VOICE: SMOOTH evens out loud and soft words; WARMTH, PRESENCE and AIR shape the tone.",
            "6.  STAGE: DOUBLE thickens and widens; SPACE adds a plate reverb.",
            "",
            "Screen: grey is what was sung, amber is what comes out. The meter shows how far off it was.",
            "Songbird adds about 34 ms of delay. Your DAW lines this up automatically on playback.",
            "Knobs: drag up/down, double-click to reset, click the number to type a value.",
            "Finish: the swatches at the bottom left, or right-click the faceplate.",
        };
        for (auto* l : lines)
            g.drawText (l, t.removeFromTop (22.0f), Justification::centredLeft);
        g.setColour (ui::amber.withAlpha (0.6f));
        g.setFont (ui::font (10.0f, true, 0.15f));
        g.drawText ("CLICK ANYWHERE TO CLOSE", r.reduced (20.0f).removeFromBottom (14.0f), Justification::centredRight);
    }
    void mouseDown (const MouseEvent&) override { setVisible (false); }
};

//==============================================================================
class SongbirdContent : public Component
{
public:
    explicit SongbirdContent (SongbirdProcessor& p)
        : proc (p),
          keySel (*p.apvts.getParameter (ids::key), "KEY"),
          scaleSel (*p.apvts.getParameter (ids::scale), "SCALE"),
          tuneOn ("ON", ui::ledRed), voiceOn ("ON", ui::ledBlue), stageOn ("ON", ui::amber),
          learn ("LEARN", ui::ledGreen), help ("? INSTRUCTIONS", ui::amber)
    {
        const std::pair<const String*, const char*> knobs[] = {
            { &ids::correction, "CORRECTION" }, { &ids::humanize, "HUMANIZE" }, { &ids::vibrato, "VIBRATO" },
            { &ids::smooth, "SMOOTH" }, { &ids::warmth, "WARMTH" }, { &ids::presence, "PRESENCE" }, { &ids::air, "AIR" },
            { &ids::doubler, "DOUBLE" }, { &ids::space, "SPACE" }, { &ids::output, "LEVEL" } };
        for (auto& k : knobs)
            addAndMakeVisible (*knobList.add (new Knob (p.apvts, *k.first, k.second, lnf)));

        keySel.displayName = [] (int i) { return String (songbird::noteName (i)); };
        scaleSel.displayName = [] (int i) { return String (songbird::scaleName (i)); };
        addAndMakeVisible (keySel);
        addAndMakeVisible (scaleSel);

        for (auto* b : { &tuneOn, &voiceOn, &stageOn })
        {
            b->setClickingTogglesState (true);
            addAndMakeVisible (*b);
        }
        tuneAtt  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::tuneOn, tuneOn);
        voiceAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::voiceOn, voiceOn);
        stageAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::stageOn, stageOn);

        learn.useOverride = true;
        learn.onClick = [this] { proc.toggleLearn(); };
        addAndMakeVisible (learn);

        help.useOverride = true;
        help.onClick = [this] { instructions.setVisible (true); instructions.toFront (false); };
        addAndMakeVisible (help);

        swatches.onPick = [this] (Finish f) { proc.setFinish (f); applyFinish(); };
        addAndMakeVisible (swatches);

        addAndMakeVisible (screen);
        addAndMakeVisible (tuner);
        addAndMakeVisible (grMeter);
        addChildComponent (instructions);

        songbird::DisplayFrame stale;
        while (p.engine.display.pop (stale)) {}   // drop frames queued while the window was closed

        setSize (SongbirdEditor::kWidth, SongbirdEditor::kHeight);
        applyFinish();
    }

    void showHelp (bool show) { instructions.setVisible (show); if (show) instructions.toFront (false); }

    void applyFinish()
    {
        shownFinish = proc.getFinish();
        pal = ui::palette (shownFinish);
        lnf.pal = pal;
        metal = ui::makeBrushedMetal (getWidth() * 2, getHeight() * 2, pal, 0x5b1d + (uint32) shownFinish * 977);
        for (auto* k : knobList) k->setPalette (pal);
        swatches.pal = pal;
        swatches.current = shownFinish;
        repaint();
    }

    void tick()
    {
        if (proc.getFinish() != shownFinish) applyFinish();

        songbird::DisplayFrame f;
        bool any = false;
        while (proc.engine.display.pop (f))
        {
            screen.push (f);
            any = true;
            if (f.voiced)
            {
                tuner.last = f;
                tuner.heldCents += ((f.inMidi - (float) f.target) * 100.0f - tuner.heldCents) * 0.25f;
                tuner.activity = 1.0f;
            }
        }
        if (! any || ! tuner.last.voiced) tuner.activity *= 0.9f;

        auto& prm = proc.apvts;
        const int key = (int) prm.getRawParameterValue (ids::key)->load();
        const int scale = (int) prm.getRawParameterValue (ids::scale)->load();
        screen.mask = songbird::scaleMask (key, scale);
        screen.root = key;

        ++blink;
        const bool learning = proc.isLearning();
        learn.caption = learning ? "STOP" : "LEARN";
        learn.ledOverride = learning ? ((blink / 8) % 2 == 0) : false;
        if (learning)
        {
            screen.status = "LISTENING...  " + String (roundToInt (proc.learnSeconds())) + " S OF SINGING   (PRESS STOP WHEN DONE)";
            screen.statusColour = ui::ledGreen;
        }
        else if (proc.learnStatus().isNotEmpty())
        {
            screen.status = proc.learnStatus();
            screen.statusColour = proc.learnStatus().startsWith ("LEARNED") ? ui::ledGreen : ui::amber;
        }
        else
        {
            screen.status = scale == songbird::Chromatic ? String ("TUNING TO THE NEAREST NOTE (CHROMATIC)")
                                                         : "TUNING TO " + String (songbird::noteName (key)) + " " + songbird::scaleName (scale);
            screen.statusColour = ui::ledGreen.withAlpha (0.8f);
        }
        if (! prm.getRawParameterValue (ids::tuneOn)->load())
        {
            screen.status = "TUNE IS OFF";
            screen.statusColour = ui::amber;
        }

        grMeter.value = proc.engine.grMeter.load();
        screen.repaint(); tuner.repaint(); grMeter.repaint(); learn.repaint();
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.drawImage (metal, b, RectanglePlacement::stretchToFit);

        if (pal.patina)
        {
            Random rng (91);
            for (int i = 0; i < 14; ++i)
            {
                const float x = rng.nextFloat() * b.getWidth(), y = rng.nextFloat() * b.getHeight(), rr = 30.0f + rng.nextFloat() * 90.0f;
                ColourGradient pg (Colour (96, 112, 84).withAlpha (0.10f), x, y, Colour (96, 112, 84).withAlpha (0.0f), x + rr, y, true);
                g.setGradientFill (pg);
                g.fillEllipse (x - rr, y - rr, 2 * rr, 2 * rr);
            }
        }

        if (pal.enamel)
        {
            // glossy enamel: a broad soft reflection across the top and a crisp highlight along the upper edge
            Path band;
            band.startNewSubPath (0.0f, 0.0f);
            band.lineTo (b.getWidth() * 0.62f, 0.0f);
            band.quadraticTo (b.getWidth() * 0.38f, b.getHeight() * 0.22f, 0.0f, b.getHeight() * 0.34f);
            band.closeSubPath();
            ColourGradient gl (Colours::white.withAlpha (pal.darkPlate ? 0.10f : 0.22f), 0.0f, 0.0f,
                               Colours::white.withAlpha (0.0f), b.getWidth() * 0.32f, b.getHeight() * 0.26f, false);
            g.setGradientFill (gl);
            g.fillPath (band);
            ColourGradient edge (Colours::white.withAlpha (pal.darkPlate ? 0.35f : 0.6f), 0.0f, 3.0f,
                                 Colours::white.withAlpha (0.0f), 0.0f, 9.0f, false);
            g.setGradientFill (edge);
            g.fillRect (0.0f, 2.0f, b.getWidth(), 7.0f);
        }

        // plate bevel
        g.setColour (Colours::white.withAlpha (pal.darkPlate ? 0.22f : 0.6f));
        g.fillRect (0.0f, 0.0f, b.getWidth(), 2.0f);
        g.fillRect (0.0f, 0.0f, 2.0f, b.getHeight());
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRect (0.0f, b.getHeight() - 2.0f, b.getWidth(), 2.0f);
        g.fillRect (b.getWidth() - 2.0f, 0.0f, 2.0f, b.getHeight());

        // logo and maker
        const auto mark = ui::birdMark ({ 50.0f, 24.0f, 44.0f, 36.0f });
        g.setColour (pal.darkPlate ? Colours::black.withAlpha (0.4f) : Colours::white.withAlpha (0.55f));
        g.fillPath (mark, AffineTransform::translation (0.0f, 1.0f));
        g.setColour (pal.text);
        g.fillPath (mark);
        ui::engraved (g, pal, "SONGBIRD", { 102.0f, 20.0f, 320.0f, 40.0f }, ui::font (36.0f, true, 0.16f), Justification::centredLeft);
        ui::engraved (g, pal, String (CharPointer_UTF8 ("VOCAL POLISH  \xc2\xb7  PITCH  \xc2\xb7  TONE  \xc2\xb7  SPACE")), { 104.0f, 58.0f, 360.0f, 14.0f },
                      ui::font (10.0f, true, 0.28f), Justification::centredLeft);
        {
            // [bear] HUMBLE BEXAR AUDIO: cream-outline bear on Gunmetal Blue and Polished Enamel Black
            const auto brandFont = ui::font (16.0f, true, 0.26f);
            const bool darkFinish = shownFinish == Finish::GunmetalBlue || shownFinish == Finish::EnamelBlack;
            const auto textArea = bexar::drawBearBeforeLabel (g, "HUMBLE BEXAR AUDIO", brandFont, { 590.0f, 30.0f, 400.0f, 22.0f },
                                                              Justification::centredRight, darkFinish);
            ui::engraved (g, pal, "HUMBLE BEXAR AUDIO", textArea, brandFont, Justification::centredRight);
        }
        ui::engravedLine (g, pal, 780.0f, 990.0f, 58.0f);

        // section titles
        auto title = [&] (const String& t, float x1, float x2)
        {
            const float w = (float) t.length() * 9.5f + 18.0f, mid = 0.5f * (x1 + x2);
            ui::engravedLine (g, pal, x1, mid - w * 0.5f, 344.0f);
            ui::engravedLine (g, pal, mid + w * 0.5f, x2, 344.0f);
            ui::engraved (g, pal, t, { mid - w * 0.5f, 336.0f, w, 16.0f }, ui::font (12.0f, true, 0.3f));
        };
        title ("TUNE", 50.0f, 314.0f);
        title ("VOICE", 334.0f, 686.0f);
        title ("STAGE", 706.0f, 882.0f);
        title ("OUTPUT", 902.0f, 990.0f);
        ui::engraved (g, pal, "SMOOTHING", { 520.0f, 494.0f, 156.0f, 12.0f }, ui::font (9.0f, true, 0.2f), Justification::centredLeft);

        ui::engravedLine (g, pal, 50.0f, 990.0f, 552.0f);

        ui::screw (g, { 20.0f, 20.0f }, 7.0f, 0.4f);
        ui::screw (g, { 1020.0f, 20.0f }, 7.0f, 1.1f);
        ui::screw (g, { 20.0f, 600.0f }, 7.0f, 0.9f);
        ui::screw (g, { 1020.0f, 600.0f }, 7.0f, 0.2f);
    }

    void resized() override
    {
        screen.setBounds (50, 88, 630, 220);
        tuner.setBounds (700, 88, 290, 108);
        keySel.setBounds (700, 206, 140, 46);
        scaleSel.setBounds (850, 206, 140, 46);
        learn.setBounds (700, 262, 290, 46);

        const int xs[] = { 50, 138, 226, 334, 422, 510, 598, 706, 794, 902 };
        for (int i = 0; i < knobList.size(); ++i)
            knobList[i]->setBounds (xs[i], 356, 88, 132);

        tuneOn.setBounds (144, 500, 76, 28);
        voiceOn.setBounds (384, 500, 76, 28);
        grMeter.setBounds (520, 508, 156, 16);
        stageOn.setBounds (756, 500, 76, 28);

        swatches.setBounds (50, 566, 520, 34);
        help.setBounds (850, 566, 140, 32);
        instructions.setBounds (getLocalBounds());
    }

    void mouseDown (const MouseEvent& e) override
    {
        const bool onLogo = Rectangle<int> (46, 18, 330, 44).contains (e.getPosition());
        if (! e.mods.isPopupMenu() && ! onLogo) return;
        PopupMenu m;
        m.addSectionHeader ("Faceplate finish");
        for (int i = 0; i < kNumFinishes; ++i)
        {
            static const char* names[] = { "Silver", "Gunmetal Blue", "Burnt Orange", "Vintage", "Glacier Blue", "Pecan",
                                           "Polished Enamel Cream", "Polished Enamel Black" };
            m.addItem (i + 1, names[i], true, (int) proc.getFinish() == i);
        }
        m.showMenuAsync (PopupMenu::Options().withMousePosition(),
                         [safe = SafePointer<SongbirdContent> (this)] (int r) {
                             if (safe != nullptr && r > 0) { safe->proc.setFinish ((Finish) (r - 1)); safe->applyFinish(); }
                         });
    }

private:
    SongbirdProcessor& proc;
    KnobLookAndFeel lnf;
    ui::Palette pal = ui::palette (Finish::Silver);
    Finish shownFinish = Finish::Silver;
    Image metal;

    OwnedArray<Knob> knobList;
    ChoiceSelector keySel, scaleSel;
    LedButton tuneOn, voiceOn, stageOn, learn, help;
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> tuneAtt, voiceAtt, stageAtt;
    PitchScreen screen;
    TunerReadout tuner;
    SegmentMeter grMeter;
    FinishSwatches swatches;
    Instructions instructions;
    int blink = 0;
};

//==============================================================================
SongbirdEditor::SongbirdEditor (SongbirdProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    content = std::make_unique<SongbirdContent> (p);
    addAndMakeVisible (*content);
    setResizable (true, true);
    setResizeLimits (kWidth / 2, kHeight / 2, kWidth * 2, kHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) kWidth / (double) kHeight);
    setSize (kWidth, kHeight);
    startTimerHz (30);
}

SongbirdEditor::~SongbirdEditor() { stopTimer(); }

void SongbirdEditor::resized()
{
    const float s = (float) getWidth() / (float) kWidth;
    content->setTransform (AffineTransform::scale (s));
}

void SongbirdEditor::timerCallback() { content->tick(); }

void SongbirdEditor::showInstructions (bool show) { content->showHelp (show); }
