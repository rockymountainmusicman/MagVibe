#include "PluginEditor.h"
#include "NameFont.h"

using namespace engraved;
using namespace engraved::colour;

namespace
{
    constexpr float w = 1000.0f, h = 508.0f, railY = 54.0f, shelfTop = 454.0f;
    constexpr float cx = 150.0f, glassTop = 206.0f, glassBottom = 388.0f;       // the lantern
    const juce::Rectangle<int> cabinet (292, 70, 674, 384);
    const juce::Rectangle<int> lit (4, 60, 282, 392);                           // what the lantern lights up
    const P flameAt (cx, 302.0f);

    juce::Path quad (float topHalf, float top, float bottomHalf, float bottom)
    {
        juce::Path p;
        p.addQuadrilateral (cx - topHalf, top, cx + topHalf, top, cx + bottomHalf, bottom, cx - bottomHalf, bottom);
        return p;
    }
    juce::Path glass() { return quad (52.0f, glassTop, 68.0f, glassBottom); }

    juce::Path hood()
    {
        juce::Path p;
        p.startNewSubPath (cx - 72.0f, glassTop);
        p.lineTo (cx - 60.0f, glassTop - 18.0f);
        p.quadraticTo (cx - 40.0f, glassTop - 58.0f, cx - 22.0f, glassTop - 62.0f);
        p.lineTo (cx + 22.0f, glassTop - 62.0f);
        p.quadraticTo (cx + 40.0f, glassTop - 58.0f, cx + 60.0f, glassTop - 18.0f);
        p.lineTo (cx + 72.0f, glassTop);
        p.closeSubPath();
        return p;
    }
    juce::Path handle()
    {
        juce::Path arc, p;
        arc.addCentredArc (cx, glassTop - 82.0f, 40.0f, 40.0f, 0.0f, -2.1f, 2.1f, true);
        juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (p, arc);
        return p;
    }
    const R chimney (cx - 18.0f, glassTop - 82.0f, 36.0f, 22.0f), foot (cx - 92.0f, shelfTop - 20.0f, 184.0f, 20.0f);
    juce::Path base() { return quad (74.0f, glassBottom, 86.0f, shelfTop - 20.0f); }
}

MagVibeEditor::MagVibeEditor (MagVibeProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    nameFace = juce::Typeface::createSystemTypefaceFor (nameplate::font, sizeof nameplate::font);
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);

    setupKnob (boost, "boost", "Boost",    " %",  0);
    setupKnob (cells, "cells", "Cells",    "",   0);
    setupKnob (speed, "speed", "Speed",    " Hz", 2);
    setupKnob (depth, "depth", "Depth",    " %",  0);
    setupKnob (lag,   "lag",   "Bulb Lag",  " %",  0);
    setupKnob (squash,"squash","Osc Shape"," %",  0);
    setupKnob (drive, "drive", "Drive",    " dB", 1);
    setupKnob (mix,   "mix",   "Dry / Wet", " %", 0);
    setupKnob (detune,"detune","Micro Pitch"," ct", 1);
    setupKnob (time,  "time",  "Time",     " ms", 1);
    setupKnob (width, "width", "Width",    " %",  0);
    setupKnob (wheel, "wheel", "Hidden Wheel", "", 0);
    setupKnob (level, "level", "Level",    " dB", 1);
    for (int i = 0; i < proc.getNumPresets(); ++i)
        presetBox.addItem (proc.getPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    modeBox.addItemList ({ "Tremolo", "Vibrato", "Full Pedal" }, 1);
    stereoBox.addItemList ({ "Mono", "Stereo" }, 1);
    content.addAndMakeVisible (stereoBox);
    content.addAndMakeVisible (modeBox);
    modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", modeBox);
    stereoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "stereo", stereoBox);
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };
    content.addAndMakeVisible (presetBox);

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

void MagVibeEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& t, const juce::String& suffix, int decimals)
{
    content.addAndMakeVisible (k.s);      // first, so its value box is made with our colours
    k.s.setTextValueSuffix (suffix);
    k.s.setNumDecimalPlacesToDisplay (decimals);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
    k.l.setText (t, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (look.fonts->titleFont (16.5f));
    k.l.setBorderSize ({});
    content.addAndMakeVisible (k.l);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.s);
}

void MagVibeEditor::drawStill (juce::Graphics& g)
{
    const Room room { w, h, railY, shelfTop };
    drawWall (g, look.theme, room);
    drawShelf (g, *look.fonts, room, "Optical Vibrato and Tremolo");
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (nameFace).withHeight (38.0f)));
    g.drawText ("MagVibe", R (20, 4, 260, 44), juce::Justification::centredLeft, false);

    // the lantern, without its light
    inked (g, handle(), steel, 2.6f, 0.4f, 4.0f);
    inked (g, box (chimney, 2.0f), steel, 2.6f, 0.5f, 3.6f);
    inked (g, base(), steel, 3.0f, 0.5f, 4.4f);
    inked (g, box (foot, 4.0f), steel, 3.0f, 0.5f, 4.0f);
    inked (g, hood(), steel, 3.0f, 0.5f, 4.4f);
    for (float x : { -34.0f, 0.0f, 34.0f })                 // vents
    {
        g.setColour (ink);
        g.fillEllipse (R (11.0f, 7.0f).withCentre ({ cx + x, glassTop - 13.0f }));
    }

    drawCabinet (g, look.theme.cabinet, cabinet.toFloat());
    g.setColour (ink);
    g.fillRect ((float) cabinet.getX() + 20.0f, (float) cabinet.getCentreY(), (float) cabinet.getWidth() - 40.0f, 1.0f);
}

