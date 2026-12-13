#include "inventory.h"

#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <cmath>
#include "MinHook.h"
#include "cooprules.h"
#include "gui.h"
#include "itempreview.h"
#include "localization.h"
#include "log.h"
#include "overlay_input.h"
#include "party.h"
#include "session.h"
#include "voidzone.h"
#include "interiors.h"

namespace coop::inventory {
namespace {
constexpr int kInventory = 0x5A4, kSize = 0x5A6, kSelected = 0x5CD;
constexpr int kMaxSlots = 256;
constexpr uint32_t kGainItem = 0x006AC690, kItemGet = 0x006C5F10, kLocalize = 0x006A7D60;
constexpr uint32_t kUseItem = 0x006B9160, kInventoryAction = 0x00D5C930;
constexpr uint32_t kInventoryStep = 0x00D5B3F0, kInventoryRefresh = 0x00D61930;
constexpr uint32_t kNodeStep = 0x00DCA0B0, kNodeTextSetString = 0x0081FF50;
constexpr int kSellButton = 0x5CF;
constexpr int kItemGrid = 0x5C2, kGridData = 0x23, kSlotSelected = 0x2B, kEvent = 0x1EB;
constexpr double kDsTypeGrid = 5;
yyc::ScriptFn g_use = nullptr, g_localize = nullptr;
yyc::EventFn g_action = nullptr, g_step = nullptr, g_refresh = nullptr, g_nodeStep = nullptr;
struct Focus { int menu=-1, player=-1, item=-1, frames=0; };
Focus focus;
bool g_canDrop = false;
int deleteMenu = -1, deleteItem = -1;
int discardMenu = -1, shownSeconds = 0;
PointerCapture pointer;
bool modalVisible = false;
gui::Rect stripArea{};
ULONGLONG deleteUntil = 0;
int g_menu = -1;
int g_used = -1;
int g_exhausted = -1;
ULONGLONG g_usedAt = 0;
int g_player = -1;

int Number(const yyc::RValue& value, int max) {
    if (!yyc::IsNumber(value)) return -1;
    const double n = yyc::ToReal(value);
    return n >= 0 && n <= max && std::floor(n) == n ? static_cast<int>(n) : -1;
}
int Id(yyc::CInstance* self) {
    return static_cast<int>(yyc::GetBuiltinReal(self, yyc::va::YYVar_id));
}
int Length(yyc::CInstance* self, yyc::RValue array, int max) {
    if ((array.kind & yyc::kKindMask) != yyc::kArray) return -1;
    yyc::RValue length{};
    const bool ok = yyc::CallBuiltin("array_length_1d", self, 1, &array, &length);
    const int count = ok ? Number(length, max) : -1;
    yyc::Free(&length);
    return count;
}
int Field(int id, int slot, int max) {
    yyc::RValue v{};
    const int n = yyc::GetVar(id, slot, &v) ? Number(v, max) : -1;
    yyc::Free(&v);
    return n;
}
yyc::CInstance* Local(yyc::CInstance* menu) {
    yyc::RValue zero = yyc::Real(0), player{};
    yyc::RValue* args[] = {&zero};
    yyc::At<yyc::ScriptFn>(yyc::va::Script_PlayerFind)(menu, menu, &player, 1, args);
    const int id = Number(player, 0x7fffffff);
    yyc::Free(&player);
    return id >= 0 ? yyc::FindInstance(id) : nullptr;
}
bool World(yyc::CInstance* self) {
    return session::CurrentRole() != session::Role::kNone && session::PlayedWorld() &&
           !interiors::IsInside() && voidzone::Place(self) == yyc::kRoomGame;
}

// ItemCount reads inventory[# slot,0] and inventory[# slot,1]. The UI's
// itemGrid below is a separate display grid whose cells contain arrays.
int GridCell(yyc::CInstance* player, int ds, int slot, int row, int limit) {
    yyc::RValue args[]{yyc::Real(ds),yyc::Real(slot),yyc::Real(row)}, cell{};
    const int n = yyc::CallBuiltin("ds_grid_get",player,3,args,&cell) ? Number(cell,limit) : -1;
    yyc::Free(&cell);
    return n;
}

struct DropStrip {
    int menu=-1, item=-1, amount=1;
    bool editing=false;
} strip;

void __cdecl NodeStep(yyc::CInstance* self, yyc::CInstance* other) {
    if (!BlocksPointer(self)) g_nodeStep(self,other);
}
bool ItemOpen(int menu) {
    yyc::RValue state{};
    yyc::GetVar(menu,0x825,&state);
    const bool opened = yyc::ToString(state)=="itemMenuOpen";
    yyc::Free(&state);
    return opened;
}
bool ActiveStrip(int menu) {
    return strip.menu==menu && menu>=0 && strip.item>=0 && !itempreview::IsOpen() &&
           !party::IsOpen() && ItemOpen(menu) && Field(menu,kSelected,rules::kMaxItems-1)==strip.item;
}
void StripStep(yyc::CInstance* self) {
    const int menu=Id(self);
    if (!World(self) || !ItemOpen(menu)) { strip={}; deleteMenu=-1; return; }
    const int item=Field(menu,kSelected,rules::kMaxItems-1);
    if (item<0) { strip={}; deleteMenu=-1; return; }
    if (strip.menu!=menu || strip.item!=item) {
        strip={menu,item,1,false};
        deleteMenu=-1;
        return;  // never apply the click that opened a new item
    }
    if (itempreview::IsOpen() || party::IsOpen() || yyc::CallReal(self,"keyboard_check",{VK_TAB})) return;
    gui::Begin(self);
    const bool pressed=gui::MousePressed();
    if (pressed && (!BlocksPointer(self) || modalVisible || !stripArea.Contains(gui::MouseX(),gui::MouseY()))) {
        strip.editing=false;
        return;
    }
    if (!pressed && !strip.editing) return;
    auto player=Local(self);
    if (!player) return;
    const int count=Count(player,item);
    if (count<=0) { strip={}; return; }
    const StripLayout l;
    auto hit=[](gui::Rect r) { return r.Contains(gui::MouseX(),gui::MouseY()); };
    if (pressed) {
        deleteMenu=-1;
        strip.editing=hit(l.NumberBox());
        if (strip.editing) strip.amount=0;
        else if (hit(l.Minus())) strip.amount=std::max(1,strip.amount-1);
        else if (hit(l.Plus())) strip.amount=std::min(count,strip.amount+1);
        else if (hit(l.All())) strip.amount=count;
        else if (hit(l.Drop())) {
            const int amount=std::clamp(strip.amount,1,count);
            if (party::Offer(player,-1,item,amount)) {
                strip.amount=1;
                if (amount==count) strip={};
                else focus={menu,Id(player),item,3};
            } else party::Notice(localization::g_russian ? u8"Не удалось выбросить предмет" : "Could not drop item");
        }
    } else {
        for (int n=0;n<10;++n) if (gui::KeyPressed('0'+n) || gui::KeyPressed(VK_NUMPAD0+n)) {
            strip.amount=rules::Digit(strip.amount,n,count);
            break;
        }
        if (gui::KeyPressed(VK_BACK)) strip.amount/=10;
        if (gui::KeyPressed(VK_RETURN)) { strip.amount=std::max(1,strip.amount); strip.editing=false; }
    }
}

// Other_11 resolves itemGrid.__myGrid[__slotSelected[0],__slotSelected[1]][0].
// The mouse's __slotHovered is a different pair. Never write it or the actual inventory.
bool SelectCell(yyc::CInstance* self, int menu, int item) {
    const int grid = Field(menu,kItemGrid,INT_MAX);
    if (grid < 0 || !yyc::FindInstance(grid)) return false;
    const int ds = Field(grid,kGridData,INT_MAX);
    if (ds < 0 || !yyc::CallReal(self,"ds_exists",{double(ds),kDsTypeGrid})) return false;
    const int w = int(yyc::CallReal(self,"ds_grid_width",{double(ds)}));
    const int h = int(yyc::CallReal(self,"ds_grid_height",{double(ds)}));
    if (w<=0 || h<=0 || w>kMaxSlots || h>kMaxSlots || w*h>kMaxSlots) return false;
    yyc::RValue pair{};
    yyc::GetVar(grid,kSlotSelected,&pair);
    const bool valid = Length(self,pair,kMaxSlots) >= 2;
    const int col = valid ? Number(yyc::ArrayElement(&pair,0),w-1) : -1;
    const int row = valid ? Number(yyc::ArrayElement(&pair,1),h-1) : -1;
    yyc::Free(&pair);
    if (!valid) return false;
    auto matches = [&](int x,int y) {
        yyc::RValue args[]{yyc::Real(ds),yyc::Real(x),yyc::Real(y)}, cell{};
        const bool hit = yyc::CallBuiltin("ds_grid_get",self,3,args,&cell) && Length(self,cell,kMaxSlots)>0 &&
                         Number(yyc::ArrayElement(&cell,0),rules::kMaxItems-1)==item;
        yyc::Free(&cell);
        return hit;
    };
    if (col>=0 && row>=0 && matches(col,row)) return true;
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        if (!matches(x,y)) continue;
        auto a=yyc::Real(x), b=yyc::Real(y);
        yyc::SetVarAt(grid,kSlotSelected,0,&a);
        yyc::SetVarAt(grid,kSlotSelected,1,&b);
        return true;
    }
    return false;
}
bool FreshInput(yyc::CInstance* self) {
    return yyc::CallReal(self,"mouse_check_button_pressed",{1}) ||
           yyc::CallReal(self,"mouse_check_button_pressed",{2}) ||
           yyc::CallReal(self,"keyboard_check_pressed",{1});
}
void __cdecl Refresh(yyc::CInstance* self, yyc::CInstance* other) {
    const int menu = Id(self);
    if (focus.menu == menu && g_menu != menu && FreshInput(self)) focus = {};
    if (focus.menu == menu || discardMenu == menu) {
        yyc::RValue event{};
        yyc::GetVar(menu,kEvent,&event);
        const auto name = yyc::ToString(event);
        yyc::Free(&event);
        if (name == "itemMenuClose" || name == "itemMenuOpen") {
            discardMenu=-1;  // the same node can become Sell
            shownSeconds=0;
        }
        if (name == "itemMenuClose") { focus = {}; deleteMenu=-1; }
        else if (name == "itemMenuOpen" && focus.menu==menu) SelectCell(self,menu,focus.item);
    }
    g_refresh(self,other);
}
void Restore(yyc::CInstance* self, yyc::CInstance* other) {
    if (focus.menu < 0 || yyc::FindInstance(focus.menu)!=self) return;
    auto player = yyc::FindInstance(focus.player);
    if (!player || Count(player,focus.item)<=0) { focus={}; return; }
    const int current=Field(focus.menu,kSelected,rules::kMaxItems-1);
    if (current < 0) { focus={}; return; }  // menu was dismissed
    if (!SelectCell(self,focus.menu,focus.item) || current==focus.item) return;
    auto selected=yyc::Real(focus.item);
    yyc::SetVar(focus.menu,kSelected,&selected);
    yyc::RValue event{};
    yyc::GetVar(focus.menu,kEvent,&event);
    const bool open = yyc::ToString(event)=="itemMenuOpen";
    yyc::Free(&event);
    if (open) g_refresh(self,other);
}
std::string DeleteLabel(int seconds) {
    std::string label=localization::g_russian ? u8"удалить" : "delete";
    if (seconds) label+=" "+std::to_string(seconds);
    return label;
}
void UpdateDeleteLabel(yyc::CInstance* self) {
    if (discardMenu<0 || yyc::FindInstance(discardMenu)!=self) return;
    const int seconds=deleteMenu==discardMenu && deleteItem==strip.item ?
        SecondsLeft(deleteUntil,GetTickCount64()) : 0;
    if (seconds==shownSeconds) return;
    const int button=Field(discardMenu,kSellButton,INT_MAX);
    if (button<0 || !yyc::FindInstance(button)) return;
    auto id=yyc::Real(button), label=yyc::String(DeleteLabel(seconds).c_str());
    yyc::RValue* args[]={&id,&label};
    yyc::RValue result{};
    yyc::At<yyc::ScriptFn>(kNodeTextSetString)(self,self,&result,2,args);
    yyc::Free(&result);
    yyc::Free(&label);
    shownSeconds=seconds;
}
void __cdecl Step(yyc::CInstance* self, yyc::CInstance* other) {
    if (focus.frames && (Id(self)!=focus.menu || FreshInput(self))) focus={};
    StripStep(self);
    g_step(self,other);
    if (focus.frames) {
        Restore(self,other);
        if (focus.frames && --focus.frames==0) focus={};
    }
    if (deleteMenu>=0 && GetTickCount64()>=deleteUntil) deleteMenu=-1;
    if (deleteMenu>=0 || shownSeconds) UpdateDeleteLabel(self);
}
// Limit this to the vanilla inventory action. Hotbar, crafting, selling, vault and museum are separate paths.
void __cdecl Action(yyc::CInstance* self, yyc::CInstance* other) {
    if (g_menu != -1) { g_action(self, other); return; }
    if (itempreview::IsOpen() || party::IsOpen() || BlocksPointer(self)) return;
    auto player = Local(self);
    if (!player) { g_action(self, other); return; }
    g_player = Id(player);
    g_menu = Id(self);
    g_canDrop = World(self);
    focus = {};
    const int previous = Field(g_menu,kSelected,rules::kMaxItems-1);
    g_used = -1;
    g_action(self, other);
    if (g_used >= 0 && yyc::FindInstance(g_menu) == self && yyc::FindInstance(g_player) == player) {
        if (Count(player, g_used) > 0) {
            focus={g_menu,g_player,g_used,3};
            Restore(self,other);
            g_exhausted = -1;
        } else {
            g_exhausted = g_menu;
            g_usedAt = GetTickCount64();
        }
    } else if (g_exhausted == g_menu && yyc::FindInstance(g_menu) == self &&
               Field(g_menu,kSelected,rules::kMaxItems-1) != previous) {
        g_exhausted = -1; // an explicit new selection
    }
    g_canDrop = false;
    g_player = g_menu = -1;
}
yyc::RValue* __cdecl Use(yyc::CInstance* self, yyc::CInstance* other, yyc::RValue* out, int argc,
                          yyc::RValue** args) {
    if (g_menu >= 0 && argc > 0 && _ReturnAddress() == yyc::At<void*>(0x00D5ED6C)) {
        const int item = Number(*args[0], rules::kMaxItems - 1);
        if (g_exhausted == g_menu && GetTickCount64()-g_usedAt < 650) {
            // Suppress one immediate repeated Use on the neighbouring stack.
            g_exhausted = -1;
            return out;
        }
        auto player = yyc::FindInstance(g_player);
        const int before = player && item >= 0 ? Count(player,item) : 0;
        auto result = g_use(self,other,out,argc,args);
        if (before && yyc::FindInstance(g_player)==player && yyc::FindInstance(g_menu)) {
            const int left = Count(player,item);
            if (left < before) {
                g_used = item;
                if (left > 0) {
                    focus={g_menu,g_player,item,3};
                    SelectCell(yyc::FindInstance(g_menu),g_menu,item);
                }
            }
        }
        return result;
    }
    return g_use(self, other, out, argc, args);
}
yyc::RValue* __cdecl Localize(yyc::CInstance* self, yyc::CInstance* other, yyc::RValue* out, int argc,
                               yyc::RValue** args) {
    if (_ReturnAddress() == yyc::At<void*>(0x00D63EFD) && argc && yyc::ToString(*args[0]) == "uiDiscard" &&
        World(self)) {
        yyc::Free(out);
        discardMenu=Id(self);
        shownSeconds=deleteMenu==discardMenu && deleteItem==Field(discardMenu,kSelected,rules::kMaxItems-1)
                     ? SecondsLeft(deleteUntil,GetTickCount64()) : 0;
        *out = yyc::String(DeleteLabel(shownSeconds).c_str());
        return out;
    }
    return g_localize(self, other, out, argc, args);
}
}  // namespace

