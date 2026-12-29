#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

ChorderProcessor::ChorderProcessor()
#if CHORDER_INSTRUMENT
    // Ableton-Variante: Instrument mit (stillem) Stereo-Ausgang und MIDI-Ausgang
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
#else
    : AudioProcessor (BusesProperties()),
#endif
      apvts (*this, nullptr, "Chorder", createLayout())
{
    using namespace ParamIDs;
    auto r = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    raw = { r (on), r (type), r (inv), r (voicing), r (bass), r (key), r (keyRoot), r (scale), r (custom),
            r (play), r (strum), r (strumDir), r (arpRate), r (arpPat), r (arpOct), r (arpGate), r (bars), r (velRnd), r (velDown), r (velUp) };
    core.reset();
    inEvents.reserve (1024);
    outEvents.reserve (8192);
}

APVTS::ParameterLayout ChorderProcessor::createLayout()
{
    using namespace juce;
    using namespace ParamIDs;
    APVTS::ParameterLayout l;
    auto choice = [&] (const String& id, const String& name, const StringArray& items, int def)
    { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };

    StringArray types, roots, scales, rates;
    for (int i = 0; i < chd::kTypes; ++i) types.add (chd::type (i).name);
    for (int i = 0; i < 12; ++i) roots.add (chd::pcName (i));
    for (int i = 0; i < chd::kScales; ++i) scales.add (chd::scale (i).name);
    scales.add ("Custom");
    for (int i = 0; i < chd::kRates; ++i) rates.add (chd::rateName (i));

    // die wichtigsten zuerst (Controller-Zuordnung)
    choice (type, "Chord Type", types, 3);
    choice (inv, "Inversion", { "Root", "1st", "2nd", "3rd" }, 0);
    choice (voicing, "Voicing", { "Closed", "Open", "Drop 2", "Wide" }, 0);
    choice (bass, "Bass", { "Off", "-1 Oct", "-2 Oct" }, 0);
    choice (play, "Play Mode", { "Chord", "Strum", "Arp" }, 0);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { strum, 1 }, "Strum Time", NormalisableRange<float> (2.0f, 200.0f, 1.0f, 0.5f), 25.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));
    choice (strumDir, "Strum Direction", { "Up", "Down", "Alternate" }, 0);
    choice (arpRate, "Arp Rate", rates, 4);
    choice (arpPat, "Arp Pattern", { "Up", "Down", "Up-Down", "Random" }, 0);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { arpOct, 1 }, "Arp Octaves", 1, 3, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { arpGate, 1 }, "Arp Gate", NormalisableRange<float> (0.05f, 1.0f, 0.01f), 0.6f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { key, 1 }, "Key On", false));
    choice (keyRoot, "Key Root", roots, 0);
    choice (scale, "Scale", scales, 0);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { custom, 1 }, "Custom Scale", 0, 4095, chd::scale (0).mask));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { on, 1 }, "Chorder On", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { velRnd, 1 }, "Random Velocity", true));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { velDown, 1 }, "Velocity Down", 0, 40, 2));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { velUp, 1 }, "Velocity Up", 0, 40, 5));
    choice (bars, "MIDI File Chord Length", { "1/2 Bar", "1 Bar", "2 Bars" }, 1);
    return l;
}

chd::Settings ChorderProcessor::settings() const
{
    auto i = [] (std::atomic<float>* p) { return (int) std::lround (p->load()); };
    chd::Settings s;
    s.on = raw.on->load() > 0.5f;
    s.shape.type = i (raw.type); s.shape.inv = i (raw.inv); s.shape.voicing = i (raw.voicing); s.shape.bass = i (raw.bass);
    s.shape.key = raw.key->load() > 0.5f; s.shape.keyRoot = i (raw.keyRoot);
    const int sc = i (raw.scale);
    s.shape.mask = sc < chd::kScales ? chd::scale (sc).mask : i (raw.custom);
    s.play = i (raw.play); s.strumMs = raw.strum->load(); s.strumDir = i (raw.strumDir);
    s.velRnd = raw.velRnd->load() > 0.5f; s.velDown = i (raw.velDown); s.velUp = i (raw.velUp);
    s.arpRate = i (raw.arpRate); s.arpPat = i (raw.arpPat); s.arpOct = i (raw.arpOct); s.arpGate = raw.arpGate->load();
    return s;
}

void ChorderProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    core.reset();
    uiHeld = -1;
    outMidi.ensureSize (65536);
}

void ChorderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();   // Chorder macht selbst keinen Ton
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    outMidi.clear();
    inEvents.clear();
    outEvents.clear();
    if (panicFlag.exchange (false)) core.releaseAll (outEvents, 0);

    // Maus auf der Tastatur
    const int ui = uiNote.load();
    if (ui != uiHeld)
    {
        if (uiHeld >= 0) inEvents.push_back ({ 0, false, 1, uiHeld, 0 });
        if (ui >= 0)     inEvents.push_back ({ 0, true, 1, ui, 100 });
        uiHeld = ui;
    }

    // Noten gehen in die Engine, alles andere (CC, Pitchbend, Aftertouch ...) laeuft durch
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = juce::jlimit (0, n - 1, meta.samplePosition);
        if (m.isNoteOnOrOff())
            inEvents.push_back ({ pos, m.isNoteOn(), m.getChannel(), m.getNoteNumber(), (int) m.getVelocity() });
        else
        {
            if (m.isAllNotesOff() || m.isAllSoundOff()) core.releaseAll (outEvents, pos);
            outMidi.addEvent (m, pos);
        }
    }

    chd::Clock clk;
    clk.sampleRate = sr;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm(); b && *b > 0.0) { clk.bpm = *b; lastBpm.store (*b); }
            if (auto q = pos->getPpqPosition()) { clk.ppq = *q; clk.running = pos->getIsPlaying(); }
            if (auto ts = pos->getTimeSignature(); ts && ts->numerator > 0 && ts->denominator > 0)
                barBeats.store (juce::jlimit (1, 32, ts->numerator * 4 / ts->denominator));
        }

    core.process (settings(), clk, inEvents.data(), (int) inEvents.size(), n, outEvents);
    for (const auto& e : outEvents)
        outMidi.addEvent (e.on ? juce::MidiMessage::noteOn (e.ch, e.note, (juce::uint8) e.vel) : juce::MidiMessage::noteOff (e.ch, e.note), e.offset);

    // Anzeige
    for (int k = 0; k < core.numFresh && numPending < (int) pending.size(); ++k) pending[(size_t) numPending++] = core.fresh[(size_t) k];
    if (numPending > 0)
    {
        const juce::SpinLock::ScopedTryLockType sl (histLock);
        if (sl.isLocked()) { for (int k = 0; k < numPending; ++k) remember (pending[(size_t) k].c, pending[(size_t) k].replace); numPending = 0; }
    }
    viewKey.store (core.lastKey());
    for (int i = 0; i < 128; ++i) viewSounding[(size_t) i].store (core.sounding (i), std::memory_order_relaxed);

    midi.swapWith (outMidi);
}

//==============================================================================
void ChorderProcessor::remember (const chd::Chord& c, bool replaceLast)   // histLock ist gehalten
{
    if (c.n == 0 || (histCount > 0 && hist[(size_t) histCount - 1] == c)) return;   // Wiederholungen zaehlen nicht
    if (replaceLast && histCount > 0) --histCount;
    if (histCount == kHistory) { std::move (hist.begin() + 1, hist.end(), hist.begin()); --histCount; }
    hist[(size_t) histCount++] = c;
    viewChanges.fetch_add (1);
}

std::vector<chd::Chord> ChorderProcessor::history() const
{
    std::vector<chd::Chord> v;
    v.reserve (kHistory);
    const juce::SpinLock::ScopedLockType sl (histLock);
    for (int i = 0; i < histCount; ++i) v.push_back (hist[(size_t) i]);
    return v;
}

