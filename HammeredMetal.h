#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <cstdint>
#include <vector>

// Hammered gunmetal, as on a hammer-finish pedal box: close-packed round dents of uneven size, lit from the top left.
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
    const float cell = 19.0f * scale;
    const int gw = (int) ((float) w / cell) + 5, gh = (int) ((float) h / cell) + 5;
    struct Dent { float x, y, r; };
    std::vector<Dent> dents ((size_t) (gw * gh));
    for (int y = 0; y < gh; ++y)
        for (int x = 0; x < gw; ++x)
            dents[(size_t) (y * gw + x)] = { ((float) x - 2.0f + 0.5f * (float) (y & 1) + 0.12f + 0.76f * hash (x, y, 1)) * cell,
                                            ((float) y - 2.0f + 0.12f + 0.76f * hash (x, y, 2)) * cell, 0.8f + 0.45f * hash (x, y, 3) };

    // the height of the surface: a pillow in each cell, with a soft valley where two meet
    std::vector<float> z ((size_t) (w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const int cx = (int) ((float) x / cell) + 2, cy = (int) ((float) y / cell) + 2;
            float a = 1.0e9f, b = 1.0e9f;
            for (int j = juce::jmax (0, cy - 2); j <= juce::jmin (gh - 1, cy + 2); ++j)
                for (int i = juce::jmax (0, cx - 2); i <= juce::jmin (gw - 1, cx + 2); ++i)
                {
                    const auto& d = dents[(size_t) (j * gw + i)];
                    const float dx = (float) x - d.x, dy = (float) y - d.y, dist = std::sqrt (dx * dx + dy * dy) / (d.r * cell);
                    if (dist < a) { b = a; a = dist; } else if (dist < b) b = dist;
                }
            const float edge = juce::jlimit (0.0f, 1.0f, (b - a) * 1.5f);
            z[(size_t) (y * w + x)] = cell * (0.075f * edge * edge * (3.0f - 2.0f * edge) - 0.10f * a * a);
        }
    // the paint flows: no sharp corners
    const int soft = juce::jmax (1, juce::roundToInt (1.1f * scale));
    for (int pass = 0; pass < 2; ++pass)
    {
        const auto from = z;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const auto at = [&] (int i, int j) { return from[(size_t) (juce::jlimit (0, h - 1, j) * w + juce::jlimit (0, w - 1, i))]; };
                z[(size_t) (y * w + x)] = 0.25f * (at (x - soft, y) + at (x + soft, y) + at (x, y - soft) + at (x, y + soft));
            }
    }

    juce::Image image (juce::Image::RGB, w, h, true);
    juce::Image::BitmapData out (image, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const auto at = [&] (int i, int j) { return z[(size_t) (juce::jlimit (0, h - 1, j) * w + juce::jlimit (0, w - 1, i))]; };
            const float nx = at (x - 1, y) - at (x + 1, y), ny = at (x, y - 1) - at (x, y + 1), nz = 1.35f;
            const float len = std::sqrt (nx * nx + ny * ny + nz * nz);
            const float lit = (-0.46f * nx - 0.56f * ny + 0.69f * nz) / len;
            const float shine = std::pow (juce::jmax (0.0f, (-0.25f * nx - 0.31f * ny + 0.917f * nz) / len), 26.0f);
            const float u = (float) x / (float) w, v = (float) y / (float) h;
            const float sweep = 1.08f - 0.30f * v - 0.16f * std::abs (u - 0.38f) + 0.05f * std::sin (5.0f * u + 2.4f * v);     // broad light across the box
            const float grain = 0.022f * (hash (x, y, 7) - 0.5f);
            const float l = sweep * (0.07f + 0.60f * juce::jmax (0.0f, lit) + 0.10f * shine) + grain;
            const auto to = [] (float c) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (255.0f * c)); };
            out.setPixelColour (x, y, juce::Colour (to (l * 0.87f), to (l * 0.92f), to (l * 0.985f)));
        }
    return image;
}
}
