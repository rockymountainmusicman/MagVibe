#pragma once
#include "PluginProcessor.h"

class MagVibeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MagVibeEditor (MagVibeProcessor&);
    ~MagVibeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    juce::ComboBox presetBox, modeBox, stereoBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, stereoAtt;
    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    void setupKnob (Knob&, const juce::String& id, const juce::String& title, const juce::String& suffix, int decimals);

    MagVibeProcessor& proc;
    Knob boost, cells, speed, depth, lag, squash, drive, mix, detune, time, width, wheel, level;
    float led = 0.0f;
    juce::Rectangle<float> ledRect;
};
