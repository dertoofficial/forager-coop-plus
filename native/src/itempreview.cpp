#include "itempreview.h"

#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "gui.h"
#include "inventory.h"
#include "overlay_input.h"
#include "party.h"
#include "localization.h"

namespace coop::itempreview {
namespace {

constexpr int kRows = 6;
constexpr int kPanel = gui::Rgb(32, 25, 37);
constexpr int kTile = gui::Rgb(63, 48, 64);
constexpr int kHighlight = gui::Rgb(235, 176, 85);
constexpr int kMuted = gui::Rgb(198, 183, 202);

using inventory::Entry;
constexpr int kDrop = -2;
bool g_waitRelease = false;

std::vector<Entry> g_entries;
int g_recipient = -1;
int g_selectedSlot = -1;
int g_selectedItem = -1;
int g_amount = 1;
int g_page = 0;
bool g_editing = false;

const Entry* Selected() {
    const auto selected = std::find_if(g_entries.begin(), g_entries.end(), [](const Entry& entry) {
        return entry.slot == g_selectedSlot && entry.item == g_selectedItem;
    });
    return selected == g_entries.end() ? nullptr : &*selected;
}

int LastPage() {
    return g_entries.empty() ? 0 : static_cast<int>((g_entries.size() - 1) / kRows);
}

struct Layout {
    double x, y, scale, horizontal;
    gui::Rect Rect(double left, double top, double right, double bottom) const {
        return {x + left * horizontal, y + top * scale, x + right * horizontal, y + bottom * scale};
    }
    gui::Rect Row(int index) const { return Rect(12, 40 + index * 23, 228, 61 + index * 23); }
};

Layout Panel() {
    const double width = gui::GuiWidth();
    const double height = gui::GuiHeight();
    const double scale = std::min(width / 280, height / 316);
    // Widen the layout and its hit targets together. Keep text and icons square.
    const double horizontal = std::min(scale * 4 / 3, (width - 40 * scale) / 240);
    return {(width - 240 * horizontal) / 2, (height - 282 * scale) / 2, scale, horizontal};
}

const char* Text(const char* english, const char* russian) {
    return localization::g_russian ? russian : english;
}

void Label(const Layout& layout, const gui::Rect& rect, const std::string& text, int color = gui::kWhite) {
    const double s = layout.scale;
    gui::GameTextBox({rect.x1+3*s,rect.y1+2*s,rect.x2-3*s,rect.y2-2*s},text,1.15*s,color,
                 gui::kAlignCenter,localization::g_russian);
}

void Button(const Layout& layout, const gui::Rect& rect, const std::string& text, bool active = false) {
    gui::Fill(rect, kTile);
    if (active) gui::Frame(rect, kHighlight);
    Label(layout, rect, text, active ? kHighlight : gui::kWhite);
}

void EditQuantity(int limit) {
    int digit = -1;
    for (int n = 0; n <= 9; ++n) {
        if (gui::KeyPressed('0' + n) || gui::KeyPressed(VK_NUMPAD0 + n)) {
            digit = n;
            break;
        }
    }
    if (digit >= 0) {
        const int previous = g_editing ? g_amount : 0;
        g_amount = rules::Digit(previous, digit, limit);
        g_editing = true;
    } else if (gui::KeyPressed(VK_BACK)) {
        g_amount /= 10;
        g_editing = true;
    } else if (gui::KeyPressed(VK_RETURN)) {
        g_amount = std::max(g_amount, 1);
        g_editing = false;
    }
}

}  // namespace

bool IsOpen() { return g_recipient != -1; }
int Recipient() { return g_recipient; }

void Close() {
    g_recipient = -1;
    g_selectedSlot = -1;
    g_selectedItem = -1;
    g_amount = 1;
    g_page = 0;
    g_editing = false;
    g_waitRelease = false;
    g_entries.clear();
}

bool Open(yyc::CInstance* player, int recipient) {
    Close();
    g_entries = inventory::Read(player);
    g_recipient = recipient;
    g_waitRelease = true;
    return true;
}

void OpenDrop(yyc::CInstance* player, int item) {
    Open(player,kDrop);
    for (size_t i=0; i<g_entries.size(); ++i) {
        if (g_entries[i].item != item) continue;
        g_selectedSlot = g_entries[i].slot;
        g_selectedItem = item;
        g_page = static_cast<int>(i/kRows);
        break;
    }
}

bool Step(yyc::CInstance* player) {
    gui::Begin(player);
    if (g_waitRelease) {
        if (!gui::Call("mouse_check_button",{1})) g_waitRelease = false;
        return true;
    }
    if (gui::KeyPressed(VK_ESCAPE)) {
        Close();
        return true;
    }
    g_entries = inventory::Read(player);
    g_page = std::min(g_page, LastPage());
    if (const Entry* entry = Selected(); entry && g_recipient!=kDrop) {
        g_amount = std::min(g_amount, entry->count);
        EditQuantity(entry->count);
    }
    if (!gui::MousePressed()) return true;
    const Layout layout = Panel();
    const double x = gui::MouseX(), y = gui::MouseY();
    if (!layout.Rect(0, 0, 240, 282).Contains(x, y) || layout.Rect(208, 8, 228, 30).Contains(x, y)) {
        Close();
        return true;
    }
    if (layout.Rect(12,244,94,270).Contains(x,y)) { Close(); return true; }
    for (int row = 0; row < kRows; ++row) {
        const size_t index = static_cast<size_t>(g_page * kRows + row);
        if (index >= g_entries.size() || !layout.Row(row).Contains(x, y)) continue;
        g_selectedSlot = g_entries[index].slot;
        g_selectedItem = g_entries[index].item;
        g_amount = 1;
        g_editing = false;
    }
    const int page = g_page;
    if (layout.Rect(12, 182, 42, 203).Contains(x, y)) g_page = std::max(0, g_page - 1);
    if (layout.Rect(198, 182, 228, 203).Contains(x, y)) g_page = std::min(LastPage(), g_page + 1);
    if (page != g_page) g_selectedSlot = -1;
    if (const Entry* entry = Selected()) {
        if (g_recipient==kDrop) {
            if (!layout.Rect(104,244,228,270).Contains(x,y)) return true;
            const int amount=inventory::DropCount(entry->count,gui::Call("keyboard_check",{VK_SHIFT})!=0);
            if (amount && party::Offer(player,-1,entry->item,amount)) Close();
            else party::Notice(Text("Could not drop item",u8"Не удалось выбросить предмет"));
        } else if (layout.Rect(12, 210, 42, 234).Contains(x, y)) {
            g_amount = std::max(1, g_amount - 1);
            g_editing = false;
        } else if (layout.Rect(153, 210, 183, 234).Contains(x, y)) {
            g_amount = std::min(entry->count, g_amount + 1);
            g_editing = false;
        } else if (layout.Rect(186,210,228,234).Contains(x,y)) {
            g_amount = entry->count;
            g_editing = false;
        } else if (g_amount && layout.Rect(104,244,228,270).Contains(x,y)) {
            if (party::Offer(player,g_recipient,entry->item,g_amount)) Close();
            else party::Notice(Text("No space or too far", u8"Нет места или игрок далеко"));
        }
    }
    return true;
}

void Draw(yyc::CInstance* context) {
    if (!IsOpen()) return;
    gui::Begin(context);
    const Layout layout = Panel();
    if (layout.scale <= 0) return;
    gui::Fill(layout.Rect(0, 0, 240, 282), kPanel, 0.97);
    gui::Frame(layout.Rect(0, 0, 240, 282), kHighlight);
    Label(layout, layout.Rect(12, 8, 200, 30), g_recipient == kDrop ? Text("MY BAG",u8"мой рюкзак") :
          Text("GIVE TO PLAYER",u8"передать игроку"), kHighlight);
    Button(layout, layout.Rect(208, 8, 228, 30), "X");
    for (int row = 0; row < kRows; ++row) {
        const size_t index = static_cast<size_t>(g_page * kRows + row);
        if (index >= g_entries.size()) break;
        const Entry& entry = g_entries[index];
        const auto rect = layout.Row(row);
        const bool active = entry.slot == g_selectedSlot && entry.item == g_selectedItem;
        gui::Fill(rect,kTile);
        if (active) gui::Frame(rect,kHighlight);
        const double y = (rect.y1+rect.y2)/2;
        inventory::Icon(context,entry.item,rect.x1+12*layout.scale,y,17*layout.scale);
        const double s = layout.scale;
        const auto count = std::to_string(entry.count);
        const double split = rect.x2-(5+std::clamp(int(count.size())*8,32,66))*s;
        gui::GameTextBox({rect.x1+25*s,rect.y1+2*s,split-4*s,rect.y2-2*s},inventory::Name(context,entry.item),
                     s,active?kHighlight:gui::kWhite,gui::kAlignLeft,localization::g_russian);
        gui::GameTextBox({split,rect.y1+2*s,rect.x2-5*s,rect.y2-2*s},count,s,kMuted,gui::kAlignRight,localization::g_russian);
    }
    if (g_entries.empty()) {
        Label(layout, layout.Rect(12, 58, 228, 80), Text("EMPTY INVENTORY", u8"инвентарь пуст"), kMuted);
    }
    if (LastPage() > 0) {
        Button(layout, layout.Rect(12, 182, 42, 203), "<");
        Button(layout, layout.Rect(198, 182, 228, 203), ">");
        Label(layout, layout.Rect(45, 182, 195, 203), std::to_string(g_page + 1) + " / " +
              std::to_string(LastPage() + 1), kMuted);
    }
    Button(layout,layout.Rect(12,244,94,270),Text("CANCEL",u8"отмена"));
    if (Selected() && g_recipient==kDrop) {
        const bool shift=gui::Call("keyboard_check",{VK_SHIFT})!=0;
        Label(layout,layout.Rect(12,210,228,234),Text("Shift + click to drop all",u8"Shift + ЛКМ — всю стопку"),kMuted);
        Button(layout,layout.Rect(104,244,228,270),inventory::DropLabel(localization::g_russian,shift),true);
    } else if (Selected()) {
        Button(layout, layout.Rect(12, 210, 42, 234), "-");
        Button(layout, layout.Rect(153, 210, 183, 234), "+");
        Button(layout, layout.Rect(186,210,228,234),Text("ALL",u8"всё"));
        Button(layout, layout.Rect(45,210,150,234),std::to_string(g_amount),g_editing);
        Button(layout,layout.Rect(104,244,228,270),Text("GIVE",u8"передать"),g_amount > 0);
    }
    gui::End();
}

}  // namespace coop::itempreview