void BeginOverlayFrame(bool modal) {
    pointer.NextFrame();
    modalVisible=modal;
    stripArea={};
}
bool BlocksPointer(yyc::CInstance* self) {
    if (pointer.sampled) return pointer.blocked;
    if (!modalVisible && !pointer.held && stripArea.x2<=stripArea.x1) return false;
    const bool pressed=yyc::CallReal(self,"mouse_check_button_pressed",{1})!=0;
    const bool over=modalVisible || (pressed && stripArea.x2>stripArea.x1 &&
        stripArea.Contains(yyc::CallReal(self,"device_mouse_x_to_gui",{0}),
                           yyc::CallReal(self,"device_mouse_y_to_gui",{0})));
    return pointer.Sample(over,pressed,yyc::CallReal(self,"mouse_check_button",{1})!=0,
                          yyc::CallReal(self,"mouse_check_button_released",{1})!=0);
}
void DrawDrop(yyc::CInstance* self) {
    auto menu = strip.menu<0 ? nullptr : yyc::FindInstance(strip.menu);
    if (!menu || yyc::IsDeactivated(menu) || !ActiveStrip(strip.menu) || !World(self) ||
        yyc::CallReal(self,"keyboard_check",{VK_TAB})) return;
    gui::Begin(self);
    const StripLayout l;
    stripArea=l.Box(0,244);
    const auto gold=gui::Rgb(251,195,96);
    auto button=[&](gui::Rect r,const std::string& label,bool active=false) {
        const bool hover=r.Contains(gui::MouseX(),gui::MouseY());
        gui::Fill(r,active ? gui::Rgb(43,106,86) : gui::Rgb(46,36,57),.97);
        gui::Frame(r,hover ? gold : gui::Rgb(110,91,124));
        gui::GameTextBox({r.x1+2*l.s,r.y1+2*l.s,r.x2-2*l.s,r.y2-2*l.s},label,l.s,
                     hover ? gold : gui::kWhite,gui::kAlignCenter,localization::g_russian);
    };
    button(l.Minus(),"-");
    button(l.NumberBox(),strip.editing && !strip.amount ? "_" : std::to_string(strip.amount),strip.editing);
    button(l.Plus(),"+");
    button(l.All(),localization::g_russian ? u8"Всё" : "All");
    button(l.Drop(),localization::g_russian ? u8"Выбросить" : "Drop",true);
    gui::End();
}

