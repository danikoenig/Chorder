// g++ -std=c++17 -O1 -Wall -Wextra -fsanitize=address,undefined -I Source tests/CoreTest.cpp -o coretest && ./coretest
#include "ChordCore.h"
#include <cstdio>
#include <map>
using namespace chd;
static int fails = 0;
#define CHECK(c) do { if (! (c)) { ++fails; std::printf ("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static bool is (const Chord& c, std::vector<int> v) { return c.n == (int) v.size() && std::equal (v.begin(), v.end(), c.note.begin()); }

struct Run
{
    Core core; Settings s; Clock clk; std::vector<NoteOut> all; int block = 512; long long t = 0;
    Run() { clk.sampleRate = 48000; clk.bpm = 120; core.reset(); s.shape.type = 0; }
    void go (int samples, std::vector<NoteIn> ev = {})
    {
        for (int done = 0; done < samples;)
        {
            const int n = std::min (block, samples - done);
            std::vector<NoteIn> in; for (auto e : ev) if (e.offset >= done && e.offset < done + n) { e.offset -= done; in.push_back (e); }
            std::vector<NoteOut> out; core.process (s, clk, in.data(), (int) in.size(), n, out);
            for (auto o : out) { CHECK (o.offset >= 0 && o.offset < n); o.offset += (int) t; all.push_back (o); }
            clk.ppq += n / 24000.0; done += n; t += n;
        }
    }
    int hanging() { std::map<int, int> m; for (auto& o : all) m[o.ch * 128 + o.note] = o.on; int c = 0; for (auto& p : m) c += p.second; return c; }
    int ons() { int c = 0; for (auto& o : all) c += o.on; return c; }
};

