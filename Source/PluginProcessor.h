#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
#include "ChordCore.h"

#ifndef CHORDER_INSTRUMENT
 #define CHORDER_INSTRUMENT 0
#endif

namespace ParamIDs
{
    inline const juce::String on { "on" }, type { "type" }, inv { "inv" }, voicing { "voicing" }, bass { "bass" };
    inline const juce::String key { "key" }, keyRoot { "keyroot" }, scale { "scale" }, custom { "custom" };
    inline const juce::String play { "play" }, strum { "strum" }, strumDir { "strumdir" };
    inline const juce::String arpRate { "arprate" }, arpPat { "arppat" }, arpOct { "arpoct" }, arpGate { "arpgate" };
    inline const juce::String velRnd { "velrnd" }, velDown { "veldown" }, velUp { "velup" };
    inline const juce::String bars { "bars" };
}

inline juce::String noteName (int midi) { return midi < 0 ? juce::String ("-") : juce::String (chd::pcName (midi)) + juce::String (midi / 12 - 2); }   // C3 = 60 (Bitwig / Ableton)

class ChorderProcessor : public juce::AudioProcessor
{
public:
    ChorderProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet().isDisabled() || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return CHORDER_INSTRUMENT ? "Chorder Instrument" : "Chorder"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return ! CHORDER_INSTRUMENT; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Bedienung aus dem GUI
    void initAll();
    void panic()              { panicFlag.store (true); }
    void toggleScaleNote (int degree);                  // Punkt in der KEY-Karte: Ton der Skala an/aus (wird zu Custom)
    chd::Settings settings() const;
    std::atomic<int> uiNote { -1 };                     // Taste, die mit der Maus gehalten wird

    // Die letzten acht gespielten Akkorde
    static constexpr int kHistory = 8;
    std::vector<chd::Chord> history() const;
    void clearHistory();
    juce::File writeMidiFile (bool wholeProgression) const;

    // Anzeige
    std::atomic<int> viewKey { -1 }, viewChanges { 0 };
    std::array<std::atomic<bool>, 128> viewSounding {};
    chd::Chord lastChord() const;                       // zuletzt gespielter Akkord (bleibt nach dem Loslassen stehen)

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void remember (const chd::Chord&, bool replaceLast);

    chd::Core core;
    std::vector<chd::NoteIn> inEvents;
    std::vector<chd::NoteOut> outEvents;
    juce::MidiBuffer outMidi;
    std::atomic<bool> panicFlag { false };
    std::atomic<double> lastBpm { 120.0 };
    std::atomic<int> barBeats { 4 };
    double sr = 44100.0;
    int uiHeld = -1;

    mutable juce::SpinLock histLock;
    std::array<chd::Chord, kHistory> hist {};
    int histCount = 0;
    std::array<chd::Core::Fresh, 16> pending {};              // falls das GUI gerade liest
    int numPending = 0;

    struct Raw { std::atomic<float> *on, *type, *inv, *voicing, *bass, *key, *keyRoot, *scale, *custom,
                                    *play, *strum, *strumDir, *arpRate, *arpPat, *arpOct, *arpGate, *bars, *velRnd, *velDown, *velUp; } raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChorderProcessor)
};
