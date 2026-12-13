#pragma once

#include <algorithm>
#include <cstdint>
#include "gui.h"

namespace coop::inventory {
struct StripLayout {
    double s=std::min(gui::GuiWidth()/390.,gui::GuiHeight()/326.);
    double x=gui::GuiWidth()*.5-122*s, y=6*s;
    gui::Rect Box(double start,double end) const { return {x+start*s,y,x+end*s,y+23*s}; }
    gui::Rect Minus() const { return Box(0,22); }
    gui::Rect NumberBox() const { return Box(25,85); }
    gui::Rect Plus() const { return Box(88,110); }
    gui::Rect All() const { return Box(113,147); }
    gui::Rect Drop() const { return Box(150,244); }
};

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
