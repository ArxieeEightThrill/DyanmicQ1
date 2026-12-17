#include "PluginEditor.h"

using namespace juce;
using namespace dq;

namespace
{
constexpr float kW = 1264.f, kH = 772.f;

struct ThemeColors
{
    bool isLight = false;
    Colour bg, header, panel, plotPan, border, graph, text, muted, accent, field, track, steel, green;
    Colour popupBg, textBoxBg, knobTop, knobBot, knobRim, gridLine, zeroLine, preLine, postLine, specFill;
    Colour nodeFill, selNodeRing, cardBg, cardSelBg, selTextOnAccent, logoBg, logoBorder, segOff;
};

ThemeColors makeTheme (Colour bg, Colour header, Colour panel, Colour plotPan, Colour border, Colour graph,
                       Colour text, Colour muted, Colour accent, Colour field, Colour track, Colour steel, Colour green,
                       bool isLight)
{
    ThemeColors t;
    t.isLight = isLight;
    t.bg = bg; t.header = header; t.panel = panel; t.plotPan = plotPan; t.border = border; t.graph = graph;
    t.text = text; t.muted = muted; t.accent = accent; t.field = field; t.track = track; t.steel = steel; t.green = green;
    t.popupBg = isLight ? panel : header.darker (0.12f);
    t.textBoxBg = isLight ? field.brighter (0.15f) : graph.brighter (0.06f);
    t.knobTop = isLight ? Colour (0xffffffff) : field.brighter (0.14f);
    t.knobBot = isLight ? Colour (0xffd8dce2) : graph.darker (0.08f);
    t.knobRim = border.brighter (isLight ? -0.05f : 0.12f);
    t.gridLine = isLight ? Colours::black : Colours::white;
    t.zeroLine = (isLight ? Colours::black : Colours::white).withAlpha (0.22f);
    t.preLine = (isLight ? Colour (0xff6b7280) : Colour (0xff7d8a98)).withAlpha (0.55f);
    t.postLine = (isLight ? Colour (0xff1f2937) : Colour (0xffd3dde8)).withAlpha (0.80f);
    t.specFill = isLight ? accent.withAlpha (0.16f) : Colour (0x66aebfd0);
    t.nodeFill = isLight ? panel : Colour (0xff1a1d22);
    t.selNodeRing = accent.interpolatedWith (isLight ? Colours::black : Colours::white, 0.55f);
    t.cardBg = panel.interpolatedWith (bg, 0.25f);
    t.cardSelBg = panel.interpolatedWith (accent, isLight ? 0.12f : 0.14f);
    t.selTextOnAccent = accent.getPerceivedBrightness() > 0.62f ? Colour (0xff18181b) : Colour (0xfffafafa);
    t.logoBg = accent.interpolatedWith (header, isLight ? 0.80f : 0.78f);
    t.logoBorder = accent.interpolatedWith (border, 0.45f);
    t.segOff = track.interpolatedWith (panel, 0.3f);
    return t;
}

ThemeColors th = makeTheme (
    Colour (0xff191c20), Colour (0xff20242a), Colour (0xff22272d), Colour (0xff1b2025), Colour (0xff333c45),
    Colour (0xff13171b), Colour (0xffe6e9ee), Colour (0xff8c95a1), Colour (0xffff9f5a), Colour (0xff292f36),
    Colour (0xff3a424c), Colour (0xff9fb3c8), Colour (0xff7bd88f), false);

enum ThemeId
{
    ThemeFlAuto = 0,
    ThemeArsiixDark,
    ThemeMacOsDark,
    ThemeMacOsLight,
    ThemeCyberNeon,
    ThemeStudioWarm,
    ThemeMidnightEmerald,
    NumThemes
};

const char* themeNames[NumThemes]
{
    "FL Studio (Auto-Follow)",
    "Arsiix Dark (Default)",
    "macOS Sequoia Dark",
    "macOS Sequoia Light",
    "Cyber Neon",
    "Studio Warm (Analog)",
    "Midnight Emerald"
};

File findFlThemeFile()
{
    const String rel ("Image-Line/FL Studio/Settings/Themes/__current.flstheme");
    std::array<File, 4> candidates {
        File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (rel),
        File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Documents").getChildFile (rel),
        File::getSpecialLocation (File::userHomeDirectory).getChildFile ("OneDrive/Documents").getChildFile (rel),
        File::getSpecialLocation (File::userHomeDirectory).getChildFile ("OneDrive/Dokumen").getChildFile (rel)
    };
    for (const auto& f : candidates)
        if (f.existsAsFile()) return f;
    return {};
}

Colour decodeFlColor (int64 v)
{
    if (v < 0) return Colour ((uint32) v).withAlpha (1.0f);
    const uint8 r = (uint8) (v & 0xff);
    const uint8 g = (uint8) ((v >> 8) & 0xff);
    const uint8 b = (uint8) ((v >> 16) & 0xff);
    return Colour (r, g, b);
}

ThemeColors buildFlTheme (const File& flFile)
{
    // Fallback: FL Studio Dark Orange
    float hueDeg = 0.f, sat = -81.f, light = -89.f;
    bool isLight = false;
    Colour accent (0xfff88a36), green (0xff7bd88f), steel (0xff9fb3c8);

    if (flFile.existsAsFile())
    {
        StringArray lines;
        flFile.readLines (lines);
        for (const auto& raw : lines)
        {
            const int eq = raw.indexOfChar ('=');
            if (eq <= 0) continue;
            const auto k = raw.substring (0, eq).trim();
            const auto val = raw.substring (eq + 1).trim();
            if      (k == "Hue")        hueDeg = val.getFloatValue();
            else if (k == "Saturation") sat = val.getFloatValue();
            else if (k == "Lightness")  light = val.getFloatValue();
            else if (k == "Lightmode")  isLight = (val.getIntValue() != 0);
            else if (k == "Highlight")  accent = decodeFlColor (val.getLargeIntValue());
            else if (k == "Selected" && accent == Colour (0xfff88a36)) accent = decodeFlColor (val.getLargeIntValue());
            else if (k == "Meter0")     green = decodeFlColor (val.getLargeIntValue());
            else if (k == "Meter2")     steel = decodeFlColor (val.getLargeIntValue());
        }
    }

    const float baseH = std::fmod (0.57f + hueDeg / 360.0f + 1.0f, 1.0f);
    const float baseS = jlimit (0.02f, 0.55f, (isLight ? 0.08f : 0.16f) * jlimit (0.05f, 2.0f, 1.0f + sat / 256.0f));
    const float baseB = isLight
        ? jlimit (0.80f, 0.96f, 0.90f + light / 768.0f)
        : jlimit (0.10f, 0.28f, 0.21f + light / 512.0f);

    const Colour bg = Colour::fromHSV (baseH, baseS, baseB, 1.0f);
    const Colour header  = isLight ? bg.darker (0.05f)  : bg.brighter (0.07f);
    const Colour panel   = isLight ? bg.brighter (0.28f) : bg.brighter (0.10f);
    const Colour plotPan = isLight ? bg.brighter (0.18f) : bg.brighter (0.03f);
    const Colour graph   = isLight ? bg.brighter (0.40f) : bg.darker (0.22f);
    const Colour border  = isLight ? bg.darker (0.16f)  : bg.brighter (0.24f);
    const Colour field   = isLight ? bg.darker (0.04f)  : bg.brighter (0.16f);
    const Colour track   = isLight ? bg.darker (0.14f)  : bg.brighter (0.28f);
    const Colour text    = isLight ? Colour (0xff1c1f24) : Colour (0xffe8ecf2);
    const Colour muted   = isLight ? Colour (0xff5c6470) : Colour (0xff929ba8);

    // Pastikan accent kontras terhadap bg
    if (std::abs (accent.getPerceivedBrightness() - bg.getPerceivedBrightness()) < 0.22f)
        accent = isLight ? accent.darker (0.45f) : accent.brighter (0.45f);

    return makeTheme (bg, header, panel, plotPan, border, graph, text, muted, accent, field, track, steel, green, isLight);
}

ThemeColors themeForId (int id)
{
    switch (id)
    {
        case ThemeFlAuto:
            return buildFlTheme (findFlThemeFile());
        case ThemeMacOsDark:
            return makeTheme (
                Colour (0xff1c1c1e), Colour (0xff242426), Colour (0xff2c2c2e), Colour (0xff222225), Colour (0xff3a3a3c),
                Colour (0xff141416), Colour (0xfff5f5f7), Colour (0xff98989d), Colour (0xff0a84ff), Colour (0xff343438),
                Colour (0xff48484a), Colour (0xff5ac8fa), Colour (0xff30d158), false);
        case ThemeMacOsLight:
            return makeTheme (
                Colour (0xfff2f2f7), Colour (0xffe9e9ef), Colour (0xffffffff), Colour (0xfffafafc), Colour (0xffd1d1d6),
                Colour (0xffffffff), Colour (0xff1d1d1f), Colour (0xff6e6e73), Colour (0xff007aff), Colour (0xffe5e5ea),
                Colour (0xffd1d1d6), Colour (0xff32ade6), Colour (0xff34c759), true);
        case ThemeCyberNeon:
            return makeTheme (
                Colour (0xff0d1017), Colour (0xff121722), Colour (0xff161c28), Colour (0xff10151f), Colour (0xff273248),
                Colour (0xff090c12), Colour (0xffeaf2ff), Colour (0xff7e8ea8), Colour (0xff00e5ff), Colour (0xff1d2536),
                Colour (0xff2b3750), Colour (0xffb388ff), Colour (0xff00e676), false);
        case ThemeStudioWarm:
            return makeTheme (
                Colour (0xff1a1614), Colour (0xff211c19), Colour (0xff26201d), Colour (0xff1e1916), Colour (0xff3e342e),
                Colour (0xff14110f), Colour (0xffefe7e0), Colour (0xff9e8f84), Colour (0xffe6b355), Colour (0xff2f2824),
                Colour (0xff473c35), Colour (0xffd4967a), Colour (0xff81c784), false);
        case ThemeMidnightEmerald:
            return makeTheme (
                Colour (0xff101715), Colour (0xff151e1b), Colour (0xff192420), Colour (0xff121a17), Colour (0xff2b3c36),
                Colour (0xff0c1210), Colour (0xffe4f0ec), Colour (0xff829c93), Colour (0xff34d399), Colour (0xff202d28),
                Colour (0xff31453e), Colour (0xff7dd3fc), Colour (0xff6ee7b7), false);
        case ThemeArsiixDark:
        default:
            return makeTheme (
                Colour (0xff191c20), Colour (0xff20242a), Colour (0xff22272d), Colour (0xff1b2025), Colour (0xff333c45),
                Colour (0xff13171b), Colour (0xffe6e9ee), Colour (0xff8c95a1), Colour (0xffff9f5a), Colour (0xff292f36),
                Colour (0xff3a424c), Colour (0xff9fb3c8), Colour (0xff7bd88f), false);
    }
}

std::unique_ptr<PropertiesFile> openSettingsFile()
{
    PropertiesFile::Options opt;
    opt.applicationName = "DynamicQ1";
    opt.filenameSuffix = ".settings";
    opt.folderName = "Arsiix";
    opt.osxLibrarySubFolder = "Application Support";
    return std::make_unique<PropertiesFile> (opt);
}

const Colour bandCol[kNumBands] { Colour (0xff6cb4ee), Colour (0xff5fd1b0), Colour (0xffff9f5a),
                                  Colour (0xff9ad97a), Colour (0xffa99be8), Colour (0xfff09ac0) };
const char* typeNames[] { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch" };

Font fnt (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

float textW (const Font& f, const String& s)
{
    GlyphArrangement ga; ga.addLineOfText (f, s, 0.f, 0.f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

Path typeGlyph (int type)
{
    Path p;
    switch (type)
    {
        case LowCut:    p.startNewSubPath (0, 9); p.cubicTo (5, 9, 6, 1, 12, 1); p.lineTo (16, 1); break;
        case LowShelf:  p.startNewSubPath (0, 2); p.cubicTo (5, 2, 6, 8, 12, 8); p.lineTo (16, 8); break;
        case HighShelf: p.startNewSubPath (0, 8); p.cubicTo (5, 8, 6, 2, 12, 2); p.lineTo (16, 2); break;
        case HighCut:   p.startNewSubPath (0, 1); p.lineTo (4, 1); p.cubicTo (10, 1, 11, 9, 16, 9); break;
        case Notch:     p.startNewSubPath (0, 2); p.lineTo (5, 2); p.lineTo (8, 9); p.lineTo (11, 2); p.lineTo (16, 2); break;
        default:        p.startNewSubPath (0, 8); p.cubicTo (5, 8, 5, 1, 8, 1); p.cubicTo (11, 1, 11, 8, 16, 8); break;
    }
    return p;
}

String fmtGainOrSlope (const BandSettings& s)
{
    if (isCut (s.type)) { static const char* sl[] { "12", "24", "36", "48", "72", "96" }; return String (sl[jlimit (0, 5, s.slope)]) + " dB/oct"; }
    if (hasGain (s.type)) return fmtDb (s.gain, true);
    return "Q " + String (s.q, 2);
}

//==============================================================================
struct LnF : LookAndFeel_V4
{
    LnF() { refreshTheme(); }

    void refreshTheme()
    {
        setColour (PopupMenu::backgroundColourId, th.popupBg);
        setColour (PopupMenu::textColourId, th.text);
        setColour (PopupMenu::highlightedBackgroundColourId, th.accent.withAlpha (0.25f));
        setColour (PopupMenu::highlightedTextColourId, th.text);
        setColour (ComboBox::textColourId, th.text);
        setColour (TextEditor::backgroundColourId, th.textBoxBg);
        setColour (TextEditor::textColourId, th.text);
        setColour (TextEditor::highlightColourId, th.accent.withAlpha (0.35f));
        setColour (TextEditor::outlineColourId, th.accent);
        setColour (TextEditor::focusedOutlineColourId, th.accent);
        setColour (CaretComponent::caretColourId, th.accent);
        setColour (TextButton::textColourOffId, th.text);
    }

    Font getComboBoxFont (ComboBox&) override { return fnt (12.f); }
    Font getPopupMenuFont() override { return fnt (13.f); }
    Font getTextButtonFont (TextButton&, int) override { return fnt (12.f, true); }
    Font getLabelFont (Label&) override { return fnt (12.5f); }

    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) override
    {
        auto r = Rectangle<float> ((float) w, (float) h).reduced (0.5f);
        g.setColour (th.field);  g.fillRoundedRectangle (r, 5.f);
        g.setColour (th.border); g.drawRoundedRectangle (r, 5.f, 1.f);
        Path p; const float ax = (float) w - 11.f, ay = (float) h * 0.5f;
        p.addTriangle (ax - 3.f, ay - 1.5f, ax + 3.f, ay - 1.5f, ax, ay + 2.f);
        g.setColour (th.muted); g.fillPath (p);
        const auto cap = box.getProperties()["caption"].toString();
        if (cap.isNotEmpty()) { g.setFont (fnt (10.f, true).withExtraKerningFactor (0.08f)); g.drawText (cap, 12, 0, 70, h, Justification::centredLeft); }
    }
    void positionComboBoxText (ComboBox& box, Label& label) override
    {
        const int inset = (int) box.getProperties()["inset"];
        label.setBounds (4 + inset, 1, box.getWidth() - 17 - inset, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hl, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const Colour accent ((uint32) (int) b.getProperties().getWithDefault ("accent", (int) th.accent.getARGB()));
        const bool on = b.getToggleState();
        Colour fill = on ? th.field.overlaidWith (accent.withAlpha (0.22f)) : th.field;
        if (down) fill = th.isLight ? fill.darker (0.08f) : fill.brighter (0.12f);
        else if (hl) fill = th.isLight ? fill.darker (0.04f) : fill.brighter (0.06f);
        g.setColour (fill);  g.fillRoundedRectangle (r, 5.f);
        g.setColour (on ? accent.withAlpha (0.9f) : th.border); g.drawRoundedRectangle (r, 5.f, 1.f);
    }

    void drawLabel (Graphics& g, Label& l) override
    {
        g.setColour (l.findColour (Label::backgroundColourId));
        g.fillRoundedRectangle (l.getLocalBounds().toFloat(), 4.f);
        if (! l.isBeingEdited())
        {
            g.setColour (l.findColour (Label::outlineColourId));
            g.drawRoundedRectangle (l.getLocalBounds().toFloat().reduced (0.5f), 4.f, 1.f);
            g.setColour (l.findColour (Label::textColourId));
            g.setFont (getLabelFont (l));
            g.drawFittedText (l.getText(), l.getLocalBounds().reduced (2, 0), Justification::centred, 1, 1.f);
        }
    }

    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float mn, float mx,
                           Slider::SliderStyle style, Slider& s) override
    {
        if (style != Slider::LinearBar) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, mn, mx, style, s); return; }
        auto r = Rectangle<float> ((float) s.getWidth(), (float) s.getHeight()).reduced (0.5f);
        g.setColour (th.textBoxBg); g.fillRoundedRectangle (r, 4.f);
        g.setColour (th.border);    g.drawRoundedRectangle (r, 4.f, 1.f);
        g.setColour (th.text); g.setFont (fnt (12.f));
        g.drawText (s.getTextFromValue (s.getValue()), r, Justification::centred);
    }

    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override
    {
        const auto fillCol = s.findColour (Slider::rotarySliderFillColourId);
        const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
        const float d = (float) jmin (w, h);
        const Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
        const float rTrack = d * 0.5f - 3.f, rBody = rTrack - 8.f;
        const float ang = a0 + pos * (a1 - a0);

        Path track; track.addCentredArc (c.x, c.y, rTrack, rTrack, 0.f, a0, a1, true);
        g.setColour (th.track); g.strokePath (track, PathStrokeType (3.f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;
        const float aStart = bipolar ? (a0 + a1) * 0.5f : a0;
        if (std::abs (ang - aStart) > 0.001f)
            val.addCentredArc (c.x, c.y, rTrack, rTrack, 0.f, jmin (aStart, ang), jmax (aStart, ang), true);
        g.setColour (s.isEnabled() ? fillCol : fillCol.withAlpha (0.4f));
        g.strokePath (val, PathStrokeType (3.f, PathStrokeType::curved, PathStrokeType::rounded));

        g.setGradientFill (ColourGradient (th.knobTop, c.x, c.y - rBody, th.knobBot, c.x, c.y + rBody, false));
        g.fillEllipse (c.x - rBody, c.y - rBody, rBody * 2.f, rBody * 2.f);
        g.setColour (th.knobRim); g.drawEllipse (c.x - rBody, c.y - rBody, rBody * 2.f, rBody * 2.f, 1.f);

        Path ptr; ptr.startNewSubPath (0.f, -rBody * 0.45f); ptr.lineTo (0.f, -rBody * 0.88f);
        g.setColour (fillCol);
        g.strokePath (ptr, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::rotation (ang).translated (c.x, c.y));
    }
};

//==============================================================================
struct IconButton : Button
{
    enum Kind { Prev, Next, Undo, Redo, Gear };
    Kind kind;
    explicit IconButton (Kind k) : Button (""), kind (k) {}
    void paintButton (Graphics& g, bool hl, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        Colour bg = th.field;
        if (down) bg = th.isLight ? bg.darker (0.08f) : bg.brighter (0.12f);
        else if (hl) bg = th.isLight ? bg.darker (0.04f) : bg.brighter (0.06f);
        g.setColour (bg); g.fillRoundedRectangle (r, 6.f);
        g.setColour (th.border); g.drawRoundedRectangle (r, 6.f, 1.f);
        Path p;
        switch (kind)
        {
            case Prev: p.startNewSubPath (2.5f, -5.5f); p.lineTo (-3.f, 0.f); p.lineTo (2.5f, 5.5f); break;
            case Next: p.startNewSubPath (-2.5f, -5.5f); p.lineTo (3.f, 0.f); p.lineTo (-2.5f, 5.5f); break;
            case Undo: case Redo:
            {
                const float m = kind == Undo ? 1.f : -1.f;
                p.startNewSubPath (5.f * m, 5.f); p.lineTo (5.f * m, -1.f); p.quadraticTo (5.f * m, -4.f, 2.f * m, -4.f); p.lineTo (-5.f * m, -4.f);
                p.startNewSubPath (-2.f * m, -7.f); p.lineTo (-5.f * m, -4.f); p.lineTo (-2.f * m, -1.f);
                break;
            }
            case Gear:
                p.addEllipse (-3.f, -3.f, 6.f, 6.f);
                for (int k = 0; k < 8; ++k)
                {
                    const float a = k * MathConstants<float>::pi / 4.f;
                    p.startNewSubPath (std::sin (a) * 5.f, -std::cos (a) * 5.f);
                    p.lineTo (std::sin (a) * 7.f, -std::cos (a) * 7.f);
                }
                break;
        }
        g.setColour (isEnabled() ? th.text : th.muted.withAlpha (0.5f));
        g.strokePath (p, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded),
                      AffineTransform::translation (r.getCentreX(), r.getCentreY()));
    }
};

//==============================================================================
class GraphView : public Component
{
public:
    GraphView (DynamicQ1Processor& p, std::function<void (int)> onSel)
        : proc (p), onSelect (std::move (onSel))
    {
        rangeP = proc.apvts.getRawParameterValue ("range");
        specP  = proc.apvts.getRawParameterValue ("spec");
        holdP  = proc.apvts.getRawParameterValue ("hold");
        preDb.fill (-120.f); postDb.fill (-120.f);
        setOpaque (false);
    }

    int selected = 2;

    Rectangle<float> plot() const { return { 53.f, 18.f, 1030.f, 250.f }; }
    float rangeDb() const { static const float r[] { 6.f, 12.f, 24.f, 30.f }; return r[jlimit (0, 3, (int) rangeP->load())]; }
    float freqToX (double f) const { return plot().getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * plot().getWidth(); }
    double xToFreq (float x) const { return 20.0 * std::pow (1000.0, (double) ((x - plot().getX()) / plot().getWidth())); }
    float dbToY (double db) const { return plot().getBottom() - (float) ((db + rangeDb()) / (2.0 * rangeDb())) * plot().getHeight(); }
    float specY (float db) const { constexpr float lo = -100.f, hi = -6.f; return plot().getBottom() - jlimit (0.f, 1.f, (db - lo) / (hi - lo)) * plot().getHeight(); }

    void update()
    {
        const int mode = (int) specP->load();
        float tmp[kN];
        int got;
        while ((got = proc.preFifo.pull (tmp, kN)) > 0)  shiftIn (preWin, tmp, got);
        while ((got = proc.postFifo.pull (tmp, kN)) > 0) shiftIn (postWin, tmp, got);
        if (mode != 3)
        {
            analyse (preWin, preDb);
            analyse (postWin, postDb);
            buildSpectrum (preDb, preLine, preFill);
            buildSpectrum (postDb, postLine, postFill);
        }
        buildCurves();
        repaint();
    }

    void paint (Graphics& g) override
    {
        const auto p = plot();
        g.setColour (th.graph); g.fillRoundedRectangle (p, 3.f);

        // grid
        const float range = rangeDb();
        const float step = range <= 6.f ? 3.f : range <= 12.f ? 6.f : range <= 24.f ? 12.f : 10.f;
        g.setFont (fnt (10.5f));
        for (float db = -range; db <= range + 0.01f; db += step)
        {
            const float y = dbToY (db);
            g.setColour (th.gridLine.withAlpha (std::abs (db) < 0.01f ? 0.0f : (th.isLight ? 0.07f : 0.05f)));
            g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
            g.setColour (th.muted);
            g.drawText ((db > 0.01f ? "+" : "") + String ((int) std::round (db)), Rectangle<float> (p.getX() - 40.f, y - 7.f, 32.f, 14.f), Justification::centredRight);
        }
        g.setColour (th.muted.withAlpha (0.8f)); g.drawText ("dB", Rectangle<float> (p.getX() - 40.f, p.getY() - 14.f, 32.f, 12.f), Justification::centredRight);
        for (double base : { 10.0, 100.0, 1000.0 })
            for (int m = 1; m <= 9; ++m)
            {
                const double f = base * m;
                if (f < 20.0 || f > 20000.0) continue;
                g.setColour (th.gridLine.withAlpha (m == 1 ? (th.isLight ? 0.12f : 0.10f) : (th.isLight ? 0.06f : 0.045f)));
                g.drawVerticalLine ((int) freqToX (f), p.getY(), p.getBottom());
            }
        struct L { double f; const char* t; };
        for (auto l : { L { 20, "20" }, L { 50, "50" }, L { 100, "100" }, L { 200, "200" }, L { 500, "500" }, L { 1000, "1k" },
                        L { 2000, "2k" }, L { 5000, "5k" }, L { 10000, "10k" }, L { 20000, "20k" } })
        {
            g.setColour (th.muted);
            g.drawText (l.t, Rectangle<float> (freqToX (l.f) - 20.f, p.getBottom() + 8.f, 40.f, 14.f), Justification::centred);
        }
        g.drawText ("Hz", Rectangle<float> (p.getX() - 52.f, p.getBottom() + 8.f, 32.f, 14.f), Justification::centredRight);

        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p.toNearestInt());

        // 0 dB
        g.setColour (th.zeroLine);
        { Path z; z.startNewSubPath (p.getX(), dbToY (0)); z.lineTo (p.getRight(), dbToY (0));
          Path d; const float dl[] { 4.f, 4.f }; PathStrokeType (1.f).createDashedStroke (d, z, dl, 2); g.fillPath (d); }

        const int mode = (int) specP->load();
        if (mode == 0 || mode == 2)
        {
            g.setGradientFill (ColourGradient (th.specFill, 0.f, p.getY(), th.specFill.withAlpha (0.02f), 0.f, p.getBottom(), false));
            g.fillPath (postFill);
        }
        if (mode == 0 || mode == 1) { g.setColour (th.preLine); g.strokePath (preLine, PathStrokeType (1.1f)); }
        if (mode == 0 || mode == 2) { g.setColour (th.postLine); g.strokePath (postLine, PathStrokeType (1.1f)); }

        if (! dynFill.isEmpty()) { g.setColour (th.accent.withAlpha (0.20f)); g.fillPath (dynFill); }
        if (! dynLine.isEmpty())
        {
            Path d; const float dl[] { 4.f, 3.f }; PathStrokeType (1.3f).createDashedStroke (d, dynLine, dl, 2);
            g.setColour (th.accent.withAlpha (0.85f)); g.fillPath (d);
        }
        g.setColour (th.accent); g.strokePath (curve, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));

        // node
        for (int pass = 0; pass < 2; ++pass)
            for (int b = 0; b < kNumBands; ++b)
            {
                if ((b == selected) != (pass == 1)) continue;
                const auto s = proc.readBand (b);
                const auto c = nodePos[b];
                const bool sel = b == selected;
                const float r = sel ? 12.f : 10.f;
                g.setColour (sel ? th.accent : th.nodeFill.withAlpha (s.on ? 1.f : 0.6f));
                g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
                g.setColour (sel ? th.selNodeRing : bandCol[b].withAlpha (s.on ? 1.f : 0.4f));
                g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.6f);
                g.setColour (sel ? th.selTextOnAccent : bandCol[b].withAlpha (s.on ? 1.f : 0.4f));
                g.setFont (fnt (11.f, true));
                g.drawText (String (b + 1), Rectangle<float> (c.x - r, c.y - r, 2 * r, 2 * r), Justification::centred);
            }

        // tooltip
        {
            const auto s = proc.readBand (selected);
            const auto c = nodePos[selected];
            String t = fmtFreq (s.freq);
            if (hasGain (s.type)) t << "  " << fmtDb (s.gain, true);
            else if (! isCut (s.type)) t << "  Q " << String (s.q, 2);
            const float tw = textW (fnt (12.f, true), t) + 20.f;
            auto box = Rectangle<float> (c.x - tw * 0.5f, c.y + 22.f, tw, 24.f);
            box.setPosition (jlimit (p.getX() + 2.f, p.getRight() - tw - 2.f, box.getX()), jmin (box.getY(), p.getBottom() - 28.f));
            g.setColour (th.popupBg.withAlpha (0.90f)); g.fillRoundedRectangle (box, 5.f);
            g.setColour (th.accent.withAlpha (0.8f)); g.drawRoundedRectangle (box, 5.f, 1.f);
            g.setColour (th.accent); g.setFont (fnt (12.f, true)); g.drawText (t, box, Justification::centred);
        }
    }

