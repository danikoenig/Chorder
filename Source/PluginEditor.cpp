#include "PluginEditor.h"

using namespace ChColours;

namespace
{
    constexpr int W = 1200, H = 675, margin = 14, headerH = 50, gap = 10;   // 16:9
    const juce::Colour chordCol = accent, keyCol = octCol, voiceCol = slideCol, playCol = accCol;

    void drawCard (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour c)
    {
        auto f = r.toFloat();
        g.setColour (card);        g.fillRoundedRectangle (f, 10.0f);
        g.setColour (cardBorder);  g.drawRoundedRectangle (f.reduced (0.5f), 10.0f, 1.0f);
        g.setColour (c);           g.fillRoundedRectangle (f.getX() + 12.0f, f.getY() + 13.0f, 3.0f, 11.0f, 1.5f);
        g.setColour (text);        g.setFont (bold (11.5f));
        g.drawText (title, r.getX() + 21, r.getY() + 8, 200, 20, juce::Justification::centredLeft);
    }
    void smallLabel (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j = juce::Justification::centredLeft)
    {
        g.setColour (textDim); g.setFont (bold (9.5f)); g.drawText (t, r, j);
    }
    void insetBox (juce::Graphics& g, juce::Rectangle<int> r)
    {
        g.setColour (inset);      g.fillRoundedRectangle (r.toFloat(), 7.0f);
        g.setColour (cardBorder); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 7.0f, 1.0f);
    }
}

std::unique_ptr<ChoiceSwitch> ChorderEditor::makeSwitch (const juce::String& id, juce::StringArray labels, juce::Colour c, const juce::String& tip)
{
    auto s = std::make_unique<ChoiceSwitch> (*processor.apvts.getParameter (id), std::move (labels), c);
    s->setTooltip (tip);
    addAndMakeVisible (*s);
    return s;
}

