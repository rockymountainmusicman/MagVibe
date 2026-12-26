#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <cstdint>
#include <vector>

// Hammered gunmetal: round hammer strikes side by side, each one a shallow polished dish with a crisp ridge where it meets the next.
namespace hammered
{
inline float hash (int x, int y, int k)
{
    auto h = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u + (uint32_t) k * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float) ((h ^ (h >> 16)) & 0xffffff) / 16777215.0f;
}

// width x height in panel units, drawn at `scale` pixels per unit
inline juce::Image metal (int width, int height, float scale)
{
    const int w = juce::roundToInt ((float) width * scale), h = juce::roundToInt ((float) height * scale);
    const float cell = 23.0f * scale, row = 0.87f * cell;
    const int gw = (int) ((float) w / cell) + 6, gh = (int) ((float) h / row) + 6;
    struct Strike { float x, y, depth, tone; };
    std::vector<Strike> strikes ((size_t) (gw * gh));
    for (int y = 0; y < gh; ++y)
        for (int x = 0; x < gw; ++x)
            strikes[(size_t) (y * gw + x)] = { ((float) x - 2.0f + 0.5f * (float) (y & 1) + 0.56f * (hash (x, y, 1) - 0.5f)) * cell,
                                              ((float) y - 2.0f + 0.56f * (hash (x, y, 2) - 0.5f)) * row,
                                              0.16f * (hash (x, y, 3) - 0.5f), 0.07f * (hash (x, y, 4) - 0.5f) };

    juce::Image image (juce::Image::RGB, w, h, true);
    juce::Image::BitmapData out (image, juce::Image::BitmapData::writeOnly);
    const auto to = [] (float c) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (255.0f * c)); };
    const auto band = [] (float d, float wide) { return std::exp (-d * d / (wide * wide)); };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const int cx = (int) ((float) x / cell) + 2, cy = (int) ((float) y / row) + 2;
            float a = 1.0e9f, b = 1.0e9f;
            const Strike* hit = nullptr;
            for (int j = juce::jmax (0, cy - 2); j <= juce::jmin (gh - 1, cy + 2); ++j)
                for (int i = juce::jmax (0, cx - 2); i <= juce::jmin (gw - 1, cx + 2); ++i)
                {
                    const auto& s = strikes[(size_t) (j * gw + i)];
                    const float dx = ((float) x - s.x) / cell, dy = ((float) y - s.y) / cell, d = dx * dx + dy * dy + s.depth;
                    if (d < a) { b = a; a = d; hit = &s; } else if (d < b) b = d;
                }
            const float dx = ((float) x - hit->x) / cell, dy = ((float) y - hit->y) / cell;
            // light from the top left falls on the far side of each dish
            const float slope = 0.62f * dx + 0.78f * dy;
            const float glint = band (slope - 0.27f, 0.13f) * band (0.78f * dx - 0.62f * dy, 0.26f);
            const float ridge = band (b - a, 0.055f);
            const float u = (float) x / (float) w, v = (float) y / (float) h, d = u + 0.45f * v;
            const float sheen = 0.40f + 0.13f * band (d - 0.46f, 0.30f) + 0.07f * band (d - 1.12f, 0.14f) - 0.05f * v;
            const float l = sheen * (1.0f + 0.31f * slope + hit->tone + 0.10f * ridge * (slope > 0.0f ? 1.0f : -1.2f)) + 0.12f * glint + 0.012f * (hash (x, y, 7) - 0.5f);
            out.setPixelColour (x, y, juce::Colour (to (l * 0.93f), to (l * 0.985f), to (l * 1.045f)));
        }
    return image;
}
}