    //--------------------------------------------------------------------------
    void mouseDown (const MouseEvent& e) override
    {
        const int h = hitNode (e.position);
        dragBand = h;
        if (h < 0) return;
        onSelect (h);
        const auto s = proc.readBand (h);
        startGain = s.gain; startY = e.position.y;
        for (auto* n : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (pid (h, n))) p->beginChangeGesture();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragBand < 0) return;
        const auto s = proc.readBand (dragBand);
        setP (pid (dragBand, "freq"), (float) jlimit (10.0, 22000.0, xToFreq (e.position.x)));
        if (hasGain (s.type))
        {
            const float dg = (startY - e.position.y) * (2.f * rangeDb() / plot().getHeight());
            setP (pid (dragBand, "gain"), jlimit (-24.f, 24.f, startGain + dg));
        }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (dragBand < 0) return;
        for (auto* n : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (pid (dragBand, n))) p->endChangeGesture();
        dragBand = -1;
    }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        const int h = hitNode (e.position);
        if (h < 0) return;
        if (auto* p = proc.apvts.getParameter (pid (h, "on")))
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.f : 1.f); p->endChangeGesture();
        }
    }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        int h = hitNode (e.position);
        if (h < 0) h = selected;
        const auto s = proc.readBand (h);
        const float nq = jlimit (0.1f, 18.f, s.q * std::exp (w.deltaY * (w.isReversed ? -1.f : 1.f) * 0.6f));
        if (auto* p = proc.apvts.getParameter (pid (h, "q")))
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (nq)); p->endChangeGesture();
        }
    }

