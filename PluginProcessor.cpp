#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // component values from the schematic
    constexpr double kC2 = 0.10e-6, kC3 = 0.22e-6, kR6 = 1.5e6;
    constexpr double kRsource = 7.5e3;           // Q1 collector resistor R4 = source impedance seen by C2
    constexpr double kLedSupply = 6.8;           // 9 V minus LED forward drop and Q2 saturation (approx.)
    constexpr double kR11 = 1.8e3, kDepthPot = 25e3;
    constexpr double kGdark = 1.0 / 2.0e6;       // LDR in the dark ~2 Mohm
    constexpr double kLdrGain = 0.224e-3;        // siemens per mA^0.8: ~1.5 kohm at full LED current
    constexpr double kVolts = 1.0;               // plugin full scale = 1 V peak at the input
}

juce::AudioProcessorValueTreeState::ParameterLayout MagVibeProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "speed", 1 }, "Speed",
        NormalisableRange<float> (0.5f, 14.0f, 0.01f, 0.5f), 5.0f, AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Depth",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 70.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "lag", 1 }, "LDR Lag",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "squash", 1 }, "Osc Shape",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
        NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Dry/Wet",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "level", 1 }, "Level",
        NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 6.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    // last, so the parameters before it keep their order for host automation
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "Tremolo", "Vibrato", "Full Pedal" }, 0));
    // 0 % is the pedal as built: its booster has a fixed 5k resistor where the usual circuit has a 5k knob, which is the knob all the way down
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "boost", 1 }, "Boost",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "stereo", 1 }, "Output", StringArray { "Mono", "Stereo" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f, AudioParameterFloatAttributes().withLabel ("%")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "detune", 1 }, "Micro Pitch",
        NormalisableRange<float> (0.0f, 50.0f, 0.1f), 9.0f, AudioParameterFloatAttributes().withLabel ("cents")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "time", 1 }, "Time",
        NormalisableRange<float> (0.0f, 40.0f, 0.1f), 6.0f, AudioParameterFloatAttributes().withLabel ("ms")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "wheel", 1 }, "Hidden Wheel",
        NormalisableRange<float> (0.0f, 50.0f, 1.0f), 0.0f, AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? String ("Off") : String (roundToInt (v)) + " %"; })
            .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "cells", 1 }, "Cells", 1, magvibe::pedal::maxCells, 1));
    return { p.begin(), p.end() };
}

MagVibeProcessor::MagVibeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pSpeed  = apvts.getRawParameterValue ("speed");
    pDepth  = apvts.getRawParameterValue ("depth");
    pLag    = apvts.getRawParameterValue ("lag");
    pSquash = apvts.getRawParameterValue ("squash");
    pDrive  = apvts.getRawParameterValue ("drive");
    pMix    = apvts.getRawParameterValue ("mix");
    pLevel  = apvts.getRawParameterValue ("level");
    pMode   = apvts.getRawParameterValue ("mode");
    pBoost  = apvts.getRawParameterValue ("boost");
    pStereo = apvts.getRawParameterValue ("stereo");
    pWidth  = apvts.getRawParameterValue ("width");
    pDetune = apvts.getRawParameterValue ("detune");
    pTime   = apvts.getRawParameterValue ("time");
    pWheel  = apvts.getRawParameterValue ("wheel");
    pCells  = apvts.getRawParameterValue ("cells");
}

bool MagVibeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()))
        || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());   // mono in, stereo out
}

void MagVibeProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    lfoPhase = 0.0; light = 0.0f;
    for (int c = 0; c < kMaxCh; ++c) vC2[c] = i2p[c] = vC3[c] = i3p[c] = 0.0;
    bulb.reset(); pedalBulb.reset();
    for (auto& v : vibe) v.reset();
    for (int m = 0; m < numModes; ++m) { weight[m].reset (sr, 0.03); weight[m].setCurrentAndTargetValue (m == modeNow() ? 1.0f : 0.0f); }
    for (int k = 0; k < magvibe::pedal::maxCells; ++k) { cellMix[k].reset (sr, 0.05); cellMix[k].setCurrentAndTargetValue (k < pCells->load() ? 1.0f : 0.0f); }
    resetPedal();
    spread.prepare (sr);
    wheel.prepare (sr);
    mixSm.reset (sr, 0.03);   mixSm.setCurrentAndTargetValue (*pMix * 0.01f);
    levelSm.reset (sr, 0.03); levelSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) *pLevel));
    driveSm.reset (sr, 0.03); driveSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) *pDrive));
}

