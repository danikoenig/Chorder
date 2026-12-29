#pragma once
#include "PluginProcessor.h"
#include "FrameOverlay.h"
#include "Look.h"
#include "Knob.h"
#include "Widgets.h"
#include "Panels.h"

class ChorderEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    FrameOverlay frameOverlay;
public:
    explicit ChorderEditor (ChorderProcessor&);
    ~ChorderEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;   // oeffentlich fuer tests/GuiSnapshot.cpp

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ChoiceSwitch> makeSwitch (const juce::String& id, juce::StringArray labels, juce::Colour, const juce::String& tip);

    ChorderProcessor& processor;
    ChLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 700 };
    float scale = 1.0f;

    juce::ToggleButton onButton { "CHORDS ON" };
    juce::TextButton initButton { "INIT" }, panicButton { "PANIC" }, clearButton { "CLEAR" };
    juce::TextButton rootPrev { "<" }, rootNext { ">" }, shiftDown { "-" }, shiftUp { "+" };

    ChordGrid grid { processor };
    KeyDots dots { processor };
    Keys keys { processor };
    DragTile chordTile { processor, false, "CHORD", ChColours::octCol }, progTile { processor, true, "PROGRESSION", ChColours::accent };

    std::unique_ptr<ChoiceSwitch> keyModeSw, invSw, voiceSw, bassSw, playSw, dirSw, patSw, barsSw;
    juce::ComboBox scaleBox, rateBox;
    Knob kStrum, kGate, kOct;
    std::unique_ptr<ButtonAtt> onAtt;
    std::unique_ptr<ComboAtt> scaleAtt, rateAtt;

    juce::Rectangle<int> cardChord, cardKey, cardVoicing, cardPlay, cardOut, rootBox, shiftBox, nameBox, chips;
    juce::Rectangle<int> lInv, lVoice, lBass, lShift, lA, lB, lBars;
    int shownPlay = -1, shownChanges = -1, shownRoot = -1, shownShift = 99, shownMode = -1;
    bool shownHeld = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChorderEditor)
};