private:
    static constexpr int kOrder = 12, kN = 1 << kOrder;

    void setP (const String& id, float v)
    {
        if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
    int hitNode (Point<float> pt) const
    {
        int best = -1; float bd = 15.f;
        for (int b = 0; b < kNumBands; ++b)
        {
            float d = nodePos[b].getDistanceFrom (pt);
            if (b == selected) d -= 2.f;
            if (d < bd) { bd = d; best = b; }
        }
        return best;
    }

    void shiftIn (std::array<float, kN>& win, const float* src, int n)
    {
        if (n >= kN) { std::copy (src + n - kN, src + n, win.begin()); return; }
        std::memmove (win.data(), win.data() + n, (size_t) (kN - n) * sizeof (float));
        std::copy (src, src + n, win.begin() + (kN - n));
    }

    void analyse (const std::array<float, kN>& win, std::array<float, kN / 2>& out)
    {
        std::copy (win.begin(), win.end(), fftData.begin());
        std::fill (fftData.begin() + kN, fftData.end(), 0.f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) kN);
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        const double fs = proc.sampleRateNow.load();
        const bool hold = holdP->load() > 0.5f;
        for (int i = 1; i < kN / 2; ++i)
        {
            const double f = i * fs / kN;
            float db = Decibels::gainToDecibels (fftData[(size_t) i] * 4.f / (float) kN, -120.f) + (float) (4.5 * std::log2 (f / 1000.0));
            float& o = out[(size_t) i];
            if (hold)             o = jmax (o, db);
            else if (db > o)      o = o * 0.35f + db * 0.65f;
            else                  o += (db - o) * 0.18f;
        }
    }

    void buildSpectrum (const std::array<float, kN / 2>& arr, Path& line, Path& fill)
    {
        const auto p = plot();
        const double fs = proc.sampleRateNow.load();
        line.clear(); fill.clear();
        bool first = true;
        for (float x = p.getX(); x <= p.getRight(); x += 2.f)
        {
            const double b0 = xToFreq (x - 1.f) * kN / fs, b1 = xToFreq (x + 1.f) * kN / fs;
            float db;
            if (b1 - b0 < 1.0)
            {
                const double bc = 0.5 * (b0 + b1);
                const int i0 = jlimit (1, kN / 2 - 3, (int) std::floor (bc));
                const float fr = (float) (bc - i0);
                db = arr[(size_t) i0] * (1.f - fr) + arr[(size_t) i0 + 1] * fr;
            }
            else
            {
                const int i0 = jmax (1, (int) b0), i1 = jmin (kN / 2 - 1, (int) std::ceil (b1));
                float mx = -200.f;
                for (int i = i0; i <= i1; ++i) mx = jmax (mx, arr[(size_t) i]);
                db = mx;
            }
            const float y = specY (db);
            if (first) { line.startNewSubPath (x, y); first = false; } else line.lineTo (x, y);
        }
        fill = line;
        fill.lineTo (p.getRight(), p.getBottom()); fill.lineTo (p.getX(), p.getBottom()); fill.closeSubPath();
    }

    double totalDbAt (const BandSettings* s, double fs, double f, int overrideBand, double overrideGain) const
    {
        double db = 0.0;
        for (int b = 0; b < kNumBands; ++b)
        {
            if (! s[b].on) continue;
            double g = s[b].gain;
            if (hasGain (s[b].type) && s[b].dyn) g += proc.dynOffsetDb[b].load();
            if (b == overrideBand) g = overrideGain;
            db += bandResponseDb (s[b].type, fs, s[b].freq, g, s[b].q, s[b].slope, f);
        }
        return db;
    }

    void buildCurves()
    {
        const auto p = plot();
        const double fs = jmax (8000.0, proc.sampleRateNow.load());
        BandSettings s[kNumBands];
        for (int b = 0; b < kNumBands; ++b) s[b] = proc.readBand (b);

        curve.clear(); dynLine.clear(); dynFill.clear();
        const auto& sb = s[selected];
        const bool showDyn = sb.on && hasGain (sb.type) && sb.dyn;
        std::vector<Point<float>> top, dyn;
        for (float x = p.getX(); x <= p.getRight() + 0.5f; x += 2.f)
        {
            const double f = xToFreq (x);
            const double db = totalDbAt (s, fs, f, -1, 0.0);
            const float y = jlimit (p.getY() - 20.f, p.getBottom() + 20.f, dbToY (db));
            top.push_back ({ x, y });
            if (showDyn)
            {
                const double d2 = totalDbAt (s, fs, f, selected, (double) sb.gain + (double) sb.range);
                dyn.push_back ({ x, jlimit (p.getY() - 20.f, p.getBottom() + 20.f, dbToY (d2)) });
            }
        }
        for (size_t i = 0; i < top.size(); ++i) { if (i == 0) curve.startNewSubPath (top[i]); else curve.lineTo (top[i]); }
        if (showDyn)
        {
            for (size_t i = 0; i < dyn.size(); ++i) { if (i == 0) dynLine.startNewSubPath (dyn[i]); else dynLine.lineTo (dyn[i]); }
            dynFill = curve;
            for (size_t i = dyn.size(); i-- > 0;) dynFill.lineTo (dyn[i]);
            dynFill.closeSubPath();
        }
        for (int b = 0; b < kNumBands; ++b)
        {
            const float x = freqToX (jlimit (20.0, 20000.0, (double) s[b].freq));
            const double db = totalDbAt (s, fs, s[b].freq, -1, 0.0);
            nodePos[b] = { x, jlimit (p.getY() + 4.f, p.getBottom() - 4.f, dbToY (s[b].on ? db : 0.0)) };
        }
    }

    DynamicQ1Processor& proc;
    std::function<void (int)> onSelect;
    std::atomic<float> *rangeP, *specP, *holdP;

    dsp::FFT fft { kOrder };
    dsp::WindowingFunction<float> window { (size_t) kN, dsp::WindowingFunction<float>::hann };
    std::array<float, kN * 2> fftData {};
    std::array<float, kN> preWin {}, postWin {};
    std::array<float, kN / 2> preDb {}, postDb {};
    Path preLine, preFill, postLine, postFill, curve, dynLine, dynFill;
    Point<float> nodePos[kNumBands] {};
    int dragBand = -1;
    float startGain = 0.f, startY = 0.f;
};

