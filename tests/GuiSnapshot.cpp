// cmake -B build-snap -DCHORDER_TEST_SRC=tests/GuiSnapshot.cpp -DCHORDER_NO_CLAP=ON && cmake --build build-snap --target ChorderTest
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
using namespace juce;
static int fails = 0;
#define CHECK(c) do { if (! (c)) { ++fails; std::printf ("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String dir = argc > 1 ? argv[1] : "/tmp";
    ChorderProcessor p;
    AudioBuffer<float> buf (CHORDER_INSTRUMENT ? 2 : 0, 512);
    p.setPlayConfigDetails (0, buf.getNumChannels(), 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    CHECK (p.producesMidi() && p.acceptsMidi());
    MidiBuffer m;
    auto on = [&] (int n) { m.clear(); m.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), 3); m.addEvent (MidiMessage::controllerEvent (1, 1, 64), 5); p.processBlock (buf, m); };
    auto off = [&] (int n) { m.clear(); m.addEvent (MidiMessage::noteOff (1, n), 3); p.processBlock (buf, m); };
    auto count = [&] (bool ons) { int c = 0; for (const auto e : m) c += ons ? e.getMessage().isNoteOn() : e.getMessage().isNoteOff(); return c; };
    CHECK (getParam (p, ParamIDs::key) == 0 && getParam (p, ParamIDs::type) == 3);
    on (61); CHECK (chd::chordName (p.lastChord()) == "C#m7"); off (61); p.clearHistory();
    setParam (p, ParamIDs::key, 1);
    for (int n : { 60, 69, 65, 67 }) { on (n); CHECK (count (true) == 4); int cc = 0; for (const auto e : m) cc += e.getMessage().isController(); CHECK (cc == 1); off (n); CHECK (count (false) == 4); }
    CHECK (p.history().size() == 4);

    const auto f = p.writeMidiFile (true);
    { MidiFile mf; FileInputStream is (f); CHECK (is.openedOk() && mf.readFrom (is)); int c = 0; for (auto* e : *mf.getTrack (0)) c += e->message.isNoteOn(); CHECK (c == 16); CHECK (mf.getLastTimestamp() == 16 * 960); }

    MemoryBlock mb; p.getStateInformation (mb);
    { ChorderProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.history() == p.history()); CHECK (getParam (q, ParamIDs::type) == getParam (p, ParamIDs::type)); }
    p.toggleScaleNote (11); CHECK (getParam (p, ParamIDs::scale) == chd::kScales); p.toggleScaleNote (11); CHECK (getParam (p, ParamIDs::scale) == 0);

    auto shot = [&] (const String& name, float sc)
    {
        ChorderEditor ed (p);
        ed.setSize (roundToInt (1200 * sc), roundToInt (675 * sc));
        ed.timerCallback();
        File out (dir + "/" + name + ".png"); out.deleteFile(); FileOutputStream os (out);
        PNGImageFormat().writeImageToStream (ed.createComponentSnapshot (ed.getLocalBounds()), os);
    };
    on (62); setParam (p, ParamIDs::inv, 1); m.clear(); p.processBlock (buf, m); CHECK (p.history().size() == 5); setParam (p, ParamIDs::inv, 0); m.clear(); p.processBlock (buf, m); CHECK (p.history().size() == 5); shot ("chorder", 1.0f); shot ("small", 0.6f);
    setParam (p, ParamIDs::key, 0); setParam (p, ParamIDs::play, 2); setParam (p, ParamIDs::voicing, 1); setParam (p, ParamIDs::bass, 1); setParam (p, ParamIDs::type, 3);
    m.clear(); p.processBlock (buf, m); shot ("arp", 1.0f);
    setParam (p, ParamIDs::play, 1); shot ("strum", 1.0f);
    setParam (p, ParamIDs::key, 1); p.toggleScaleNote (3); p.toggleScaleNote (4); shot ("custom", 1.0f);
    p.initAll(); m.clear(); p.processBlock (buf, m); for (auto& s : p.viewSounding) CHECK (! s.load());
    CHECK (p.history().empty()); shot ("init", 1.0f);
    std::printf (fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails != 0;
}
