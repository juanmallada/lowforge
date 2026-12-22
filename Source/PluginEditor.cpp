#include "PluginEditor.h"

using namespace juce;

static const Colour lime { 0xffb7e33c };
static const Colour limeDim { 0xff8fc94e };
static const Colour panelText { 0xffd5d5dd };
static const Colour ledBg { 0xff0b1408 };

struct LFLookAndFeel : public LookAndFeel_V4
{
    LFLookAndFeel()
    {
        setColour (Slider::textBoxTextColourId, lime);
        setColour (Slider::textBoxBackgroundColourId, Colour (0xff101408));
        setColour (Slider::textBoxOutlineColourId, Colour (0xff3a4a2a));
        setColour (TextButton::buttonColourId, Colour (0xff2c2c33));
        setColour (TextButton::textColourOffId, panelText);
        setColour (TextButton::buttonOnColourId, lime);
        setColour (TextButton::textColourOnId, Colour (0xff141a10));
        setColour (ComboBox::backgroundColourId, Colour (0xff101408));
        setColour (ComboBox::textColourId, lime);
        setColour (ComboBox::outlineColourId, Colour (0xff3a4a2a));
        setColour (ComboBox::arrowColourId, lime);
        setColour (PopupMenu::backgroundColourId, Colour (0xff1d1d23));
        setColour (PopupMenu::textColourId, panelText);
        setColour (PopupMenu::highlightedBackgroundColourId, lime);
        setColour (PopupMenu::highlightedTextColourId, Colour (0xff141a10));
    }
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, Slider&) override
    {
        auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (7.0f);
        auto centre = bounds.getCentre();
        float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        // marcacoes
        g.setColour (Colour (0xff9a9aa3));
        for (int i = 0; i <= 10; ++i)
        {
            float a = startAngle + (endAngle - startAngle) * i / 10.0f;
            auto p1 = centre.getPointOnCircumference (radius + 3.0f, a);
            auto p2 = centre.getPointOnCircumference (radius + 6.0f, a);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, 1.2f);
        }
        ColourGradient grad (Colour (0xff7d7d88), centre.x - radius, centre.y - radius,
                             Colour (0xff24242a), centre.x + radius, centre.y + radius, false);
        g.setGradientFill (grad);
        g.fillEllipse (bounds);
        g.setColour (Colour (0xff0e0e12));
        g.drawEllipse (bounds, 1.6f);
        float angle = startAngle + pos * (endAngle - startAngle);
        auto tip = centre.getPointOnCircumference (radius - 2.0f, angle);
        g.setColour (lime);
        g.drawLine (centre.x, centre.y, tip.x, tip.y, 2.6f);
        g.fillEllipse (centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
    }
    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos,
                           float, float, Slider::SliderStyle, Slider&) override
    {
        auto track = Rectangle<float> ((float) x + w * 0.5f - 3.0f, (float) y + 4.0f, 6.0f, (float) h - 8.0f);
        g.setColour (Colour (0xff0c0c0f));
        g.fillRoundedRectangle (track, 3.0f);
        float fillTop = track.getBottom() - pos * track.getHeight();
        g.setColour (limeDim);
        g.fillRoundedRectangle (track.withTop (fillTop), 3.0f);
        auto handle = Rectangle<float> ((float) x + 2.0f, fillTop - 5.0f, (float) w - 4.0f, 10.0f);
        g.setColour (Colour (0xff4a4a54));
        g.fillRoundedRectangle (handle, 2.0f);
        g.setColour (lime);
        g.fillRect (handle.withHeight (2.0f));
        g.setColour (Colour (0xff0c0c0f));
        for (int i = 1; i < 6; ++i)
            g.drawVerticalLine ((int) (handle.getX() + handle.getWidth() * i / 6.0f),
                                handle.getY() + 2.0f, handle.getBottom() - 1.0f);
    }
    Font getTextButtonFont (TextButton&, int) override { return Font (FontOptions (13.0f, Font::bold)); }
    Font getComboBoxFont (ComboBox&) override { return Font (FontOptions (13.0f, Font::bold)); }
};

// ---------- pecas pequenas ----------
struct Knob : public Component
{
    Slider slider;
    Label label;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
    Knob (const String& text)
    {
        slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (slider);
        label.setText (text, dontSendNotification);
        label.setJustificationType (Justification::centred);
        label.setFont (Font (FontOptions (10.5f, Font::bold)));
        label.setColour (Label::textColourId, panelText);
        addAndMakeVisible (label);
    }
    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds (b.removeFromBottom (14));
        slider.setBounds (b);
    }
};

struct Fader : public Component
{
    Slider slider;
    Label label;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att;
    Fader (const String& text)
    {
        slider.setSliderStyle (Slider::LinearVertical);
        slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (slider);
        label.setText (text, dontSendNotification);
        label.setJustificationType (Justification::centred);
        label.setFont (Font (FontOptions (11.0f, Font::bold)));
        label.setColour (Label::textColourId, panelText);
        addAndMakeVisible (label);
    }
    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds (b.removeFromTop (14));
        slider.setBounds (b);
    }
};

struct WaveSelector : public Component
{
    LowForgeProcessor& proc; String paramId;
    TextButton prev { "<" }, next { ">" };
    WaveSelector (LowForgeProcessor& p, const String& id) : proc (p), paramId (id)
    {
        addAndMakeVisible (prev); addAndMakeVisible (next);
        prev.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
    }
    void step (int d)
    {
        int v = ((int) proc.param (paramId) + d + 5) % 5;
        proc.setParam (paramId, (float) v);
        repaint();
    }
    void resized() override
    {
        auto b = getLocalBounds();
        prev.setBounds (b.removeFromLeft (18));
        next.setBounds (b.removeFromRight (18));
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().reduced (20, 0).toFloat();
        g.setColour (Colour (0xff0a1206));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (Colour (0xff3a4a2a));
        g.drawRoundedRectangle (b, 3.0f, 1.0f);
        static const char* names[5] = { "SAW", "SQUARE", "PULSE", "TRIANGLE", "SINE" };
        int wave = jlimit (0, 4, (int) proc.param (paramId));
        auto draw = b.withTrimmedRight (58.0f).reduced (5.0f, 4.0f);
        Path path;
        auto pt = [&] (float fx, float fy) { return Point<float> (draw.getX() + fx * draw.getWidth(),
                                                                   draw.getY() + fy * draw.getHeight()); };
        switch (wave)
        {
            case 0: path.startNewSubPath (pt (0, 1)); path.lineTo (pt (1, 0)); path.lineTo (pt (1, 1)); break;
            case 1: path.startNewSubPath (pt (0, 1)); path.lineTo (pt (0, 0)); path.lineTo (pt (0.5f, 0));
                    path.lineTo (pt (0.5f, 1)); path.lineTo (pt (1, 1)); break;
            case 2: path.startNewSubPath (pt (0, 1)); path.lineTo (pt (0, 0)); path.lineTo (pt (0.3f, 0));
                    path.lineTo (pt (0.3f, 1)); path.lineTo (pt (1, 1)); break;
            case 3: path.startNewSubPath (pt (0, 1)); path.lineTo (pt (0.5f, 0)); path.lineTo (pt (1, 1)); break;
            default:
                path.startNewSubPath (pt (0, 0.5f));
                for (int i = 1; i <= 32; ++i)
                {
                    float fx = i / 32.0f;
                    path.lineTo (pt (fx, 0.5f - 0.5f * std::sin (fx * MathConstants<float>::twoPi)));
                }
                break;
        }
        g.setColour (lime);
        g.strokePath (path, PathStrokeType (2.0f));
        g.setFont (Font (FontOptions (12.0f, Font::bold)));
        g.drawText (names[wave], b.withTrimmedLeft (b.getWidth() - 58.0f), Justification::centredLeft);
    }
};

// Visualizador do filtro: clicar e segurar cicla LO/BAND/HI/ALL
struct FilterTypeDisplay : public Component, private Timer
{
    LowForgeProcessor& proc;
    std::function<String()> paramIdFn;
    FilterTypeDisplay (LowForgeProcessor& p) : proc (p) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void cycle()
    {
        auto id = paramIdFn();
        proc.setParam (id, (float) (((int) proc.param (id) + 1) % 4));
        repaint();
    }
    void mouseDown (const MouseEvent&) override { cycle(); startTimer (650); }
    void mouseUp (const MouseEvent&) override { stopTimer(); }
    void timerCallback() override { cycle(); }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff0a1206));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (Colour (0xff3a4a2a));
        g.drawRoundedRectangle (b, 3.0f, 1.0f);
        g.setColour (Colour (0xff2c4a1c));
        for (int i = 1; i < 3; ++i)
        {
            g.drawHorizontalLine ((int) (b.getY() + b.getHeight() * i / 3.0f), b.getX(), b.getRight());
            g.drawVerticalLine ((int) (b.getX() + b.getWidth() * i / 3.0f), b.getY(), b.getBottom());
        }
        int type = jlimit (0, 3, (int) proc.param (paramIdFn()));
        static const char* names[4] = { "LO", "BAND", "HI", "ALL" };
        auto d = b.reduced (5.0f, 4.0f);
        auto pt = [&] (float fx, float fy) { return Point<float> (d.getX() + fx * d.getWidth(),
                                                                   d.getY() + fy * d.getHeight()); };
        Path path;
        switch (type)
        {
            case 0: path.startNewSubPath (pt (0, 0.25f)); path.lineTo (pt (0.55f, 0.25f));
                    path.quadraticTo (pt (0.75f, 0.25f), pt (0.82f, 0.6f)); path.lineTo (pt (1, 0.9f)); break;
            case 1: path.startNewSubPath (pt (0, 0.9f));
                    path.quadraticTo (pt (0.35f, 0.9f), pt (0.45f, 0.35f));
                    path.quadraticTo (pt (0.5f, 0.1f), pt (0.55f, 0.35f));
                    path.quadraticTo (pt (0.65f, 0.9f), pt (1, 0.9f)); break;
            case 2: path.startNewSubPath (pt (0, 0.9f)); path.lineTo (pt (0.2f, 0.6f));
                    path.quadraticTo (pt (0.3f, 0.25f), pt (0.45f, 0.25f)); path.lineTo (pt (1, 0.25f)); break;
            default: path.startNewSubPath (pt (0, 0.4f)); path.lineTo (pt (1, 0.4f)); break;
        }
        g.setColour (lime);
        g.strokePath (path, PathStrokeType (2.4f));
        g.setFont (Font (FontOptions (10.0f, Font::bold)));
        g.drawText (names[type], b.reduced (3.0f), Justification::topRight);
    }
};