//==============================================================================
class MeterView : public Component
{
public:
    explicit MeterView (DynamicQ1Processor& p) : proc (p) {}

    void resetPeak() { maxPeak = -100.f; repaint(); }

    void update()
    {
        const float db[2] { Decibels::gainToDecibels (proc.peakL.exchange (0.f), -100.f),
                            Decibels::gainToDecibels (proc.peakR.exchange (0.f), -100.f) };
        for (int c = 0; c < 2; ++c)
        {
            lvl[c] = jmax (db[c], lvl[c] - 1.1f);
            if (db[c] >= hold[c]) { hold[c] = db[c]; holdT[c] = 40; }
            else if (--holdT[c] < 0) hold[c] = jmax (lvl[c], hold[c] - 0.9f);
            maxPeak = jmax (maxPeak, db[c]);
        }
        repaint();
    }

    void paint (Graphics& g) override
    {
        g.setColour (th.text); g.setFont (fnt (11.f, true).withExtraKerningFactor (0.08f));
        g.drawText ("OUTPUT", 0, 16, getWidth(), 14, Justification::centred);
        g.setColour (maxPeak > -0.05f ? Colour (0xffff6b5a) : th.green); g.setFont (fnt (12.f, true));
        g.drawText (maxPeak < -99.f ? "-inf dBFS" : String (maxPeak, 1) + " dBFS", 0, 40, getWidth(), 16, Justification::centred);

        const float top = 70.f, bottom = 269.f, pitch = 4.f;
        const int nSeg = (int) ((bottom - top) / pitch);
        g.setFont (fnt (10.f)); g.setColour (th.muted);
        for (int db : { 0, -6, -12, -24, -48 })
            g.drawText (String (db), Rectangle<float> (4.f, top + (float) (-db) / 48.f * (bottom - top) - 7.f, 34.f, 14.f), Justification::centredRight);
        for (int c = 0; c < 2; ++c)
        {
            const float x = 46.f + (float) c * 16.f;
            for (int i = 0; i < nSeg; ++i)
            {
                const float segDb = -(float) i * 48.f / (float) nSeg;
                const bool lit = lvl[c] >= segDb;
                const bool isHold = std::abs (hold[c] - segDb) < 48.f / (float) nSeg * 0.5f;
                Colour col = segDb > -3.f ? Colour (0xffff7a59) : segDb > -12.f ? Colour (0xffd9d97a) : Colour (0xff7fd48a);
                g.setColour (lit ? col : (isHold ? col.withAlpha (0.9f) : th.segOff));
                g.fillRect (x, top + (float) i * pitch, 12.f, 3.f);
            }
        }
        g.setColour (th.muted); g.setFont (fnt (10.5f, true));
        g.drawText ("L", Rectangle<float> (46.f, bottom + 8.f, 12.f, 12.f), Justification::centred);
        g.drawText ("R", Rectangle<float> (62.f, bottom + 8.f, 12.f, 12.f), Justification::centred);
    }

private:
    DynamicQ1Processor& proc;
    float lvl[2] { -100.f, -100.f }, hold[2] { -100.f, -100.f }, maxPeak = -100.f;
    int holdT[2] { 0, 0 };
};

