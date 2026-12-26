#pragma once
#include "PluginProcessor.h"
#include "Engraved.h"

// The panel, after the plugin's icon: a lantern whose light swells and fades with the bulb inside the circuit.
class MagVibeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MagVibeEditor (MagVibeProcessor&);
    ~MagVibeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawStill (juce::Graphics&);
    void drawLight (juce::Graphics&);

    engraved::Look look { { engraved::colour::dusk, juce::Colour (0xffc4ad9d), engraved::colour::paper, engraved::colour::paper, 8, 0.07f } };   // must stay the first member

    static constexpr int baseW = 1000, baseH = 508;
    juce::Component content;     // all controls live here and are scaled to the window size
    engraved::Still scene;
    juce::Typeface::Ptr nameFace;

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
};
