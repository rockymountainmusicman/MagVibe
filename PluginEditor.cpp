#include "PluginEditor.h"
#include "HammeredMetal.h"
#include "Lettering.h"

namespace
{
    using R = juce::Rectangle<float>;
    using P = juce::Point<float>;
    const juce::Colour blackPaint (0xff0b0c0e), pointer (0xffd8301f), chalk (0xfff1efe8);
    const P lamp (450.0f, 343.0f);
    constexpr float lens = 21.0f;

    juce::Path lettered (const char* text, P topLeft, float scale)
    {
        auto p = juce::Drawable::parseSVGPath (text);
        p.applyTransform (juce::AffineTransform::scale (scale).translated (topLeft));
        return p;
    }

    // glossy black paint on bare metal: a thin light edge below, where the paint stands up
    void painted (juce::Graphics& g, const juce::Path& p)
    {
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.fillPath (p, juce::AffineTransform::translation (0.9f, 1.3f));
        g.setColour (blackPaint);
        g.fillPath (p);
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (p);
        const auto b = p.getBounds();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), b.getX(), b.getY(), juce::Colours::transparentWhite, b.getX(), b.getCentreY(), false));
        g.fillRect (b);
    }

    // 1930s streamlining: three speed lines on each side of the lamp, the middle one longest
    juce::Path speedLines()
    {
        juce::Path p;
        for (float side : { -1.0f, 1.0f })
            for (int i = -1; i <= 1; ++i)
            {
                const float y = lamp.y + 11.0f * (float) i, from = i == 0 ? 42.0f : 40.0f, to = i == 0 ? 98.0f : 78.0f, t = 2.6f;
                p.startNewSubPath (lamp.x + side * from, y - t);
                p.lineTo (lamp.x + side * (to - 5.0f), y - t);
                p.quadraticTo (lamp.x + side * to, y - t, lamp.x + side * to, y);
                p.quadraticTo (lamp.x + side * to, y + t, lamp.x + side * (to - 5.0f), y + t);
                p.lineTo (lamp.x + side * from, y + t);
                p.closeSubPath();
            }
        return p;
    }
}

MagVibeEditor::Look::Look() : face (juce::Typeface::createSystemTypefaceFor (lettering::marker, sizeof lettering::marker))
{
    setColour (juce::Slider::textBoxTextColourId, chalk);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, pointer.withAlpha (0.6f));
    setColour (juce::ComboBox::textColourId, chalk);
    setColour (juce::ComboBox::arrowColourId, pointer);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff17191c));
    setColour (juce::PopupMenu::textColourId, chalk);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pointer.darker (0.3f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

// the black skirted knobs of the pedal, with their red teardrop
void MagVibeEditor::Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto area = R ((float) x, (float) y, (float) w, (float) h);
    const float r = 0.5f * juce::jmin (area.getWidth(), area.getHeight()) - 5.0f;
    const P c = area.getCentre();
    const auto disc = [&] (float radius, P at) { return R (2.0f * radius, 2.0f * radius).withCentre (at); };

    for (int i = 4; i > 0; --i)      // its shadow on the metal
    {
        g.setColour (juce::Colours::black.withAlpha (0.11f));
        g.fillEllipse (disc (r + (float) i * 0.6f, c.translated (r * 0.05f, r * 0.05f + (float) i * 0.8f)));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3d42), c.x - r * 0.6f, c.y - r, juce::Colour (0xff08090a), c.x + r * 0.5f, c.y + r, false));
    g.fillEllipse (disc (r, c));
    g.setColour (juce::Colour (0xff131417));
    g.fillEllipse (disc (r * 0.94f, c));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff08090a), c.x - r * 0.5f, c.y - r * 0.7f, juce::Colour (0xff34363b), c.x + r * 0.5f, c.y + r * 0.8f, false));
    g.fillEllipse (disc (r * 0.76f, c));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff33353a), c.x - r * 0.4f, c.y - r * 0.6f, juce::Colour (0xff141518), c.x + r * 0.4f, c.y + r * 0.6f, false));
    g.fillEllipse (disc (r * 0.70f, c));

    juce::Path drop;                 // round at the middle of the knob, its point at the rim
    const float b = r * 0.24f;
    drop.startNewSubPath (0.0f, -r * 0.97f);
    drop.cubicTo (b * 0.25f, -r * 0.62f, b, -r * 0.44f, b, -r * 0.16f);
    drop.cubicTo (b, r * 0.16f, -b, r * 0.16f, -b, -r * 0.16f);
    drop.cubicTo (-b, -r * 0.44f, -b * 0.25f, -r * 0.62f, 0.0f, -r * 0.97f);
    drop.closeSubPath();
    g.setColour (s.isMouseOverOrDragging() ? pointer.brighter (0.25f) : pointer);
    g.fillPath (drop, juce::AffineTransform::rotation (start + pos * (end - start)).translated (c));
}