class GrBar : public Component
{
public:
    void setValue (float grDb, float scaleDb) { if (grDb != gr || scaleDb != scale) { gr = grDb; scale = scaleDb; repaint(); } }
    void paint (Graphics& g) override
    {
        g.setColour (th.muted); g.setFont (fnt (10.f, true).withExtraKerningFactor (0.06f));
        g.drawText ("GAIN REDUCTION", 0, 0, 130, 14, Justification::centredLeft);
        g.setColour (th.accent); g.setFont (fnt (12.f, true));
        g.drawText (fmtDb (gr, false), getWidth() - 90, 0, 90, 14, Justification::centredRight);
        const int n = 24;
        const float segW = (getWidth() - (float) (n - 1) * 2.f) / (float) n;
        const float frac = jlimit (0.f, 1.f, std::abs (gr) / jmax (1.f, scale));
        for (int i = 0; i < n; ++i)
        {
            const bool lit = (float) (n - i) / (float) n <= frac + 0.0001f;   // terisi dari kanan (0 dB) ke kiri
            g.setColour (lit ? th.accent.withAlpha (0.55f + 0.45f * (float) i / (float) n) : th.segOff);
            g.fillRect ((float) i * (segW + 2.f), 24.f, segW, 6.f);
        }
        g.setColour (th.muted); g.setFont (fnt (10.f));
        g.drawText (String (-roundToInt (scale)) + " dB", 0, 36, 60, 12, Justification::centredLeft);
        g.drawText ("0", getWidth() - 40, 36, 40, 12, Justification::centredRight);
    }
private:
    float gr = 0.f, scale = 4.f;
};

//==============================================================================
class BandCard : public Component
{
public:
    BandCard (DynamicQ1Processor& p, int i, std::function<void (int)> sel) : proc (p), idx (i), onSelect (std::move (sel)) {}
    bool selected = false;

    void mouseDown (const MouseEvent& e) override
    {
        if (e.position.x > (float) getWidth() - 34.f && e.position.y < 34.f)
        {
            if (auto* p = proc.apvts.getParameter (pid (idx, "on")))
            { p->beginChangeGesture(); p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.f : 1.f); p->endChangeGesture(); }
        }
        onSelect (idx);
    }

    void paint (Graphics& g) override
    {
        const auto s = proc.readBand (idx);
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (selected ? th.cardSelBg : th.cardBg); g.fillRoundedRectangle (r, 8.f);
        g.setColour (selected ? th.accent.withAlpha (0.9f) : th.border); g.drawRoundedRectangle (r, 8.f, 1.f);
        const float alpha = s.on ? 1.f : 0.45f;

        // nomor
        auto nb = Rectangle<float> (12.f, 12.f, 22.f, 22.f);
        if (selected) { g.setColour (th.accent); g.fillRoundedRectangle (nb, 5.f); }
        else          { g.setColour (th.border); g.drawRoundedRectangle (nb, 5.f, 1.f); }
        g.setColour (selected ? th.selTextOnAccent : th.text.withAlpha (alpha)); g.setFont (fnt (12.f, true));
        g.drawText (String (idx + 1), nb, Justification::centred);

        // glyph + nama tipe
        g.setColour (bandCol[idx].withAlpha (alpha));
        g.strokePath (typeGlyph (s.type), PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (44.f, 18.f));
        g.setColour (th.text.withAlpha (alpha)); g.setFont (fnt (13.f, true));
        g.drawText (typeNames[jlimit (0, 5, s.type)], 66, 10, 90, 26, Justification::centredLeft);

        // indikator on/off
        g.setColour (s.on ? bandCol[idx] : th.muted.withAlpha (0.5f));
        g.fillEllipse ((float) getWidth() - 20.f, 18.f, 7.f, 7.f);

        if (s.dyn && hasGain (s.type))
        {
            auto tag = Rectangle<float> ((float) getWidth() - 62.f, 12.f, 32.f, 18.f);
            g.setColour (th.accent.withAlpha (0.18f)); g.fillRoundedRectangle (tag, 4.f);
            g.setColour (th.accent); g.setFont (fnt (9.5f, true)); g.drawText ("DYN", tag, Justification::centred);
        }

        g.setColour ((selected ? th.accent : th.text).withAlpha (alpha)); g.setFont (fnt (18.f, true));
        g.drawText (fmtFreq (s.freq), 12, 42, 110, 26, Justification::centredLeft);
        g.setColour ((selected && hasGain (s.type) ? th.accent : th.muted).withAlpha (alpha)); g.setFont (fnt (12.f));
        g.drawText (fmtGainOrSlope (s), getWidth() - 96, 46, 84, 20, Justification::centredRight);
    }