// Seletor que cicla ao clicar (input/destinos/misc)
struct CycleSelector : public Component
{
    LowForgeProcessor& proc; String paramId;
    StringArray options; bool big = false;
    CycleSelector (LowForgeProcessor& p, const String& id, StringArray opts, bool isBig = false)
        : proc (p), paramId (id), options (std::move (opts)), big (isBig)
    { setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent& e) override
    {
        int d = e.mods.isRightButtonDown() ? -1 : 1;
        int n = options.size();
        int v = ((int) proc.param (paramId) + d + n) % n;
        proc.setParam (paramId, (float) v);
        repaint();
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff101408));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (Colour (0xff3a4a2a));
        g.drawRoundedRectangle (b, 3.0f, 1.0f);
        g.setColour (lime);
        g.setFont (Font (FontOptions (big ? 20.0f : 12.5f, Font::bold)));
        int v = jlimit (0, options.size() - 1, (int) proc.param (paramId));
        g.drawText (options[v], b.reduced (4.0f, 0.0f),
                    big ? Justification::centred : Justification::centredLeft, true);
    }
};

struct Meters : public Component
{
    LowForgeProcessor& proc;
    explicit Meters (LowForgeProcessor& p) : proc (p) {}
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        float levels[2] = { proc.meterA.load(), proc.meterB.load() };
        const char* labels[2] = { "A", "B" };
        for (int ch = 0; ch < 2; ++ch)
        {
            float x = b.getX() + ch * (b.getWidth() * 0.5f) + 2.0f;
            float w = b.getWidth() * 0.5f - 6.0f;
            int segs = 7;
            float segH = (b.getHeight() - 14.0f) / segs;
            for (int s = 0; s < segs; ++s)
            {
                float thresh = (s + 1) / (float) segs;
                bool on = levels[ch] >= thresh * 0.9f;
                Colour c = s >= 6 ? Colour (0xffff5a3c) : s >= 5 ? Colour (0xffe8e33c) : limeDim;
                g.setColour (on ? c : c.withAlpha (0.18f));
                float y = b.getBottom() - 14.0f - (s + 1) * segH + 1.0f;
                g.fillRoundedRectangle (x, y, w, segH - 2.0f, 2.0f);
            }
            g.setColour (panelText);
            g.setFont (Font (FontOptions (10.0f, Font::bold)));
            g.drawText (labels[ch], Rectangle<float> (x, b.getBottom() - 13.0f, w, 12.0f), Justification::centred);
        }
    }
};

// Grafico da distorcao por faixa (arrastar bordas)
struct DistortGraph : public Component
{
    LowForgeProcessor& proc;
    int dragging = -1;
    explicit DistortGraph (LowForgeProcessor& p) : proc (p) {}
    float freqToX (float f) const
    { return getLocalBounds().toFloat().getX() + std::log (f / 20.0f) / std::log (1000.0f) * getWidth(); }
    float xToFreq (float x) const
    { return 20.0f * std::pow (1000.0f, (x - getLocalBounds().toFloat().getX()) / (float) getWidth()); }
    void mouseDown (const MouseEvent& e) override
    {
        float loX = freqToX (proc.param ("fxDistortLo"));
        float hiX = freqToX (proc.param ("fxDistortHi"));
        dragging = std::abs (e.position.x - loX) < std::abs (e.position.x - hiX) ? 0 : 1;
        mouseDrag (e);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        float f = jlimit (20.0f, 16000.0f, xToFreq (e.position.x));
        if (dragging == 0) proc.setParam ("fxDistortLo", jmin (f, proc.param ("fxDistortHi") * 0.9f));
        else if (dragging == 1) proc.setParam ("fxDistortHi", jmax (f, proc.param ("fxDistortLo") * 1.1f));
        repaint();
    }
    void mouseUp (const MouseEvent&) override { dragging = -1; }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff000000).withAlpha (0.35f));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (Colour (0xff3a5a26));
        g.drawRoundedRectangle (b, 5.0f, 1.0f);
        g.setColour (Colour (0xff2c4a1c));
        for (int i = 1; i < 5; ++i)
            g.drawHorizontalLine ((int) (b.getY() + b.getHeight() * i / 5.0f), b.getX(), b.getRight());
        bool band = (int) proc.param ("fxDistortMode") == 1;
        float loX = freqToX (proc.param ("fxDistortLo"));
        float hiX = freqToX (proc.param ("fxDistortHi"));
        if (band)
        {
            g.setColour (lime.withAlpha (0.10f));
            g.fillRect (loX, b.getY(), hiX - loX, b.getHeight());
            g.setColour (lime);
            g.drawVerticalLine ((int) loX, b.getY(), b.getBottom());
            g.drawVerticalLine ((int) hiX, b.getY(), b.getBottom());
            g.setFont (Font (FontOptions (11.0f, Font::bold)));
            g.drawText ("SELECT RANGE", b, Justification::centredTop);
            auto fmt = [] (float f) { return f >= 1000.0f ? String (f / 1000.0f, 1) + " kHz"
                                                          : String ((int) f) + " Hz"; };
            g.setColour (limeDim);
            g.drawText (fmt (proc.param ("fxDistortLo")),
                        Rectangle<float> (loX - 30, b.getBottom() - 15, 60, 13), Justification::centred);
            g.drawText (fmt (proc.param ("fxDistortHi")),
                        Rectangle<float> (hiX - 30, b.getBottom() - 15, 60, 13), Justification::centred);
        }
        Path curve;
        curve.startNewSubPath (b.getX(), b.getY() + b.getHeight() * 0.72f);
        curve.cubicTo (b.getX() + b.getWidth() * 0.3f, b.getY() + b.getHeight() * 0.68f,
                       b.getX() + b.getWidth() * 0.45f, b.getY() + b.getHeight() * 0.45f,
                       b.getX() + b.getWidth() * 0.65f, b.getY() + b.getHeight() * 0.55f);
        curve.cubicTo (b.getX() + b.getWidth() * 0.85f, b.getY() + b.getHeight() * 0.65f,
                       b.getRight(), b.getY() + b.getHeight() * 0.7f,
                       b.getRight(), b.getY() + b.getHeight() * 0.7f);
        g.setColour (lime);
        g.strokePath (curve, PathStrokeType (2.2f));
    }
};

// EQ parametrico: clicar adiciona banda (botao + BAND), arrastar ponto = freq/gain
struct EqGraph : public Component
{
    LowForgeProcessor& proc;
    int dragging = -1;
    int selected = 0;
    explicit EqGraph (LowForgeProcessor& p) : proc (p) {}
    float freqToX (float f) const
    { return std::log (f / 20.0f) / std::log (900.0f) * (float) getWidth(); }
    float xToFreq (float x) const
    { return 20.0f * std::pow (900.0f, x / (float) getWidth()); }
    float gainToY (float db) const
    { return getHeight() * 0.5f - db / 18.0f * getHeight() * 0.45f; }
    float yToGain (float y) const
    { return jlimit (-18.0f, 18.0f, (getHeight() * 0.5f - y) / (getHeight() * 0.45f) * 18.0f); }
    void mouseDown (const MouseEvent& e) override
    {
        int bands = (int) proc.param ("fxEqBands");
        dragging = -1;
        float best = 24.0f;
        for (int i = 0; i < bands; ++i)
        {
            String bn = String (i + 1);
            float dx = e.position.x - freqToX (proc.param ("fxEqFreq" + bn));
            float dy = e.position.y - gainToY (proc.param ("fxEqGain" + bn));
            float dist = std::sqrt (dx * dx + dy * dy);
            if (dist < best) { best = dist; dragging = i; }
        }
        if (dragging >= 0) { selected = dragging; mouseDrag (e); }
        repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging < 0) return;
        String bn = String (dragging + 1);
        proc.setParam ("fxEqFreq" + bn, jlimit (20.0f, 18000.0f, xToFreq (e.position.x)));
        proc.setParam ("fxEqGain" + bn, yToGain (e.position.y));
        repaint();
    }
    void mouseUp (const MouseEvent&) override { dragging = -1; }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff0c1206));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (Colour (0xff3a4a2a));
        g.drawRoundedRectangle (b, 5.0f, 1.0f);
        g.setColour (Colour (0xff2c3a20));
        for (int i = 1; i < 5; ++i)
            g.drawHorizontalLine ((int) (b.getY() + b.getHeight() * i / 5.0f), b.getX(), b.getRight());
        int bands = (int) proc.param ("fxEqBands");
        Path curve;
        for (int x = 0; x <= getWidth(); x += 4)
        {
            float f = xToFreq ((float) x);
            float db = 0;
            for (int i = 0; i < bands; ++i)
            {
                String bn = String (i + 1);
                float bf = proc.param ("fxEqFreq" + bn);
                float bg = proc.param ("fxEqGain" + bn);
                float q = proc.param ("fxEqQ" + bn);
                float oct = std::log2 (f / bf);
                db += bg * std::exp (-oct * oct * q * 0.7f);
            }
            float y = gainToY (db);
            if (x == 0) curve.startNewSubPath ((float) x, y); else curve.lineTo ((float) x, y);
        }
        g.setColour (lime);
        g.strokePath (curve, PathStrokeType (2.2f));
        for (int i = 0; i < bands; ++i)
        {
            String bn = String (i + 1);
            float x = freqToX (proc.param ("fxEqFreq" + bn));
            float y = gainToY (proc.param ("fxEqGain" + bn));
            g.setColour (i == selected ? Colours::white : lime);
            g.fillEllipse (x - 5, y - 5, 10, 10);
            g.setColour (Colour (0xff141a10));
            g.setFont (Font (FontOptions (9.0f, Font::bold)));
            g.drawText (bn, Rectangle<float> (x - 5, y - 5, 10, 10), Justification::centred);
        }
    }
};