void MagVibeEditor::Look::drawLabel (juce::Graphics& g, juce::Label& l)
{
    if (l.isBeingEdited()) return;
    const bool value = dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr;
    const auto b = l.getLocalBounds().toFloat();
    if (value)      // the number sits on a small painted patch, so it reads on the metal
    {
        const auto font = marker (b.getHeight() * 0.80f);
        const float tw = juce::GlyphArrangement::getStringWidth (font, l.getText()) + 14.0f;
        g.setColour (blackPaint.withAlpha (0.80f));
        g.fillRoundedRectangle (b.withSizeKeepingCentre (juce::jmin (tw, b.getWidth()), b.getHeight() - 1.0f), 5.0f);
        g.setColour (chalk);
        g.setFont (font);
        g.drawText (l.getText(), b, juce::Justification::centred, false);
        return;
    }
    g.setFont (l.getFont());
    if (dynamic_cast<juce::ComboBox*> (l.getParentComponent()) != nullptr)
    {
        g.setColour (chalk);
        g.drawText (l.getText(), b.withTrimmedLeft (6.0f), l.getJustificationType(), true);
        return;
    }
    g.setColour (juce::Colours::white.withAlpha (0.30f));
    g.drawText (l.getText(), b.translated (0.8f, 1.2f), l.getJustificationType(), false);
    g.setColour (blackPaint);
    g.drawText (l.getText(), b, l.getJustificationType(), false);
}

void MagVibeEditor::Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto b = R ((float) w, (float) h).reduced (1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.fillRoundedRectangle (b.translated (0.6f, 1.0f), 6.0f);
    g.setColour (blackPaint);
    g.fillRoundedRectangle (b, 6.0f);
    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = 0.5f * (float) h;
    arrow.addTriangle (ax - 5.0f, ay - 3.0f, ax + 5.0f, ay - 3.0f, ax, ay + 4.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

MagVibeEditor::MagVibeEditor (MagVibeProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);

    // the three knobs of the pedal, by the pedal's names
    setupKnob (depth, "depth", "DEPTH", " %",  0, true);
    setupKnob (rate,  "speed", "RATE",  " Hz", 2, true);
    setupKnob (vol,   "level", "VOL",   " dB", 1, true);

    setupKnob (boost, "boost", "Boost",       " %",  0);
    setupKnob (cells, "cells", "Cells",       "",    0);
    setupKnob (lag,   "lag",   "Bulb Lag",    " %",  0);
    setupKnob (squash,"squash","Osc Shape",   " %",  0);
    setupKnob (drive, "drive", "Drive",       " dB", 1);
    setupKnob (mix,   "mix",   "Dry / Wet",   " %",  0);
    setupKnob (detune,"detune","Micro Pitch", " ct", 1);
    setupKnob (time,  "time",  "Time",        " ms", 1);
    setupKnob (width, "width", "Width",       " %",  0);

    for (int i = 0; i < proc.getNumPresets(); ++i)
        presetBox.addItem (proc.getPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    modeBox.addItemList ({ "Tremolo", "Vibrato", "Full Pedal" }, 1);
    stereoBox.addItemList ({ "Mono", "Stereo" }, 1);
    for (auto* box : { &presetBox, &modeBox, &stereoBox })
        content.addAndMakeVisible (box);
    modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", modeBox);
    stereoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "stereo", stereoBox);
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };

    setOpaque (true);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}