private:
    DynamicQ1Processor& proc;
    int idx;
    std::function<void (int)> onSelect;
};

//==============================================================================
class MainView : public Component, private Timer
{
public:
    explicit MainView (DynamicQ1Processor& p)
        : proc (p),
          graph (p, [this] (int b) { selectBand (b); }),
          meter (p)
    {
        setLookAndFeel (&lnf);
        auto& apvts = proc.apvts;

        // ---------- header ----------
        presetBox.getProperties().set ("caption", "PRESET");
        presetBox.getProperties().set ("inset", 52);
        {
            int id = 1;
            for (auto& pr : DynamicQ1Processor::presets()) presetBox.addItem (pr.name, id++);
            presetBox.setSelectedId (proc.currentPreset + 1, dontSendNotification);
            presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };
        }
        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (+1); };
        undoBtn.onClick = [this] { proc.undoManager.undo(); };
        redoBtn.onClick = [this] { proc.undoManager.redo(); };
        gearBtn.onClick = [this] { showSettingsMenu(); };

        for (auto* b : { &abA, &abB })
        {
            b->setClickingTogglesState (false);
            b->getProperties().set ("accent", (int) th.accent.getARGB());
            b->setColour (TextButton::textColourOnId, th.accent);
        }
        abA.onClick = [this] { proc.switchAB (0); };
        abB.onClick = [this] { proc.switchAB (1); };

        styleToggle (powerBtn, th.green);
        powerBtn.setClickingTogglesState (true);
        powerAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (apvts, "on", powerBtn);

        // ---------- spectrum header ----------
        fillCombo (specBox, "spec");  fillCombo (rangeBox, "range");
        specBox.getProperties().set ("inset", 0);
        specAtt  = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "spec", specBox);
        rangeAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "range", rangeBox);
        styleToggle (holdBtn, th.accent);
        holdBtn.setClickingTogglesState (true);
        holdAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (apvts, "hold", holdBtn);
        resetPeakBtn.onClick = [this] { meter.resetPeak(); };

        // ---------- cards ----------
        for (int i = 0; i < kNumBands; ++i)
        {
            cards[i] = std::make_unique<BandCard> (proc, i, [this] (int b) { selectBand (b); });
            addAndMakeVisible (*cards[i]);
        }

        // ---------- panel knobs ----------
        setupKnob (freqK, th.text, false);  setupKnob (gainK, th.accent, true);  setupKnob (qK, th.text, false);
        setupKnob (thrK, th.accent, false); setupKnob (rangeK, th.accent, true); setupKnob (atkK, th.steel, false); setupKnob (relK, th.steel, false);
        setupKnob2 (freqK, th.accent); setupKnob2 (qK, th.accent); setupKnob2 (atkK, th.steel); setupKnob2 (relK, th.steel);

        fillCombo (typeBox, "b1_type");   fillCombo (slopeBox, "b1_slope");  fillCombo (modeBox, "b1_mode");
        fillCombo (srcBox, "b1_dsrc");    fillCombo (chBox, "b1_dch");
        styleToggle (bandOnBtn, th.accent); styleToggle (dynOnBtn, th.accent);
        styleToggle (soloBtn, th.accent);   styleToggle (listenBtn, th.accent);
        bandOnBtn.setClickingTogglesState (true); dynOnBtn.setClickingTogglesState (true);
        soloBtn.setClickingTogglesState (true);   listenBtn.setClickingTogglesState (true);
        soloBtn.onClick = [this]
        {
            proc.soloBand.store (soloBtn.getToggleState() ? sel : -1);
            if (soloBtn.getToggleState()) { listenBtn.setToggleState (false, dontSendNotification); proc.listenBand.store (-1); }
        };
        listenBtn.onClick = [this]
        {
            proc.listenBand.store (listenBtn.getToggleState() ? sel : -1);
            if (listenBtn.getToggleState()) { soloBtn.setToggleState (false, dontSendNotification); proc.soloBand.store (-1); }
        };

        // ---------- status bar ----------
        osBox.addItem (String::fromUTF8 ("1\xC3\x97 oversampling"), 1);
        osBox.addItem (String::fromUTF8 ("2\xC3\x97 oversampling"), 2);
        osBox.addItem (String::fromUTF8 ("4\xC3\x97 oversampling"), 3);
        osAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "os", osBox);
        styleToggle (autoBtn, th.accent);
        autoBtn.setClickingTogglesState (true);
        autoBtn.onStateChange = [this] { autoBtn.setButtonText (autoBtn.getToggleState() ? "Auto gain: On" : "Auto gain: Off"); };
        autoAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (apvts, "autogain", autoBtn);
        autoBtn.setButtonText (autoBtn.getToggleState() ? "Auto gain: On" : "Auto gain: Off");
        for (auto* s : { &mixS, &outS })
        {
            s->setSliderStyle (Slider::LinearBar);
            s->setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
            s->setPopupDisplayEnabled (false, false, nullptr);
        }
        mixAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, "mix", mixS);
        outAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, "out", outS);
        mixS.setDoubleClickReturnValue (true, 100.0);
        outS.setDoubleClickReturnValue (true, 0.0);

        for (Component* c : std::initializer_list<Component*> {
                 &presetBox, &prevBtn, &nextBtn, &undoBtn, &redoBtn, &abA, &abB, &powerBtn, &gearBtn,
                 &graph, &meter, &specBox, &rangeBox, &holdBtn, &resetPeakBtn,
                 &freqK, &gainK, &qK, &thrK, &rangeK, &atkK, &relK,
                 &typeBox, &slopeBox, &modeBox, &srcBox, &chBox, &bandOnBtn, &dynOnBtn, &soloBtn, &listenBtn, &grBar,
                 &osBox, &autoBtn, &mixS, &outS })
            addAndMakeVisible (c);

        presetBox.setTooltip ("Preset");
        resetPeakBtn.setColour (TextButton::textColourOffId, th.muted);
        abA.setToggleState (true, dontSendNotification);

        int savedTheme = ThemeArsiixDark;
        if (auto sf = openSettingsFile())
            savedTheme = jlimit (0, (int) NumThemes - 1, sf->getIntValue ("themeId", (int) ThemeArsiixDark));
        applyTheme (savedTheme, false);

        selectBand (2);
        startTimerHz (30);
    }

    ~MainView() override { stopTimer(); setLookAndFeel (nullptr); }

    //--------------------------------------------------------------------------
    void resized() override
    {
        presetBox.setBounds (414, 15, 280, 33);
        prevBtn.setBounds (704, 15, 34, 33);  nextBtn.setBounds (746, 15, 34, 33);
        undoBtn.setBounds (788, 15, 34, 33);  redoBtn.setBounds (829, 15, 34, 33);
        abA.setBounds (1063, 15, 30, 33);     abB.setBounds (1101, 15, 30, 33);
        powerBtn.setBounds (1139, 15, 66, 33); gearBtn.setBounds (1213, 15, 34, 33);

        graph.setBounds (17, 125, 1105, 308);
        meter.setBounds (1122, 83, 125, 350);
        resetPeakBtn.setBounds (1138, 393, 92, 24);
        specBox.setBounds (889, 95, 92, 24); rangeBox.setBounds (987, 95, 74, 24); holdBtn.setBounds (1066, 95, 44, 24);

        for (int i = 0; i < kNumBands; ++i)
            cards[i]->setBounds (roundToInt (17.f + (float) i * 198.5f), 445, 190, 76);

        const int ky = 603, kh = 92;
        auto place = [ky, kh] (Slider& s, int cx) { s.setBounds (cx - 35, ky, 70, kh); };
        place (freqK, 91); place (gainK, 216); place (qK, 341);
        place (thrK, 497); place (rangeK, 625); place (atkK, 760); place (relK, 898);

        typeBox.setBounds (209, 546, 82, 22); soloBtn.setBounds (297, 546, 54, 22); bandOnBtn.setBounds (357, 546, 50, 22);
        slopeBox.setBounds (216 - 46, 627, 92, 24);
        modeBox.setBounds (828, 546, 84, 22); dynOnBtn.setBounds (918, 546, 46, 22);
        listenBtn.setBounds (1170, 546, 64, 22);
        srcBox.setBounds (1159, 582, 74, 22); chBox.setBounds (1159, 611, 74, 22);
        grBar.setBounds (1001, 640, 232, 52);

        osBox.setBounds (193, 741, 132, 22);
        autoBtn.setBounds (1005, 741, 92, 22);
        mixS.setBounds (1134, 741, 44, 22);
        outS.setBounds (1208, 741, 48, 22);
    }

    void paint (Graphics& g) override
    {
        g.fillAll (th.bg);

        // header
        g.setColour (th.header); g.fillRect (0.f, 0.f, kW, 68.f);
        g.setColour (th.border.withAlpha (0.6f)); g.drawHorizontalLine (67, 0.f, kW);
        auto logo = Rectangle<float> (17.f, 10.f, 42.f, 42.f);
        g.setColour (th.logoBg); g.fillRoundedRectangle (logo, 9.f);
        g.setColour (th.logoBorder); g.drawRoundedRectangle (logo.reduced (0.5f), 9.f, 1.2f);
        { Path w; w.startNewSubPath (0, 0); w.lineTo (4, 0); w.lineTo (7, -9); w.lineTo (12, 9); w.lineTo (15, 0); w.lineTo (19, 0);
          g.setColour (th.accent); g.strokePath (w, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded),
                                               AffineTransform::translation (logo.getCentreX() - 9.5f, logo.getCentreY())); }
        g.setColour (th.text); g.setFont (fnt (28.f, true));
        g.drawText ("Dynamic", 71, 8, 130, 32, Justification::centredLeft);
        g.setColour (th.accent); g.drawText ("Q1", 71 + (int) textW (fnt (28.f, true), "Dynamic ") , 8, 50, 32, Justification::centredLeft);
        g.setColour (th.muted); g.setFont (fnt (10.f).withExtraKerningFactor (0.1f));
        g.drawText ("Arsiix Dynamic EQ", 72, 42, 200, 14, Justification::centredLeft);

        // spectrum panel
        auto sp = Rectangle<float> (17.f, 83.f, 1230.f, 350.f);
        g.setColour (th.plotPan); g.fillRoundedRectangle (sp, 8.f);
        g.setColour (th.border);  g.drawRoundedRectangle (sp.reduced (0.5f), 8.f, 1.f);
        g.setColour (th.border);  g.drawVerticalLine (1122, 84.f, 432.f);
        g.setColour (th.text); g.setFont (fnt (11.5f, true).withExtraKerningFactor (0.1f));
        g.drawText ("SPECTRUM", 32, 97, 90, 20, Justification::centredLeft);
        g.setFont (fnt (11.5f));
        auto legend = [&g] (int x, Colour c, const char* t)
        {
            g.setColour (c); g.fillRoundedRectangle ((float) x, 105.f, 12.f, 2.f, 1.f);
            g.setColour (th.muted); g.drawText (t, x + 15, 97, 60, 20, Justification::centredLeft);
        };
        legend (117, th.preLine.withAlpha (1.f), "Pre"); legend (160, th.postLine.withAlpha (1.f), "Post"); legend (212, th.accent, "EQ curve");

        // panel bawah
        auto panel = [&g] (Rectangle<float> r) { g.setColour (th.panel); g.fillRoundedRectangle (r, 8.f); g.setColour (th.border); g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 1.f); };
        panel ({ 17.f, 534.f, 398.f, 185.f }); panel ({ 427.f, 534.f, 549.f, 185.f }); panel ({ 988.f, 534.f, 259.f, 185.f });
        g.setColour (th.border.withAlpha (0.7f));
        g.drawHorizontalLine (576, 31.f, 401.f); g.drawHorizontalLine (576, 441.f, 962.f); g.drawHorizontalLine (576, 1002.f, 1233.f);

        g.setFont (fnt (11.5f, true).withExtraKerningFactor (0.1f));
        g.setColour (th.accent);
        const String bn = "BAND " + String (sel + 1).paddedLeft ('0', 2);
        g.drawText (bn, 31, 546, 60, 22, Justification::centredLeft);
        g.setColour (th.text);
        g.drawText ("FILTER", 31 + 62, 546, 70, 22, Justification::centredLeft);
        g.drawText ("DYNAMICS", 441, 546, 120, 22, Justification::centredLeft);
        g.drawText ("DETECTOR", 1002, 546, 120, 22, Justification::centredLeft);

        g.setColour (th.muted); g.setFont (fnt (10.5f, true).withExtraKerningFactor (0.08f));
        const auto s = proc.readBand (sel);
        const bool cut = isCut (s.type);
        auto lab = [&g] (const String& t, int cx) { g.drawText (t, cx - 55, 584, 110, 16, Justification::centred); };
        lab ("FREQUENCY", 91); lab (cut ? "SLOPE" : "GAIN", 216); lab ("Q", 341);
        lab ("THRESHOLD", 497); lab ("RANGE", 625); lab ("ATTACK", 760); lab ("RELEASE", 898);
        g.setFont (fnt (12.f)); g.setColour (th.text);
        g.drawText ("Source", 1002, 582, 80, 22, Justification::centredLeft);
        g.drawText ("Channel", 1002, 611, 80, 22, Justification::centredLeft);

        // status bar
        g.setColour (th.header); g.fillRect (0.f, 733.f, kW, 39.f);
        g.setColour (th.border.withAlpha (0.6f)); g.drawHorizontalLine (733, 0.f, kW);
        g.setColour (th.muted); g.setFont (fnt (10.f, true).withExtraKerningFactor (0.1f));
        g.drawText ("PROCESSING", 17, 741, 80, 22, Justification::centredLeft);
        auto pill = Rectangle<float> (91.f, 741.f, 96.f, 22.f);
        g.setColour (th.field); g.fillRoundedRectangle (pill, 5.f); g.setColour (th.border); g.drawRoundedRectangle (pill.reduced (0.5f), 5.f, 1.f);
        g.setColour (th.text); g.setFont (fnt (12.f)); g.drawText ("Natural phase", pill, Justification::centred);
        g.setColour (th.muted);
        const double latMs = proc.latencyNow.load() * 1000.0 / jmax (1.0, proc.sampleRateNow.load());
        g.drawText ("Latency", 340, 741, 56, 22, Justification::centredLeft);
        g.setColour (th.text); g.drawText (String (latMs, 1) + " ms", 396, 741, 60, 22, Justification::centredLeft);
        g.setColour (th.green); g.fillEllipse (631.f, 748.f, 7.f, 7.f);
        g.setFont (fnt (10.f, true).withExtraKerningFactor (0.1f)); g.drawText ("STEREO", 644, 741, 80, 22, Justification::centredLeft);
        g.setColour (th.muted); g.drawText ("MIX", 1104, 741, 28, 22, Justification::centredLeft); g.drawText ("OUT", 1180, 741, 28, 22, Justification::centredLeft);
    }

