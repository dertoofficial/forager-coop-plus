#pragma once

#include "gui.h"
#include <cmath>
#include <string>
#include <vector>

namespace coop::pixel {

inline constexpr int kGlyphRows = 10;  // Two rows above the capital height and one below the baseline.

inline constexpr unsigned char glyphs[33][kGlyphRows] = {
    {0,0,62,99,99,127,99,99,99},
    {0,0,127,96,96,126,99,99,126},
    {0,0,126,99,99,126,99,99,126},
    {0,0,127,96,96,96,96,96,96},
    {0,0,28,54,54,54,54,54,127,99}, // Д: feet below the baseline
    {0,0,127,96,96,124,96,96,127},
    {0,0,107,107,62,28,62,107,107},
    {0,0,126,3,3,30,3,3,126},
    {0,0,99,99,103,111,123,115,99},
    {34,28,99,99,103,111,123,115,99}, // Й: breve
    {0,0,99,102,108,120,108,102,99},
    {0,0,31,27,27,27,27,123,115},
    {0,0,99,119,127,107,99,99,99},
    {0,0,99,99,99,127,99,99,99},
    {0,0,62,99,99,99,99,99,62},
    {0,0,127,99,99,99,99,99,99},
    {0,0,126,99,99,126,96,96,96},
    {0,0,63,96,96,96,96,96,63},
    {0,0,127,28,28,28,28,28,28},
    {0,0,99,99,99,63,3,3,62},
    {0,0,28,62,107,107,62,28,28},
    {0,0,99,99,54,28,54,99,99},
    {0,0,102,102,102,102,102,127,3},
    {0,0,99,99,99,63,3,3,3},
    {0,0,107,107,107,107,107,107,127},
    {0,0,107,107,107,107,107,127,3},
    {0,0,112,48,48,62,51,51,62},
    {0,0,99,99,99,123,107,107,123},
    {0,0,96,96,96,126,99,99,126},
    {0,0,126,3,3,31,3,3,126},
    {0,0,110,123,107,123,107,107,110},
    {0,0,63,99,99,63,27,51,99},
    {34,0,127,96,96,124,96,96,127}
};

inline bool Draw(double x, double y,
                 const std::string& text,
                 double scale, int color,
                 int align, double maxWidth,
                 bool outline) {

    static constexpr unsigned char blank[kGlyphRows] =
        {0,0,0,0,0,0,0,0,0};
    static constexpr unsigned char dot[kGlyphRows] =
        {0,0,0,0,0,0,0,96,96};
    static constexpr unsigned char colon[kGlyphRows] =
        {0,0,0,96,96,0,96,96,0};
    static constexpr unsigned char dash[kGlyphRows] =
        {0,0,0,0,0,127,0,0,0};

    std::vector<const unsigned char*> letters;
    bool cyrillic = false;

    for (size_t i = 0; i < text.size();) {
        unsigned int cp =
            static_cast<unsigned char>(text[i++]);

        if (cp >= 0xC0 && cp < 0xE0) {
            if (i >= text.size()) return false;

            unsigned int b =
                static_cast<unsigned char>(text[i++]);

            if ((b & 0xC0) != 0x80) return false;

            cp = ((cp & 31) << 6) | (b & 63);
        }

        if (cp >= 0x0410 && cp <= 0x042F)
            cp += 32;

        if (cp >= 0x0430 && cp <= 0x044F) {
            letters.push_back(glyphs[cp - 0x0430]);
            cyrillic = true;
        } else if (cp == 0x0451 || cp == 0x0401) {
            letters.push_back(glyphs[32]);
            cyrillic = true;
        } else if (cp == ' ') {
            letters.push_back(blank);
        } else if (cp == '.') {
            letters.push_back(dot);
        } else if (cp == ':') {
            letters.push_back(colon);
        } else if (cp == '-') {
            letters.push_back(dash);
        } else {
            return false;
        }
    }

    if (!cyrillic || letters.empty()) return false;

    const int pad = 2;

    auto advance = [&](const unsigned char* glyph) {
        if (glyph == blank) return 5;
        if (glyph == dot || glyph == colon) return 4;
        return 9;
    };

    int width = 0;
    for (const auto* glyph : letters)
        width += advance(glyph);

    width -= 2;

    const int w = width + pad * 2;
    const int h = kGlyphRows + pad * 2;

    std::vector<unsigned char> mask(w * h, 0);
    std::vector<unsigned char> pixels(w * h, 0);

    int pen = pad;

    for (const auto* glyph : letters) {
        for (int row = 0; row < kGlyphRows; ++row) {
            for (int col = 0; col < 7; ++col) {
                if (glyph[row] & (1 << (6-col))) {
                    const int px = pen + col;
                    const int py = pad + row;
                    if (px < w)
                        mask[py*w + px] = 1;
                }
            }
        }
        pen += advance(glyph);
    }
    if (outline) {
        // Shadow layer
        for (int py = 1; py < h-2; ++py) {
            for (int px = 1; px < w-1; ++px) {
                if (!mask[py*w+px]) continue;

                for (int dy = 0; dy <= 2; ++dy)
                    for (int dx = 0; dx <= 2; ++dx)
                        pixels[(py+dy)*w+px+dx] = 1;
            }
        }

        // Outline layer
        for (int py = 1; py < h-1; ++py) {
            for (int px = 1; px < w-1; ++px) {
                if (!mask[py*w+px]) continue;

                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx)
                        pixels[(py+dy)*w+px+dx] = 2;
            }
        }
    }

    // Foreground layer
    for (size_t i = 0; i < mask.size(); ++i)
        if (mask[i]) pixels[i] = 3;

    double pixel = std::floor(scale * 1.50 + 0.5);
    if (pixel < 1.0) pixel = 1.0;

    if (maxWidth > 0 && w * pixel > maxWidth) {
        const double fit = std::floor(maxWidth / w);
        pixel = fit >= 1.0 ? fit : maxWidth / w;
    }

    double startX = x;

    if (align == gui::kAlignCenter)
        startX -= width * pixel / 2;
    else if (align == gui::kAlignRight)
        startX -= width * pixel;

    startX -= pad * pixel;
    startX = std::floor(startX + 0.5);

    const double startY = std::floor(
        y - (pad + 2 + 3.5) * pixel + 0.5
    );
    const int colors[4] = {
        0,
        gui::Rgb(44,39,35),
        gui::Rgb(24,20,25),
        color
    };

    // Draw horizontal pixel runs.
    gui::Call("draw_set_alpha", {1});

    for (int layer = outline ? 1 : 3; layer <= 3; ++layer) {
        gui::Call("draw_set_colour",
                  {double(colors[layer])});

        for (int py = 0; py < h; ++py) {
            int px = 0;

            while (px < w) {
                if (pixels[py*w+px] != layer) {
                    ++px;
                    continue;
                }

                const int begin = px;

                while (px < w &&
                       pixels[py*w+px] == layer)
                    ++px;

                gui::Call("draw_rectangle", {
                    startX + begin*pixel,
                    startY + py*pixel,
                    startX + px*pixel,
                    startY + (py+1)*pixel,
                    0
                });
            }
        }
    }

    return true;
}

}