std::vector<Entry> Read(yyc::CInstance* player) {
    std::vector<Entry> entries;
    if (!player) return entries;
    const int ds=Field(Id(player),kInventory,INT_MAX);
    const int slots=Capacity(player);
    if (slots<=0 || ds<0 || !yyc::CallReal(player,"ds_exists",{double(ds),kDsTypeGrid}) ||
        yyc::CallReal(player,"ds_grid_width",{double(ds)})<slots ||
        yyc::CallReal(player,"ds_grid_height",{double(ds)})<2) return entries;
    for (int slot = 0; slot < slots; ++slot) {
        const int item=GridCell(player,ds,slot,0,rules::kMaxItems-1);
        if (item<0) continue;
        const int count=GridCell(player,ds,slot,1,rules::kMaxAmount);
        if (rules::ValidStack(item, count)) entries.push_back({slot, item, count});
    }
    return entries;
}
int Capacity(yyc::CInstance* player) { return Field(Id(player), kSize, kMaxSlots); }
int Count(yyc::CInstance* player, int item) {
    int total = 0;
    for (const auto& e : Read(player)) if (item == e.item) total = std::min(rules::kMaxAmount, total + e.count);
    return total;
}
bool Exists(yyc::CInstance* self, int item) {
    if (item < 0 || item >= rules::kMaxItems) return false;
    // ItemGet itself looks up object 2's item table, independently of the room's active instance list.
    yyc::RValue items{};
    const bool valid = yyc::GetVar(2, 0x5CC, &items) && item < Length(self, items, rules::kMaxItems);
    yyc::Free(&items);
    return valid;
}
bool CanChange(yyc::CInstance* player, int item, int delta) {
    if (!delta || delta < -rules::kMaxAmount || delta > rules::kMaxAmount || !Exists(player, item)) return false;
    const int count = Count(player, item);
    if (delta < 0) return count >= -delta;
    if (count > 0) return count <= rules::kMaxAmount - delta;
    return static_cast<int>(Read(player).size()) < Capacity(player);
}
bool Change(yyc::CInstance* player, int item, int delta) {
    if (!CanChange(player, item, delta)) return false;
    const int before = Count(player, item);
    yyc::RValue a = yyc::Real(item), b = yyc::Real(std::abs(delta)), result{};
    yyc::RValue* args[] = {&a, &b};
    yyc::At<yyc::ScriptFn>(delta < 0 ? yyc::script::RemoveItem : kGainItem)(player, player, &result, 2, args);
    yyc::Free(&result);
    const int after = Count(player, item);
    if (after != before + delta) Log("items: %d changed %d -> %d, expected delta %d", item, before, after, delta);
    return after == before + delta;
}
std::string Name(yyc::CInstance* context, int item) {
    const std::string key = "itemName" + std::to_string(item);
    yyc::RValue arg = yyc::String(key.c_str()), result{};
    yyc::RValue* args[] = {&arg};
    yyc::At<yyc::ScriptFn>(kLocalize)(context, context, &result, 1, args);
    const auto text = yyc::ToString(result);
    yyc::Free(&arg);
    yyc::Free(&result);
    return text.empty() || text == key ? "#" + std::to_string(item) : text;
}
void Icon(yyc::CInstance* context, int item, double x, double y, double size) {
    if (!Exists(context, item)) return;
    yyc::RValue a = yyc::Real(item), b = yyc::Real(0), result{}; // uiInventory.itemSprite = ItemGet(item, 0)
    yyc::RValue* args[] = {&a, &b};
    yyc::At<yyc::ScriptFn>(kItemGet)(context, context, &result, 2, args);
    const double sprite = Number(result, 100000);
    yyc::Free(&result);
    if (sprite < 0 || !gui::Call("sprite_exists", {sprite})) return;
    const double w = gui::Call("sprite_get_width", {sprite}), h = gui::Call("sprite_get_height", {sprite});
    if (w <= 0 || h <= 0) return;
    const double s = size / std::max(w,h);
    gui::SpritePart(static_cast<int>(sprite), 0, 0, 0, w, h, x - w*s/2, y - h*s/2, s, s);
}
bool InterceptDiscard(void* caller, int argc, yyc::RValue** args) {
    // Return 00D5F14D = discard. 00D5F249 follows SellItem, which has already credited the coins.
    if (!g_canDrop || g_menu < 0 || caller != yyc::At<void*>(0x00D5F14D) || !argc) return false;
    const int item = Number(*args[0], rules::kMaxItems - 1);
    if (item<0) return true;
    const auto now=GetTickCount64();
    if (deleteMenu==g_menu && deleteItem==item && now<deleteUntil) {
        deleteMenu=deleteItem=-1;
        return false; // native deletion, including the native quantity and UI refresh
    }
    deleteMenu=g_menu;
    deleteItem=item;
    deleteUntil=now+3000;
    return true;
}
bool InstallHooks() {
    return MH_CreateHook(yyc::At<void*>(kNodeStep), reinterpret_cast<void*>(&NodeStep),
              reinterpret_cast<void**>(&g_nodeStep)) == MH_OK &&
           MH_CreateHook(yyc::At<void*>(kInventoryStep), reinterpret_cast<void*>(&Step),
              reinterpret_cast<void**>(&g_step)) == MH_OK &&
           MH_CreateHook(yyc::At<void*>(kInventoryRefresh), reinterpret_cast<void*>(&Refresh),
              reinterpret_cast<void**>(&g_refresh)) == MH_OK &&
           MH_CreateHook(yyc::At<void*>(kInventoryAction), reinterpret_cast<void*>(&Action),
              reinterpret_cast<void**>(&g_action)) == MH_OK &&
           MH_CreateHook(yyc::At<void*>(kUseItem), reinterpret_cast<void*>(&Use),
              reinterpret_cast<void**>(&g_use)) == MH_OK &&
           MH_CreateHook(yyc::At<void*>(kLocalize), reinterpret_cast<void*>(&Localize),
              reinterpret_cast<void**>(&g_localize)) == MH_OK;
}
void Reset() {
    pointer={}; stripArea={}; modalVisible=false;
    discardMenu=-1; shownSeconds=0; deleteUntil=0;
    focus={}; strip={}; g_canDrop=false;
    deleteMenu=deleteItem=g_menu=g_player=g_exhausted=g_used=-1;
}
}  // namespace coop::inventory
