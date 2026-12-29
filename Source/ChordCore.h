#pragma once
// Chorder - Akkord-Engine (ohne JUCE, daher einzeln testbar).
//
// Eine Taste rein, ein Akkord raus. Typen, Inversion, Voicing und Bass wie in The One.
// KEY: OFF       = Akkordtyp gilt, wie er ist
//      FILTER    = Tasten ausserhalb der Tonart bleiben stumm, tonartfremde Akkordtoene fallen weg
//      CONSTRAIN = Taste rutscht auf den naechsten Ton der Tonart, der Akkord wird aus der Tonart geschichtet
// Ausgabe als Akkord, Strum oder Arp. Keine Speicher-Allokation im Audio-Thread.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace chd
{
constexpr int kTypes = 18;
constexpr int kMaxNotes = 8;

struct Type { const char* name; const char* suffix; int n; int semis[5]; int degs[5]; };
inline const Type& type (int i)
{
    static const Type t[kTypes] = {
        { "MAJOR",  "",      3, { 0, 4, 7 },          { 0, 2, 4 } },
        { "MINOR",  "m",     3, { 0, 3, 7 },          { 0, 2, 4 } },
        { "MAJ 7",  "maj7",  4, { 0, 4, 7, 11 },      { 0, 2, 4, 6 } },
        { "MIN 7",  "m7",    4, { 0, 3, 7, 10 },      { 0, 2, 4, 6 } },
        { "DOM 7",  "7",     4, { 0, 4, 7, 10 },      { 0, 2, 4, 6 } },
        { "MAJ 6",  "6",     4, { 0, 4, 7, 9 },       { 0, 2, 4, 5 } },
        { "MIN 6",  "m6",    4, { 0, 3, 7, 9 },       { 0, 2, 4, 5 } },
        { "ADD 9",  "add9",  4, { 0, 4, 7, 14 },      { 0, 2, 4, 8 } },
        { "MAJ 9",  "maj9",  5, { 0, 4, 7, 11, 14 },  { 0, 2, 4, 6, 8 } },
        { "MIN 9",  "m9",    5, { 0, 3, 7, 10, 14 },  { 0, 2, 4, 6, 8 } },
        { "DOM 9",  "9",     5, { 0, 4, 7, 10, 14 },  { 0, 2, 4, 6, 8 } },
        { "SUS 2",  "sus2",  3, { 0, 2, 7 },          { 0, 1, 4 } },
        { "SUS 4",  "sus4",  3, { 0, 5, 7 },          { 0, 3, 4 } },
        { "DIM",    "dim",   3, { 0, 3, 6 },          { 0, 2, 4 } },
        { "DIM 7",  "dim7",  4, { 0, 3, 6, 9 },       { 0, 2, 4, 6 } },
        { "HALF DIM", "m7b5", 4, { 0, 3, 6, 10 },     { 0, 2, 4, 6 } },
        { "AUG",    "aug",   3, { 0, 4, 8 },          { 0, 2, 4 } },
        { "POWER",  "5",     3, { 0, 7, 12 },         { 0, 4, 7 } } };
    return t[std::clamp (i, 0, kTypes - 1)];
}

// In CONSTRAIN (7-Ton-Skala) bestimmt die Tonart, ob ein Akkord Dur oder Moll ist: acht Familien statt 18 Typen
constexpr int kFamilies = 8;
struct Family { const char* name; int type; };
inline const Family& family (int i)
{
    static const Family f[kFamilies] = { { "TRIAD", 0 }, { "7TH", 2 }, { "9TH", 8 }, { "6TH", 5 },
                                         { "ADD 9", 7 }, { "SUS 2", 11 }, { "SUS 4", 12 }, { "POWER", 17 } };
    return f[std::clamp (i, 0, kFamilies - 1)];
}
inline int familyOf (int ty)
{
    for (int f = 0; f < kFamilies; ++f)
    {
        const auto& a = type (ty); const auto& b = type (family (f).type);
        if (a.n == b.n && std::equal (a.degs, a.degs + a.n, b.degs)) return f;
    }
    return 0;
}

//==============================================================================
constexpr int kScales = 12;          // danach folgt "Custom"
struct Scale { const char* name; int mask; };
constexpr int bits (std::initializer_list<int> l) { int m = 0; for (int i : l) m |= 1 << i; return m; }
inline const Scale& scale (int i)
{
    static const Scale s[kScales] = {
        { "Major",       bits ({ 0, 2, 4, 5, 7, 9, 11 }) }, { "Minor",      bits ({ 0, 2, 3, 5, 7, 8, 10 }) },
        { "Dorian",      bits ({ 0, 2, 3, 5, 7, 9, 10 }) }, { "Phrygian",   bits ({ 0, 1, 3, 5, 7, 8, 10 }) },
        { "Lydian",      bits ({ 0, 2, 4, 6, 7, 9, 11 }) }, { "Mixolydian", bits ({ 0, 2, 4, 5, 7, 9, 10 }) },
        { "Locrian",     bits ({ 0, 1, 3, 5, 6, 8, 10 }) }, { "Harm Minor", bits ({ 0, 2, 3, 5, 7, 8, 11 }) },
        { "Mel Minor",   bits ({ 0, 2, 3, 5, 7, 9, 11 }) }, { "Maj Penta",  bits ({ 0, 2, 4, 7, 9 }) },
        { "Min Penta",   bits ({ 0, 3, 5, 7, 10 }) },       { "Blues",      bits ({ 0, 3, 5, 6, 7, 10 }) } };
    return s[std::clamp (i, 0, kScales - 1)];
}

enum KeyMode { kKeyOff = 0, kKeyFilter = 1, kKeyConstrain = 2 };
enum PlayMode { kChord = 0, kStrum = 1, kArp = 2 };
constexpr int kRates = 8;
inline const char* rateName (int i)
{
    static const char* n[kRates] = { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T" };
    return n[std::clamp (i, 0, kRates - 1)];
}
inline double rateBeats (int i)
{
    static const double b[kRates] = { 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0 };
    return b[std::clamp (i, 0, kRates - 1)];
}

struct Shape   // alles, was die Toene des Akkords bestimmt
{
    int type = 0, inv = 0, voicing = 0, bass = 0;
    int keyMode = kKeyConstrain, keyRoot = 0, mask = 0xAB5, shift = 0;
    bool operator== (const Shape& o) const
    {
        return type == o.type && inv == o.inv && voicing == o.voicing && bass == o.bass && keyMode == o.keyMode
            && keyRoot == o.keyRoot && mask == o.mask && shift == o.shift;
    }
};

struct Settings
{
    bool on = true;
    Shape shape;
    int play = kChord;
    double strumMs = 25.0;  int strumDir = 0;                         // UP, DOWN, ALT
    int arpRate = 4, arpPat = 0, arpOct = 1;  double arpGate = 0.6;   // UP, DOWN, UP-DOWN, RANDOM
};

struct Chord
{
    int root = -1, n = 0;
    std::array<int, kMaxNotes> note {};
    bool operator== (const Chord& o) const { return root == o.root && n == o.n && std::equal (note.begin(), note.begin() + n, o.note.begin()); }
    bool has (int v) const { return std::find (note.begin(), note.begin() + n, v) != note.begin() + n; }
};

//==============================================================================
inline int mod12 (int a) { return ((a % 12) + 12) % 12; }
inline int popcount12 (int m) { int c = 0; for (int i = 0; i < 12; ++i) c += (m >> i) & 1; return c; }
inline int safeMask (int m) { m &= 0xFFF; return m == 0 ? 0xFFF : m; }
inline bool inKey (const Shape& s, int note) { return ((safeMask (s.mask) >> mod12 (note - s.keyRoot)) & 1) != 0; }
inline bool diatonic (const Shape& s) { return s.keyMode == kKeyConstrain && popcount12 (safeMask (s.mask)) == 7; }

inline int snap (const Shape& s, int note)   // naechster Ton der Tonart, bei Gleichstand nach unten
{
    for (int d = 0; d < 12; ++d)
    {
        if (inKey (s, note - d)) return note - d;
        if (inKey (s, note + d)) return note + d;
    }
    return note;
}
inline int stepInKey (const Shape& s, int note, int steps)   // note liegt in der Tonart
{
    const int dir = steps < 0 ? -1 : 1;
    for (int k = std::abs (steps); k > 0; --k)
        do note += dir; while (! inKey (s, note));
    return note;
}

// Akkord zur gespielten Taste. n = 0: Taste bleibt stumm (FILTER)
inline Chord build (const Shape& s, int key)
{
    Chord c;
    int root = key;
    if (s.keyMode == kKeyFilter && ! inKey (s, key)) return c;
    if (s.keyMode == kKeyConstrain) root = snap (s, key);
    if (s.keyMode != kKeyOff) root = stepInKey (s, root, s.shift);

    const auto& t = type (s.type);
    std::array<int, kMaxNotes> v {};
    int n = 0;
    for (int i = 0; i < t.n; ++i)
    {
        int x = t.semis[i];
        if (diatonic (s)) x = stepInKey (s, root, t.degs[i]) - root;
        else if (s.keyMode == kKeyConstrain) x = snap (s, root + x) - root;
        else if (s.keyMode == kKeyFilter && ! inKey (s, root + x)) continue;
        if (std::find (v.begin(), v.begin() + n, x) == v.begin() + n) v[(size_t) n++] = x;
    }
    auto sortV = [&] { std::sort (v.begin(), v.begin() + n); };
    sortV();
    for (int i = 0; i < std::min (s.inv, n - 1); ++i) v[(size_t) i] += 12;
    sortV();
    if (n >= 3)
    {
        if (s.voicing == 1)      for (int i = 1; i < n; i += 2) v[(size_t) i] += 12;                          // Open
        else if (s.voicing == 2) v[(size_t) n - 2] -= 12;                                                    // Drop 2
        else if (s.voicing == 3) { for (int i = 1; i < n; i += 2) v[(size_t) i] += 12; v[0] -= 12; }          // Wide
    }
    if (s.bass > 0) v[(size_t) n++] = -12 * s.bass;

    // in den MIDI-Bereich falten, doppelte Toene weglassen
    c.root = std::clamp (root, 0, 127);
    for (int i = 0; i < n; ++i)
    {
        int x = root + v[(size_t) i];
        while (x > 127) x -= 12;
        while (x < 0) x += 12;
        if (! c.has (x)) c.note[(size_t) c.n++] = x;
    }
    std::sort (c.note.begin(), c.note.begin() + c.n);
    return c;
}

inline const char* pcName (int pc)
{
    static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[mod12 (pc)];
}
// Name aus den Toenen, z.B. "Dm7", mit Basston "Dm7/F"
inline std::string chordName (const Chord& c)
{
    if (c.n == 0 || c.root < 0) return {};
    int have = 0;
    for (int i = 0; i < c.n; ++i) have |= 1 << mod12 (c.note[(size_t) i] - c.root);
    std::string s = pcName (c.root);
    bool found = false;
    for (int t = 0; t < kTypes && ! found; ++t)
    {
        int m = 0;
        for (int i = 0; i < type (t).n; ++i) m |= 1 << (type (t).semis[i] % 12);
        if (m == have) { s += type (t).suffix; found = true; }
    }
    if (! found)
    {   // seltene Leiterakkorde: Grundbau plus Zusatz
        auto h = [&] (int x) { return ((have >> x) & 1) != 0; };
        const bool third = h (3) || h (4);
        if (h (3) && ! h (4)) s += "m";
        if (h (11) && third) s += h (2) || h (1) ? "maj9" : "maj7";
        else if (h (10)) s += h (2) || h (1) ? "9" : "7";
        else if (h (9)) s += "6";
        else if (h (8) && h (7)) s += "b6";
        else if (h (2) && third) s += "add9";
        else if (h (1) && third) s += "addb9";
        else if (h (1)) s += "sus b2";
        else if (h (2)) s += "sus2";
        else if (h (6) && h (7)) s += "sus #4";
        else if (h (5)) s += "sus4";
        if (h (1) && (h (10) || h (11))) s += " b9";
        if (h (6) && ! h (7)) s += " b5";
        if (h (8) && ! h (7)) s += " #5";
    }
    if (mod12 (c.note[0]) != mod12 (c.root)) { s += "/"; s += pcName (c.note[0]); }
    return s;
}

//==============================================================================
inline int arpLength (int n, int octs, int pat)
{
    const int total = n * std::max (1, octs);
    return pat == 2 && total > 2 ? 2 * total - 2 : total;
}
inline int arpNote (const Chord& c, int step, int pat, int octs)
{
    if (c.n == 0) return -1;
    const int total = c.n * std::max (1, octs);
    int k = step % std::max (1, arpLength (c.n, octs, pat));
    if (pat == 1) k = total - 1 - k;
    else if (pat == 2 && k >= total) k = 2 * total - 2 - k;
    else if (pat == 3)
    {
        std::uint32_t x = (std::uint32_t) step * 2654435761u + 12345u;
        x ^= x >> 15; x *= 2246822519u; x ^= x >> 13;
        k = (int) (x % (std::uint32_t) total);
    }
    int v = c.note[(size_t) (k % c.n)] + 12 * (k / c.n);
    while (v > 127) v -= 12;
    return v;
}

struct PNote { double start, len; int note, vel; };
// Akkordfolge als Noten (fuer das MIDI-File), jeder Akkord "beats" lang
inline void render (const std::vector<Chord>& prog, const Settings& s, double beats, double bpm, int vel, std::vector<PNote>& out)
{
    out.clear();
    for (size_t i = 0; i < prog.size(); ++i)
    {
        const double t0 = (double) i * beats;
        const auto& c = prog[i];
        if (s.play == kArp)
        {
            const double L = rateBeats (s.arpRate);
            const int steps = (int) std::floor (beats / L + 1.0e-6);
            for (int k = 0; k < steps; ++k)
                out.push_back ({ t0 + k * L, L * s.arpGate, arpNote (c, k, s.arpPat, s.arpOct), vel });
        }
        else
            for (int k = 0; k < c.n; ++k)
            {
                const bool down = s.strumDir == 1 || (s.strumDir == 2 && (i & 1) == 1);
                const double d = s.play == kStrum ? (down ? c.n - 1 - k : k) * s.strumMs * 0.001 * bpm / 60.0 : 0.0;
                if (d < beats) out.push_back ({ t0 + d, beats - d, c.note[(size_t) k], vel });
            }
    }
}

//==============================================================================
struct NoteIn  { int offset; bool on; int ch, note, vel; };
struct NoteOut { int offset; bool on; int ch, note, vel; };
struct Clock   { double sampleRate = 44100.0, bpm = 120.0, ppq = 0.0; bool running = false; };

class Core
{
public:
    void reset()
    {
        for (auto& h : held) h = {};
        for (auto& c : count) c.fill (0);
        for (auto& p : passed) p.fill (false);
        order = 0; arpOn = -1; arpKey = -1; lastCell = kNoCell; flip = false; first = true; freeBeat = 0.0; numHeld = 0;
    }

    struct Fresh { Chord c; bool replace = false; };        // replace = gehaltener Akkord wurde umgeformt
    std::array<Fresh, 8> fresh {};  int numFresh = 0;   // in diesem Block neu gespielte Akkorde (fuer die Anzeige)

    void process (const Settings& s, const Clock& clk, const NoteIn* in, int numIn, int n, std::vector<NoteOut>& out)
    {
        numFresh = 0;
        const double spb = 60.0 / std::clamp (clk.bpm, 20.0, 999.0) * clk.sampleRate;
        if (first) { cur = s; first = false; }
        if (cur.on && ! s.on) releaseAll (out, 0);
        const bool reshape = ! (s.shape == cur.shape), remode = s.play != cur.play;
        cur = s;
        if (remode) { silence (out, 0); for (auto& h : held) if (h.active) startVoice (h, clk, out, 0); arpKey = -1; }
        if (reshape) morph (out, 0);

        const double L = rateBeats (s.arpRate);
        const double eps = 1.0 / (spb * L);
        int e = 0;
        for (int i = 0; i < n; ++i)
        {
            if (numHeld == 0 && arpOn < 0)
            {   // nichts klingt: direkt zum naechsten Ereignis
                if (e >= numIn) break;
                i = std::max (i, in[e].offset);
            }
            const bool wasIdle = numHeld == 0;
            while (e < numIn && in[e].offset <= i) { handle (in[e], clk, out, i); ++e; }
            if (wasIdle && numHeld > 0) freeBeat = -(double) i / spb;

            if (cur.play == kStrum)
                for (auto& h : held)
                    if (h.active)
                        for (int k = 0; k < h.c.n; ++k)
                            if (h.wait[(size_t) k] > 0 && --h.wait[(size_t) k] == 0) play (h, k, out, i);

            if (cur.play == kArp) arp (clk.running ? clk.ppq + i / spb : freeBeat + i / spb, L, eps, spb, out, i);
        }
        if (clk.running) freeBeat = clk.ppq + n / spb; else freeBeat += n / spb;
    }

    void releaseAll (std::vector<NoteOut>& out, int pos)
    {
        silence (out, pos);
        for (auto& h : held) h.active = false;
        numHeld = 0;
    }

    int lastKey() const { const auto* h = latest(); return h ? h->key : -1; }
    const Chord* lastChord() const { const auto* h = latest(); return h ? &h->c : nullptr; }
    bool sounding (int note) const { for (const auto& c : count) if (c[(size_t) note] > 0) return true; return false; }

private:
    static constexpr long long kNoCell = -(1LL << 60);
    struct Held
    {
        bool active = false; int key = 0, ch = 1, vel = 100; long long age = 0;
        Chord c; std::array<bool, kMaxNotes> snd {}; std::array<int, kMaxNotes> wait {};
    };
    std::array<Held, 24> held {};
    std::array<std::array<std::uint8_t, 128>, 17> count {};
    std::array<std::array<bool, 128>, 17> passed {};
    long long order = 0;
    int numHeld = 0;
    Settings cur; bool first = true, flip = false;
    double freeBeat = 0.0;
    // Arp
    int arpOn = -1, arpCh = 1, arpLeft = 0, arpStep = 0;
    long long arpKey = -1, lastCell = kNoCell;

    const Held* latest() const
    {
        const Held* b = nullptr;
        for (const auto& h : held) if (h.active && (! b || h.age > b->age)) b = &h;
        return b;
    }

    // Toene, die mehrere Tasten gemeinsam haben, werden gezaehlt: Note-Off erst beim letzten Loslassen
    void noteOn (std::vector<NoteOut>& out, int pos, int ch, int note, int vel)
    {
        auto& c = count[(size_t) ch][(size_t) note];
        if (c > 0) out.push_back ({ pos, false, ch, note, 0 });
        ++c;
        out.push_back ({ pos, true, ch, note, vel });
    }
    void noteOff (std::vector<NoteOut>& out, int pos, int ch, int note)
    {
        auto& c = count[(size_t) ch][(size_t) note];
        if (c > 0 && --c == 0) out.push_back ({ pos, false, ch, note, 0 });
    }
    void play (Held& h, int k, std::vector<NoteOut>& out, int pos)
    {
        h.snd[(size_t) k] = true; h.wait[(size_t) k] = 0;
        noteOn (out, pos, h.ch, h.c.note[(size_t) k], h.vel);
    }
    void stopVoice (Held& h, std::vector<NoteOut>& out, int pos)
    {
        for (int k = 0; k < h.c.n; ++k)
        {
            if (h.snd[(size_t) k]) noteOff (out, pos, h.ch, h.c.note[(size_t) k]);
            h.snd[(size_t) k] = false; h.wait[(size_t) k] = 0;
        }
    }
    void stopArp (std::vector<NoteOut>& out, int pos) { if (arpOn >= 0) noteOff (out, pos, arpCh, arpOn); arpOn = -1; }
    void silence (std::vector<NoteOut>& out, int pos)
    {
        for (auto& h : held) if (h.active) stopVoice (h, out, pos);
        stopArp (out, pos);
    }
    void startVoice (Held& h, const Clock& clk, std::vector<NoteOut>& out, int pos)
    {
        h.snd.fill (false); h.wait.fill (0);
        if (cur.play == kArp) return;
        const bool down = cur.strumDir == 1 || (cur.strumDir == 2 && flip);
        if (cur.play == kStrum) flip = ! flip;
        for (int j = 0; j < h.c.n; ++j)
        {
            const int k = cur.play == kStrum && down ? h.c.n - 1 - j : j;
            const int d = cur.play == kStrum ? (int) std::lround (j * cur.strumMs * 0.001 * clk.sampleRate) : 0;
            // +1, weil der Zaehler noch im selben Sample einmal heruntergezaehlt wird
            if (d > 0) h.wait[(size_t) k] = d + 1; else play (h, k, out, pos);
        }
    }
    void release (Held& h, std::vector<NoteOut>& out, int pos) { stopVoice (h, out, pos); h.active = false; --numHeld; }

    void handle (const NoteIn& ev, const Clock& clk, std::vector<NoteOut>& out, int pos)
    {
        const int ch = std::clamp (ev.ch, 1, 16), note = std::clamp (ev.note, 0, 127);
        Held* h = nullptr;
        for (auto& x : held) if (x.active && x.key == note && x.ch == ch) h = &x;
        if (! ev.on)
        {
            if (h) { release (*h, out, pos); if (numHeld == 0) stopArp (out, pos); }
            else if (passed[(size_t) ch][(size_t) note]) { passed[(size_t) ch][(size_t) note] = false; out.push_back ({ pos, false, ch, note, 0 }); }
            return;
        }
        if (! cur.on) { passed[(size_t) ch][(size_t) note] = true; out.push_back ({ pos, true, ch, note, ev.vel }); return; }
        if (h) release (*h, out, pos);
        const Chord c = build (cur.shape, note);
        if (c.n == 0) return;
        Held* slot = nullptr;
        for (auto& x : held) if (! x.active) { slot = &x; break; }
        if (! slot)
        {
            slot = &held[0];
            for (auto& x : held) if (x.age < slot->age) slot = &x;
            release (*slot, out, pos);
        }
        if (numHeld == 0) { arpKey = -1; lastCell = kNoCell; }
        slot->active = true; slot->key = note; slot->ch = ch; slot->vel = std::clamp (ev.vel, 1, 127); slot->age = ++order; slot->c = c;
        ++numHeld;
        if (numFresh < (int) fresh.size()) fresh[(size_t) numFresh++] = { c, false };
        startVoice (*slot, clk, out, pos);
    }

    // Akkordtyp, Tonart usw. geaendert, waehrend Tasten gehalten sind: gemeinsame Toene klingen weiter
    void morph (std::vector<NoteOut>& out, int pos)
    {
        for (auto& h : held)
        {
            if (! h.active) continue;
            Chord c = build (cur.shape, h.key);
            if (c.n == 0) { c.root = h.c.root; }
            if (c == h.c) continue;
            Held old = h;
            h.c = c; h.snd.fill (false); h.wait.fill (0);
            for (int k = 0; k < old.c.n; ++k)
                if (old.snd[(size_t) k] && ! c.has (old.c.note[(size_t) k])) noteOff (out, pos, h.ch, old.c.note[(size_t) k]);
            if (cur.play != kArp)
                for (int k = 0; k < c.n; ++k)
                {
                    bool keep = false;
                    for (int j = 0; j < old.c.n; ++j) keep |= old.snd[(size_t) j] && old.c.note[(size_t) j] == c.note[(size_t) k];
                    if (keep) h.snd[(size_t) k] = true; else play (h, k, out, pos);
                }
            if (c.n > 0 && &h == latest() && numFresh < (int) fresh.size()) fresh[(size_t) numFresh++] = { c, true };
        }
    }

    void arp (double beat, double L, double eps, double spb, std::vector<NoteOut>& out, int pos)
    {
        if (arpOn >= 0 && --arpLeft <= 0) stopArp (out, pos);
        const Held* h = latest();
        if (! h) return;
        const double x = beat / L + eps;
        const long long cell = (long long) std::floor (x);
        bool fire = false;
        if (h->age != arpKey)
        {   // neue Taste: von vorn; kurz nach der Rasterlinie sofort, sonst auf der naechsten
            arpKey = h->age; arpStep = 0;
            fire = x - (double) cell < 0.35 && lastCell != cell;
            lastCell = cell;
        }
        else if (cell > lastCell || cell < lastCell - 1) { fire = true; lastCell = cell; }
        if (! fire || h->c.n == 0) return;
        stopArp (out, pos);
        arpOn = arpNote (h->c, arpStep++, cur.arpPat, cur.arpOct);
        arpCh = h->ch;
        noteOn (out, pos, arpCh, arpOn, h->vel);
        arpLeft = std::max (1, (int) std::lround (L * spb * std::clamp (cur.arpGate, 0.05, 1.0)));
    }
};
}