int main()
{
    Shape off;
    for (int key = 0; key < 100; ++key) { const auto a = build (off, key), b = build (off, key + 1); CHECK (a.n == 4); for (int i = 0; i < 4; ++i) CHECK (b.note[(size_t) i] == a.note[(size_t) i] + 1); }   // Grundstellung: fix parallel
    // Typen, gleich wie The One
    off.type = 3; CHECK (is (build (off, 60), { 60, 63, 67, 70 }));  CHECK (chordName (build (off, 60)) == "Cm7");
    off.inv = 1;  CHECK (is (build (off, 60), { 63, 67, 70, 72 }));  CHECK (chordName (build (off, 60)) == "Cm7/D#");
    off.inv = 0; off.voicing = 1; CHECK (is (build (off, 60), { 60, 67, 75, 82 }));
    off.voicing = 2; CHECK (is (build (off, 60), { 55, 60, 63, 70 }));
    off.voicing = 3; CHECK (is (build (off, 60), { 48, 67, 75, 82 }));
    off.voicing = 0; off.bass = 1; CHECK (is (build (off, 60), { 48, 60, 63, 67, 70 }));
    for (int t = 0; t < kTypes; ++t) { Shape x; x.type = t; const auto c = build (x, 60); CHECK (chordName (c).substr (0, 1) == "C"); CHECK (c.n == type (t).n); }

    // KEY an, C-Dur: MIN 7 wird auf jeder Stufe zum richtigen Septakkord
    Shape k; k.key = true;
    const char* sev[] { "Cmaj7", "Dm7", "Em7", "Fmaj7", "G7", "Am7", "Bm7b5" }; const int deg[] { 60, 62, 64, 65, 67, 69, 71 };
    for (int i = 0; i < 7; ++i) CHECK (chordName (build (k, deg[i])) == sev[i]);
    CHECK (build (k, 61).root == 60);
    // jede Skala, jeder Typ, jede Taste: nie ein tonartfremder Ton
    for (int sc = 0; sc < kScales; ++sc) for (int r = 0; r < 12; ++r) for (int t = 0; t < kTypes; ++t) for (int v = 0; v < 4; ++v) for (int key = 0; key < 128; ++key)
    {
        Shape x; x.key = true; x.keyRoot = r; x.mask = scale (sc).mask; x.type = t; x.voicing = v; x.inv = v; x.bass = v % 3;
        const auto c = build (x, key);
        CHECK (c.n > 0);
        for (int i = 0; i < c.n; ++i) { CHECK (inKey (x, c.note[(size_t) i])); CHECK (c.note[(size_t) i] >= 0 && c.note[(size_t) i] < 128); }
    }
    { Shape x; x.key = true; x.mask = 0; CHECK (build (x, 61).n == 4); }

    // Akkord an/aus, gemeinsame Toene
    { Run r; r.go (4800, { { 10, true, 1, 60, 90 }, { 1000, true, 1, 64, 90 }, { 2000, false, 1, 60, 0 }, { 3000, false, 1, 64, 0 } });
      CHECK (r.hanging() == 0); CHECK (r.ons() == 6); CHECK (r.all[0].offset == 10 && r.all[0].vel == 90);
      bool e4 = false; for (auto& o : r.all) if (o.offset <= 2000 && o.note == 64) e4 = o.on; CHECK (e4); }
    // Typ wechseln waehrend gehalten: C-E-G bleibt, B kommt dazu
    { Run r; r.go (1000, { { 0, true, 1, 60, 90 } }); r.all.clear(); r.s.shape.type = 2; r.go (1000); CHECK (r.all.size() == 1 && r.all[0].on && r.all[0].note == 71);
      r.go (100, { { 5, false, 1, 60, 0 } }); r.all.erase (r.all.begin(), r.all.begin()); int offs = 0; for (auto& o : r.all) offs += ! o.on; CHECK (offs == 4); }
    // Strum: 25 ms = 1200 Samples Abstand; frueh losgelassen haengt nichts
    { Run r; r.s.play = kStrum; r.go (9600, { { 100, true, 1, 60, 90 } }); CHECK (r.ons() == 3); CHECK (r.all[1].offset == 1300 && r.all[2].offset == 2500); r.go (10, { { 0, false, 1, 60, 0 } }); CHECK (r.hanging() == 0); }
    { Run r; r.s.play = kStrum; r.s.strumDir = 1; r.go (9600, { { 0, true, 1, 60, 90 }, { 1300, false, 1, 60, 0 } }); CHECK (r.ons() == 2 && r.all[0].note == 67); CHECK (r.hanging() == 0); }
    // Arp 1/16 bei 120 bpm = 6000 Samples, mit und ohne DAW, blockgroessen-unabhaengig
    for (int run = 0; run < 2; ++run)
    {
        std::vector<NoteOut> ref;
        for (int b : { 64, 512, 333, 4096 })
        {
            Run r; r.block = b; r.clk.running = run; r.s.play = kArp; r.s.arpPat = 2; r.s.arpOct = 2;
            r.go (96000, { { 0, true, 1, 60, 90 }, { 95000, false, 1, 60, 0 } });
            CHECK (r.ons() == 16); CHECK (r.hanging() == 0);
            int k = 0; for (auto& o : r.all) if (o.on) { CHECK (std::abs (o.offset - 6000 * k) <= 1); ++k; }
            if (ref.empty()) ref = r.all; else { CHECK (ref.size() == r.all.size()); for (size_t i = 0; i < std::min (ref.size(), r.all.size()); ++i) CHECK (ref[i].note == r.all[i].note && std::abs (ref[i].offset - r.all[i].offset) <= 1); }
        }
    }
    // Zufallstest: Regler und Tasten wild, am Ende haengt nichts
    { unsigned x = 7; auto rnd = [&] (int m) { x = x * 1664525u + 1013904223u; return (int) ((x >> 8) % (unsigned) m); };
      Run r; r.block = 128;
      for (int i = 0; i < 20000; ++i)
      {
          if (rnd (8) == 0) { r.s.shape.type = rnd (18); r.s.shape.inv = rnd (4); r.s.shape.voicing = rnd (4); r.s.shape.bass = rnd (3); r.s.shape.key = rnd (2); r.s.shape.keyRoot = rnd (12); r.s.shape.mask = rnd (4096); }
          if (rnd (20) == 0) { r.s.play = rnd (3); r.s.on = rnd (4) != 0; r.s.strumDir = rnd (3); r.s.arpPat = rnd (4); r.s.arpOct = 1 + rnd (3); r.clk.running = rnd (2); }
          std::vector<NoteIn> ev; for (int j = rnd (4); j > 0; --j) ev.push_back ({ rnd (128), rnd (2) == 0, 1 + rnd (2), rnd (128), 1 + rnd (127) });
          std::sort (ev.begin(), ev.end(), [] (auto& a, auto& b) { return a.offset < b.offset; });
          r.go (128, ev);
      }
      std::vector<NoteIn> offs; for (int c = 1; c <= 2; ++c) for (int n = 0; n < 128; ++n) offs.push_back ({ 0, false, c, n, 0 });
      r.go (128, offs); r.go (48000); CHECK (r.hanging() == 0); }
    // Zufalls-Velocity: gespielt 100, -2 / +5 = 98 bis 105, je Ton verschieden; 0 / 0 = gespielt; Ende bei 1 und 127
    for (int mode = 0; mode < 3; ++mode)
    {
        Run r; r.s.play = mode; r.s.velRnd = true;
        auto range = [&] (int vel, int down, int up, int wantLo, int wantHi)
        {
            r.all.clear(); r.s.velDown = down; r.s.velUp = up;
            for (int i = 0; i < 200; ++i) r.go (9000, { { 0, true, 1, 60, vel }, { 8000, false, 1, 60, 0 } });
            int lo = 200, hi = 0; for (auto& o : r.all) if (o.on) { lo = std::min (lo, o.vel); hi = std::max (hi, o.vel); }
            CHECK (lo == wantLo && hi == wantHi);
        };
        range (100, 2, 5, 98, 105); range (100, 0, 0, 100, 100); range (127, 0, 5, 127, 127); range (125, 2, 5, 123, 127); range (2, 5, 0, 1, 2);
        r.s.velRnd = false; range (60, 9, 9, 60, 60);
    }
    // MIDI-File
    { Settings s; std::vector<PNote> o; render ({ build (k, 60), build (k, 65) }, s, 4.0, 120.0, 100, o); CHECK (o.size() == 8 && o[4].start == 4.0); s.play = kArp; render ({ build (k, 60) }, s, 4.0, 120, 100, o); CHECK (o.size() == 16); }
    std::printf (fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails != 0;
}