chd::Chord ChorderProcessor::lastChord() const
{
    const juce::SpinLock::ScopedLockType sl (histLock);
    return histCount > 0 ? hist[(size_t) histCount - 1] : chd::Chord();
}

void ChorderProcessor::clearHistory()
{
    { const juce::SpinLock::ScopedLockType sl (histLock); histCount = 0; }
    viewChanges.fetch_add (1);
}

juce::File ChorderProcessor::writeMidiFile (bool whole) const
{
    auto h = history();
    if (h.empty()) return {};
    if (! whole) h = { h.back() };
    const double len[] { 0.5, 1.0, 2.0 };
    const double bpm = lastBpm.load();
    const double beats = len[juce::jlimit (0, 2, (int) std::lround (raw.bars->load()))] * barBeats.load();

    std::vector<chd::PNote> notes;
    chd::render (h, settings(), beats, bpm, 100, notes);
    constexpr double tpq = 960.0;
    juce::MidiMessageSequence seq;
    for (const auto& p : notes)
    {
        const double a = std::round (p.start * tpq);
        const double b = juce::jmax (a + 1.0, std::round ((p.start + p.len) * tpq) - 1.0);
        seq.addEvent (juce::MidiMessage::noteOn (1, p.note, (juce::uint8) p.vel), a);
        seq.addEvent (juce::MidiMessage::noteOff (1, p.note), b);
    }
    seq.sort();
    seq.updateMatchedPairs();
    auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp (std::round (beats * tpq * (double) h.size()));
    seq.addEvent (end);
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote ((int) tpq);
    mf.addTrack (seq);

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Chorder");
    dir.createDirectory();
    juce::String name = "Chorder";
    if (whole) name << " Progression";
    else name << " " << juce::File::createLegalFileName (juce::String (chd::chordName (h.back())).replaceCharacter ('/', '-').replace ("#", "sharp"));
    auto f = dir.getChildFile (name + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk() || ! mf.writeTo (os)) return {};
    return f;
}

//==============================================================================
void ChorderProcessor::initAll()
{
    for (auto* p : getParameters())
        if (std::abs (p->getValue() - p->getDefaultValue()) > 1.0e-6f)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    clearHistory();
    panic();
}

void ChorderProcessor::toggleScaleNote (int degree)
{
    const int mask = settings().shape.mask ^ (1 << juce::jlimit (0, 11, degree));
    auto set = [this] (const juce::String& id, float v)
    {
        auto* p = apvts.getParameter (id);
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
    };
    // passt das Muster wieder zu einer bekannten Skala, wird diese angezeigt
    for (int i = 0; i < chd::kScales; ++i)
        if (chd::scale (i).mask == mask) { set (ParamIDs::scale, (float) i); return; }
    set (ParamIDs::custom, (float) mask);
    set (ParamIDs::scale, (float) chd::kScales);
}

void ChorderProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::StringArray chords;
    for (const auto& c : history())
    {
        juce::StringArray a { juce::String (c.root) };
        for (int i = 0; i < c.n; ++i) a.add (juce::String (c.note[(size_t) i]));
        chords.add (a.joinIntoString (" "));
    }
    state.setProperty ("history", chords.joinIntoString (";"), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ChorderProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto vt = juce::ValueTree::fromXml (*xml);
    const auto chords = juce::StringArray::fromTokens (vt.getProperty ("history").toString(), ";", "");
    apvts.replaceState (vt);
    clearHistory();
    const juce::SpinLock::ScopedLockType sl (histLock);
    for (const auto& t : chords)
    {
        const auto a = juce::StringArray::fromTokens (t, " ", "");
        if (a.size() < 2) continue;
        chd::Chord c;
        c.root = juce::jlimit (0, 127, a[0].getIntValue());
        for (int i = 1; i < a.size() && c.n < chd::kMaxNotes; ++i) c.note[(size_t) c.n++] = juce::jlimit (0, 127, a[i].getIntValue());
        remember (c, false);
    }
}

juce::AudioProcessorEditor* ChorderProcessor::createEditor() { return new ChorderEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChorderProcessor(); }