// Cadeia do FUNIL
struct FunilChain : public Component
{
    LowForgeProcessor& proc;
    int selected = -1;
    int insertAt = -1; // posicao onde o proximo elemento da paleta entra
    explicit FunilChain (LowForgeProcessor& p) : proc (p) {}
    static StringArray elementNames()
    { return { "Filter", "EQ", "Distortion", "Delay", "Reverb", "Chorus", "Phaser", "Compressor", "FM/AM" }; }
    struct NodeRect { Rectangle<float> bounds; int index; bool plus; };
    std::vector<NodeRect> layoutNodes() const
    {
        std::vector<NodeRect> out;
        float x = 4, y = 6;
        auto names = elementNames();
        auto addNode = [&] (const String& text, int index, bool plus)
        {
            float w = plus ? 22.0f : jmax (64.0f, 12.0f + text.length() * 8.5f);
            if (x + w > getWidth() - 4 && x > 4) { x = 4; y += 42; }
            out.push_back ({ { x, y, w, 32.0f }, index, plus });
            x += w + 16.0f;
        };
        addNode ("OSC", -2, false);
        addNode ("+", 0, true);
        for (int i = 0; i < (int) proc.funilChain.size(); ++i)
        {
            addNode (names[proc.funilChain[(size_t) i]], i, false);
            addNode ("+", i + 1, true);
        }
        addNode ("MASTER", -3, false);
        return out;
    }
    void mouseDown (const MouseEvent& e) override
    {
        for (auto& n : layoutNodes())
        {
            if (! n.bounds.contains (e.position)) continue;
            if (n.plus) { insertAt = n.index; selected = -1; }
            else if (n.index >= 0)
            {
                if (e.mods.isRightButtonDown())
                {
                    proc.funilChain.erase (proc.funilChain.begin() + n.index);
                    selected = -1;
                }
                else { selected = n.index; insertAt = n.index + 1; }
            }
            repaint();
            return;
        }
    }
    void addElement (int elem)
    {
        int pos = insertAt >= 0 ? insertAt : (int) proc.funilChain.size();
        pos = jlimit (0, (int) proc.funilChain.size(), pos);
        proc.funilChain.insert (proc.funilChain.begin() + pos, elem);
        selected = pos;
        insertAt = pos + 1;
        repaint();
    }
    void paint (Graphics& g) override
    {
        auto names = elementNames();
        for (auto& n : layoutNodes())
        {
            if (n.plus)
            {
                g.setColour (Colour (0xff16200f));
                g.fillEllipse (n.bounds);
                g.setColour (insertAt == n.index ? Colours::white : lime);
                g.drawEllipse (n.bounds, 1.2f);
                g.setFont (Font (FontOptions (15.0f, Font::bold)));
                g.drawText ("+", n.bounds, Justification::centred);
                g.setColour (lime);
                g.setFont (Font (FontOptions (14.0f, Font::bold)));
                g.drawText (">", n.bounds.translated (n.bounds.getWidth() + 1, 0).withWidth (14),
                            Justification::centred);
            }
            else
            {
                String text = n.index == -2 ? "OSC" : n.index == -3 ? "MASTER"
                              : names[proc.funilChain[(size_t) n.index]];
                bool sel = n.index >= 0 && n.index == selected;
                g.setColour (Colour (0xff26262d));
                g.fillRoundedRectangle (n.bounds, 6.0f);
                g.setColour (sel ? lime : Colour (0xff55555f));
                g.drawRoundedRectangle (n.bounds, 6.0f, sel ? 1.8f : 1.0f);
                g.setColour (sel ? lime : panelText);
                g.setFont (Font (FontOptions (13.0f, Font::bold)));
                g.drawText (text, n.bounds, Justification::centred);
                g.setColour (lime);
                g.setFont (Font (FontOptions (14.0f, Font::bold)));
                g.drawText (">", n.bounds.translated (n.bounds.getWidth() + 1, 0).withWidth (14),
                            Justification::centred);
            }
        }
    }
};

// ---------- editor principal ----------
struct LowForgeEditor::Impl : public Component
{
    LowForgeProcessor& proc;
    LFLookAndFeel lnf;
    Image markImg, nameImg;
    Font acreFont;
    int currentPart = 0;
    String currentPage = "distort";

    // top
    TextButton partA { "PART A" }, partB { "PART B" }, noiseBtn { "NOISE" }, funilBtn { "FUNIL" };
    Label polyLabel, voicesLabel;
    // osciladores (2 visiveis, part selecionada)
    struct OscUI
    {
        Label title;
        std::unique_ptr<CycleSelector> pitch, note, voices;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::unique_ptr<WaveSelector> wave;
        TextButton retrig, solo;
        std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> retrigAtt, soloAtt;
        Label pitchLabel, noteLabel, waveLabel, voicesText, retrigText;
    };
    OscUI oscUI[2];
    // amp env
    Label ampTitle;
    std::vector<std::unique_ptr<Fader>> ampFaders;
    // filtro
    Label filterTitle, inputLabel, typeLabel, slopeLabel, fcTitle;
    std::unique_ptr<CycleSelector> filterInput;
    FilterTypeDisplay filterType;
    std::unique_ptr<Knob> filterCutoff, filterReso;
    std::vector<std::unique_ptr<Knob>> fcKnobs;
    // mixer + logo
    Label mixerTitle;
    std::vector<std::unique_ptr<Fader>> mixFaders;
    std::unique_ptr<Knob> mixPan;
    Meters meters;
    // LED
    TextButton bankBtns[4];
    TextButton presetPrev { "<" }, presetNext { ">" }, menuBtn { "MENU" };
    Label presetLabel;
    Label masterFxLabel;
    struct FxItem { String id, label, onParam; TextButton btn; };
    std::vector<std::unique_ptr<FxItem>> fxItems;
    std::map<String, std::unique_ptr<Component>> pages;
    // bottom
    std::vector<std::unique_ptr<Fader>> modEnvFaders[2];
    std::vector<std::unique_ptr<CycleSelector>> destSelectors;
    std::vector<std::unique_ptr<Knob>> lfoKnobs[2];
    std::vector<std::unique_ptr<CycleSelector>> miscSelectors;
    Label sectionTitles[6];
    Label lfoWaveLabel[2], lfoFreeLabel[2], miscSourceLabel[2];
    std::unique_ptr<CycleSelector> lfoWaveSel[2];
    TextButton lfoFreeBtn[2];
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> lfoFreeAtt[2];
    // teclado
    MidiKeyboardComponent keyboard;
    Label bendLabel;
    // overlay idioma
    Component languageOverlay;
    TextButton langBtns[3];
    Label langTitle;
    std::unique_ptr<FileChooser> chooser;

    static String oscId (int part, int osc, const String& name)
    { return "osc" + String (part) + String (osc) + name; }

