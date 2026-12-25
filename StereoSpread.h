#pragma once
// MagVibe's stereo image: TheMitch's micro pitch voices around the pedal. JUCE-free.
//
// The pedal itself stays in the centre. The left side gets a copy shifted up a few cents, the right side a copy shifted down, each
// a little late (Time). Width sets how loud the copies are; the gain is trimmed so that turning it up does not turn up the
// volume. Added to mono, the centre is always there, so the sound cannot cancel itself out.
#include "MitchDsp.h"

namespace magvibe
{
class StereoSpread
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& v : voice) v.prepare (sampleRate);
        // the right voice starts its sweep half way between the left one's crossfades, so the sides never crossfade together
        voice[1].process (0.0f, 1.0 - 0.25 * 0.050 * fs, 0.0);
        glide = 1.0 - std::exp (-1.0 / (0.03 * fs));
        slew = 1.0 - std::exp (-1.0 / (0.15 * fs));
        amount = target = 0.0;
        snap = true;
    }
    // width 0 .. 1 (0 = off), cents: how far each side is shifted, ms (0 .. 40): how late the left copy is; the right is 25 % later
    void set (double width, double cents, double ms)
    {
        target = width;
        up = std::pow (2.0, cents / 1200.0);
        down = std::pow (2.0, -cents / 1200.0);
        baseTarget = ms * 0.001 * fs;
        if (snap) { amount = target; base = baseTarget; snap = false; }
    }
    // One stereo sample in place. The voices always listen, so switching to stereo has their short delay already filled.
    void process (float& l, float& r)
    {
        base += (baseTarget - base) * slew;                     // turning Time slides the copies, without clicks
        const float vl = voice[0].process (l, up, base + 4.0), vr = voice[1].process (r, down, 1.25 * base + 4.0);
        amount += (target - amount) * glide;
        if (target <= 0.0 && amount < 1.0e-5) amount = 0.0;
        if (amount <= 0.0) return;                              // exactly the pedal
        const float a = (float) amount, g = 1.0f / std::sqrt (1.0f + a * a);
        l = (l + a * vl) * g;
        r = (r + a * vr) * g;
    }

private:
    mitch::Voice voice[2];
    double fs = 48000.0, up = 1.0, down = 1.0, glide = 1.0, amount = 0.0, target = 0.0;
    double slew = 1.0, base = 0.0, baseTarget = 0.0;
    bool snap = true;
};
}
