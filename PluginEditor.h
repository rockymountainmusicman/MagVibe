#pragma once
#include "PluginProcessor.h"

// The panel, after Magi-Vibe 001, the hand-built pedal: hammered metal and black paint, with a 1930s jewel lamp for its light.
class MagVibeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MagVibeEditor (MagVibeProcessor&);
    ~MagVibeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Look : juce::LookAndFeel_V4
    {
        Look();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
        void drawLabel (juce::Graphics&, juce::Label&) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override { return marker (16.0f); }
        juce::Font getPopupMenuFont() override { return marker (17.0f); }
        juce::Font marker (float height) const { return juce::Font (juce::FontOptions (face).withHeight (height)); }
        juce::Typeface::Ptr face;
    };

    void timerCallback() override;
    void drawStill (juce::Graphics&);

    Look look;      // must stay the first member, so the controls are gone before it is
    static constexpr int baseW = 900, baseH = 600;
    juce::Component content;     // all controls live here and are scaled to the window size
    juce::Image still;           // the box and its paint, drawn once for each window size

    juce::ComboBox presetBox, modeBox, stereoBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, stereoAtt;
    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    void setupKnob (Knob&, const juce::String& id, const juce::String& title, const juce::String& suffix, int decimals, bool big = false);

    MagVibeProcessor& proc;
    Knob depth, rate, vol, boost, cells, lag, squash, drive, mix, detune, time, width;
    float led = 0.0f;
};
