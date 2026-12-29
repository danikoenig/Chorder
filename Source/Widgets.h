#pragma once

#include "PluginProcessor.h"
#include "Colours.h"

// Segment-Schalter (z.B. FWD | REV | PING | RND), an einen Choice-Parameter gebunden
class ChoiceSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceSwitch (juce::RangedAudioParameter& prm, juce::StringArray labelsIn, juce::Colour c)
        : labels (std::move (labelsIn)), colour (c),
          att (prm, [this] (float v) { selected = juce::roundToInt (v); repaint(); })
    {
        att.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace ChColours;
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (inset);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cardBorder);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        const int n = labels.size();
        const float w = r.getWidth() / (float) n;
        for (int i = 0; i < n; ++i)
        {
            auto seg = juce::Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight()).reduced (2.0f);
            const bool on = i == selected;
            if (on)
            {
                g.setColour (colour.withAlpha (0.9f));
                g.fillRoundedRectangle (seg, 4.0f);
            }
            else if (i == hover)
            {
                g.setColour (cardBorder);
                g.fillRoundedRectangle (seg, 4.0f);
            }
            g.setColour (on ? bgBottom : textDim);
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawFittedText (labels[i], seg.toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit (0, labels.size() - 1, (int) ((float) e.x / (float) getWidth() * (float) labels.size()));
        att.setValueAsCompleteGesture ((float) i);
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = (int) ((float) e.x / (float) getWidth() * (float) labels.size());
        if (h != hover) { hover = h; repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }

private:
    juce::StringArray labels;
    juce::Colour colour;
    int selected = 0, hover = -1;
    juce::ParameterAttachment att;
};