void MagVibeProcessor::resetPedal()
{
    striker::Params bp; bp.boost = pBoost->load() * 0.01; bp.match = false;
    fetzerIdle = magvibe::fetzer::drain (0.0);
    for (int c = 0; c < kMaxCh; ++c)
    {
        booster[c].restart(); booster[c].prepare (sr, bp); booster[c].setLevel (bp);
        splitter[c].reset(); for (auto& v : pedalVibe[c]) v.reset();
        fetzer[c].reset (magvibe::fetzer::drain); fetzerComp[c].reset (fetzerIdle);
        for (auto& d : pedalDry[c]) d.reset();
        dcX[c] = dcY[c] = 0.0;
    }
    solvePedalGain (pBoost->load());
    pedalGainNow = pedalGain;
}

// How far the volume knob in front of the JFET is open for a picked note (0.2 V) to come out as loud as it went in. The JFET makes
// up about 14 dB, so that is well down, which keeps the JFET clean. It also makes Boost change the tone and not the volume.
void MagVibeProcessor::solvePedalGain (float boost)
{
    if (juce::approximatelyEqual (boost, solvedBoost)) return;
    solvedBoost = boost;
    const double Rs = striker::knobOhms (boost * 0.01), vg = striker::bias (Rs).vg, idle = striker::drain (vg, Rs);
    const ufx::adaa::AsymSoftLimit limit { 2.7, 6.0 };
    constexpr int n = 48;
    double v[n], mean = 0.0, power = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double x = 0.2 * std::sin (juce::MathConstants<double>::twoPi * (i + 0.5) / n);
        v[i] = limit.f (striker::drain (vg + x, Rs) - idle);
        mean += v[i] / n;
    }
    for (double y : v) power += (y - mean) * (y - mean) / n;
    const double jfetGain = (magvibe::fetzer::drain (-0.001) - magvibe::fetzer::drain (0.001)) / 0.002;
    pedalGain = 0.2 * std::sqrt (0.5) / (std::sqrt (power) * jfetGain);
}

void MagVibeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (buffer.getNumChannels(), kMaxCh);
    if (getTotalNumInputChannels() == 1 && nch == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);   // mono in, stereo out: same signal on both sides
    else
        for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i) buffer.clear (i, 0, n);
    if (nch == 0 || n == 0) return;

    for (int m = 0; m < numModes; ++m)
    {
        if (m == fullPedal && m == modeNow() && weight[m].getTargetValue() < 0.5f && ! weight[m].isSmoothing()) resetPedal();
        weight[m].setTargetValue (m == modeNow() ? 1.0f : 0.0f);
    }
    mixSm.setTargetValue (pMix->load() * 0.01f);
    levelSm.setTargetValue (juce::Decibels::decibelsToGain (pLevel->load()));
    driveSm.setTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));

    const double T = 1.0 / sr;
    const float wheelAmount = pWheel->load() * 0.01f * juce::jmin (1.0f, pMix->load() * 0.02f);     // nothing left at Dry/Wet 0
    const double inc = (double) pSpeed->load() * wheel.drift (wheelAmount) * T;
    const float lag = pLag->load() * 0.01f;
    const float atk = 1.0f - std::exp (-1.0f / (float) (sr * (0.005 + 0.015 * lag)));    // LDR lights up quickly...
    const float rel = 1.0f - std::exp (-1.0f / (float) (sr * (0.020 + 0.120 * lag)));    // ...and relaxes slowly

    // Depth pot is a rheostat in series with the LED: more depth = less resistance = more LED current
    const double depth = pDepth->load() * 0.01;
    const double iMaxmA = 1000.0 * kLedSupply / (kR11 + kDepthPot * (1.0 - depth));
    const double k = 1.0 + 3.0 * (double) pSquash->load() * 0.01;       // oscillator overdrive: 1 = sine, 4 = nearly square

    // fixed circuit constants
    const double b2 = T / (2.0 * kC2), b3 = T / (2.0 * kC3);
    const double Gs = 1.0 / (kRsource + b2), G3 = 1.0 / b3, G6 = 1.0 / kR6;
    const double Kc = G3 * G6 / (G6 + G3);
    bulb.prepare (sr, lag); pedalBulb.prepare (sr, lag);
    const double vibLoad = b2 * G6, pedalLoad = b2 * (G6 + 1.0 / magvibe::fetzer::gateOhms);
    solvePedalGain (pBoost->load());
    striker::Params boostParams; boostParams.boost = pBoost->load() * 0.01; boostParams.match = false;
    for (auto& b : booster) b.setLevel (boostParams);
    double swing = 0.0;
    for (int k = 1; k < magvibe::pedal::maxCells; ++k) cellMix[k].setTargetValue (k < pCells->load() ? 1.0f : 0.0f);
    spread.set (pStereo->load() > 0.5f ? pWidth->load() * 0.01 : 0.0, pDetune->load(), pTime->load());
    const double pedalGlide = 1.0 - std::exp (-1.0 / (0.02 * sr)), dcPole = std::exp (-juce::MathConstants<double>::twoPi * 5.0 / sr);

    float* data[kMaxCh] = { buffer.getWritePointer (0), nch > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int i = 0; i < n; ++i)
    {
        // Q2 phase-shift oscillator -> LED current -> LDR illumination
        const double s = std::sin (juce::MathConstants<double>::twoPi * lfoPhase);
        lfoPhase += inc;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        const double u = juce::jlimit (0.0, 1.0, 0.5 + 0.5 * k * s);
        const float target = (float) (iMaxmA * u);
        light += (target - light) * (target > light ? atk : rel);
        const double GL = kGdark + kLdrGain * std::pow (juce::jmax (1.0e-6, (double) light), 0.8);

        const double denom = Gs + GL + Kc;
        const float wTrem = weight[tremolo].getNextValue(), wVib = weight[vibrato].getNextValue(), wPedal = weight[fullPedal].getNextValue();
        pedalGainNow += (pedalGain - pedalGainNow) * pedalGlide;
        const double gT = b2 * magvibe::ldrConductance (bulb.process (2.0 * u - 1.0, depth));
        const double gP = b2 * magvibe::pedal::ldrConductance (pedalBulb.follow (magvibe::pedal::ledLight (2.0 * u - 1.0, depth)));
        const float mix = mixSm.getNextValue(), level = levelSm.getNextValue(), drive = driveSm.getNextValue();

        float cell[magvibe::pedal::maxCells] {};
        for (int k = 1; k < magvibe::pedal::maxCells; ++k) cell[k] = cellMix[k].getNextValue();

        for (int c = 0; c < nch; ++c)
        {
            const float dry = data[c][i];

            // Q1: inverting stage, gain ~1, asymmetric clipping (about +2.7 V up, -6 V down at the collector)
            double col = -(double) dry * drive * kVolts;
            col = col > 0.0 ? 2.7 * std::tanh (col / 2.7) : 6.0 * std::tanh (col / 6.0);

            // C2 / LDR / C3 / R6 network, solved with the trapezoidal rule
            const double a  = vC2[c] + b2 * i2p[c];
            const double a3 = vC3[c] + b3 * i3p[c];
            const double Vx = (Gs * (col - a) + Kc * a3) / denom;
            const double Vo = G3 * (Vx - a3) / (G6 + G3);
            const double i2 = Gs * (col - a - Vx);
            const double i3 = G3 * (Vx - Vo - a3);
            vC2[c] = a + b2 * i2;  i2p[c] = i2;
            vC3[c] = a3 + b3 * i3; i3p[c] = i3;

            const float wet = (float) (-Vo / kVolts) / drive;        // undo the stage inversion; drive only affects the clipping
            const float trem = (dry * (1.0f - mix) + wet * mix) * level;

            // Vibrato: the same signal through the LDR phase shifter. The tremolo network loses about 6 dB, which the default
            // Level makes up; the phase shifter loses nothing, so it is halved to come out at the same loudness.
            const float bent = (float) (-vibe[c].process (col, gT, vibLoad) / kVolts) / drive;
            const float vibOut = (dry * (1.0f - mix) + bent * mix) * 0.5f * level;
            float pedalOut = 0.0f;
            if (wPedal > 0.0f)
            {
                // Clean at low Boost, dirtier as it rises: booster, phase splitter, LDR and C2, the volume knob, then the JFET. The booster and
                // the JFET both turn the signal over, so the splitter sees it upside down (booster[] itself keeps it upright).
                const double boosted = booster[c].process (juce::jlimit (-16.0, 16.0, (double) dry * drive * kVolts), boostParams, swing);
                double vibrato = splitter[c].process (-boosted);
                for (int k = 1; k < magvibe::pedal::maxCells; ++k)
                    if (cell[k] > 0.0f) vibrato += (pedalVibe[c][k].process (vibrato, gP * magvibe::pedal::smallerCap[k], 0.0) - vibrato) * cell[k];
                    else pedalVibe[c][k].reset();
                vibrato = pedalVibe[c][0].process (vibrato, gP, pedalLoad);
                const double gate = vibrato * pedalGainNow * 0.5 * level / drive;      // Level is the pedal's volume knob, ahead of the JFET
                const double drain = fetzerComp[c].process (fetzer[c].process (gate, magvibe::fetzer::drain)) - fetzerIdle;
                dcY[c] = dcPole * (dcY[c] + drain - dcX[c]);  dcX[c] = drain;       // the output capacitor
                const float d = (float) pedalDry[c][2].process (pedalDry[c][1].process (pedalDry[c][0].process (dry)));
                pedalOut = d * (1.0f - mix) * 0.5f * level + (float) dcY[c] * mix;
            }
            data[c][i] = wTrem >= 1.0f ? trem : trem * wTrem + vibOut * wVib + pedalOut * wPedal;
        }
        if (nch == 2) spread.process (data[0][i], data[1][i]);
    }
    wheel.process (data[0], nch == 2 ? data[1] : data[0], n, wheelAmount, 2.5f);
    ledDisplay.store (modeNow() == fullPedal ? (float) std::pow (pedalBulb.value(), 0.5) : modeNow() == vibrato ? (float) bulb.value() : (float) juce::jlimit (0.0, 1.0, (double) light / 3.9));
}

