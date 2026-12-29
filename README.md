# Chorder

One key in, a whole chord out. Free MIDI plugin for macOS (Apple Silicon), VST3, CLAP and Audio Unit. By Dani Koenig.
Chorder makes no sound of its own: put it before any synth.

![Chorder](docs/screenshot.png)

- **Chord**: 18 types, or eight families (triad, 7th, 9th ...) when the key decides between major and minor. Change it while you hold a key
- **Key**: root, 12 scales or your own (click the dots). OFF, FILTER (leaves out notes outside the key) or CONSTRAIN (every chord stays in the key). SHIFT moves the chords by steps of the scale
- **Voicing**: inversion, closed / open / drop 2 / wide, bass note one or two octaves lower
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
