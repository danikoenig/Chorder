# Chorder

One key in, a whole chord out. Free MIDI plugin for macOS (Apple Silicon), VST3, CLAP and Audio Unit. By Dani Koenig.
Chorder makes no sound of its own: put it before any synth.

![Chorder](docs/screenshot.png)

- **Chord**: 18 types. Every key plays the same chord type, like the chord section of The One. Change it while you hold a key
- **Key** (on / off, off by default): root and scale (major, minor, pentatonic and more), or your own scale by clicking the notes. When it is on, wrong notes move to the right place in the scale
- **Voicing**: inversion, closed / open / drop 2 / wide, bass note one or two octaves lower
- **Random velocity**: every note differs a little from the velocity you play, two handles set how far down and up
- **Play**: chord, strum (up, down, alternate) or arp in DAW tempo
- **MIDI drag-out**: the last chord, or the last eight chords as a progression

## Use

- **Bitwig**: put Chorder on an instrument track before the instrument.
- **Logic Pro**: MIDI FX slot > Audio Units > Dani Koenig > Chorder.
- **Ableton Live**: put **Chorder Instrument** on its own MIDI track. On the synth track set *MIDI From* to that track, below it *Chorder Instrument*, and *Monitor* to *In*.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build --config Release
g++ -std=c++17 -I Source tests/CoreTest.cpp -o coretest && ./coretest
```

GitHub Actions builds every push on `main`. A commit message with `[release]` creates a release.