namespace
{
    struct Preset { juce::String name; std::vector<std::pair<juce::String, float>> values; };

    const std::vector<Preset>& presetTable()
    {
        static const std::vector<Preset> t {
        { "Default", {  } },
        { "Magi-Vibe 001", { { "mode", 2.0f }, { "cells", 4.0f }, { "boost", 0.0f }, { "speed", 4.2f }, { "depth", 100.0f }, { "lag", 10.0f }, { "mix", 50.0f } } },
        { "Slow Vibrato", { { "mode", 1.0f }, { "speed", 3.0f }, { "depth", 60.0f }, { "lag", 70.0f }, { "squash", 10.0f }, { "drive", 0.0f } } },
        { "Smooth Tremolo", { { "mode", 0.0f }, { "speed", 5.5f }, { "depth", 80.0f }, { "lag", 60.0f }, { "squash", 20.0f } } },
        { "Fast Chop", { { "mode", 0.0f }, { "speed", 10.0f }, { "depth", 90.0f }, { "lag", 15.0f }, { "squash", 80.0f } } },
        { "Squarewave Stutter", { { "mode", 0.0f }, { "speed", 7.0f }, { "depth", 100.0f }, { "lag", 5.0f }, { "squash", 100.0f }, { "drive", 6.0f } } },
        { "Dirty Throb", { { "mode", 0.0f }, { "speed", 4.0f }, { "depth", 85.0f }, { "lag", 40.0f }, { "squash", 40.0f }, { "drive", 12.0f } } },
        { "Subtle Shimmer", { { "mode", 0.0f }, { "speed", 6.0f }, { "depth", 30.0f }, { "lag", 80.0f }, { "squash", 0.0f }, { "mix", 70.0f } } },
        { "Hand-Built Pedal", { { "mode", 2.0f }, { "boost", 0.0f }, { "speed", 4.2f }, { "depth", 75.0f }, { "lag", 5.0f } } },
        { "Pushed Pedal", { { "mode", 2.0f }, { "boost", 50.0f }, { "speed", 4.2f }, { "depth", 75.0f }, { "lag", 5.0f } } },
        { "Four-Cell Vibrato", { { "mode", 2.0f }, { "cells", 4.0f }, { "boost", 0.0f }, { "speed", 5.5f }, { "depth", 100.0f }, { "lag", 10.0f } } },
        { "Warm Wobble", { { "mode", 1.0f }, { "speed", 5.0f }, { "depth", 100.0f }, { "lag", 30.0f }, { "squash", 10.0f } } },
        { "Swirl", { { "mode", 1.0f }, { "speed", 1.2f }, { "depth", 100.0f }, { "lag", 60.0f }, { "squash", 0.0f }, { "mix", 50.0f } } },
        { "Wide Vibrato", { { "mode", 1.0f }, { "speed", 4.5f }, { "depth", 80.0f }, { "lag", 40.0f }, { "stereo", 1.0f } } },
        { "Wide Hand-Built Pedal", { { "mode", 2.0f }, { "boost", 0.0f }, { "speed", 4.2f }, { "depth", 75.0f }, { "lag", 5.0f }, { "stereo", 1.0f } } },
        { "Wide Tremolo", { { "mode", 0.0f }, { "speed", 5.5f }, { "depth", 80.0f }, { "lag", 60.0f }, { "squash", 20.0f }, { "stereo", 1.0f }, { "width", 80.0f } } },
        { "Vibrato on the Wheel", { { "mode", 1.0f }, { "speed", 3.2f }, { "depth", 70.0f }, { "lag", 60.0f }, { "squash", 10.0f }, { "wheel", 20.0f } } }
        };
        return t;
    }
}