ChorderEditor::ChorderEditor (ChorderProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    auto& a = p.apvts;
    namespace ID = ParamIDs;

    auto button = [this] (juce::TextButton& b, const juce::String& tip, std::function<void()> f) { b.setTooltip (tip); b.onClick = std::move (f); addAndMakeVisible (b); };
    button (initButton, "INIT: set every control back to its default and clear the chord list", [this] { processor.initAll(); });
    button (panicButton, "PANIC: silence all notes", [this] { processor.panic(); });
    panicButton.getProperties().set ("fill", muteCol.toString());
    button (clearButton, "Clear the list of played chords", [this] { processor.clearHistory(); });

    onButton.getProperties().set ("style", "labelled");
    onButton.getProperties().set ("accent", accent.toString());
    onButton.setTooltip ("On: every key plays a chord. Off: your notes pass through unchanged");
    addAndMakeVisible (onButton);
    onAtt = std::make_unique<ButtonAtt> (a, ID::on, onButton);
    keyButton.getProperties().set ("accent", keyCol.toString());
    keyButton.setTooltip ("Off: the chord stays exactly as chosen. On: wrong notes move to the right place in the scale");
    addAndMakeVisible (keyButton);
    keyAtt = std::make_unique<ButtonAtt> (a, ID::key, keyButton);
    velButton.getProperties().set ("accent", voiceCol.toString());
    velButton.setTooltip ("Random velocity. On: every note differs a little from the velocity you play. Off: all notes get the velocity you play");
    addAndMakeVisible (velButton);
    velAtt = std::make_unique<ButtonAtt> (a, ID::velRnd, velButton);
    velRange.setTooltip ("How far each note may differ from the velocity you play (orange line): left handle = softer, right handle = louder. "
                         "Shift = fine, double-click = -2 / +5");
    addAndMakeVisible (velRange);

    grid.setTooltip ("Chord type: every key plays this chord. Change it while you hold a key and the chord changes with it");
    dots.setTooltip ("The notes of the scale. Click a dot to add or remove a note and make your own scale, right-click = new root");
    keys.setTooltip ("Orange = the key you play, turquoise = the notes that go to your synth. Click to play");
    chordTile.setTooltip ("Drag the last chord onto a track as a MIDI file, with the current strum or arp");
    progTile.setTooltip ("Drag all chords of the list onto a track as one MIDI file, with the current strum or arp");
    for (juce::Component* c : { (juce::Component*) &grid, (juce::Component*) &dots, (juce::Component*) &keys, (juce::Component*) &chordTile, (juce::Component*) &progTile })
        addAndMakeVisible (c);

    invSw   = makeSwitch (ID::inv, { "ROOT", "1ST", "2ND", "3RD" }, voiceCol, "Inversion: which chord note is at the bottom");
    voiceSw = makeSwitch (ID::voicing, { "CLOSED", "OPEN", "DROP 2", "WIDE" }, voiceCol, "Voicing: how far the notes are spread");
    bassSw  = makeSwitch (ID::bass, { "OFF", "-1 OCT", "-2 OCT" }, voiceCol, "Adds the root one or two octaves lower");
    playSw  = makeSwitch (ID::play, { "CHORD", "STRUM", "ARP" }, playCol, "CHORD: all notes at once. STRUM: one after the other. ARP: arpeggio in DAW tempo");
    dirSw   = makeSwitch (ID::strumDir, { "UP", "DOWN", "ALT" }, playCol, "Strum direction. ALT changes with every chord");
    patSw   = makeSwitch (ID::arpPat, { "UP", "DOWN", "UP-DN", "RND" }, playCol, "Arp pattern");
    barsSw  = makeSwitch (ID::bars, { "1/2", "1", "2" }, chordCol, "Bars per chord in the MIDI file");

    auto combo = [this] (juce::ComboBox& b, const juce::StringArray& items, juce::Colour c, const juce::String& tip)
    {
        b.addItemList (items, 1); b.getProperties().set ("accent", c.toString()); b.setTooltip (tip); addAndMakeVisible (b);
    };
    combo (rootBox, a.getParameter (ID::keyRoot)->getAllValueStrings(), keyCol, "Root note of the key");
    combo (scaleBox, a.getParameter (ID::scale)->getAllValueStrings(), keyCol, "Scale of the key");
    combo (rateBox, a.getParameter (ID::arpRate)->getAllValueStrings(), playCol, "Arp speed, synced to the DAW tempo");
    rootAtt  = std::make_unique<ComboAtt> (a, ID::keyRoot, rootBox);
    scaleAtt = std::make_unique<ComboAtt> (a, ID::scale, scaleBox);
    rateAtt  = std::make_unique<ComboAtt> (a, ID::arpRate, rateBox);

    kStrum.setup (*this, a, ID::strum, "Time", playCol);    kStrum.slider.setTooltip ("Time between two notes of the strum");
    kGate.setup (*this, a, ID::arpGate, "Gate", playCol);   kGate.slider.setTooltip ("Length of the arp notes");
    kOct.setup (*this, a, ID::arpOct, "Octaves", playCol);  kOct.slider.setTooltip ("Range of the arp");

    setResizable (true, true);
    setResizeLimits (W * 6 / 10, H * 6 / 10, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (W, H);
    timerCallback();
    startTimerHz (30);
}

ChorderEditor::~ChorderEditor() { stopTimer(); setLookAndFeel (nullptr); }

void ChorderEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale (scale));
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) H, false));
    g.fillAll();

    // Kopfzeile wie bei den anderen Plugins; Logo: gestapelte Akkordtoene
    {
        const juce::Colour cs[] { accent, octCol, slideCol };
        for (int i = 0; i < 3; ++i) { g.setColour (cs[i]); g.fillRoundedRectangle (15.0f + (float) i * 3.0f, 30.0f - (float) i * 8.0f, 18.0f, 5.0f, 1.5f); }
        g.setColour (text); g.setFont (bold (19.0f));
        g.drawText (CHORDER_INSTRUMENT ? "CHORDER INSTRUMENT" : "CHORDER", 48, 10, 300, 22, juce::Justification::centredLeft);
        g.setColour (textDim); g.setFont (juce::FontOptions (11.0f));
        g.drawText (juce::String::fromUTF8 ("by Dani Koenig  \xc2\xb7  v") + JucePlugin_VersionString, 48, 30, 220, 14, juce::Justification::centredLeft);
    }

    drawCard (g, cardChord, "CHORD", chordCol);
    drawCard (g, cardKey, "KEY", keyCol);
    drawCard (g, cardVoicing, "VOICING", voiceCol);
    drawCard (g, cardPlay, "PLAY", playCol);
    drawCard (g, cardOut, "OUTPUT", chordCol);

    smallLabel (g, "INVERSION", lInv); smallLabel (g, "SPREAD", lVoice); smallLabel (g, "BASS NOTE", lBass); smallLabel (g, "RND VELOCITY", lVel);
    smallLabel (g, "BARS PER CHORD", lBars);
    if (shownPlay == chd::kStrum) smallLabel (g, "DIRECTION", lA);
    if (shownPlay == chd::kArp) { smallLabel (g, "RATE", lA); smallLabel (g, "PATTERN", lB); }
    if (shownPlay == chd::kChord)
    {
        g.setColour (textDim); g.setFont (juce::FontOptions (12.0f));
        g.drawText ("All notes at once. Choose STRUM or ARP to spread them in time.", cardPlay.reduced (14, 0).withTrimmedTop (70), juce::Justification::centred);
    }

    g.setColour (textDim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (shownKey == 1 ? "Wrong notes move into the key" : "Off: the chord stays fixed on every key", cardKey.getX() + 130, cardKey.getY() + 8, cardKey.getWidth() - 144, 20, juce::Justification::centredRight);

    // Akkordname gross, daneben die Liste der gespielten Akkorde
    const auto hist = processor.history();
    insetBox (g, nameBox);
    if (hist.empty())
    {
        g.setColour (textDim); g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Play a key", nameBox, juce::Justification::centred);
    }
    else
    {
        const auto& c = hist.back();
        auto r = nameBox.reduced (10, 6);
        juce::StringArray ns; for (int i = 0; i < c.n; ++i) ns.add (noteName (c.note[(size_t) i]));
        g.setColour (textDim); g.setFont (juce::FontOptions (11.5f));
        g.drawText (ns.joinIntoString ("  "), r.removeFromBottom (18), juce::Justification::centred);
        g.setColour (shownHeld ? accent : text); g.setFont (bold (30.0f));
        g.drawFittedText (chd::chordName (c), r, juce::Justification::centred, 1, 0.5f);
    }
    const int cw = (chips.getWidth() - 6 * (ChorderProcessor::kHistory - 1)) / ChorderProcessor::kHistory;
    for (int i = 0; i < ChorderProcessor::kHistory; ++i)
    {
        juce::Rectangle<int> r (chips.getX() + i * (cw + 6), chips.getY(), cw, chips.getHeight());
        const bool has = i < (int) hist.size(), last = i == (int) hist.size() - 1;
        g.setColour (inset); g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (last ? accent : cardBorder.withAlpha (has ? 1.0f : 0.6f)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
        g.setColour (has ? text : textDim.withAlpha (0.4f)); g.setFont (bold (12.5f));
        g.drawFittedText (has ? juce::String (chd::chordName (hist[(size_t) i])) : juce::String (i + 1), r.reduced (4, 2), juce::Justification::centred, 1, 0.6f);
    }
}

void ChorderEditor::resized()
{
    frameOverlay.attach (*this, (float) W);
    scale = juce::jmax (0.3f, (float) getWidth() / (float) W);
    auto r = juce::Rectangle<int> (0, 0, W, H).reduced (margin, 0).withTrimmedBottom (margin);
    auto head = r.removeFromTop (headerH);
    initButton.setBounds (head.removeFromRight (84).withSizeKeepingCentre (84, 30));   head.removeFromRight (8);
    panicButton.setBounds (head.removeFromRight (84).withSizeKeepingCentre (84, 30));  head.removeFromRight (8);
    onButton.setBounds (head.removeFromRight (122).withSizeKeepingCentre (122, 30));

    auto row1 = r.removeFromTop (202); r.removeFromTop (gap);
    auto row2 = r.removeFromTop (138); r.removeFromTop (gap);
    cardOut = r;
    cardKey = row1.removeFromRight (560); row1.removeFromRight (gap); cardChord = row1;
    cardPlay = row2.removeFromRight (560); row2.removeFromRight (gap); cardVoicing = row2;

    grid.setBounds (cardChord.reduced (12, 0).withTrimmedTop (36).withTrimmedBottom (12));

    {   // KEY: An/Aus, Grundton, Skala; darunter die Toene
        keyButton.setBounds (cardKey.getX() + 60, cardKey.getY() + 6, 62, 24);
        auto c = cardKey.reduced (12, 0).withTrimmedTop (40).withTrimmedBottom (12);
        auto top = c.removeFromTop (32);
        rootBox.setBounds (top.removeFromLeft (120)); top.removeFromLeft (10);
        scaleBox.setBounds (top);
        c.removeFromTop (14);
        dots.setBounds (c.withSizeKeepingCentre (500, c.getHeight()));
    }
    {   // VOICING
        auto c = cardVoicing.reduced (12, 0).withTrimmedTop (32);
        const int w = (c.getWidth() - 24) / 3;
        auto col = [&] (juce::Rectangle<int>& l, juce::Component& sw) { auto x = c.removeFromLeft (w); c.removeFromLeft (12); l = x.removeFromTop (18); sw.setBounds (x.removeFromTop (32)); };
        col (lInv, *invSw); col (lVoice, *voiceSw); col (lBass, *bassSw);
        auto v = cardVoicing.reduced (12, 0).withTrimmedTop (94).withHeight (30);
        lVel = v.removeFromLeft (84); velButton.setBounds (v.removeFromLeft (62).withSizeKeepingCentre (62, 24)); v.removeFromLeft (10);
        velRange.setBounds (v);
    }
    {   // PLAY
        playSw->setBounds (cardPlay.getX() + 90, cardPlay.getY() + 6, 240, 28);
        auto c = cardPlay.reduced (12, 0).withTrimmedTop (46).withTrimmedBottom (8);
        auto knobs = c.removeFromRight (180);
        kStrum.setBounds (juce::Rectangle<int> (cardPlay.getX() + 212, knobs.getY(), 90, knobs.getHeight()));
        Knob::layoutRow (knobs, { &kGate, &kOct });
        auto l = c.removeFromLeft (120); c.removeFromLeft (14);
        lA = l.removeFromTop (18);
        rateBox.setBounds (l.removeFromTop (32));
        dirSw->setBounds (rateBox.getBounds().withWidth (180));
        c.setWidth (200);
        lB = c.removeFromTop (18);
        patSw->setBounds (c.removeFromTop (32));
    }
    {   // OUTPUT
        auto c = cardOut.reduced (12, 0).withTrimmedTop (36).withTrimmedBottom (12);
        clearButton.setBounds (cardOut.getRight() - 12 - 70, cardOut.getY() + 6, 70, 24);
        auto k = c.removeFromBottom (84); c.removeFromBottom (10);
        keys.setBounds (k);
        progTile.setBounds (c.removeFromRight (104)); c.removeFromRight (8);
        chordTile.setBounds (c.removeFromRight (90)); c.removeFromRight (12);
        nameBox = c.removeFromLeft (220); c.removeFromLeft (12);
        auto foot = c.removeFromBottom (28); c.removeFromBottom (8);
        lBars = foot.removeFromLeft (96);
        barsSw->setBounds (foot.removeFromLeft (150));
        chips = c;
    }
    for (auto* c : getChildren())
        if (c != &tooltips && c != &frameOverlay)
            c->setTransform (juce::AffineTransform::scale (scale));
}

void ChorderEditor::timerCallback()
{
    velRange.setEnabled (getParam (processor, ParamIDs::velRnd) == 1);
    grid.refresh(); dots.refresh(); keys.refresh();
    const int play = getParam (processor, ParamIDs::play), key = getParam (processor, ParamIDs::key), ch = processor.viewChanges.load();
    const bool held = processor.viewKey.load() >= 0;
    if (play != shownPlay)
    {
        const bool st = play == chd::kStrum, ar = play == chd::kArp;
        dirSw->setVisible (st); kStrum.slider.setVisible (st); kStrum.label.setVisible (st);
        rateBox.setVisible (ar); patSw->setVisible (ar);
        for (auto* k : { &kGate, &kOct }) { k->slider.setVisible (ar); k->label.setVisible (ar); }
    }
    if (play != shownPlay || key != shownKey || ch != shownChanges || held != shownHeld)
    {
        shownPlay = play; shownKey = key; shownChanges = ch; shownHeld = held;
        const bool any = ! processor.history().empty();
        chordTile.setEnabled (any); progTile.setEnabled (any); clearButton.setEnabled (any);
        repaint();
    }
}