    Impl (LowForgeProcessor& p)
        : proc (p), filterType (p), meters (p),
          keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&lnf);
        markImg = ImageCache::getFromMemory (BinaryData::mllmark_png, BinaryData::mllmark_pngSize);
        nameImg = ImageCache::getFromMemory (BinaryData::lowforgename_png, BinaryData::lowforgename_pngSize);
        auto typeface = Typeface::createSystemTypefaceFor (BinaryData::AcreBlack_ttf, BinaryData::AcreBlack_ttfSize);
        if (typeface != nullptr) acreFont = Font (FontOptions (typeface).withHeight (30.0f));

        auto setupLabel = [this] (Label& l, const String& text, float size = 12.0f,
                                  Colour c = panelText, Justification j = Justification::centred)
        {
            l.setText (text, dontSendNotification);
            l.setFont (Font (FontOptions (size, Font::bold)));
            l.setColour (Label::textColourId, c);
            l.setJustificationType (j);
            addAndMakeVisible (l);
        };

        // top bar
        for (auto* b : { &partA, &partB, &noiseBtn, &funilBtn })
        {
            b->setClickingTogglesState (false);
            addAndMakeVisible (b);
        }
        partA.onClick = [this] { selectPart (0); };
        partB.onClick = [this] { selectPart (1); };
        noiseBtn.onClick = [this] { showPage ("noise"); };
        funilBtn.onClick = [this] { showPage ("funil"); };
        setupLabel (polyLabel, "16  Polyphony", 13.0f, panelText, Justification::centredLeft);
        setupLabel (voicesLabel, "0 / 64  Voices    PART SELECT", 13.0f, panelText, Justification::centredLeft);

        // osciladores
        StringArray pitchOpts, voiceOpts;
        for (int i = -12; i <= 12; ++i) pitchOpts.add (String (i));
        for (int i = 1; i <= 8; ++i) voiceOpts.add (String (i));
        const char* knobNames[6] = { "Volume", "Phase", "Detune", "Stereo", "Pan", "Fine" };
        for (int o = 0; o < 2; ++o)
        {
            auto& ui = oscUI[o];
            setupLabel (ui.title, "OSCILLATOR A" + String (o + 1), 12.0f, Colour (0xffb9b9c4));
            setupLabel (ui.pitchLabel, "PITCH", 10.0f);
            setupLabel (ui.noteLabel, "NOTE", 10.0f);
            setupLabel (ui.waveLabel, "WAVE", 11.0f);
            setupLabel (ui.voicesText, "VOICES", 10.0f);
            setupLabel (ui.retrigText, "RETRIG", 10.0f);
            ui.pitch = std::make_unique<CycleSelector> (proc, oscId (0, o, "Pitch"), pitchOpts);
            ui.note = std::make_unique<CycleSelector> (proc, oscId (0, o, "Note"), pitchOpts);
            ui.voices = std::make_unique<CycleSelector> (proc, oscId (0, o, "Voices"), voiceOpts);
            addAndMakeVisible (*ui.pitch); addAndMakeVisible (*ui.note); addAndMakeVisible (*ui.voices);
            for (auto* n : knobNames)
            {
                auto k = std::make_unique<Knob> (n);
                addAndMakeVisible (*k);
                ui.knobs.push_back (std::move (k));
            }
            ui.wave = std::make_unique<WaveSelector> (proc, oscId (0, o, "Wave"));
            addAndMakeVisible (*ui.wave);
            ui.retrig.setButtonText ("");
            ui.retrig.setClickingTogglesState (true);
            ui.solo.setButtonText ("SOLO");
            ui.solo.setClickingTogglesState (true);
            ui.solo.setColour (TextButton::buttonOnColourId, Colour (0xffe8b93c));
            addAndMakeVisible (ui.retrig); addAndMakeVisible (ui.solo);
        }

        // amp env
        setupLabel (ampTitle, "AMP ENV A", 12.0f, Colour (0xffb9b9c4));
        for (auto* n : { "A", "D", "S", "R" })
        {
            auto f = std::make_unique<Fader> (n);
            addAndMakeVisible (*f);
            ampFaders.push_back (std::move (f));
        }

        // filtro
        setupLabel (filterTitle, "FILTER A", 12.0f, Colour (0xffb9b9c4));
        setupLabel (inputLabel, "INPUT\nSELECT", 12.0f);
        setupLabel (typeLabel, "TYPE", 12.0f);
        setupLabel (slopeLabel, "12dB\n/ 24dB", 11.0f);
        filterInput = std::make_unique<CycleSelector> (proc, "filterAInput",
                                                        StringArray { "-", "A", "B", "AB" }, true);
        addAndMakeVisible (*filterInput);
        filterType.paramIdFn = [this] { return currentPart == 0 ? "filterAType" : "filterBType"; };
        addAndMakeVisible (filterType);
        filterCutoff = std::make_unique<Knob> ("Cutoff");
        filterReso = std::make_unique<Knob> ("Reso");
        addAndMakeVisible (*filterCutoff); addAndMakeVisible (*filterReso);
        setupLabel (fcTitle, "FILTER CONTROL", 12.0f, Colour (0xffb9b9c4));
        for (auto* n : { "Cutoff", "Reso", "Keytrack", "Drive" })
        {
            auto k = std::make_unique<Knob> (n);
            addAndMakeVisible (*k);
            fcKnobs.push_back (std::move (k));
        }
        const char* fcIds[4] = { "fcCutoff", "fcReso", "fcKeytrack", "fcDrive" };
        for (int i = 0; i < 4; ++i) attachKnob (*fcKnobs[(size_t) i], fcIds[i]);

        // mixer
        setupLabel (mixerTitle, "MIXER", 12.0f, Colour (0xffb9b9c4));
        const char* mixNames[3] = { "MIX A", "MIX B", "MAIN" };
        const char* mixIds[3] = { "mixA", "mixB", "mixMain" };
        for (int i = 0; i < 3; ++i)
        {
            auto f = std::make_unique<Fader> (mixNames[i]);
            addAndMakeVisible (*f);
            f->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, mixIds[i], f->slider);
            f->slider.setComponentID (mixIds[i]);
            mixFaders.push_back (std::move (f));
        }
        mixPan = std::make_unique<Knob> ("Pan");
        addAndMakeVisible (*mixPan);
        attachKnob (*mixPan, "mixPan");
        addAndMakeVisible (meters);

        buildLed (setupLabel);
        buildBottom (setupLabel);

        // teclado
        keyboard.setAvailableRange (36, 96);
        keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, Colours::white);
        keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff141418));
        addAndMakeVisible (keyboard);
        setupLabel (bendLabel, "BEND\nRANGE +/-\n12", 10.0f);

        // overlay de idioma (primeiro acesso)
        addChildComponent (languageOverlay);
        langTitle.setText ("Select language / Selecione o idioma / Seleccione el idioma", dontSendNotification);
        langTitle.setFont (Font (FontOptions (17.0f, Font::bold)));
        langTitle.setColour (Label::textColourId, Colours::white);
        langTitle.setJustificationType (Justification::centred);
        languageOverlay.addAndMakeVisible (langTitle);
        const char* langs[3] = { "English", "Portugues", "Espanol" };
        for (int i = 0; i < 3; ++i)
        {
            langBtns[i].setButtonText (langs[i]);
            languageOverlay.addAndMakeVisible (langBtns[i]);
            langBtns[i].onClick = [this, i]
            {
                proc.setParam ("cfgLanguage", (float) i);
                proc.languageChosen = true;
                proc.saveSettings();
                languageOverlay.setVisible (false);
            };
        }
        languageOverlay.setVisible (! proc.languageChosen);

        selectPart (0);
        showPage ("distort");
        setSize (1140, 644);
    }

    ~Impl() override { setLookAndFeel (nullptr); }

    void attachKnob (Knob& k, const String& id)
    {
        k.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
        k.slider.setComponentID (id);
    }
    void attachFader (Fader& f, const String& id)
    {
        f.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, f.slider);
        f.slider.setComponentID (id);
    }

    void selectPart (int part)
    {
        currentPart = part;
        String pn = part == 0 ? "A" : "B";
        partA.setToggleState (part == 0, dontSendNotification);
        partB.setToggleState (part == 1, dontSendNotification);
        partA.setColour (TextButton::buttonColourId, part == 0 ? lime : Colour (0xff2c2c33));
        partA.setColour (TextButton::textColourOffId, part == 0 ? Colour (0xff141a10) : panelText);
        partB.setColour (TextButton::buttonColourId, part == 1 ? lime : Colour (0xff2c2c33));
        partB.setColour (TextButton::textColourOffId, part == 1 ? Colour (0xff141a10) : panelText);
        const char* knobIds[6] = { "Volume", "Phase", "Detune", "Stereo", "Pan", "Fine" };
        for (int o = 0; o < 2; ++o)
        {
            auto& ui = oscUI[o];
            ui.title.setText ("OSCILLATOR " + pn + String (o + 1), dontSendNotification);
            ui.pitch->paramId = oscId (part, o, "Pitch");
            ui.note->paramId = oscId (part, o, "Note");
            ui.voices->paramId = oscId (part, o, "Voices");
            ui.wave->paramId = oscId (part, o, "Wave");
            for (int k = 0; k < 6; ++k) attachKnob (*ui.knobs[(size_t) k], oscId (part, o, knobIds[k]));
            ui.retrigAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
                proc.apvts, oscId (part, o, "Retrig"), ui.retrig);
            ui.soloAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
                proc.apvts, oscId (part, o, "Solo"), ui.solo);
            ui.pitch->repaint(); ui.note->repaint(); ui.voices->repaint(); ui.wave->repaint();
        }
        ampTitle.setText ("AMP ENV " + pn, dontSendNotification);
        const char* envIds[4] = { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i) attachFader (*ampFaders[(size_t) i], "amp" + pn + envIds[i]);
        filterTitle.setText ("FILTER " + pn, dontSendNotification);
        filterInput->paramId = "filter" + pn + "Input";
        filterInput->repaint();
        filterType.repaint();
        attachKnob (*filterCutoff, "filter" + pn + "Cutoff");
        attachKnob (*filterReso, "filter" + pn + "Reso");
    }

    struct PageData
    {
        Component comp;
        Label title;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::vector<std::unique_ptr<Fader>> faders;
        std::vector<std::unique_ptr<TextButton>> buttons;
        std::vector<std::unique_ptr<ComboBox>> combos;
        std::vector<std::unique_ptr<Label>> labels;
        std::vector<std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
        std::vector<std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;
        std::unique_ptr<Component> extra; // grafico/cadeia
    };
    std::map<String, std::unique_ptr<PageData>> pageData;

    PageData& makePage (const String& id, const String& title)
    {
        auto pd = std::make_unique<PageData>();
        pd->title.setText (title, dontSendNotification);
        pd->title.setFont (Font (FontOptions (19.0f, Font::bold)));
        pd->title.setColour (Label::textColourId, lime);
        pd->comp.addAndMakeVisible (pd->title);
        addChildComponent (pd->comp);
        auto& ref = *pd;
        pageData[id] = std::move (pd);
        return ref;
    }
    Knob& pageKnob (PageData& pd, const String& label, const String& paramId)
    {
        auto k = std::make_unique<Knob> (label);
        k->label.setColour (Label::textColourId, limeDim);
        pd.comp.addAndMakeVisible (*k);
        attachKnob (*k, paramId);
        auto& ref = *k;
        pd.knobs.push_back (std::move (k));
        return ref;
    }
    TextButton& pageButton (PageData& pd, const String& text, const String& toggleParam = "")
    {
        auto b = std::make_unique<TextButton> (text);
        pd.comp.addAndMakeVisible (*b);
        if (toggleParam.isNotEmpty())
        {
            b->setClickingTogglesState (true);
            pd.btnAtts.push_back (std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
                proc.apvts, toggleParam, *b));
        }
        auto& ref = *b;
        pd.buttons.push_back (std::move (b));
        return ref;
    }
    ComboBox& pageCombo (PageData& pd, StringArray options, const String& paramId)
    {
        auto c = std::make_unique<ComboBox>();
        c->addItemList (options, 1);
        pd.comp.addAndMakeVisible (*c);
        pd.comboAtts.push_back (std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (
            proc.apvts, paramId, *c));
        auto& ref = *c;
        pd.combos.push_back (std::move (c));
        return ref;
    }
    Label& pageLabel (PageData& pd, const String& text, float size = 13.0f)
    {
        auto l = std::make_unique<Label>();
        l->setText (text, dontSendNotification);
        l->setFont (Font (FontOptions (size, Font::bold)));
        l->setColour (Label::textColourId, limeDim);
        pd.comp.addAndMakeVisible (*l);
        auto& ref = *l;
        pd.labels.push_back (std::move (l));
        return ref;
    }
    // botao liga/desliga do efeito (nada ativo ate ativar)
    TextButton& fxOnButton (PageData& pd, const String& paramId)
    {
        auto& b = pageButton (pd, "OFF", paramId);
        b.onStateChange = [&b] { b.setButtonText (b.getToggleState() ? "ON" : "OFF"); };
        b.setButtonText (proc.param (paramId) > 0.5f ? "ON" : "OFF");
        return b;
    }

    void showPage (const String& id)
    {
        currentPage = id;
        for (auto& kv : pageData) kv.second->comp.setVisible (kv.first == id);
        noiseBtn.setColour (TextButton::buttonColourId, id == "noise" ? lime : Colour (0xff2c2c33));
        noiseBtn.setColour (TextButton::textColourOffId, id == "noise" ? Colour (0xff141a10) : panelText);
        funilBtn.setColour (TextButton::buttonColourId, id == "funil" ? lime : Colour (0xff2c2c33));
        funilBtn.setColour (TextButton::textColourOffId, id == "funil" ? Colour (0xff141a10) : panelText);
        for (auto& fx : fxItems)
        {
            bool sel = fx->id == id;
            fx->btn.setColour (TextButton::buttonColourId, sel ? lime : Colour (0xff101408));
            fx->btn.setColour (TextButton::textColourOffId, sel ? Colour (0xff141a10) : limeDim);
        }
        refreshFxMenu();
        resized();
    }

    void refreshFxMenu()
    {
        for (auto& fx : fxItems)
        {
            bool on = proc.param (fx->onParam) > 0.5f;
            fx->btn.setButtonText (String (on ? "● " : "○ ") + fx->label);
        }
        presetLabel.setText (String (proc.currentSlot + 1).paddedLeft ('0', 3) + ": " + proc.presetName,
                             dontSendNotification);
        for (int i = 0; i < 4; ++i)
        {
            bool sel = proc.currentBank == i;
            bankBtns[i].setColour (TextButton::buttonColourId, sel ? lime : Colour (0xff2c2c33));
            bankBtns[i].setColour (TextButton::textColourOffId, sel ? Colour (0xff141a10) : panelText);
        }
        bendLabel.setText ("BEND\nRANGE +/-\n" + String ((int) proc.param ("cfgBendRange")), dontSendNotification);
    }

    template <typename SetupLabel>
    void buildLed (SetupLabel& setupLabel)
    {
        for (int i = 0; i < 4; ++i)
        {
            bankBtns[i].setButtonText (String (i + 1));
            addAndMakeVisible (bankBtns[i]);
            bankBtns[i].onClick = [this, i] { proc.currentBank = i; proc.loadPresetFromSlot(); refreshFxMenu(); };
        }
        addAndMakeVisible (presetPrev); addAndMakeVisible (presetNext); addAndMakeVisible (menuBtn);
        presetPrev.onClick = [this] { proc.setCurrentProgram ((proc.currentSlot + 127) % 128); refreshFxMenu(); };
        presetNext.onClick = [this] { proc.setCurrentProgram ((proc.currentSlot + 1) % 128); refreshFxMenu(); };
        menuBtn.onClick = [this] { showPage ("menu"); };
        presetLabel.setFont (Font (FontOptions (15.0f, Font::bold)));
        presetLabel.setColour (Label::textColourId, lime);
        presetLabel.setJustificationType (Justification::centred);
        presetLabel.setEditable (true);
        presetLabel.onTextChange = [this]
        {
            auto t = presetLabel.getText();
            auto colon = t.indexOf (":");
            proc.presetName = (colon >= 0 ? t.substring (colon + 1) : t).trim();
            refreshFxMenu();
        };
        addAndMakeVisible (presetLabel);
        setupLabel (masterFxLabel, "MASTER FX", 11.0f, Colour (0xff9a9aa3), Justification::centredLeft);

        struct FxDef { const char* id; const char* label; const char* on; };
        const FxDef defs[8] = { { "arpeg", "ARPEG", "fxArpegOn" }, { "distort", "DISTORT", "fxDistortOn" },
            { "phaser", "PHASER", "fxPhaserOn" }, { "chorus", "CHORUS", "fxChorusOn" },
            { "eq", "EQ", "fxEqOn" }, { "delay", "DELAY", "fxDelayOn" },
            { "reverb", "REVERB", "fxReverbOn" }, { "compr", "COMPR", "fxComprOn" } };
        for (auto& d : defs)
        {
            auto item = std::make_unique<FxItem>();
            item->id = d.id; item->label = d.label; item->onParam = d.on;
            item->btn.setButtonText (String ("○ ") + d.label);
            addAndMakeVisible (item->btn);
            String id = d.id;
            item->btn.onClick = [this, id] { showPage (id); };
            fxItems.push_back (std::move (item));
        }

        buildFxPages();
        buildNoisePage();
        buildFunilPage();
        buildMenuPage();
        buildConfigPage();
    }

    void buildFxPages()
    {
        {   // ARPEG
            auto& pd = makePage ("arpeg", "ARPEGGIATOR");
            fxOnButton (pd, "fxArpegOn");
            pageCombo (pd, { "Up", "Down", "UpDown", "Random" }, "fxArpegMode");
            pageKnob (pd, "Rate", "fxArpegRate");
            pageKnob (pd, "Gate", "fxArpegGate");
        }
        {   // DISTORTION
            auto& pd = makePage ("distort", "DISTORTION");
            fxOnButton (pd, "fxDistortOn");
            auto& total = pageButton (pd, "TOTAL - whole sound");
            auto& band = pageButton (pd, "BAND - select the range");
            total.onClick = [this, &total, &band]
            { proc.setParam ("fxDistortMode", 0); total.setToggleState (true, dontSendNotification);
              band.setToggleState (false, dontSendNotification); repaint(); };
            band.onClick = [this, &total, &band]
            { proc.setParam ("fxDistortMode", 1); band.setToggleState (true, dontSendNotification);
              total.setToggleState (false, dontSendNotification); repaint(); };
            total.setClickingTogglesState (true); band.setClickingTogglesState (true);
            total.setToggleState ((int) proc.param ("fxDistortMode") == 0, dontSendNotification);
            band.setToggleState ((int) proc.param ("fxDistortMode") == 1, dontSendNotification);
            pageCombo (pd, { "Overdrive", "Hard Clip", "Foldback", "Decimate", "Tube" }, "fxDistortType");
            pd.extra = std::make_unique<DistortGraph> (proc);
            pd.comp.addAndMakeVisible (*pd.extra);
            pageKnob (pd, "Amount", "fxDistortAmount");
            pageKnob (pd, "Drive", "fxDistortDrive");
            pageKnob (pd, "Mix", "fxDistortMix");
        }
        {   // PHASER / CHORUS
            auto& pd = makePage ("phaser", "PHASER");
            fxOnButton (pd, "fxPhaserOn");
            pageKnob (pd, "Rate", "fxPhaserRate");
            pageKnob (pd, "Depth", "fxPhaserDepth");
            pageKnob (pd, "Mix", "fxPhaserMix");
            auto& cd = makePage ("chorus", "CHORUS");
            fxOnButton (cd, "fxChorusOn");
            pageKnob (cd, "Rate", "fxChorusRate");
            pageKnob (cd, "Depth", "fxChorusDepth");
            pageKnob (cd, "Mix", "fxChorusMix");
        }
        {   // EQ
            auto& pd = makePage ("eq", "EQ - PARAMETRIC");
            fxOnButton (pd, "fxEqOn");
            pd.extra = std::make_unique<EqGraph> (proc);
            pd.comp.addAndMakeVisible (*pd.extra);
            auto& add = pageButton (pd, "+ BAND");
            auto& info = pageLabel (pd, "No bands yet - add one:");
            add.onClick = [this, &pd, &info]
            {
                int bands = (int) proc.param ("fxEqBands");
                if (bands < 4)
                {
                    proc.setParam ("fxEqBands", (float) (bands + 1));
                    if (auto* graph = dynamic_cast<EqGraph*> (pd.extra.get())) graph->selected = bands;
                }
                info.setText (String ((int) proc.param ("fxEqBands")) + " band(s) - drag the points",
                              dontSendNotification);
                pd.comp.repaint();
            };
            pageKnob (pd, "Freq", "fxEqFreq1");
            pageKnob (pd, "Gain", "fxEqGain1");
            pageKnob (pd, "Q", "fxEqQ1");
        }
        {   // DELAY
            auto& pd = makePage ("delay", "DELAY");
            fxOnButton (pd, "fxDelayOn");
            pageKnob (pd, "Time", "fxDelayTime");
            pageKnob (pd, "Feedback", "fxDelayFeedback");
            pageKnob (pd, "Pitch", "fxDelayPitch");
            pageKnob (pd, "Mix", "fxDelayMix");
            pageButton (pd, "Ping-Pong", "fxDelayPingPong");
            pageLabel (pd, "Pitch on the repeats (semitones)");
        }
        {   // REVERB
            auto& pd = makePage ("reverb", "REVERB");
            fxOnButton (pd, "fxReverbOn");
            pageLabel (pd, "Type");
            pageCombo (pd, { "-", "Hall", "Room", "Plate", "Spring", "Cathedral", "Shimmer" }, "fxReverbType");
            pageKnob (pd, "Size", "fxReverbSize");
            pageKnob (pd, "Decay", "fxReverbDecay");
            pageKnob (pd, "Damping", "fxReverbDamping");
            pageKnob (pd, "PreDelay", "fxReverbPreDelay");
            pageKnob (pd, "Mix", "fxReverbMix");
        }
        {   // COMPR
            auto& pd = makePage ("compr", "COMPRESSOR");
            fxOnButton (pd, "fxComprOn");
            pageKnob (pd, "Threshold", "fxComprThreshold");
            pageKnob (pd, "Ratio", "fxComprRatio");
            pageKnob (pd, "Attack", "fxComprAttack");
            pageKnob (pd, "Mix", "fxComprMix");
        }
    }

    void buildNoisePage()
    {
        auto& pd = makePage ("noise", "NOISE OSCILLATOR");
        fxOnButton (pd, "noiseOn");
        pageButton (pd, "SOLO", "noiseSolo");
        pageKnob (pd, "Volume", "noiseVolume");
        pageKnob (pd, "Pan", "noisePan");
        pageKnob (pd, "Cutoff", "noiseCutoff");
        pageKnob (pd, "Reso", "noiseReso");
        pageLabel (pd, "Type");
        pageCombo (pd, { "White", "Pink", "Brown" }, "noiseType");
        pageLabel (pd, "Filter");
        pageCombo (pd, { "Lowpass", "Highpass", "Bandpass" }, "noiseFilterType");
        pageLabel (pd, "Output");
        pageCombo (pd, { "Filter A", "Filter B", "Direct", "FX" }, "noiseOutput");
        const char* envIds[4] = { "noiseA", "noiseD", "noiseS", "noiseR" };
        const char* envNames[4] = { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i)
        {
            auto f = std::make_unique<Fader> (envNames[i]);
            f->label.setColour (Label::textColourId, limeDim);
            pd.comp.addAndMakeVisible (*f);
            attachFader (*f, envIds[i]);
            pd.faders.push_back (std::move (f));
        }
    }

    void buildFunilPage()
    {
        auto& pd = makePage ("funil", "FUNIL");
        fxOnButton (pd, "funilOn");
        pageLabel (pd, "link the elements in any order - repeats allowed");
        auto chain = std::make_unique<FunilChain> (proc);
        auto* chainPtr = chain.get();
        pd.extra = std::move (chain);
        pd.comp.addAndMakeVisible (*pd.extra);
        pageLabel (pd, "Add:");
        for (int i = 0; i < 9; ++i)
        {
            auto& b = pageButton (pd, "+ " + FunilChain::elementNames()[i]);
            b.onClick = [chainPtr, i] { chainPtr->addElement (i); };
        }
        pageLabel (pd, "Mod between oscillators:");
        pageCombo (pd, { "FM", "AM", "Ring", "Sync" }, "funilFmMode");
        pageCombo (pd, { "OSC A1", "OSC A2", "OSC B1", "OSC B2" }, "funilFmSource");
        pageLabel (pd, "->");
        pageCombo (pd, { "OSC A1", "OSC A2", "OSC B1", "OSC B2" }, "funilFmTarget");
        pageKnob (pd, "Amount", "funilFmAmount");
        pageLabel (pd, "Click + to choose the insert point - right-click a node to remove it");
    }

    void buildMenuPage()
    {
        auto& pd = makePage ("menu", "MASTER FX");
        auto& loadP = pageButton (pd, "Load Preset");
        auto& saveP = pageButton (pd, "Save Preset");
        auto& loadB = pageButton (pd, "Load Bank");
        auto& saveB = pageButton (pd, "Save Bank");
        auto& init = pageButton (pd, "Init Preset");
        auto& config = pageButton (pd, "Config");
        loadP.onClick = [this] { proc.loadPresetFromSlot(); refreshFxMenu(); showPage ("distort"); };
        saveP.onClick = [this] { proc.savePresetToSlot(); refreshFxMenu(); };
        init.onClick = [this] { proc.initPreset(); refreshFxMenu(); showPage ("distort"); };
        config.onClick = [this] { showPage ("config"); };
        saveB.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> ("Save Bank", File(), "*.xml");
            chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles,
                [this] (const FileChooser& fc)
                {
                    auto dest = fc.getResult();
                    if (dest != File())
                        proc.bankFile (proc.currentBank).copyFileTo (dest.withFileExtension ("xml"));
                });
        };
        loadB.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> ("Load Bank", File(), "*.xml");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                [this] (const FileChooser& fc)
                {
                    auto src = fc.getResult();
                    if (src.existsAsFile())
                    {
                        src.copyFileTo (proc.bankFile (proc.currentBank));
                        proc.loadPresetFromSlot();
                        refreshFxMenu();
                    }
                });
        };
        pageLabel (pd, "Bank 1 - 2 - 3 - 4: presets saved in the slots of the same bank.");
    }

    void buildConfigPage()
    {
        auto& pd = makePage ("config", "CONFIG");
        pageLabel (pd, "Language");
        pageCombo (pd, { "English", "Portugues", "Espanol" }, "cfgLanguage");
        auto& learn = pageButton (pd, "Midi Learn");
        learn.setClickingTogglesState (true);
        learn.onClick = [this, &learn]
        {
            proc.midiLearnArmed = learn.getToggleState();
            learn.setButtonText (learn.getToggleState() ? "Click a knob, then move a CC..." : "Midi Learn");
        };
        pageButton (pd, "Sync", "cfgSync");
        pageLabel (pd, "Bend Range (+/- semitones, max 36)");
        pageKnob (pd, "Bend", "cfgBendRange");
        pageButton (pd, "Mono Legato", "cfgMonoLegato");
        pageLabel (pd, "Legato Mode");
        pageCombo (pd, { "Normal", "Slide" }, "cfgLegatoMode");
        pageKnob (pd, "Portamento", "cfgPortamento");
        pageLabel (pd, "Oversampling");
        pageCombo (pd, { "Off", "2x", "4x" }, "cfgOversampling");
        pageLabel (pd, "UI Size");
        pageCombo (pd, { "100%", "125%", "150%", "200%" }, "cfgUiSize");
        pageLabel (pd, "First launch asks the language, then saves it for next uses.");
    }

    template <typename SetupLabel>
    void buildBottom (SetupLabel& setupLabel)
    {
        const char* titles[6] = { "MOD ENV 1", "MOD ENV 2", "LFO 1", "LFO 2", "MISC 1", "MISC 2" };
        for (int i = 0; i < 6; ++i)
            setupLabel (sectionTitles[i], titles[i], 12.0f, Colour (0xffb9b9c4));
        const StringArray dests { "-", "Cutoff AB", "Reso AB", "Phase A", "Phase B",
                                  "LFO1 Gain", "LFO2 Gain", "Pan", "Pitch" };
        for (int e = 0; e < 2; ++e)
        {
            String n = String (e + 1);
            const char* envNames[4] = { "A", "D", "S", "R" };
            for (int i = 0; i < 4; ++i)
            {
                auto f = std::make_unique<Fader> (envNames[i]);
                addAndMakeVisible (*f);
                attachFader (*f, "modEnv" + n + envNames[i]);
                modEnvFaders[e].push_back (std::move (f));
            }
            for (int d = 1; d <= 2; ++d)
            {
                auto sel = std::make_unique<CycleSelector> (proc, "modEnv" + n + "Dest" + String (d), dests);
                addAndMakeVisible (*sel);
                destSelectors.push_back (std::move (sel));
            }
            setupLabel (lfoWaveLabel[e], "WAVE", 11.0f);
            setupLabel (lfoFreeLabel[e], "FREE", 11.0f);
            lfoWaveSel[e] = std::make_unique<CycleSelector> (proc, "lfo" + n + "Wave",
                                                             StringArray { "Sine", "Triangle", "Square", "Saw" });
            addAndMakeVisible (*lfoWaveSel[e]);
            lfoFreeBtn[e].setButtonText ("");
            lfoFreeBtn[e].setClickingTogglesState (true);
            addAndMakeVisible (lfoFreeBtn[e]);
            lfoFreeAtt[e] = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (
                proc.apvts, "lfo" + n + "Free", lfoFreeBtn[e]);
            for (auto* kn : { "Rate", "Gain", "Offset" })
            {
                auto k = std::make_unique<Knob> (kn);
                addAndMakeVisible (*k);
                attachKnob (*k, "lfo" + n + kn);
                lfoKnobs[e].push_back (std::move (k));
            }
            auto sel = std::make_unique<CycleSelector> (proc, "lfo" + n + "Dest", dests);
            addAndMakeVisible (*sel);
            destSelectors.push_back (std::move (sel));
        }
        const StringArray miscRoutes { "-", "Velocity -> Cutoff AB", "ModWheel -> LFO1 Gain",
            "Amp Env A -> LFO1 Gain", "Velocity -> Reso AB", "ModWheel -> Cutoff AB",
            "Aftertouch -> Cutoff AB", "Velocity -> Pan", "ModWheel -> Pitch" };
        for (int m = 0; m < 2; ++m)
        {
            setupLabel (miscSourceLabel[m], "SOURCE", 10.0f, Colour (0xff9a9aa3), Justification::centredLeft);
            for (int s = 0; s < 3; ++s)
            {
                auto sel = std::make_unique<CycleSelector> (
                    proc, "misc" + String (m + 1) + "Src" + String (s + 1), miscRoutes);
                addAndMakeVisible (*sel);
                miscSelectors.push_back (std::move (sel));
            }
        }
    }

    // geometria das secoes
    Rectangle<int> topBar   { 26, 8, 1088, 34 };
    Rectangle<int> oscRect[2] { { 26, 48, 430, 118 }, { 668, 48, 446, 118 } };
    Rectangle<int> ampRect  { 462, 48, 200, 118 };
    Rectangle<int> filterRect { 26, 172, 300, 124 };
    Rectangle<int> fcRect     { 26, 302, 300, 122 };
    Rectangle<int> ledRect    { 332, 172, 500, 252 };
    Rectangle<int> mixerRect  { 838, 172, 276, 124 };
    Rectangle<int> logoRect   { 838, 302, 276, 122 };
    Rectangle<int> bottomRects[6] { { 26, 430, 166, 128 }, { 198, 430, 166, 128 },
                                    { 370, 430, 166, 128 }, { 542, 430, 166, 128 },
                                    { 714, 430, 194, 128 }, { 914, 430, 200, 128 } };
    Rectangle<int> keysRect   { 26, 564, 1088, 72 };

    void resized() override
    {
        // top bar
        polyLabel.setBounds (topBar.getX() + 78, topBar.getY() + 5, 150, 24);
        voicesLabel.setBounds (topBar.getX() + 232, topBar.getY() + 5, 300, 24);
        int bx = topBar.getX() + 545;
        for (auto* b : { &partA, &partB, &noiseBtn, &funilBtn })
        {
            b->setBounds (bx, topBar.getY() + 6, 92, 22);
            bx += 98;
        }
        // osciladores
        for (int o = 0; o < 2; ++o)
        {
            auto r = oscRect[o].reduced (8, 4);
            auto& ui = oscUI[o];
            ui.title.setBounds (r.removeFromTop (16));
            auto pitchCol = r.removeFromLeft (46);
            ui.pitchLabel.setBounds (pitchCol.removeFromTop (14));
            ui.pitch->setBounds (pitchCol.removeFromTop (24).reduced (4, 1));
            ui.noteLabel.setBounds (pitchCol.removeFromTop (14));
            ui.note->setBounds (pitchCol.removeFromTop (24).reduced (4, 1));
            r.removeFromLeft (6);
            auto knobRow = r.removeFromTop (58);
            int kw = knobRow.getWidth() / 6;
            for (int k = 0; k < 6; ++k)
                ui.knobs[(size_t) k]->setBounds (knobRow.removeFromLeft (kw));
            auto sub = r;
            ui.waveLabel.setBounds (sub.removeFromLeft (42));
            ui.wave->setBounds (sub.removeFromLeft (196).reduced (0, 3));
            auto voicesBox = sub.removeFromLeft (52);
            ui.voices->setBounds (voicesBox.removeFromTop (20).reduced (8, 0));
            ui.voicesText.setBounds (voicesBox);
            auto retrigBox = sub.removeFromLeft (52);
            ui.retrig.setBounds (retrigBox.removeFromTop (16).reduced (10, 2));
            ui.retrigText.setBounds (retrigBox);
            ui.solo.setBounds (sub.reduced (2, 6));
        }
        // amp env
        {
            auto r = ampRect.reduced (8, 4);
            ampTitle.setBounds (r.removeFromTop (16));
            int fw = r.getWidth() / 4;
            for (auto& f : ampFaders) f->setBounds (r.removeFromLeft (fw));
        }
        // filtro
        {
            auto r = filterRect.reduced (8, 4);
            filterTitle.setBounds (r.removeFromTop (16));
            auto row = r.removeFromTop (46);
            inputLabel.setBounds (row.removeFromLeft (52));
            filterInput->setBounds (row.removeFromLeft (70).reduced (2, 4));
            typeLabel.setBounds (row.removeFromLeft (42));
            filterType.setBounds (row.removeFromLeft (86).reduced (2, 3));
            slopeLabel.setBounds (row);
            auto knobRow = r;
            int kw = 76;
            int startX = knobRow.getX() + (knobRow.getWidth() - kw * 2) / 2;
            filterCutoff->setBounds (startX, knobRow.getY(), kw, knobRow.getHeight());
            filterReso->setBounds (startX + kw, knobRow.getY(), kw, knobRow.getHeight());
        }
        {
            auto r = fcRect.reduced (8, 4);
            fcTitle.setBounds (r.removeFromTop (16));
            int kw = r.getWidth() / 4;
            for (auto& k : fcKnobs) k->setBounds (r.removeFromLeft (kw).reduced (2, 8));
        }
        // mixer
        {
            auto r = mixerRect.reduced (8, 4);
            mixerTitle.setBounds (r.removeFromTop (16));
            int fw = 46;
            for (auto& f : mixFaders) f->setBounds (r.removeFromLeft (fw));
            mixPan->setBounds (r.removeFromLeft (58).reduced (2, 10));
            meters.setBounds (r.reduced (4, 4));
        }
        // LED
        layoutLed();
        // bottom
        for (int i = 0; i < 6; ++i)
            sectionTitles[i].setBounds (bottomRects[i].reduced (8, 4).removeFromTop (16));
        int destIdx = 0;
        for (int e = 0; e < 2; ++e)
        {
            auto r = bottomRects[e].reduced (8, 4);
            r.removeFromTop (18);
            auto faderRow = r.removeFromTop (62);
            int fw = faderRow.getWidth() / 4;
            for (auto& f : modEnvFaders[e]) f->setBounds (faderRow.removeFromLeft (fw));
            destSelectors[(size_t) destIdx++]->setBounds (r.removeFromTop (20).reduced (0, 1));
            destSelectors[(size_t) destIdx++]->setBounds (r.removeFromTop (20).reduced (0, 1));
        }
        for (int e = 0; e < 2; ++e)
        {
            auto r = bottomRects[2 + e].reduced (8, 4);
            r.removeFromTop (18);
            auto waveRow = r.removeFromTop (22);
            lfoWaveLabel[e].setBounds (waveRow.removeFromLeft (42));
            lfoWaveSel[e]->setBounds (waveRow.removeFromLeft (62).reduced (0, 1));
            lfoFreeLabel[e].setBounds (waveRow.removeFromLeft (36));
            lfoFreeBtn[e].setBounds (waveRow.reduced (2, 4));
            auto knobRow = r.removeFromTop (56);
            int kw = knobRow.getWidth() / 3;
            for (auto& k : lfoKnobs[e]) k->setBounds (knobRow.removeFromLeft (kw));
            destSelectors[(size_t) destIdx++]->setBounds (r.removeFromTop (20).reduced (0, 1));
        }
        int miscIdx = 0;
        for (int m = 0; m < 2; ++m)
        {
            auto r = bottomRects[4 + m].reduced (8, 4);
            r.removeFromTop (18);
            miscSourceLabel[m].setBounds (r.removeFromTop (14));
            for (int s = 0; s < 3; ++s)
                miscSelectors[(size_t) miscIdx++]->setBounds (r.removeFromTop (24).reduced (0, 2));
        }
        // teclado
        bendLabel.setBounds (keysRect.getX() + 2, keysRect.getY() + 12, 52, 48);
        keyboard.setBounds (keysRect.withTrimmedLeft (56).withTrimmedRight (8).reduced (0, 4));
        // overlay idioma
        languageOverlay.setBounds (getLocalBounds());
        langTitle.setBounds (getWidth() / 2 - 350, getHeight() / 2 - 90, 700, 30);
        for (int i = 0; i < 3; ++i)
            langBtns[i].setBounds (getWidth() / 2 - 240 + i * 170, getHeight() / 2 - 40, 150, 44);
    }

    void layoutLed()
    {
        auto r = ledRect.reduced (10, 8);
        auto bankRow = r.removeFromTop (26);
        for (int i = 0; i < 4; ++i)
            bankBtns[i].setBounds (bankRow.removeFromLeft (34).reduced (2, 1));
        presetPrev.setBounds (bankRow.removeFromLeft (26).reduced (2, 1));
        menuBtn.setBounds (bankRow.removeFromRight (64).reduced (2, 1));
        presetNext.setBounds (bankRow.removeFromRight (26).reduced (2, 1));
        presetLabel.setBounds (bankRow.reduced (2, 1));
        r.removeFromTop (6);
        auto menuCol = r.removeFromLeft (108);
        masterFxLabel.setBounds (menuCol.removeFromTop (16));
        for (auto& fx : fxItems)
            fx->btn.setBounds (menuCol.removeFromTop (23).reduced (0, 1));
        r.removeFromLeft (10);
        for (auto& kv : pageData)
        {
            kv.second->comp.setBounds (r);
            layoutPage (kv.first, *kv.second, r.withPosition (0, 0));
        }
    }

    void layoutPage (const String& id, PageData& pd, Rectangle<int> area)
    {
        pd.title.setBounds (area.removeFromTop (26));
        if (id == "distort")
        {
            auto row = area.removeFromTop (30);
            pd.buttons[0]->setBounds (row.removeFromLeft (52).reduced (1, 3));       // ON/OFF
            pd.buttons[1]->setBounds (row.removeFromLeft (128).reduced (1, 3));      // TOTAL
            pd.buttons[2]->setBounds (row.removeFromLeft (128).reduced (1, 3));      // BAND
            pd.combos[0]->setBounds (row.reduced (1, 3));
            if (pd.extra) pd.extra->setBounds (area.removeFromTop (104).reduced (0, 4));
            auto knobRow = area;
            int kw = knobRow.getWidth() / 3;
            for (auto& k : pd.knobs) k->setBounds (knobRow.removeFromLeft (kw).reduced (6, 2));
        }
        else if (id == "eq")
        {
            auto row = area.removeFromTop (28);
            pd.buttons[0]->setBounds (row.removeFromLeft (52).reduced (1, 3));
            pd.buttons[1]->setBounds (row.removeFromLeft (84).reduced (1, 3));
            pd.labels[0]->setBounds (row);
            if (pd.extra) pd.extra->setBounds (area.removeFromTop (104).reduced (0, 4));
            auto knobRow = area;
            int kw = knobRow.getWidth() / 3;
            for (auto& k : pd.knobs) k->setBounds (knobRow.removeFromLeft (kw).reduced (6, 2));
        }
        else if (id == "noise")
        {
            auto row = area.removeFromTop (28);
            pd.buttons[0]->setBounds (row.removeFromLeft (52).reduced (1, 3));
            pd.buttons[1]->setBounds (row.removeFromLeft (64).reduced (1, 3));
            auto knobRow = area.removeFromTop (64);
            int kw = knobRow.getWidth() / 4;
            for (auto& k : pd.knobs) k->setBounds (knobRow.removeFromLeft (kw).reduced (4, 2));
            auto comboRow = area.removeFromTop (48);
            for (int i = 0; i < 3; ++i)
            {
                auto col = comboRow.removeFromLeft (comboRow.getWidth() / (3 - i));
                pd.labels[(size_t) i]->setBounds (col.removeFromTop (16));
                pd.combos[(size_t) i]->setBounds (col.reduced (2, 2));
            }
            auto faderRow = area;
            int fw = faderRow.getWidth() / 4;
            for (auto& f : pd.faders) f->setBounds (faderRow.removeFromLeft (fw).reduced (8, 2));
        }
        else if (id == "funil")
        {
            auto row = area.removeFromTop (28);
            pd.buttons[0]->setBounds (row.removeFromLeft (52).reduced (1, 3));
            pd.labels[0]->setBounds (row);
            if (pd.extra) pd.extra->setBounds (area.removeFromTop (92));
            auto addRow = area.removeFromTop (30);
            pd.labels[1]->setBounds (addRow.removeFromLeft (36));
            int bw = addRow.getWidth() / 5;
            for (int i = 0; i < 9; ++i)
            {
                if (i == 5) { addRow = area.removeFromTop (30); addRow.removeFromLeft (36); }
                pd.buttons[(size_t) (i + 1)]->setBounds (addRow.removeFromLeft (bw).reduced (1, 3));
            }
            auto modRow = area.removeFromTop (34);
            pd.labels[2]->setBounds (modRow.removeFromLeft (150));
            pd.combos[0]->setBounds (modRow.removeFromLeft (70).reduced (1, 4));
            pd.combos[1]->setBounds (modRow.removeFromLeft (84).reduced (1, 4));
            pd.labels[3]->setBounds (modRow.removeFromLeft (24));
            pd.combos[2]->setBounds (modRow.removeFromLeft (84).reduced (1, 4));
            if (! pd.knobs.empty()) pd.knobs[0]->setBounds (area.removeFromLeft (70));
            pd.labels[4]->setBounds (area);
        }
        else if (id == "menu")
        {
            for (int i = 0; i < 6; ++i)
            {
                auto row = area.removeFromTop (34);
                pd.buttons[(size_t) i]->setBounds (row.removeFromLeft (210).reduced (1, 3));
            }
            pd.labels[0]->setBounds (area.removeFromTop (24));
        }
        else if (id == "config")
        {
            auto row1 = area.removeFromTop (32);
            pd.labels[0]->setBounds (row1.removeFromLeft (80));
            pd.combos[0]->setBounds (row1.removeFromLeft (130).reduced (1, 4));
            pd.buttons[0]->setBounds (row1.removeFromLeft (190).reduced (1, 4));   // midi learn
            pd.buttons[1]->setBounds (row1.removeFromLeft (70).reduced (1, 4));    // sync
            auto row2 = area.removeFromTop (64);
            pd.labels[1]->setBounds (row2.removeFromLeft (190));
            pd.knobs[0]->setBounds (row2.removeFromLeft (64));
            pd.buttons[2]->setBounds (row2.removeFromLeft (110).reduced (1, 14));  // mono legato
            pd.labels[2]->setBounds (row2.removeFromLeft (80));
            pd.combos[1]->setBounds (row2.reduced (1, 16));
            auto row3 = area.removeFromTop (64);
            pd.knobs[1]->setBounds (row3.removeFromLeft (80));
            pd.labels[3]->setBounds (row3.removeFromLeft (100));
            pd.combos[2]->setBounds (row3.removeFromLeft (90).reduced (1, 16));
            pd.labels[4]->setBounds (row3.removeFromLeft (70));
            pd.combos[3]->setBounds (row3.reduced (1, 16));
            pd.labels[5]->setBounds (area.removeFromTop (24));
        }
        else
        {
            // paginas genericas de FX: ON/OFF + combo opcional + knobs
            auto row = area.removeFromTop (30);
            if (! pd.buttons.empty()) pd.buttons[0]->setBounds (row.removeFromLeft (52).reduced (1, 3));
            for (size_t i = 1; i < pd.buttons.size(); ++i)
                pd.buttons[i]->setBounds (row.removeFromLeft (100).reduced (1, 3));
            for (auto& c : pd.combos)
                c->setBounds (row.removeFromLeft (140).reduced (1, 3));
            for (auto& l : pd.labels)
                l->setBounds (area.removeFromTop (20));
            auto knobRow = area;
            if (! pd.knobs.empty())
            {
                int kw = knobRow.getWidth() / (int) pd.knobs.size();
                for (auto& k : pd.knobs) k->setBounds (knobRow.removeFromLeft (kw).reduced (6, 8));
            }
        }
    }

    void drawSection (Graphics& g, Rectangle<int> r)
    {
        auto rf = r.toFloat();
        ColourGradient grad (Colour (0xff3d3d46), rf.getX(), rf.getY(),
                             Colour (0xff1d1d23), rf.getX(), rf.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (rf, 7.0f);
        g.setColour (Colour (0xff101014));
        g.drawRoundedRectangle (rf, 7.0f, 1.0f);
        g.setColour (Colour (0x14ffffff));
        for (float x = rf.getX() + 3; x < rf.getRight() - 2; x += 3.0f)
            g.drawVerticalLine ((int) x, rf.getY() + 2, rf.getBottom() - 2);
        // parafusos
        for (auto corner : { rf.getTopLeft(), rf.getTopRight() })
        {
            auto c = corner + Point<float> (corner.x == rf.getX() ? 9.0f : -9.0f, 9.0f);
            g.setColour (Colour (0xff8a8a94));
            g.fillEllipse (c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);
            g.setColour (Colour (0xff222228));
            g.drawLine (c.x - 3, c.y + 3, c.x + 3, c.y - 3, 1.4f);
        }
    }

    void paint (Graphics& g) override
    {
        // fundo grafite + laterais de madeira
        g.fillAll (Colour (0xff26262c));
        for (int side = 0; side < 2; ++side)
        {
            float x = side == 0 ? 0.0f : getWidth() - 21.0f;
            ColourGradient wood (Colour (0xff7a4a22), x, 0, Colour (0xffc08a4a), x + 21.0f, 0, false);
            g.setGradientFill (wood);
            g.fillRect (x, 0.0f, 21.0f, (float) getHeight());
            g.setColour (Colour (0x33000000));
            for (float y = 0; y < getHeight(); y += 7.0f)
                g.drawHorizontalLine ((int) y, x, x + 21.0f);
        }
        // top bar
        drawSection (g, topBar);
        if (markImg.isValid())
            g.drawImage (markImg, topBar.getX() + 10, topBar.getY() + 6, 58, 22,
                         0, 0, markImg.getWidth(), markImg.getHeight());
        // secoes
        drawSection (g, oscRect[0]); drawSection (g, oscRect[1]);
        drawSection (g, ampRect);
        drawSection (g, filterRect); drawSection (g, fcRect);
        drawSection (g, mixerRect);
        for (auto& r : bottomRects) drawSection (g, r);
        // LED
        {
            auto rf = ledRect.toFloat();
            g.setColour (Colour (0xff2c2c33));
            g.fillRoundedRectangle (rf, 12.0f);
            ColourGradient ledGrad (Colour (0xff111c0b), rf.getCentreX(), rf.getCentreY(),
                                    Colour (0xff070e05), rf.getRight(), rf.getBottom(), true);
            g.setGradientFill (ledGrad);
            g.fillRoundedRectangle (rf.reduced (3.0f), 10.0f);
        }
        // quadro do nome
        {
            auto rf = logoRect.toFloat();
            ColourGradient grad (Colour (0xff24242b), rf.getX(), rf.getY(),
                                 Colour (0xff16161b), rf.getX(), rf.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (rf, 8.0f);
            g.setColour (Colour (0xff3a3a44));
            g.drawRoundedRectangle (rf, 8.0f, 2.0f);
            if (nameImg.isValid())
            {
                int w = logoRect.getWidth() - 28;
                int h = w * nameImg.getHeight() / jmax (1, nameImg.getWidth());
                g.drawImage (nameImg, logoRect.getX() + 14, logoRect.getY() + 16, w, h,
                             0, 0, nameImg.getWidth(), nameImg.getHeight());
                int sloganY = logoRect.getY() + 22 + h;
                g.setFont (Font (FontOptions (15.0f, Font::bold)));
                auto slogan = "Make your sound. ";
                int sw = (int) TextLayout::getStringWidth (g.getCurrentFont(), slogan);
                int bw = (int) TextLayout::getStringWidth (g.getCurrentFont(), "Better.");
                int sx = logoRect.getCentreX() - (sw + bw) / 2;
                g.setColour (Colour (0xffc9c9d1));
                g.drawText (slogan, sx, sloganY, sw + 4, 20, Justification::centredLeft);
                g.setColour (lime);
                g.drawText ("Better.", sx + sw, sloganY, bw + 4, 20, Justification::centredLeft);
            }
        }
        // fundo do teclado
        g.setColour (Colour (0xff0c0c0f));
        g.fillRoundedRectangle (keysRect.toFloat(), 8.0f);
        if (languageOverlay.isVisible())
        {
            g.setColour (Colours::black.withAlpha (0.82f));
            g.fillRect (getLocalBounds());
        }
    }
};

LowForgeEditor::LowForgeEditor (LowForgeProcessor& p)
    : AudioProcessorEditor (&p), proc (p), impl (std::make_unique<Impl> (p))
{
    addAndMakeVisible (*impl);
    impl->addMouseListener (static_cast<juce::MouseListener*> (static_cast<juce::Component*> (this)), true);
    setResizable (true, true);
    setResizeLimits (760, 430, 2280, 1288);
    float scale = 1.0f + (float) (int) proc.param ("cfgUiSize") * 0.25f;
    setSize ((int) (1140 * scale), (int) (644 * scale));
    startTimerHz (24);
}

LowForgeEditor::~LowForgeEditor() { stopTimer(); }

void LowForgeEditor::resized()
{
    float scale = jmin (getWidth() / 1140.0f, getHeight() / 644.0f);
    impl->setTransform (AffineTransform::scale (scale));
    impl->setBounds (0, 0, 1140, 644);
}

void LowForgeEditor::paint (Graphics& g) { g.fillAll (Colour (0xff1e1e24)); }

void LowForgeEditor::timerCallback()
{
    impl->meters.repaint();
    impl->voicesLabel.setText (String (proc.activeVoices.load()) + " / 64  Voices    PART SELECT",
                               dontSendNotification);
    impl->refreshFxMenu();
}

void LowForgeEditor::mouseDown (const MouseEvent& e)
{
    if (! proc.midiLearnArmed.load()) return;
    auto* comp = e.eventComponent;
    while (comp != nullptr)
    {
        if (comp->getComponentID().isNotEmpty())
        {
            proc.midiLearnTarget = comp->getComponentID();
            return;
        }
        comp = comp->getParentComponent();
    }
}
