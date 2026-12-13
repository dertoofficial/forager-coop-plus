#pragma once

#include <algorithm>
#include <cstdint>
#include "gui.h"

namespace coop::inventory {
// uiInventory's 440 x 560 item card has two 160 x 80 columns at x = +/-90.
// Keep the same outside edges (y = 90..260 relative to the centre).
struct ItemActions {
    static constexpr int Height = 52;
    static constexpr int Centre(int row) { return 116 + row * 59; }
    static gui::Rect Drop(gui::Rect card) {
        const double sx=(card.x2-card.x1)/440., sy=(card.y2-card.y1)/560.;
        const double y=(card.y1+card.y2)*.5 + Centre(2)*sy;
        return {card.x1+50*sx,y-Height*.5*sy,card.x2-50*sx,y+Height*.5*sy};
    }
};

inline int DropCount(int count, bool shift) {
    return count <= 0 ? 0 : shift ? count : 1;
}

inline const char* DropLabel(bool russian, bool shift) {
    if (russian) return shift ? u8"выбросить всё" : u8"выбросить";
    return shift ? "drop all" : "drop";
}

// All vanilla nodes must see the same decision, even if a Plus action closes
// the window or removes the entire stack before the other Step events run.
struct PointerCapture {
    bool held=false, sampled=false, blocked=false;
    bool Sample(bool over, bool press, bool down, bool release) {
        if (!sampled) {
            sampled=true;
            if (press) held=over;
            blocked=held && (press || down || release);
            if (release || (!press && !down)) held=false;
        }
        return blocked;
    }
    void NextFrame() { sampled=false; }
};

inline int SecondsLeft(uint64_t until, uint64_t now) {
    return until>now ? int((until-now+999)/1000) : 0;
}
}  // namespace coop::inventory
