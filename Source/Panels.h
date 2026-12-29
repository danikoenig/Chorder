#pragma once
#include "PluginProcessor.h"
#include "Colours.h"

inline juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }
inline void setParam (ChorderProcessor& p, const juce::String& id, float v)
{
    auto* a = p.apvts.getParameter (id);
    a->beginChangeGesture(); a->setValueNotifyingHost (a->convertTo0to1 (v)); a->endChangeGesture();
}
inline int getParam (ChorderProcessor& p, const juce::String& id) { return (int) std::lround (p.apvts.getRawParameterValue (id)->load()); }

// Die 18 Akkordtypen als Tasten
class ChordGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChordGrid (ChorderProcessor& p) : proc (p) {}
    void refresh()
    {
        const int sel = getParam (proc, ParamIDs::type);
        if (sel != selected) { selected = sel; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        for (int i = 0; i < chd::kTypes; ++i)
        {
            auto r = cell (i);
            const bool on = i == selected;
            g.setColour (on ? accent : (i == hover ? cardBorder : inset));
            g.fillRoundedRectangle (r, 7.0f);
            g.setColour (on ? accent : cardBorder.brighter (0.15f));
            g.drawRoundedRectangle (r, 7.0f, 1.0f);
            g.setColour (on ? bgBottom : text);
            g.setFont (bold (12.0f));
            g.drawText (chd::type (i).name, r, juce::Justification::centred);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = at (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override   { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = at (e.position);
        if (i >= 0) { setParam (proc, ParamIDs::type, (float) i); refresh(); }
    }
private:
    juce::Rectangle<float> cell (int i) const
    {
        const int cols = 6, rows = 3;
        const float gap = 6.0f, w = ((float) getWidth() - gap * (float) (cols - 1)) / (float) cols, h = ((float) getHeight() - gap * (float) (rows - 1)) / (float) rows;
        return juce::Rectangle<float> ((float) (i % cols) * (w + gap), (float) (i / cols) * (h + gap), w, h).reduced (0.5f);
    }
    int at (juce::Point<float> p) const { for (int i = 0; i < chd::kTypes; ++i) if (cell (i).contains (p)) return i; return -1; }
    ChorderProcessor& proc;
    int selected = -1, hover = -1;
};

// Tonart: Grundton mit Pfeilen und die zwoelf Toene als Punkte in Klaviatur-Anordnung
class KeyDots : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit KeyDots (ChorderProcessor& p) : proc (p) {}
    void refresh()
    {
        const auto s = proc.settings().shape;
        const auto c = proc.lastChord();
        const int now = proc.viewKey.load() >= 0 && c.n > 0 ? c.root % 12 : -1;
        if (s.mask != mask || s.keyRoot != root || (int) s.key != mode || now != playing) { mask = s.mask; root = s.keyRoot; mode = s.key; playing = now; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        const float a = mode == 0 ? 0.35f : 1.0f;
        for (int pc = 0; pc < 12; ++pc)
        {
            const bool on = ((mask >> chd::mod12 (pc - root)) & 1) != 0;
            auto r = dot (pc);
            if (pc == hover) { g.setColour (text.withAlpha (0.12f)); g.fillEllipse (r.expanded (5.0f)); }
            g.setColour (on ? octCol.withAlpha (a) : knobTrack.brighter (0.15f));
            g.fillEllipse (r);
            if (pc == root) { g.setColour (accent.withAlpha (a)); g.drawEllipse (r.expanded (3.5f), 2.5f); }
            if (pc == playing) { g.setColour (text); g.fillEllipse (r.reduced (r.getWidth() * 0.3f)); }
            g.setColour (on ? text.withAlpha (a) : textDim.withAlpha (0.7f));
            g.setFont (bold (10.0f));
            const bool black = isBlack (pc);
            g.drawText (chd::pcName (pc), r.withSizeKeepingCentre (30.0f, 12.0f).translated (0.0f, black ? -20.0f : 22.0f), juce::Justification::centred);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const int h = at (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override   { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int pc = at (e.position);
        if (pc < 0) return;
        if (e.mods.isPopupMenu()) setParam (proc, ParamIDs::keyRoot, (float) pc);
        else if (pc != root) proc.toggleScaleNote (chd::mod12 (pc - root));   // der Grundton bleibt immer an
        refresh();
    }
private:
    static bool isBlack (int pc) { return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    juce::Rectangle<float> dot (int pc) const
    {
        static const float x[12] { 0, 0.5f, 1, 1.5f, 2, 3, 3.5f, 4, 4.5f, 5, 5.5f, 6 };
        const float step = (float) getWidth() / 7.0f, d = isBlack (pc) ? 16.0f : 21.0f;
        return juce::Rectangle<float> (d, d).withCentre ({ step * (x[pc] + 0.5f), isBlack (pc) ? 27.0f : 62.0f });
    }
    int at (juce::Point<float> p) const { for (int i = 0; i < 12; ++i) if (dot (i).expanded (6.0f).contains (p)) return i; return -1; }
    ChorderProcessor& proc;
    int mask = -1, root = -1, mode = -1, hover = -1, playing = -1;
};

// Tastatur: gespielte Taste orange, klingende Akkordtoene tuerkis; mit der Maus spielbar
class Keys : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int lo = 24, hi = 108;   // C0 .. C7
    explicit Keys (ChorderProcessor& p) : proc (p) {}
    ~Keys() override { proc.uiNote.store (-1); }
    void refresh()
    {
        bool ch = false;
        for (int i = lo; i <= hi; ++i) { const bool v = proc.viewSounding[(size_t) i].load(); ch |= v != snd[(size_t) i]; snd[(size_t) i] = v; }
        const int k = proc.viewKey.load(); ch |= k != key; key = k;
        if (ch) repaint();
    }
    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        for (int pass = 0; pass < 2; ++pass)
            for (int n = lo; n <= hi; ++n)
            {
                const bool black = isBlack (n);
                if (black != (pass == 1)) continue;
                auto r = rect (n);
                const bool on = snd[(size_t) n];
                g.setColour (on ? octCol : (black ? juce::Colour (0xff16171b) : juce::Colour (0xffc9ccd2)));
                g.fillRoundedRectangle (r, 2.0f);
                if (black) { g.setColour (juce::Colours::black); g.drawRoundedRectangle (r, 2.0f, 1.0f); }
                if (n == key)
                {
                    g.setColour (accent);
                    g.fillRoundedRectangle (r.removeFromBottom (black ? 9.0f : 11.0f).reduced (1.0f), 2.0f);
                }
                else if (! black && n % 12 == 0)
                {
                    g.setColour (juce::Colour (0xff5b606a)); g.setFont (juce::FontOptions (8.5f));
                    g.drawText (noteName (n), r.removeFromBottom (12.0f), juce::Justification::centred);
                }
            }
    }
    void mouseDown (const juce::MouseEvent& e) override { proc.uiNote.store (at (e.position)); }
    void mouseDrag (const juce::MouseEvent& e) override { proc.uiNote.store (at (e.position)); }
    void mouseUp (const juce::MouseEvent&) override     { proc.uiNote.store (-1); }
private:
    static bool isBlack (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
    static int whites (int n) { static const int w[12] { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 }; return (n / 12) * 7 + w[n % 12]; }
    juce::Rectangle<float> rect (int n) const
    {
        const float w = (float) getWidth() / (float) (whites (hi) - whites (lo) + 1);
        const float x = (float) (whites (n) - whites (lo)) * w;
        if (isBlack (n)) return { x - w * 0.3f, 0.0f, w * 0.6f, (float) getHeight() * 0.6f };
        return { x + 0.5f, 0.0f, w - 1.0f, (float) getHeight() };
    }
    int at (juce::Point<float> p) const
    {
        for (int pass = 0; pass < 2; ++pass) for (int n = lo; n <= hi; ++n) if (isBlack (n) == (pass == 0) && rect (n).contains (p)) return n;
        return -1;
    }
    ChorderProcessor& proc;
    std::array<bool, 128> snd {}; int key = -1;
};

// Velocity-Abweichung: Mitte = gespielte Velocity, linker Griff = nach unten, rechter Griff = nach oben
class VelRange : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit VelRange (ChorderProcessor& p) :
        aDown (*p.apvts.getParameter (ParamIDs::velDown), [this] (float v) { down = juce::roundToInt (v); repaint(); }),
        aUp   (*p.apvts.getParameter (ParamIDs::velUp),   [this] (float v) { up = juce::roundToInt (v); repaint(); })
    { aDown.sendInitialUpdate(); aUp.sendInitialUpdate(); }

    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        const float a = isEnabled() ? 1.0f : 0.35f, y = (float) getHeight() * 0.5f, x1 = xOf (-down), x2 = xOf (up);
        g.setColour (knobTrack);
        g.fillRoundedRectangle (xOf (-kMax), y - 3.0f, xOf (kMax) - xOf (-kMax), 6.0f, 3.0f);
        g.setColour (slideCol.withAlpha (a));
        g.fillRect (x1, y - 3.0f, x2 - x1, 6.0f);
        g.setColour (accent.withAlpha (a));                       // gespielte Velocity
        g.fillRoundedRectangle (xOf (0) - 1.0f, y - 10.0f, 2.0f, 20.0f, 1.0f);
        for (int k = 0; k < 2; ++k)                               // Griffe stehen aussen, so bleiben beide auch bei 0 greifbar
        {
            g.setColour ((drag == k + 1 ? slideCol : text).withAlpha (a));
            g.fillRoundedRectangle (k == 0 ? x1 - kHandle - 1.0f : x2 + 1.0f, y - 9.0f, kHandle, 18.0f, 3.0f);
        }
        g.setFont (bold (12.0f)); g.setColour (text.withAlpha (a));
        g.drawText (down > 0 ? "-" + juce::String (down) : "0", 0, 0, (int) kText, getHeight(), juce::Justification::centred);
        g.drawText (up > 0 ? "+" + juce::String (up) : "0", getWidth() - (int) kText, 0, (int) kText, getHeight(), juce::Justification::centred);
    }
    void enablementChanged() override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = std::abs (e.position.x - xOf (-down) + kHandle * 0.5f) <= std::abs (e.position.x - xOf (up) - kHandle * 0.5f) ? 1 : 2;
        start = drag == 1 ? down : up; startX = e.position.x;
        (drag == 1 ? aDown : aUp).beginGesture();
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag == 0) return;
        const float units = (e.position.x - startX) / (xOf (kMax) - xOf (0)) * (float) kMax * (e.mods.isShiftDown() ? 0.25f : 1.0f);
        (drag == 1 ? aDown : aUp).setValueAsPartOfGesture ((float) juce::jlimit (0, kMax, start + juce::roundToInt (drag == 1 ? -units : units)));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (drag != 0) (drag == 1 ? aDown : aUp).endGesture();
        drag = 0; repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override { aDown.setValueAsCompleteGesture (2.0f); aUp.setValueAsCompleteGesture (5.0f); }
private:
    static constexpr int kMax = 40;
    static constexpr float kHandle = 9.0f, kText = 34.0f;
    float xOf (int v) const { const float l = kText + kHandle + 1.0f; return l + ((float) getWidth() - 2.0f * l) * (float) (v + kMax) / (float) (2 * kMax); }
    int down = 2, up = 5, drag = 0, start = 0; float startX = 0.0f;
    juce::ParameterAttachment aDown, aUp;
};

// Ziehfeld fuer MIDI-Files (wie bei Grinder)
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragTile (ChorderProcessor& p, bool progression, juce::String title, juce::Colour c) : proc (p), whole (progression), name (std::move (title)), colour (c)
    { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        const float a = isEnabled() ? 1.0f : 0.35f;
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (hover && isEnabled() ? colour.withAlpha (0.22f) : inset);
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (hover && isEnabled() ? colour : cardBorder.brighter (0.2f));
        g.drawRoundedRectangle (r, 7.0f, 1.0f);
        auto ic = r.withSizeKeepingCentre (30.0f, 18.0f).withY (r.getCentreY() - 28.0f);
        g.setColour (colour.withAlpha (a));
        for (int c = 0; c < (whole ? 3 : 1); ++c)
            for (int k = 0; k < 3; ++k)
                g.fillRoundedRectangle (ic.getX() + (whole ? (float) c * 10.0f : 5.0f), ic.getY() + (float) k * 6.0f + (whole ? (float) (c % 2) * 2.0f : 0.0f), whole ? 8.0f : 20.0f, 3.5f, 1.0f);
        g.setColour (text.withAlpha (a)); g.setFont (bold (10.5f));
        g.drawText (name, r.withTop (r.getCentreY() - 4.0f).withHeight (14.0f), juce::Justification::centred);
        g.setColour (textDim.withAlpha (a)); g.setFont (bold (8.5f));
        g.drawText ("DRAG .MID", r.withTop (r.getCentreY() + 11.0f).withHeight (12.0f), juce::Justification::centred);
    }
    void enablementChanged() override { repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override  { started = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (started || ! isEnabled() || e.getDistanceFromDragStart() < 4) return;
        started = true;
        const auto f = proc.writeMidiFile (whole);
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
    }
private:
    ChorderProcessor& proc; bool whole; juce::String name; juce::Colour colour; bool hover = false, started = false;
};