void MagVibeEditor::drawLight (juce::Graphics& g)
{
    const float l = juce::jlimit (0.0f, 1.0f, led);
    {
        // the glow and the rays fall on the wallpaper, not on the lantern itself
        juce::Graphics::ScopedSaveState save (g);
        for (const auto& part : { handle(), hood(), base(), box (foot), box (chimney) })
        {
            juce::Path around (part);
            around.setUsingNonZeroWinding (false);
            around.addRectangle (lit.expanded (60));
            g.reduceClipRegion (around);
        }
        g.reduceClipRegion (lit);
        g.setGradientFill (juce::ColourGradient (light.withAlpha (0.85f * l), flameAt, light.withAlpha (0.0f), flameAt.translated (150.0f, 0), true));
        g.fillRect (lit);
        g.setColour (ink.withAlpha (0.25f + 0.75f * l));
        for (int side : { -1, 1 })
            for (float a : { -0.42f, -0.14f, 0.14f, 0.42f })
            {
                const float from = 88.0f + 10.0f * std::abs (a), to = from + 12.0f + 26.0f * l;
                const P dir ((float) side * std::cos (a), std::sin (a));
                juce::Path ray;
                ray.startNewSubPath (flameAt + dir * from);
                ray.lineTo (flameAt + dir * to);
                g.strokePath (ray, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
    }

    const auto pane = glass();
    g.setColour (juce::Colour (0xff6d5c3f).interpolatedWith (light, l));
    g.fillPath (pane);
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (pane);
        g.setGradientFill (juce::ColourGradient (paper.withAlpha (0.85f * l), flameAt, paper.withAlpha (0.0f), flameAt.translated (62.0f, 0), true));
        g.fillRect (pane.getBounds());
    }

    // the flame grows with the light
    juce::Path flame;
    const float fh = 26.0f + 20.0f * l, fw = 10.0f + 8.0f * l, y = flameAt.y + 34.0f;
    flame.startNewSubPath (flameAt.x, y - 2.0f * fh);
    flame.cubicTo (flameAt.x + fw * 0.4f, y - 1.4f * fh, flameAt.x + fw * 1.5f, y - 0.8f * fh, flameAt.x, y);
    flame.cubicTo (flameAt.x - fw * 1.5f, y - 0.8f * fh, flameAt.x - fw * 0.4f, y - 1.4f * fh, flameAt.x, y - 2.0f * fh);
    g.setColour (paper.withAlpha (0.45f + 0.55f * l));
    g.fillPath (flame);
    g.setColour (ink);
    g.strokePath (flame, juce::PathStrokeType (2.6f));
    g.fillRect (R (4.0f, 14.0f).withCentre ({ cx, y + 7.0f }));
    inked (g, box ({ cx - 20.0f, y + 12.0f, 40.0f, glassBottom - y - 12.0f }, 2.0f), steel, 2.4f, 0.5f, 3.6f);

    // the cage
    for (float t : { -0.62f, 0.62f })
        g.drawLine (cx + t * 52.0f, glassTop, cx + t * 68.0f, glassBottom, 5.0f);
    g.strokePath (pane, juce::PathStrokeType (5.0f));
}

void MagVibeEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    scene.paint (g, baseW, baseH, [this] (juce::Graphics& ig) { drawStill (ig); });
    drawLight (g);
}

void MagVibeEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    content.setBounds (0, 0, baseW, baseH);

    presetBox.setBounds (baseW - 230, 12, 210, 28);
    modeBox.setBounds (baseW - 368, 12, 128, 28);
    stereoBox.setBounds (baseW - 486, 12, 108, 28);

    std::vector<Knob*> rows[2] { { &boost, &cells, &speed, &depth, &lag, &squash, &drive }, { &mix, &detune, &time, &width, &wheel, &level } };
    auto area = cabinet.reduced (14, 0);
    const int rowH = area.getHeight() / 2;
    for (auto& row : rows)
    {
        auto line = area.removeFromTop (rowH).withTrimmedTop (18).withTrimmedBottom (12);
        const int cellW = line.getWidth() / (int) row.size();
        for (auto* k : row)
        {
            auto cell = line.removeFromLeft (cellW);
            k->l.setBounds (cell.removeFromTop (22));
            k->s.setBounds (cell);
        }
    }
}

void MagVibeEditor::timerCallback()
{
    const bool pedal = modeBox.getSelectedId() == 3;      // Boost belongs to the full pedal
    const bool stereo = stereoBox.getSelectedId() == 2;   // Micro Pitch, Time and Width belong to the stereo output
    const auto show = [] (Knob& k, bool on) { k.s.setEnabled (on); k.s.setAlpha (on ? 1.0f : 0.35f); k.l.setAlpha (on ? 1.0f : 0.35f); };
    show (boost, pedal); show (cells, pedal); show (detune, stereo); show (time, stereo); show (width, stereo);

    const float now = proc.ledDisplay.load();
    if (std::abs (now - led) < 0.004f) return;
    led = now;
    repaint (lit.transformedBy (juce::AffineTransform::scale ((float) getWidth() / (float) baseW)));
}