MagVibeEditor::~MagVibeEditor()
{
    stopTimer();
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MagVibeEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& t, const juce::String& suffix, int decimals, bool big)
{
    content.addAndMakeVisible (k.s);      // first, so its value box is made with our colours
    k.s.setTextValueSuffix (suffix);
    k.s.setNumDecimalPlacesToDisplay (decimals);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, big ? 22 : 20);
    k.l.setText (t, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (look.marker (big ? 31.0f : 19.5f));
    k.l.setBorderSize ({});
    k.l.setInterceptsMouseClicks (false, false);
    content.addAndMakeVisible (k.l);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.s);
}

void MagVibeEditor::drawStill (juce::Graphics& g)
{
    const R box ((float) baseW, (float) baseH);
    g.drawImage (hammered::metal (baseW, baseH, juce::jlimit (1.0f, 2.0f, (float) still.getWidth() / (float) baseW)), box);

    // the rolled edges of the box
    for (int i = 0; i < 9; ++i)
    {
        const float a = 1.0f - (float) i / 9.0f;
        g.setColour (juce::Colours::black.withAlpha (0.34f * a * a));
        g.drawRect (box.reduced ((float) i), 1.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawRoundedRectangle (box.reduced (8.0f), 12.0f, 1.2f);

    painted (g, lettered (lettering::name, { 204.0f, 186.0f }, 1.0f));
    painted (g, lettered (lettering::signature, { 826.0f, 532.0f }, 0.52f));
    painted (g, speedLines());

    // the lamp's holder: stepped chrome rings, as on a 1930s radio
    const auto ring = [&] (float radius, juce::uint32 top, juce::uint32 bottom)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (top), lamp.x - radius * 0.6f, lamp.y - radius, juce::Colour (bottom), lamp.x + radius * 0.6f, lamp.y + radius, false));
        g.fillEllipse (R (2.0f * radius, 2.0f * radius).withCentre (lamp));
    };
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (R (72.0f, 72.0f).withCentre (lamp.translated (1.5f, 2.5f)));
    ring (35.0f, 0xff0b0c0e, 0xff0b0c0e);
    ring (33.5f, 0xfff6f7f8, 0xff666a70);
    ring (29.5f, 0xff4a4d52, 0xffd8dade);
    ring (28.0f, 0xfff0f1f3, 0xff7b7f85);
    ring (24.0f, 0xff33353a, 0xffb9bcc1);
    ring (22.5f, 0xff0b0c0e, 0xff0b0c0e);
}

