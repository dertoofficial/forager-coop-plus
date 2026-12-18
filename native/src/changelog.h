#pragma once

#include "gui.h"

namespace coop::notes {

// Player-facing history travels with the DLL and works offline.
struct Translation {
    const char* en;
    const char* ru;
    const char* Get(bool russian) const { return russian ? ru : en; }
};
struct Release {
    const char* name;
    Translation title;
    Translation changes[6];
};

inline constexpr Release history[] = {
    {"Alpha.6", {"Quick drop", u8"Быстрый выброс"}, {
        {"Drop sits below the other inventory actions.", u8"Клик по кнопке внизу выбрасывает одну вещь."},
        {"Click for one item. Shift and click for all.", u8"Удерживайте Shift, чтобы выбросить всю стопку."},
        {"Dropping the last item closes the card.", u8"Пустая карточка сразу закрывается."},
        {"Choose an amount when giving items to friends.", u8"При передаче другу доступен выбор количества."},
        {"Click Delete again within three seconds.", u8"На подтверждение удаления есть три секунды."},
        {"Russian labels fit more UI scales.", u8"Обновлён масштаб русских подписей."}
    }},
    {"Alpha.5", {"Connection stability", u8"Стабильность соединения"}, {
        {"Similar long names keep separate characters.", u8"У похожих длинных имён разные персонажи."},
        {"Guests see crafting after the host confirms it.", u8"Крафт виден гостям после ответа хоста."},
        {"The full world is checked before transfer.", u8"Копия мира проверяется перед отправкой."},
        {"Network work is limited per frame.", u8"Сетевая нагрузка за кадр ограничена."},
        {"Co-op stops if required game hooks fail.", u8"При сбое запуска мода кооператив отключается."}
    }},
    {"Alpha.4", {"Playing together", u8"Играем вместе"}, {
        {"Choose shared or personal levels and skills.", u8"Выбор общих или личных уровней и навыков."},
        {"Set rules for coins and resource drops.", u8"Настройки монет и добычи ресурсов."},
        {"Get missed points and chest loot on return.", u8"При входе выдают очки и пропущенные награды."},
        {"Give items to nearby friends or drop them.", u8"Передавайте вещи друзьям или бросайте на землю."},
        {"Hold Tab for ping or show it above players.", u8"Пинг над игроком или в списке по Tab."},
        {"In-game fonts and compact notifications.", u8"Игровой шрифт и компактные уведомления."}
    }}
};
inline constexpr int pageCount = int(sizeof(history) / sizeof(history[0]));

struct JournalLayout {
    double s, x, y;
    gui::Rect icon, panel;
    JournalLayout(double w, double h)
        : s((w/640. < h/360.) ? w/640. : h/360.),
          x((w-504*s)/2), y((h-278*s)/2),
          icon{w-38*s,10*s,w-10*s,38*s}, panel{ x,y,x+504*s,y+278*s } {}
    gui::Rect Box(double a, double b, double c, double d) const {
        return {x+a*s,y+b*s,x+c*s,y+d*s};
    }
    gui::Rect Row(int i) const { return Box(12,42+i*25,131,65+i*25); }
    gui::Rect Close() const { return Box(469,6,497,34); }
};

struct Journal {
    bool open = false, releasing = false;
    int page = 0;

    bool Captures() const { return open || releasing; }

    void Input(const JournalLayout& layout, double mx, double my, bool click,
               bool held, bool escape, int move) {
        if (releasing) {
            if (!held && !click && !escape) releasing = false;
            return;
        }
        if (layout.s <= 0) return;
        if (!open) {
            if (click && layout.icon.Contains(mx,my)) {
                page = 0;
                open = true;
            }
            return;
        }
        if (escape || (click && (layout.Close().Contains(mx,my) || !layout.panel.Contains(mx,my)))) {
            open = false;
            releasing = true;
            return;
        }
        if (click) {
            for (int i=0; i<pageCount; ++i) {
                if (layout.Row(i).Contains(mx,my)) page = i;
            }
        } else if (move && page+move>=0 && page+move<pageCount) {
            page += move;
        }
    }
};

}  // namespace coop::notes
