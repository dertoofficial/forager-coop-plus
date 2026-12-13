#pragma once

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>
#include <windows.h>
#include "assets.h"
#include "coop_font.h"
#include "gui.h"

namespace coop::pixel {

inline const Glyph* Find(wchar_t c) {
    if (c >= L'a' && c <= L'z') c -= 32;
    if (c >= L'а' && c <= L'я') c -= 32;
    if (c == L'ё') c = L'Ё';
    if (c == 0xa0) c = L' ';
    const auto g = std::lower_bound(std::begin(kAtlas), std::end(kAtlas), c,
                                   [](const Glyph& a, wchar_t b) { return a.code < b; });
    return g != std::end(kAtlas) && g->code == c ? g : nullptr;
}

// Coordinates include the outline, accents, descenders and shadow. One cell's
// trailing edge is also the next cell's leading edge, even at fractional GUI scales.
inline bool Draw(yyc::CInstance* self, double x, double y, const std::string& text, double size,
                 int color, int align, double maxWidth, double maxHeight, bool reserveCaret, double alpha = 1) {
    if (text.empty() || size <= 0) return true;
    std::wstring chars(text.size(), 0);
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), int(text.size()),
                                          chars.data(), int(chars.size()));
    if (!count) return false;
    std::vector<const Glyph*> run;
    run.reserve(count);
    int width = reserveCaret ? Find(L'_')->width : 0;
    for (int i = 0; i < count; ++i) {
        const Glyph* g = Find(chars[i]);
        if (!g) return false;  // Let the game handle other alphabets.
        run.push_back(g);
        width += g->width;
    }

    static const int sprite = assets::AddSprite(self, kPng, sizeof(kPng), "coop_font.png", 1, 0, 0);
    if (sprite < 0) return false;

    const double fitX = maxWidth > 0 ? maxWidth / width : size;
    const double fitY = maxHeight > 0 ? maxHeight / kHeight : size;
    // Allow modest condensation on long labels without squashing the cap height.
    double sy = (std::min)({size, fitY, fitX * 1.16});
    double sx = (std::min)(sy, fitX);
    const double nearest = std::round(sy);
    if (nearest >= 1 && std::abs(nearest - sy) <= .16 &&
        (!maxHeight || nearest <= fitY) && (!maxWidth || nearest <= fitX)) sx = sy = nearest;

    const double left = x - width * sx * (align == gui::kAlignCenter ? .5 : align == gui::kAlignRight ? 1 : 0);
    const double top = y - kHeight * sy * .5;
    // In room coordinates a pixel may be smaller than one unit. Keep those subpixels.
    const auto snap = [](double value, double step) { return step >= 1 ? std::round(value) : value; };
    const double y1 = snap(top, sy), y2 = snap(top + kHeight * sy, sy);
    int pen = 0;
    for (const Glyph* g : run) {
        const double start = snap(left + pen * sx, sx);
        pen += g->width;
        if (g->code == L' ') continue;
        const double end = snap(left + pen * sx, sx);
        gui::SpritePart(sprite, 0, g->x, g->y, g->width, kHeight, start, y1,
                        (end - start) / g->width, (y2 - y1) / kHeight, color, alpha);
    }
    return true;
}

}  // namespace coop::pixel