int MagVibeProcessor::getNumPresets() const { return (int) presetTable().size(); }

juce::String MagVibeProcessor::getPresetName (int index) const
{
    const auto& t = presetTable();
    return juce::isPositiveAndBelow (index, (int) t.size()) ? t[(size_t) index].name : juce::String();
}

void MagVibeProcessor::applyPreset (int index)
{
    const auto& t = presetTable();
    if (! juce::isPositiveAndBelow (index, (int) t.size())) return;

    // every parameter goes back to its default first, except the ones a preset should not change
    const juce::StringArray keep { "level" };
    for (auto* prm : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! keep.contains (p->paramID))
                p->setValueNotifyingHost (p->getDefaultValue());

    for (const auto& kv : t[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

juce::AudioProcessorEditor* MagVibeProcessor::createEditor() { return new MagVibeEditor (*this); }

void MagVibeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void MagVibeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            // settings saved before Vibrato mode, stereo or Hidden Wheel existed keep the sound they were made with
            const bool hasMode = xml->getChildByAttribute ("id", "mode") != nullptr;
            const bool hasCells = xml->getChildByAttribute ("id", "cells") != nullptr;
            const bool hasStereo = xml->getChildByAttribute ("id", "stereo") != nullptr;
            const bool hasWheel = xml->getChildByAttribute ("id", "wheel") != nullptr;
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            if (! hasCells)
                if (auto* p = apvts.getParameter ("cells")) p->setValueNotifyingHost (0.0f);      // one cell
            if (! hasMode)
                if (auto* p = apvts.getParameter ("mode")) p->setValueNotifyingHost (0.0f);
            if (! hasStereo)
                if (auto* p = apvts.getParameter ("stereo")) p->setValueNotifyingHost (0.0f);
            if (! hasWheel)
                if (auto* p = apvts.getParameter ("wheel")) p->setValueNotifyingHost (0.0f);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MagVibeProcessor(); }
