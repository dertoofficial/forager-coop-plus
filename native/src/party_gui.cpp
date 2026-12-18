#include "party_internal.h"

#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <tuple>
#include <vector>
#include "character.h"
#include "gui.h"
#include "inventory.h"
#include "itempreview.h"
#include "localization.h"
#include "session.h"

namespace coop::party {
namespace {
using gui::Rect;
constexpr auto panel = gui::Rgb(31,25,39), tile = gui::Rgb(59,48,67), gold = gui::Rgb(251,195,96);
constexpr auto soft = gui::Rgb(204,189,215), mint = gui::Rgb(114,229,158), red = gui::Rgb(255,111,100);
bool open = false, overhead = false, prefsLoaded = false;
unsigned remaining = 0;
ULONGLONG chestStart = 0;
std::string notice;
const char* T(const char* en,const char* ru) { return localization::g_russian ? ru : en; }
std::filesystem::path Prefs() {
    wchar_t path[MAX_PATH]{};
    const auto n = GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return {};
    return std::filesystem::path(path) / L"Forager" / L"coop_ping.txt";
}
struct Layout {
    double w = gui::GuiWidth(), h = gui::GuiHeight(), s = std::min(w/390,h/326);
    Rect Box(double x, double y, double width, double height) const {
        const double x0 = w/2 + (x-167)*s, y0 = h/2 + (y-142)*s;
        return {x0,y0,x0+width*s,y0+height*s};
    }
    Rect Gear() const { return {w-30*s,6*s,w-6*s,30*s}; }
    Rect Row(int n) const { return Box(12,35+28*n,310,25); }
    Rect Personal() const { return Box(12,211,310,25); }
    Rect Drop() const { return Box(12,245,153,27); }
    Rect Exit() const { return Box(174,245,148,27); }
};
bool Over(const Rect& r) { return r.Contains(gui::MouseX(),gui::MouseY()); }
void Label(const Rect& r, const std::string& text, double s, int color=gui::kWhite,
           int align=gui::kAlignCenter, double size=1.15) {
    gui::GameTextBox({r.x1+5*s,r.y1+1.5*s,r.x2-5*s,r.y2-1.5*s},text,size*s,color,align,localization::g_russian);
}
void Button(const Rect& r,const std::string& text,double scale) {
    gui::Fill(r,tile);
    if (Over(r)) gui::Frame(r,gold);
    Label(r,text,scale,Over(r)?gold:gui::kWhite);
}
void Gear(const Layout& l) {
    const auto r = l.Gear();
    const double x = (r.x1+r.x2)/2, y = (r.y1+r.y2)/2;
    gui::Fill(r,panel,.94);
    gui::Frame(r,Over(r)?gold:tile);
    auto dot = [&](int dx,int dy,int radius,int color) {
        gui::Fill({x+(dx-radius)*l.s,y+(dy-radius)*l.s,x+(dx+radius)*l.s,y+(dy+radius)*l.s},color);
    };
    const int c = Over(r)?gold:soft;
    dot(0,0,6,c);
    for (int i=0; i<8; ++i) dot(int(std::round(7*std::cos(i*.785398))),int(std::round(7*std::sin(i*.785398))),2,c);
    dot(0,0,3,panel);
    if (Over(r)) Label({r.x1-130*l.s,r.y1,r.x1,r.y2},T("Co-op settings",u8"Настройки коопа"),l.s,gold);
}
constexpr rules::Option order[] = {rules::Level,rules::Tree,rules::Money,rules::Loot};
void RuleLabel(const Rect& cell, const char* label, double scale, bool tree) {
    Label(cell,label,scale,gui::kWhite,gui::kAlignLeft);
    if (!tree || !localization::g_russian) return;
    // The Russian capital Д has two stray pixels at the bottom of its 26 px font cell.
    // Clip only the first glyph's bottom padding against the opaque row background.
    // The actual feet end at +9 font pixels. The unwanted marks start at +13.
    const double unit = 11 * 1.15 * scale / 26;
    const double x = std::round(cell.x1 + 5 * scale);
    const double y = std::round((cell.y1 + cell.y2) * .5);
    gui::Fill({x, y + std::round(11 * unit), x + std::ceil(17 * unit), y + std::ceil(15 * unit)},tile);
}
void DrawMenu(const Layout& l) {
    const auto box = l.Box(0,0,334,284);
    gui::Fill(box,panel,.98);
    gui::Frame(box,gold);
    Label(l.Box(12,5,310,26),T("World rules",u8"Правила мира"),l.s,gold,gui::kAlignCenter,1.5);
    const char* labels[] = {T("Level and XP",u8"Уровень и опыт"),T("Skill tree",u8"Дерево навыков"),
        T("Coins",u8"Монеты"),T("Resource drops",u8"Ресурсы")};
    const char* tips[] = {T("Missed points are granted on return",u8"Пропущенные очки получишь при входе"),
        T("Share new skills or learn separately",u8"Новые навыки для всех или для себя"),
        T("Personal wallets stay separate",u8"Личные кошельки хранятся отдельно"),
        T("Anyone can collect shared drops",u8"Общие ресурсы может подобрать каждый")};
    const char* hint = T("Hover over a rule",u8"Наведи курсор на настройку");
    const bool locked = !Host() || net::IsConnected();
    for (int i=0; i<4; ++i) {
        const Rect row = l.Row(i);
        gui::Fill(row,tile);
        if (Over(row)) { hint = tips[i]; gui::Frame(row,locked?soft:gold); }
        const bool on = Shared(order[i]);
        // Simple player glyphs, one for personal, two for shared.
        for (int p = 0; p <= int(on); ++p) {
            const double x = row.x1+(7+p*8)*l.s, y = row.y1+6*l.s;
            gui::Fill({x,y,x+5*l.s,y+5*l.s},on?mint:soft);
            gui::Fill({x-l.s,y+6*l.s,x+6*l.s,y+13*l.s},on?mint:soft);
        }
        RuleLabel({row.x1+24*l.s,row.y1,row.x2-98*l.s,row.y2},labels[i],l.s,order[i]==rules::Tree);
        Label({row.x2-98*l.s,row.y1,row.x2,row.y2},on?T("Shared",u8"Общее"):T("Personal",u8"Личное"),
              l.s,on?mint:soft,gui::kAlignRight);
    }
    Label(l.Box(10,147,314,18),hint,l.s,soft,gui::kAlignCenter,.98);
    Label(l.Box(10,166,314,17),!Host()?T("Host only",u8"Меняет только хост"):
        locked?T("Change rules before guests join",u8"Меняй правила до подключения гостей"):
        T("Saved to this world",u8"Сохраняется в этом мире"),l.s,gold,gui::kAlignCenter,.98);
    gui::Fill(l.Box(12,196,73,1),tile);
    gui::Fill(l.Box(249,196,73,1),tile);
    Label(l.Box(86,185,162,23),T("My settings",u8"Мои настройки"),l.s,gold,gui::kAlignCenter,1.25);
    const Rect personal = l.Personal();
    gui::Fill(personal,tile);
    if (Over(personal)) gui::Frame(personal,gold);
    Label(l.Box(16,211,217,25),T("Ping above players",u8"Пинг над игроками"),l.s,gui::kWhite,gui::kAlignLeft);
    Label(l.Box(233,211,89,25),overhead?T("ON",u8"ВКЛ"):T("OFF",u8"ВЫКЛ"),
          l.s,overhead?mint:soft,gui::kAlignRight);
    Button(l.Drop(),T("My bag",u8"Рюкзак"),l.s);
    Button(l.Exit(),T("Done",u8"Готово"),l.s);
}
int Color(int ms) { return ms < 0 ? soft : ms < 80 ? mint : ms < 160 ? gold : red; }
int Ping(net::PeerId who) {
    const auto it = latency.find(who);
    return it != latency.end() ? it->second : -1;
}
void Roster(const Layout& l) {
    const double s = l.s;
    const double x = l.w/2-110*s, top = 12*s;
    Rect box{x,top,x+220*s,top+(36+22*(1+names.size()))*s};
    gui::Fill(box,panel,.96);
    gui::Frame(box,gold);
    Label({x,top,box.x2,top+25*s},T("Players",u8"Игроки"),s,gold);
    double y = top+27*s;
    auto row = [&](const std::string& name, int ms) {
        gui::Fill({x+6*s,y,x+214*s,y+20*s},tile);
        Label({x+7*s,y,x+139*s,y+20*s},name,s,gui::kWhite,gui::kAlignLeft);
        Label({x+139*s,y,x+194*s,y+20*s},ms<0?"--":std::to_string(ms)+T(" ms",u8" мс"),s,Color(ms),gui::kAlignRight);
        for (int i=0; i<4; ++i) {
            const double left = x+(195+4*i)*s;
            const int bars = ms<0?0:ms<80?4:ms<160?3:ms<300?2:1;
            gui::Fill({left,y+(14-3*i)*s,left+3*s,y+16*s},i<bars?Color(ms):panel);
        }
        y += 22*s;
    };
    row(character::OwnName(),Host()?0:Ping(0));
    for (const auto& [peer,name] : names) row(name,peer?Ping(peer):0);
}
}  // namespace

void Notice(const std::string& text) { notice=text; remaining=180; }
void MissedChest() { chestStart = GetTickCount64(); }
void UpdateGui() {
    if (remaining && !chestStart) --remaining;
    if (!prefsLoaded) {
        prefsLoaded = true;
        std::ifstream in(Prefs());
        overhead = in.get() == '1';
    }
    if (!inField) Close();
}
bool IsOpen() { return open; }
void Close() { open=false; }
void ResetGui() { open=false; remaining=0; chestStart=0; notice.clear(); }

bool Input(yyc::CInstance* player,bool menu) {
    if (!inField || menu) { Close(); return false; }
    gui::Begin(player);
    const Layout l;
    if (l.s <= 0) return false;
    if (!open) return open = gui::MousePressed() && Over(l.Gear());
    if (gui::KeyPressed(VK_ESCAPE)) { Close(); return true; }
    if (!gui::MousePressed()) return true;
    if (Over(l.Exit()) || !Over(l.Box(0,0,334,284))) Close();
    else if (Over(l.Drop())) { Close(); itempreview::OpenDrop(player); }
    else if (Over(l.Personal())) {
        const uint8_t value = overhead?'0':'1';
        const auto path = Prefs();
        if (!path.empty() && files::WriteAtomic(path,&value,1)) overhead = !overhead;
        else Notice(T("Settings could not be saved",u8"Не удалось записать настройку"));
    } else if (Host() && !net::IsConnected()) {
        for (int i=0;i<4;++i) if (Over(l.Row(i))) Toggle(order[i]);
    }
    return true;
}
void Draw(yyc::CInstance* self) {
    if (!session::PlayedWorld() || session::CurrentRole()==session::Role::kNone) return;
    gui::Begin(self);
    const Layout l;
    if (l.s <= 0) return;
    if (inField && !itempreview::IsOpen()) {
        if (open) DrawMenu(l);
        else Gear(l);
    }
    const bool modal = open || itempreview::IsOpen();
    if (!modal && gui::Call("keyboard_check",{VK_TAB})) Roster(l);
    const double elapsed = double(GetTickCount64()-chestStart);
    if (chestStart && elapsed >= 4200) chestStart = 0;
    if (chestStart || remaining) {
        const double t = chestStart ? std::min({1.,elapsed/320.,(4200.-elapsed)/650.})
                                    : std::min({1.,(181.-remaining)/9.,remaining/24.});
        const double opacity = t*t*(3-2*t);
        const double s = l.s, x = l.w*.5, y = l.h-(modal ? 8.5 : 25.)*s;
        const auto& text = chestStart ? T("Someone opened a chest without you...",u8"Кто-то открыл сундук без вас…") : notice;
        gui::GameTextBox({x-155*s,y-5*s,x+155*s,y+5*s},text,.8*s,gui::kWhite,
                         gui::kAlignCenter,localization::g_russian,opacity,4*s);
    }
    gui::End();
}
void DrawPing(net::PeerId peer, double x, double y) {
    if (!overhead) return;
    const int ms = Ping(peer);
    if (ms >= 0) gui::GameTextBox({x-18,y-3.5,x+18,y+3.5},std::to_string(ms),.52,Color(ms),gui::kAlignCenter,localization::g_russian);
}
// Labels are visual only. Preserve the individual pickup IDs and positions.
struct Pile {
    double x,y;
    int64_t count;
    bool landed = false;
};
using Piles=std::map<std::tuple<int,int,int>,Pile>;
static Pile& AddPile(Piles& piles,const book::Drop& d) {
    const auto key=std::make_tuple(int(std::floor(d.y/16)),int(std::floor(d.x/16)),d.item);
    auto& pile=piles.try_emplace(key,Pile{d.x,d.y,0}).first->second;
    pile.count+=d.count;
    return pile;
}
// The first flight lasts 18 steps, then a short bounce. Pickup uses the stored landing tile.
struct Pose { double x, height; };
static Pose ThrowPose(double progress, double landingX) {
    if (progress >= 1) return {landingX,0};
    const bool bounce = progress >= .75;
    const double t = bounce ? (progress-.75)*4 : progress/.75;
    const double height = 4*t*(1-t)*(bounce ? 2.25 : 13);
    return {bounce ? landingX : landingX-kThrowDistance*(1-t),height};
}
static Rect CountBox(double x,double y,size_t digits,const std::vector<Rect>& occupied) {
    // At the game's 1/3.5 scale a three-character label fits in one 16px tile.
    const double half=std::max(5.,2.25*digits+1);
    // Keep the centre directly over the item. Prefer the lowest free row.
    constexpr double pitch = 8;
    Rect box{x-half,y-21,x+half,y-14};
    // Mark every row crossed by an icon or an earlier label in one pass.
    const int rows=std::max(1,1+int(box.y1/pitch));
    std::vector<bool> busy(rows);
    for (const auto& other:occupied) {
        if (other.x1>=box.x2 || other.x2<=box.x1 || other.y1>=box.y2) continue;
        const int first=std::max(0,1+int(std::floor((box.y1-other.y2)/pitch)));
        for (int row=first;row<rows && box.y2-row*pitch>other.y1;++row) busy[row]=true;
    }
    const auto free=std::find(busy.begin(),busy.end(),false);
    const double offset=free==busy.end() ? 0 : pitch*(free-busy.begin());
    box.y1-=offset;
    box.y2-=offset;
    return box;
}
static void DrawDrops(yyc::CInstance* self, double x, double y, ULONGLONG now) {
    Piles piles;
    std::vector<Rect> occupied;
    for (const auto& [id,d] : ground) {
        if (!rules::InReach(x,y,d.x,d.y,640)) continue;
        const double progress = ThrowProgress(id);
        const auto pose = ThrowPose(progress,d.x);
        auto& pile = AddPile(piles,d);
        // Keep every pickup ID, but render overlapping copies of the same settled stack once.
        if (progress >= 1 && pile.landed) continue;
        if (progress >= 1) pile.landed = true;
        const double shadow = 5-pose.height*.15;
        const double shade = .43-pose.height*.016;
        gui::Fill({pose.x-shadow+1,d.y-1,pose.x+shadow-1,d.y+1},panel,shade);
        gui::Fill({pose.x-shadow,d.y-.5,pose.x-shadow+1,d.y+.5},panel,shade);
        gui::Fill({pose.x+shadow-1,d.y-.5,pose.x+shadow,d.y+.5},panel,shade);
        const double top = d.y-pose.height;
        inventory::Icon(self,d.item,pose.x,top-6+std::sin(now*.004+id),13);
        if (pile.count == d.count || progress >= 1) {
            pile.x = pose.x;
            pile.y = top-1;
        }
        // Reserve the full bobbing range so adjacent rows stay still while icons move.
        occupied.push_back({pose.x-7,top-15,pose.x+7,top+3});
    }
    for (const auto& entry:piles) {
        const auto& pile=entry.second;
        if (pile.count<=1) continue;
        const auto text="x"+std::to_string(pile.count);
        const auto box=CountBox(pile.x,pile.y,text.size(),occupied);
        occupied.push_back(box);
        gui::ResourceCount(box,text,localization::g_russian);
    }
}
void DrawWorld(yyc::CInstance* self) {
    if (!inField || ground.empty()) return;
    DrawDrops(self, yyc::GetBuiltinReal(self,yyc::va::YYVar_x),
              yyc::GetBuiltinReal(self,yyc::va::YYVar_y), GetTickCount64());
}
}  // namespace coop::party