private:
    //--------------------------------------------------------------------------
    void styleToggle (TextButton& b, Colour accent)
    {
        b.getProperties().set ("accent", (int) accent.getARGB());
        b.setColour (TextButton::textColourOnId, accent);
    }
    void fillCombo (ComboBox& box, const String& id)
    {
        if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (c->choices, 1);
    }
    void setupKnob (Slider& s, Colour textCol, bool bipolar)
    {
        s.setSliderStyle (Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 62, 22);
        s.setRotaryParameters (1.25f * MathConstants<float>::pi, 2.75f * MathConstants<float>::pi, true);
        s.setColour (Slider::rotarySliderFillColourId, textCol == th.text ? th.accent : textCol);
        s.setColour (Slider::textBoxTextColourId, textCol);
        s.setColour (Slider::textBoxBackgroundColourId, th.textBoxBg);
        s.setColour (Slider::textBoxOutlineColourId, th.border);
        s.getProperties().set ("bipolar", bipolar);
        s.setMouseDragSensitivity (220);
    }
    void setupKnob2 (Slider& s, Colour arc) { s.setColour (Slider::rotarySliderFillColourId, arc); }

    void applyTheme (int id, bool save = true)
    {
        themeId = jlimit (0, (int) NumThemes - 1, id);
        th = themeForId (themeId);
        if (themeId == ThemeFlAuto)
        {
            const auto flFile = findFlThemeFile();
            lastFlThemeTime = flFile.existsAsFile() ? flFile.getLastModificationTime() : Time();
        }
        if (save)
            if (auto sf = openSettingsFile()) { sf->setValue ("themeId", themeId); sf->saveIfNeeded(); }

        lnf.refreshTheme();
        styleToggle (abA, th.accent); styleToggle (abB, th.accent);
        styleToggle (powerBtn, th.green);
        styleToggle (holdBtn, th.accent);
        styleToggle (bandOnBtn, th.accent); styleToggle (dynOnBtn, th.accent);
        styleToggle (soloBtn, th.accent);   styleToggle (listenBtn, th.accent);
        styleToggle (autoBtn, th.accent);
        resetPeakBtn.setColour (TextButton::textColourOffId, th.muted);

        auto recolourKnob = [] (Slider& s, Colour textCol, Colour arcCol)
        {
            s.setColour (Slider::rotarySliderFillColourId, arcCol);
            s.setColour (Slider::textBoxTextColourId, textCol);
            s.setColour (Slider::textBoxBackgroundColourId, th.textBoxBg);
            s.setColour (Slider::textBoxOutlineColourId, th.border);
        };
        recolourKnob (freqK,  th.text,   th.accent);
        recolourKnob (gainK,  th.accent, th.accent);
        recolourKnob (qK,     th.text,   th.accent);
        recolourKnob (thrK,   th.accent, th.accent);
        recolourKnob (rangeK, th.accent, th.accent);
        recolourKnob (atkK,   th.steel,  th.steel);
        recolourKnob (relK,   th.steel,  th.steel);

        sendLookAndFeelChange();
        repaint();
        if (auto* p = getParentComponent()) p->repaint();
    }

    template <typename Att, typename Comp>
    void attach (std::unique_ptr<Att>& att, const char* name, Comp& c)
    {
        att.reset();
        att = std::make_unique<Att> (proc.apvts, pid (sel, name), c);
    }
    void bindKnob (std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>& att, const char* name, Slider& s)
    {
        attach (att, name, s);
        if (auto* p = proc.apvts.getParameter (pid (sel, name)))
            s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    }

    void selectBand (int b)
    {
        sel = jlimit (0, kNumBands - 1, b);
        graph.selected = sel;
        using A = AudioProcessorValueTreeState;
        bindKnob (freqAtt, "freq", freqK); bindKnob (gainAtt, "gain", gainK); bindKnob (qAtt, "q", qK);
        bindKnob (thrAtt, "thr", thrK);    bindKnob (rangeAtt2, "range", rangeK);
        bindKnob (atkAtt, "atk", atkK);    bindKnob (relAtt, "rel", relK);
        attach<A::ComboBoxAttachment> (typeAtt, "type", typeBox);   attach<A::ComboBoxAttachment> (slopeAtt, "slope", slopeBox);
        attach<A::ComboBoxAttachment> (modeAtt, "mode", modeBox);   attach<A::ComboBoxAttachment> (srcAtt, "dsrc", srcBox);
        attach<A::ComboBoxAttachment> (chAtt, "dch", chBox);
        attach<A::ButtonAttachment> (bandOnAtt, "on", bandOnBtn);   attach<A::ButtonAttachment> (dynOnAtt, "dyn", dynOnBtn);

        soloBtn.setToggleState (false, dontSendNotification);  proc.soloBand.store (-1);
        listenBtn.setToggleState (false, dontSendNotification); proc.listenBand.store (-1);
        for (int i = 0; i < kNumBands; ++i) { cards[i]->selected = (i == sel); cards[i]->repaint(); }
        lastType = -1;
        refreshEnabled();
        repaint();
    }

    void refreshEnabled()
    {
        const auto s = proc.readBand (sel);
        if (s.type == lastType) return;
        lastType = s.type;
        const bool cut = isCut (s.type), gainT = hasGain (s.type);
        slopeBox.setVisible (cut);
        gainK.setVisible (! cut);
        gainK.setEnabled (gainT);   gainK.setAlpha (gainT ? 1.f : 0.35f);
        qK.setEnabled (! cut);      qK.setAlpha (cut ? 0.35f : 1.f);
        for (Component* c : std::initializer_list<Component*> { &thrK, &rangeK, &atkK, &relK, &modeBox, &dynOnBtn })
        { c->setEnabled (gainT); c->setAlpha (gainT ? 1.f : 0.35f); }
        repaint();
    }

    void stepPreset (int d)
    {
        const int n = presetBox.getNumItems();
        int id = presetBox.getSelectedId() + d;
        if (id < 1) id = n; if (id > n) id = 1;
        presetBox.setSelectedId (id, sendNotificationSync);
    }

    void showSettingsMenu()
    {
        PopupMenu themeSub;
        for (int i = 0; i < (int) NumThemes; ++i)
            themeSub.addItem (100 + i, themeNames[i], true, i == themeId);

        PopupMenu m;
        m.addSubMenu ("UI Theme", themeSub);
        m.addSeparator();
        m.addItem (1, "Reset to Init preset");
        m.addItem (2, "Reset peak meter");
        m.addSeparator();
        m.addItem (3, "About Arsiix Dynamic Q1");
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&gearBtn), [this] (int r)
        {
            if (r >= 100 && r < 100 + (int) NumThemes) applyTheme (r - 100, true);
            else if (r == 1) { presetBox.setSelectedId (1, sendNotificationSync); }
            else if (r == 2) meter.resetPeak();
            else if (r == 3)
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Arsiix Dynamic Q1",
                    "6-band dynamic equalizer (VST3)\nMin-phase IIR, 1x/2x/4x oversampling, external sidechain.\n\nDouble-click a node to toggle a band, scroll over a node to change Q.");
        });
    }

    void timerCallback() override
    {
        graph.update();
        meter.update();
        const auto s = proc.readBand (sel);
        const float gr = proc.dynOffsetDb[sel].load();
        grBar.setValue (hasGain (s.type) && s.dyn ? gr : 0.f, jmax (4.f, std::abs (s.range)));

        if (++tick % 3 == 0)
        {
            for (auto& c : cards) c->repaint();
            abA.setToggleState (proc.getABSlot() == 0, dontSendNotification);
            abB.setToggleState (proc.getABSlot() == 1, dontSendNotification);
            undoBtn.setEnabled (proc.undoManager.canUndo());
            redoBtn.setEnabled (proc.undoManager.canRedo());
            refreshEnabled();
            const int lat = proc.latencyNow.load();
            if (lat != lastLat) { lastLat = lat; repaint (330, 733, 200, 39); }
            const int pr = proc.currentPreset + 1;
            if (pr != presetBox.getSelectedId() && presetBox.getSelectedId() == 0) presetBox.setSelectedId (pr, dontSendNotification);
        }

        if (themeId == ThemeFlAuto && tick % 60 == 0)
        {
            const auto flFile = findFlThemeFile();
            if (flFile.existsAsFile())
            {
                const auto mod = flFile.getLastModificationTime();
                if (mod != lastFlThemeTime) applyTheme (ThemeFlAuto, false);
            }
        }
    }

    //--------------------------------------------------------------------------
    DynamicQ1Processor& proc;
    LnF lnf;
    int sel = 2, tick = 0, lastType = -1, lastLat = -1, themeId = ThemeArsiixDark;
    Time lastFlThemeTime;

    ComboBox presetBox, specBox, rangeBox, typeBox, slopeBox, modeBox, srcBox, chBox, osBox;
    IconButton prevBtn { IconButton::Prev }, nextBtn { IconButton::Next }, undoBtn { IconButton::Undo },
               redoBtn { IconButton::Redo }, gearBtn { IconButton::Gear };
    TextButton abA { "A" }, abB { "B" }, powerBtn { "ON" }, holdBtn { "Hold" }, resetPeakBtn { "RESET PEAK" },
               bandOnBtn { "On" }, dynOnBtn { "On" }, soloBtn { "Solo" }, listenBtn { "Listen" }, autoBtn { "Auto gain: Off" };
    Slider freqK, gainK, qK, thrK, rangeK, atkK, relK, mixS, outS;
    GraphView graph;
    MeterView meter;
    GrBar grBar;
    std::unique_ptr<BandCard> cards[kNumBands];

    using A = AudioProcessorValueTreeState;
    std::unique_ptr<A::ButtonAttachment> powerAtt, holdAtt, autoAtt, bandOnAtt, dynOnAtt;
    std::unique_ptr<A::ComboBoxAttachment> specAtt, rangeAtt, osAtt, typeAtt, slopeAtt, modeAtt, srcAtt, chAtt;
    std::unique_ptr<A::SliderAttachment> freqAtt, gainAtt, qAtt, thrAtt, rangeAtt2, atkAtt, relAtt, mixAtt, outAtt;
};
} // namespace

//==============================================================================
DynamicQ1Editor::DynamicQ1Editor (DynamicQ1Processor& p) : AudioProcessorEditor (p)
{
    view = std::make_unique<MainView> (p);
    addAndMakeVisible (*view);
    setResizable (true, true);
    setResizeLimits (632, 386, 2528, 1544);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
    setSize (1138, 695);
}

DynamicQ1Editor::~DynamicQ1Editor() { view.reset(); }
void DynamicQ1Editor::paint (Graphics& g) { g.fillAll (th.bg); }

void DynamicQ1Editor::resized()
{
    view->setBounds (0, 0, (int) kW, (int) kH);
    view->setTransform (AffineTransform::scale ((float) getWidth() / kW));
}
