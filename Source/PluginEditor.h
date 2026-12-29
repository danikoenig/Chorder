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

    juce::ToggleButton onButton { "CHORDS ON" }, keyButton, velButton;
    juce::TextButton initButton { "INIT" }, panicButton { "PANIC" }, clearButton { "CLEAR" };

    ChordGrid grid { processor };
    KeyDots dots { processor };
    Keys keys { processor };
    VelRange velRange { processor };
    DragTile chordTile { processor, false, "CHORD", ChColours::octCol }, progTile { processor, true, "PROGRESSION", ChColours::accent };

    std::unique_ptr<ChoiceSwitch> invSw, voiceSw, bassSw, playSw, dirSw, patSw, barsSw;
    juce::ComboBox rootBox, scaleBox, rateBox;
    Knob kStrum, kGate, kOct;
    std::unique_ptr<ButtonAtt> onAtt, keyAtt, velAtt;
    std::unique_ptr<ComboAtt> rootAtt, scaleAtt, rateAtt;

    juce::Rectangle<int> cardChord, cardKey, cardVoicing, cardPlay, cardOut, nameBox, chips;
    juce::Rectangle<int> lInv, lVoice, lBass, lVel, lA, lB, lBars;
    int shownPlay = -1, shownChanges = -1, shownKey = -1;
    bool shownHeld = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChorderEditor)
};