void MagVibeEditor::paint (juce::Graphics& g)
{
    const float scale = (float) getWidth() / (float) baseW, pixels = juce::jlimit (1.0f, 2.0f * scale, scale * g.getInternalContext().getPhysicalPixelScaleFactor());
    const int w = juce::roundToInt ((float) baseW * pixels), h = juce::roundToInt ((float) baseH * pixels);
    if (still.getWidth() != w || still.getHeight() != h)
    {
        still = juce::Image (juce::Image::RGB, w, h, true);
        juce::Graphics ig (still);
        ig.addTransform (juce::AffineTransform::scale ((float) w / (float) baseW, (float) h / (float) baseH));
        drawStill (ig);
    }
    g.drawImage (still, getLocalBounds().toFloat());

    // the red LED
    g.addTransform (juce::AffineTransform::scale (scale));
    const float l = juce::jlimit (0.0f, 1.0f, led);
    const auto red = [l] (float shade) { return juce::Colour (0xff2a0403).interpolatedWith (juce::Colour (0xffff3a1e), juce::jlimit (0.0f, 1.0f, 0.10f + 0.20f * shade + l * (0.55f + 0.45f * shade))); };
    // a cut glass jewel: eight facets around a flat top, each catching the light differently
    const auto corner = [] (float radius, int i) { const float a = juce::MathConstants<float>::twoPi * ((float) i + 0.5f) / 8.0f; return lamp + P (std::sin (a), -std::cos (a)) * radius; };
    g.setColour (red (0.2f));
    g.fillEllipse (R (2.0f * lens, 2.0f * lens).withCentre (lamp));
    static constexpr float shade[] { 0.55f, 0.20f, 0.05f, 0.15f, 0.35f, 0.60f, 0.85f, 1.0f };
    juce::Path top;
    for (int i = 0; i < 8; ++i)
    {
        juce::Path facet;
        facet.addQuadrilateral (corner (lens, i).x, corner (lens, i).y, corner (lens, i + 1).x, corner (lens, i + 1).y,
                                corner (11.5f, i + 1).x, corner (11.5f, i + 1).y, corner (11.5f, i).x, corner (11.5f, i).y);
        g.setColour (red (shade[i]));
        g.fillPath (facet);
        if (i == 0) top.startNewSubPath (corner (11.5f, i)); else top.lineTo (corner (11.5f, i));
    }
    top.closeSubPath();
    g.setGradientFill (juce::ColourGradient (red (1.0f).interpolatedWith (juce::Colour (0xffffc9a8), 0.7f * l), lamp, red (0.6f), lamp.translated (12.0f, 6.0f), true));
    g.fillPath (top);
    g.setColour (juce::Colours::white.withAlpha (0.35f + 0.25f * l));
    g.fillEllipse (R (6.0f, 3.5f).withCentre (lamp.translated (-9.5f, -12.5f)));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3b1d).withAlpha (0.55f * l), lamp, juce::Colour (0x00ff3b1d), lamp.translated (86.0f, 0.0f), true));
    g.fillEllipse (R (172.0f, 172.0f).withCentre (lamp));
}

void MagVibeEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    content.setBounds (0, 0, baseW, baseH);

    int x = 150;
    for (auto* k : { &depth, &rate, &vol })
    {
        k->s.setBounds (x - 62, 18, 124, 132);
        k->l.setBounds (x - 62, 150, 124, 30);
        x += 300;
    }
    modeBox.setBounds (62, 328, 142, 30);
    stereoBox.setBounds (214, 328, 118, 30);
    presetBox.setBounds (568, 328, 270, 30);

    const int cell = 91;
    x = 36;
    for (auto* k : { &boost, &cells, &lag, &squash, &drive, &mix, &detune, &time, &width })
    {
        k->s.setBounds (x, 432, cell, 92);
        k->l.setBounds (x - 4, 408, cell + 8, 22);
        x += cell + 1;
    }
}

void MagVibeEditor::timerCallback()
{
    const bool pedal = modeBox.getSelectedId() == 3;      // Boost and Cells belong to the full pedal
    const bool stereo = stereoBox.getSelectedId() == 2;   // Micro Pitch, Time and Width belong to the stereo output
    const auto show = [] (Knob& k, bool on) { k.s.setEnabled (on); k.s.setAlpha (on ? 1.0f : 0.45f); k.l.setAlpha (on ? 1.0f : 0.5f); };
    show (boost, pedal); show (cells, pedal); show (detune, stereo); show (time, stereo); show (width, stereo);

    const float now = proc.ledDisplay.load();
    if (std::abs (now - led) < 0.004f) return;
    led = now;
    repaint ((R (174.0f, 174.0f).withCentre (lamp) * ((float) getWidth() / (float) baseW)).getSmallestIntegerContainer());
}
