#include "menu.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <algorithm>
#include <charconv>
#include <cstring>
#include <string>
#include <vector>

#include "MinHook.h"
#include "assets.h"
#include "character.h"
#include "coop_button_png.h"
#include "coop_ui_png.h"
#include "debugport.h"
#include "gui.h"
#include "localization.h"
#include "lan.h"
#include "log.h"
#include "mutant.h"
#include "release_notes.h"
#include "changelog.h"
#include "session.h"
#include "steam.h"
#include "world.h"
#include "yyc.h"

namespace coop {

namespace {

// COOP_VERSION is set by native\build.ps1 from the git tag (or its -Version); nothing to edit here on release.
#ifndef COOP_VERSION
#define COOP_VERSION "dev"
#endif
constexpr char kMultiplayerVersionLabel[] = "Forager Co-op Plus " COOP_VERSION;

constexpr unsigned kGuestLeaveSettleSteps = 60;  // SaveGame is asynchronous
unsigned g_guestLeaveSteps = 0;

// Main menu objects and events (decompiled/code/index.tsv, data/objects.tsv, data/sprites.tsv).
constexpr int kObjMenuButton = 249;  // objNewMainMenuButton
constexpr int kSprMenuPlay = 1329;   // sprMainMenuPlay: the PLAY button opens the save selection
constexpr int kSprMenuModding = 1327;
constexpr int kRoomGame = yyc::kRoomGame;
constexpr uint32_t kControlStep = 0x00E95C80;
constexpr uint32_t kControlDrawGui = 0x00E9BAA0;
constexpr uint32_t kButtonStep = 0x00EFCAC0;
constexpr uint32_t kButtonDraw = 0x00F01060;
constexpr uint32_t kButtonUser0 = 0x00EFFA20;

constexpr int kObjFeaturedFanArt = 254;           // the FEATURED FAN ART picture: COOP takes its place
constexpr double kCoopButtonAboveModding = 78;    // room pixels: the fan art's spot, above MODDING
constexpr int kSlotText = 0x866;                  // a menu button's `text` (var_slots.tsv)
constexpr double kCoopSpriteOriginX = 49, kCoopSpriteOriginY = 13;  // as sprMainMenuModding
// The COOP screen is made of the game's own pieces: its boxes and the main menu's button bodies.
constexpr int kSprTextBox = 1266;          // frames: 4 dark blue with a white rim, 5 dark blue with a gold rim
constexpr int kSprTextBoxDisabled = 1268;  // darker: 0 dark slate
constexpr double kBoxCorner = 8;           // sprite pixels kept whole at the corners of a box
constexpr double kBodyCap = 6;             // ... and at the ends of a button body
constexpr int kUiFrames = 4;
enum UiFrame { kUiGreen = 0, kUiPurple = 1, kUiGrey = 2, kUiPink = 3 };  // native/assets/coop_ui.png
constexpr size_t kMaxAddressLength = 21;    // "255.255.255.255:65535"
constexpr uint64_t kHostReplyTimeoutMs = 25000;
constexpr uint64_t kWorldIdleTimeoutMs = 40000;
constexpr double kCoopButtonTextScale = 1;  // room pixels; the menu room is 320x180

namespace color {
constexpr int kShade = gui::Rgb(0, 0, 0);
constexpr int kPanel = gui::Rgb(38, 36, 58);
constexpr int kRow = gui::Rgb(58, 56, 88);
constexpr int kRowHover = gui::Rgb(78, 76, 118);
constexpr int kBorder = gui::Rgb(255, 196, 64);
constexpr int kGreen = gui::Rgb(92, 196, 72);
constexpr int kPurple = gui::Rgb(136, 84, 200);
constexpr int kPurpleLight = gui::Rgb(160, 110, 224);
constexpr int kButtonShadow = gui::Rgb(48, 26, 72);
constexpr int kGrey = gui::Rgb(110, 110, 130);
constexpr int kText = gui::Rgb(255, 255, 255);
constexpr int kDim = gui::Rgb(180, 180, 200);
constexpr int kPanelFloor = gui::Rgb(22, 24, 44);
constexpr int kButtonIdle = gui::Rgb(225, 225, 225);  // a button not under the mouse is a little darker
}  // namespace color

struct Layout {
    gui::Rect panel, create, back, ipBox, connect, nameBox;
    std::vector<gui::Rect> rows, joins;
    double scale;
};

yyc::EventFn g_origControlStep = nullptr;
yyc::EventFn g_origControlDrawGui = nullptr;
yyc::EventFn g_origButtonStep = nullptr;
yyc::EventFn g_origButtonDraw = nullptr;
yyc::EventFn g_origButtonUser0 = nullptr;

int g_coopButtonId = 0;
int g_coopSprite = -1;  // the COOP button's sprite (sprite_add); -1 not loaded yet, -2 could not be loaded
int g_uiSprite = -1;    // the COOP screen's button bodies; the same
bool g_open = false;
notes::Journal g_journal;
notes::Announcement g_noticeCard;
bool g_ipFocused = false;
std::string g_ipText;
bool g_nameFocused = false;
std::string g_nameText;  // the guest's name for the host (kept between games)
bool g_nameLoaded = false;
constexpr size_t kMaxNameLength = 16;
std::string g_status;
std::string g_notice;  // how the last session ended; shown when the COOP screen opens next
std::vector<lan::Server> g_servers;
bool g_loadingWorld = false;

bool IsCoopButton(yyc::CInstance* self) {
    return g_coopButtonId != 0 && yyc::GetBuiltinReal(self, yyc::va::YYVar_id) == g_coopButtonId;
}

yyc::CInstance* FindMenuButton(yyc::CInstance* self, int sprite) {
    gui::Begin(self);
    const int count = static_cast<int>(gui::Call("instance_number", {kObjMenuButton}));
    for (int i = 0; i < count; ++i) {
        const int id = static_cast<int>(gui::Call("instance_find", {kObjMenuButton, static_cast<double>(i)}));
        yyc::CInstance* button = yyc::FindInstance(id);
        if (button != nullptr && id != g_coopButtonId &&
            yyc::GetBuiltinReal(button, yyc::va::YYVar_sprite_index) == sprite) {
            return button;
        }
    }
    return nullptr;
}

// The COOP button's own sprite, made like the game's menu buttons (native/assets/coop_button.png, embedded).
bool CoopSpriteReady(yyc::CInstance* self) {
    if (g_coopSprite == -1) {
        const int sprite = assets::AddSprite(self, kCoopButtonPng, sizeof(kCoopButtonPng), "coop_button.png", 2,
                                             kCoopSpriteOriginX, kCoopSpriteOriginY);
        g_coopSprite = sprite >= 0 ? sprite : -2;
    }
    return g_coopSprite >= 0;
}

// The COOP screen's button bodies (native/assets/coop_ui.png, embedded).
bool UiSpriteReady(yyc::CInstance* self) {
    if (g_uiSprite == -1) {
        const int sprite = assets::AddSprite(self, kCoopUiPng, sizeof(kCoopUiPng), "coop_ui.png", kUiFrames, 0, 0);
        g_uiSprite = sprite >= 0 ? sprite : -2;
    }
    return g_uiSprite >= 0;
}

// The FEATURED FAN ART picture goes: the COOP button stands in its place.
void RemoveFanArt() {
    if (gui::Call("instance_number", {kObjFeaturedFanArt}) > 0) gui::Call("instance_destroy", {kObjFeaturedFanArt});
}

// Once the button has set itself up as MODDING (its Alarm_0 fills `text`), it gets its own look: our sprite and,
// for languages the game writes over a blank button, the word.
void DressCoopButton(yyc::CInstance* control) {
    yyc::CInstance* button = g_coopButtonId != 0 ? yyc::FindInstance(g_coopButtonId) : nullptr;
    if (button == nullptr || !CoopSpriteReady(control)) return;
    if (yyc::GetBuiltinReal(button, yyc::va::YYVar_sprite_index) == g_coopSprite) return;
    yyc::RValue text{};
    yyc::GetVar(g_coopButtonId, kSlotText, &text);
    const bool setUp = (text.kind & yyc::kKindMask) == yyc::kString;
    yyc::Free(&text);
    if (!setUp) return;
    yyc::SetBuiltinReal(button, yyc::va::YYVar_sprite_index, g_coopSprite);
    yyc::RValue word = yyc::String("coop");  // lowercase: the game font draws it as capitals
    yyc::SetVar(g_coopButtonId, kSlotText, &word);
    yyc::Free(&word);
}

// A copy of the MODDING button in the fan art's place; its click is redirected to the Coop screen.
void EnsureCoopButton(yyc::CInstance* control) {
    if (g_coopButtonId != 0 && yyc::FindInstance(g_coopButtonId) != nullptr) return;
    g_coopButtonId = 0;
    yyc::CInstance* modding = FindMenuButton(control, kSprMenuModding);
    if (modding == nullptr) return;
    const double x = yyc::GetBuiltinReal(modding, yyc::va::YYVar_x);
    const double y = yyc::GetBuiltinReal(modding, yyc::va::YYVar_y) - kCoopButtonAboveModding;
    const double depth = yyc::GetBuiltinReal(modding, yyc::va::YYVar_depth);
    g_coopButtonId = static_cast<int>(gui::Call("instance_create_depth", {x, y, depth, kObjMenuButton}));
    if (yyc::CInstance* button = yyc::FindInstance(g_coopButtonId)) {
        // Before its Alarm_0 runs, so the button sizes itself like MODDING.
        yyc::SetBuiltinReal(button, yyc::va::YYVar_sprite_index, kSprMenuModding);
    }
    Log("menu: COOP button %d at (%.0f, %.0f)", g_coopButtonId, x, y);
}

Layout ComputeLayout() {
    Layout l{};
    const double w = gui::GuiWidth();
    const double h = gui::GuiHeight();
    l.scale = (std::min)(h / 720.0, w / 1000.0);
    const double s = l.scale;
    const double pw = (std::min)(960 * s, w - 40 * s);
    const double ph = (std::min)(600 * s, h - 40 * s);
    l.panel = {(w - pw) / 2, (h - ph) / 2, (w + pw) / 2, (h + ph) / 2};
    const gui::Rect& p = l.panel;
    // Buttons are 52 high: a button body (26 sprite pixels) at 2 screen pixels per sprite pixel, as the boxes.
    l.create = {p.x2 - 230 * s, p.y1 + 28 * s, p.x2 - 28 * s, p.y1 + 80 * s};
    l.back = {p.x1 + 28 * s, p.y2 - 80 * s, p.x1 + 204 * s, p.y2 - 28 * s};
    l.connect = {p.x2 - 230 * s, p.y2 - 80 * s, p.x2 - 28 * s, p.y2 - 28 * s};
    l.ipBox = {l.connect.x1 - 340 * s, l.connect.y1, l.connect.x1 - 16 * s, l.connect.y2};
    l.nameBox = {l.ipBox.x1, l.ipBox.y1 - 68 * s, l.ipBox.x2, l.ipBox.y1 - 16 * s};
    const double rowHeight = 70 * s;
    double y = p.y1 + 96 * s;
    for (size_t i = 0; i < g_servers.size() && y + rowHeight <= l.nameBox.y1 - 44 * s; ++i, y += rowHeight + 8 * s) {
        const gui::Rect row{p.x1 + 28 * s, y, p.x2 - 28 * s, y + rowHeight};
        l.rows.push_back(row);
        l.joins.push_back({row.x2 - 190 * s, row.y1 + 10 * s, row.x2 - 12 * s, row.y2 - 10 * s});
    }
    return l;
}

// Without the sprites (they could not be loaded) the screen is drawn in flat colours.
void MenuText(double x, double y,
              const std::string& text,
              double scale, int color,
              int align = gui::kAlignLeft, bool wide = false) {
    gui::Text(x, y, text, scale, color, align,
              localization::g_russian, wide ? gui::GuiWidth() * 0.66 : 0.0, true, wide);
}

void ServerText(const gui::Rect& row, const gui::Rect& join, const lan::Server& server, double s) {
    const double cy = (row.y1+row.y2)*.5, left = row.x1+24*s, right = join.x1-114*s;
    gui::TextBox({left,cy-29*s,right,cy-1*s},server.hostName,2.1*s,color::kText,
                 gui::kAlignLeft,localization::g_russian);
    gui::TextBox({left,cy+2*s,right,cy+29*s},server.worldName+"   "+server.address,1.95*s,color::kDim,
                 gui::kAlignLeft,localization::g_russian);
    gui::TextBox({right+8*s,row.y1,join.x1-16*s,row.y2},
                 std::to_string(server.players)+"/"+std::to_string(server.capacity),2.25*s,
                 server.players < server.capacity ? color::kText : color::kDim,gui::kAlignRight,false);
}

void ButtonText(const gui::Rect& r,
                const std::string& label,
                double y, double scale) {
    static const char* plus[] = {
        "..###..",
        "..#+#..",
        "###+###",
        "#+++++#",
        "###+###",
        "..#+#..",
        "..###.."
    };

    static const char* arrow[] = {
        "...#...",
        "...##..",
        "####+#.",
        "#+++++#",
        "####+#.",
        "...##..",
        "...#..."
    };

    const char** pixels = nullptr;
    bool mirror = false;

    if (label == localization::Tr("CREATE")) {
        pixels = plus;
    } else if (label == localization::Tr("BACK")) {
        pixels = arrow;
        mirror = true;
    } else if (label == localization::Tr("CONNECT") ||
               label == localization::Tr("JOIN")) {
        pixels = arrow;
    }

    const double h = r.y2 - r.y1;
    const double pixel = h / 20.0;
    const double space = pixels ? h * 0.67 : 0.0;

    if (pixels) {
        const double ix = r.x1 + h * 0.15;
        const double iy = y - pixel * 3.5;

        for (int py = 0; py < 7; ++py) {
            for (int px = 0; px < 7; ++px) {
                const char p =
                    pixels[py][mirror ? 6 - px : px];

                if (p == '.') continue;

                gui::Fill({
                    ix + px * pixel,
                    iy + py * pixel,
                    ix + (px + 1) * pixel,
                    iy + (py + 1) * pixel
                }, p == '#' ? gui::Rgb(30, 22, 25)
                            : gui::kWhite);
            }
        }
    }

    gui::TextBox({r.x1+space+h*.12,y-h*.34,r.x2-h*.12,y+h*.34},label,scale*1.5,
                 color::kText,gui::kAlignCenter,localization::g_russian);
}

void FlatButton(const gui::Rect& r, const std::string& label, int fill, double mx, double my, double scale) {
    gui::Fill(r, fill, r.Contains(mx, my) ? 1.0 : 0.85);
    gui::Frame(r, color::kBorder);
    ButtonText(r, label, (r.y1 + r.y2) / 2, scale);
}

void FieldValue(const gui::Rect& r, const std::string& text, bool focused, double inset, double textScale) {
    const bool caret = focused && (GetTickCount() / 500) % 2 == 0;
    gui::TextBox({r.x1+inset,r.y1+inset*.5,r.x2-inset,r.y2-inset*.5},text+(caret?"_":""),
                 textScale*1.5,color::kText,gui::kAlignLeft,localization::g_russian,focused && !caret);
}

void DrawStatus(const Layout& l, double textScale) {
    if (g_status.empty()) return;
    const double width = l.panel.x2 - l.panel.x1 - 40 * l.scale;
    gui::Text((l.panel.x1 + l.panel.x2) / 2, l.nameBox.y1 - 26 * l.scale,
              localization::Tr(g_status.c_str()), textScale, color::kBorder,
              gui::kAlignCenter, localization::g_russian, width, true, false, false, 30*l.scale);
}

void DrawFlat(const Layout& l) {
    const double s = l.scale;
    const double mx = gui::MouseX();
    const double my = gui::MouseY();
    const double textScale = 1.5 * s;

    gui::Fill({0, 0, gui::GuiWidth(), gui::GuiHeight()}, color::kShade, 0.6);
    gui::Fill(l.panel, color::kPanel);
    gui::Frame(l.panel, color::kBorder);
    MenuText(l.panel.x1 + 32 * s, l.panel.y1 + 54 * s, "COOP", 3 * s, color::kBorder);
    FlatButton(l.create, localization::Tr("CREATE"), color::kGreen, mx, my, textScale);

    if (g_servers.empty() && session::CurrentRole() != session::Role::kGuest) {
        MenuText((l.panel.x1 + l.panel.x2) / 2, (l.panel.y1 + l.back.y1) / 2,
                  localization::Tr("Looking for servers in your network..."), textScale, color::kDim, gui::kAlignCenter, true);
    }
    for (size_t i = 0; i < l.rows.size(); ++i) {
        const gui::Rect& row = l.rows[i];
        const lan::Server& server = g_servers[i];
        gui::Fill(row, row.Contains(mx, my) ? color::kRowHover : color::kRow);
        ServerText(row,l.joins[i],server,s);
        const bool room = server.players < server.capacity;
        FlatButton(l.joins[i], localization::Tr(room ? "JOIN" : "FULL"), room ? color::kGreen : color::kGrey,
                   mx, my, textScale);
    }

    FlatButton(l.back, localization::Tr("BACK"), color::kPurple, mx, my, textScale);
    MenuText(l.ipBox.x1 - 16 * s, (l.ipBox.y1 + l.ipBox.y2) / 2, "IP:", textScale, color::kDim, gui::kAlignRight);
    gui::Fill(l.ipBox, g_ipFocused ? color::kRowHover : color::kRow);
    gui::Frame(l.ipBox, g_ipFocused ? color::kText : color::kBorder);
    FieldValue(l.ipBox, g_ipText, g_ipFocused, 18 * s, textScale);
    FlatButton(l.connect, localization::Tr("CONNECT"), color::kGreen, mx, my, textScale);
    MenuText(l.nameBox.x1 - 16 * s, (l.nameBox.y1 + l.nameBox.y2) / 2, localization::Tr("NAME:"), textScale, color::kDim,
              gui::kAlignRight);
    gui::Fill(l.nameBox, g_nameFocused ? color::kRowHover : color::kRow);
    gui::Frame(l.nameBox, g_nameFocused ? color::kText : color::kBorder);
    FieldValue(l.nameBox, g_nameText, g_nameFocused, 18 * s, textScale);
    DrawStatus(l, textScale);
}

void SpriteButton(const gui::Rect& r, const std::string& label, int frame, double mx, double my, double textScale) {
    gui::Bar3(g_uiSprite, frame, r, kBodyCap, r.Contains(mx, my) ? gui::kWhite : color::kButtonIdle);
    // The body's face is its upper part (a darker rim below): the word sits a little above the middle.
    ButtonText(r, label, r.y1 + (r.y2 - r.y1) * 0.42, textScale);
}

// A text field: the game's dark box, with a white rim while typing into it.
void Field(const gui::Rect& r, const std::string& label, const std::string& text, bool focused, double k,
           double textScale) {
    const double s = k / 2;
    MenuText(r.x1 - 16 * s, (r.y1 + r.y2) / 2, label, textScale, color::kDim,
                      gui::kAlignRight);
    gui::Box9(kSprTextBox, focused ? 4 : 5, r, kBoxCorner, k);
    FieldValue(r, text, focused, 18 * s, textScale);
}

// The game's look: its boxes, the main menu's button bodies, the COOP button as the title.
void DrawSprites(const Layout& l) {
    const double s = l.scale;
    const double k = 2 * s;  // screen pixels per sprite pixel
    const double mx = gui::MouseX();
    const double my = gui::MouseY();
    const double textScale = 1.5 * s;

    gui::Fill({0, 0, gui::GuiWidth(), gui::GuiHeight()}, color::kShade, 0.6);
    // The box's middle is see-through (the game lays it over things to darken them): a solid floor under it.
    gui::Fill({l.panel.x1 + 2 * k, l.panel.y1 + 2 * k, l.panel.x2 - 2 * k, l.panel.y2 - 2 * k}, color::kPanelFloor);
    gui::Box9(kSprTextBox, 5, l.panel, kBoxCorner, k);
    // Title: the COOP button itself (its origin is its centre).
    gui::Call("draw_sprite_ext", {double(g_coopSprite), 0, l.panel.x1 + 40 * s + kCoopSpriteOriginX * k,
                                  l.create.y1 + kCoopSpriteOriginY * k, k, k, 0, gui::kWhite, 1});
    SpriteButton(l.create, localization::Tr("CREATE"), kUiGreen, mx, my, textScale);

    if (g_servers.empty() && session::CurrentRole() != session::Role::kGuest) {
        MenuText((l.panel.x1 + l.panel.x2) / 2, (l.panel.y1 + l.back.y1) / 2,
                          localization::Tr("Looking for servers in your network..."), textScale, color::kDim,
                          gui::kAlignCenter, true);
    }
    for (size_t i = 0; i < l.rows.size(); ++i) {
        const gui::Rect& row = l.rows[i];
        const lan::Server& server = g_servers[i];
        const bool hover = row.Contains(mx, my);
        gui::Box9(hover ? kSprTextBox : kSprTextBoxDisabled, hover ? 4 : 0, row, kBoxCorner, k);
        ServerText(row,l.joins[i],server,s);
        const bool room = server.players < server.capacity;
        SpriteButton(l.joins[i], room ? localization::Tr("JOIN") : localization::Tr("FULL"), room ? kUiGreen : kUiGrey, mx, my, textScale);
    }

    SpriteButton(l.back, localization::Tr("BACK"), kUiPurple, mx, my, textScale);
    Field(l.nameBox, localization::Tr("NAME:"), g_nameText, g_nameFocused, k, textScale);
    Field(l.ipBox, "IP:", g_ipText, g_ipFocused, k, textScale);
    SpriteButton(l.connect, localization::Tr("CONNECT"), kUiGreen, mx, my, textScale);
    DrawStatus(l, textScale);
}

void Draw(yyc::CInstance* self) {
    localization::Refresh(self);
    gui::Begin(self);
    const Layout l = ComputeLayout();
    if (CoopSpriteReady(self) && UiSpriteReady(self)) {
        DrawSprites(l);
    } else {
        DrawFlat(l);
    }
    gui::End();
}

// A session that never reached a world - a join still connecting, or CREATE and
// then back out of the save screen - ends, so the player can start another one (it took a game restart before).
// False if a session that did reach a world is still on.
bool CancelUnplayedSession(const char* why) {
    if (session::CurrentRole() == session::Role::kNone) return true;
    if (session::PlayedWorld() || g_loadingWorld) return false;
    Log("menu: %s - the session that never reached a world is cancelled", why);
    const bool guest = session::CurrentRole() == session::Role::kGuest;
    session::Leave();
    if (guest) world::RemoveGuestSaveSlot();  // what had come of the host's world
    return true;
}

// Accepted a Steam invite: join that host through Steam. The name is the one typed in the COOP screen last (or
// the computer's), as for any join.
void StartJoinSteam(uint64_t host) {
    if (!CancelUnplayedSession("a Steam invite")) {
        Log("menu: a Steam invite, but already in a session");
        return;
    }
    character::SetGuestName(g_nameText.empty() ? character::SavedGuestName() : g_nameText);
    g_open = true;  // the COOP screen tells how the join goes
    g_status = session::JoinSteam(host) ? "Joining through Steam..." : "Steam is unavailable.";
}

void StartJoin(const std::string& address, uint16_t port) {
    if (!CancelUnplayedSession("another join")) {
        g_status = "Leave your current session first.";
        return;
    }
    if (g_nameText.empty()) {
        g_status = "Enter your name first.";
        return;
    }
    character::SetGuestName(g_nameText);
    session::Join(address, port);
    g_status = "Connecting to the host...";
}

void ConnectByIp() {
    const size_t colon = g_ipText.find(':');
    const std::string address = g_ipText.substr(0, colon);
    in_addr parsedAddress{};
    if (InetPtonA(AF_INET, address.c_str(), &parsedAddress) != 1) {
        g_status = "Enter a valid IPv4 address.";
        return;
    }

    unsigned port = kGamePort;
    if (colon != std::string::npos) {
        const char* end = g_ipText.data() + g_ipText.size();
        const auto parsed = std::from_chars(g_ipText.data() + colon + 1, end, port);
        if (parsed.ec != std::errc{} || parsed.ptr != end || port == 0 || port > 65535) {
            g_status = "Port must be between 1 and 65535.";
            return;
        }
    }
    StartJoin(address, static_cast<uint16_t>(port));
}

// CREATE: host whatever the player picks on the game's own save screen (an existing save or a new world).
// Testing aid: COOP_DEBUG_HOST_SLOT=<n> hosts save slot n (saveData<n>) straight away, without the save screen
// (its rows move with every world played, so a test cannot count on a row).
int DebugHostSlot() {
    char value[16] = {};
    return GetEnvironmentVariableA("COOP_DEBUG_HOST_SLOT", value, sizeof(value)) > 0 ? atoi(value) : -1;
}

void CreateServer(yyc::CInstance* control) {
    yyc::CInstance* play = FindMenuButton(control, kSprMenuPlay);
    if (play == nullptr || !CancelUnplayedSession("CREATE")) return;
    session::Host();
    g_open = false;
    yyc::RValue* saveFile = yyc::GlobalVar(yyc::slot::saveFile);
    if (const int slot = DebugHostSlot(); slot >= 0 && saveFile != nullptr) {
        yyc::Free(saveFile);
        *saveFile = yyc::Real(slot);
        gui::Begin(control);
        gui::Call("room_goto", {kRoomGame});
        Log("menu: debug: hosting save slot %d", slot);
        return;
    }
    yyc::PerformEvent(play, play, yyc::kEvOther, yyc::kEvUser0);
}

void LoadGuestWorld(yyc::CInstance* control) {
    yyc::RValue* saveFile = yyc::GlobalVar(yyc::slot::saveFile);
    if (saveFile == nullptr) return;
    yyc::Free(saveFile);
    *saveFile = yyc::Real(world::kGuestSlot);
    g_loadingWorld = true;
    g_open = false;
    gui::Begin(control);
    gui::Call("room_goto", {kRoomGame});
    Log("menu: loading the host world from slot %d", world::kGuestSlot);
}

void UpdateNameInput() {
    if (!g_nameFocused) return;
    std::string typed = gui::TypedText();
    typed.erase(std::remove_if(typed.begin(), typed.end(),
                               [](char c) {
                                   return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                            (c >= '0' && c <= '9') || c == '-' || c == '_');
                               }),
                typed.end());
    if (typed.size() > kMaxNameLength) typed.resize(kMaxNameLength);
    g_nameText = typed;
}

void UpdateIpInput() {
    UpdateNameInput();
    if (!g_ipFocused) return;
    std::string typed = gui::TypedText();
    typed.erase(std::remove_if(typed.begin(), typed.end(),
                               [](char c) { return !((c >= '0' && c <= '9') || c == '.' || c == ':'); }),
                typed.end());
    if (typed.size() > kMaxAddressLength) typed.resize(kMaxAddressLength);
    g_ipText = typed;
}

// Back/Esc: leaving the screen while still connecting gives the join up.
void CloseScreen() {
    if (session::CurrentRole() == session::Role::kGuest) CancelUnplayedSession("Back while connecting");
    g_open = false;
}

void HandleInput(yyc::CInstance* control) {
    UpdateIpInput();
    if (gui::KeyPressed(VK_ESCAPE)) {
        if (g_ipFocused || g_nameFocused) {
            g_ipFocused = g_nameFocused = false;
        } else {
            CloseScreen();
        }
        return;
    }
    if (g_nameFocused && gui::KeyPressed(VK_RETURN)) {
        g_nameFocused = false;
        return;
    }
    if (g_ipFocused && gui::KeyPressed(VK_RETURN)) {
        g_ipFocused = false;
        ConnectByIp();
        return;
    }
    if (!gui::MousePressed()) return;
    const Layout l = ComputeLayout();
    const double mx = gui::MouseX();
    const double my = gui::MouseY();
    g_ipFocused = l.ipBox.Contains(mx, my);
    g_nameFocused = l.nameBox.Contains(mx, my);
    if (g_ipFocused) {
        gui::SetTypedText(g_ipText);
    } else if (g_nameFocused) {
        gui::SetTypedText(g_nameText);
    } else if (l.create.Contains(mx, my)) {
        CreateServer(control);
    } else if (l.back.Contains(mx, my)) {
        CloseScreen();
    } else if (l.connect.Contains(mx, my)) {
        ConnectByIp();
    } else {
        for (size_t i = 0; i < l.joins.size(); ++i) {
            if (l.joins[i].Contains(mx, my) && g_servers[i].players < g_servers[i].capacity) {
                StartJoin(g_servers[i].address, g_servers[i].port);
            }
        }
    }
}

// Testing aid: COOP_DEBUG_DUMPSPRITES=1 saves the main menu's sprites as PNGs (one per frame) into
// %LOCALAPPDATA%\Forager (coop_sprite_*.png), the material the COOP button's sprite is made from. Drawn onto a
// surface and saved from it (sprite_save does nothing for sprites on texture pages). Draw event only.
void DumpSprites(yyc::CInstance* control) {
    static bool done = false;
    if (done || GetEnvironmentVariableA("COOP_DEBUG_DUMPSPRITES", nullptr, 0) == 0) return;
    done = true;
    gui::Begin(control);
    const std::pair<const char*, int> sprites[] = {
        {"sprPlayerIdle", 0},          {"sprMainMenuExit", 1325},    {"sprMainMenuExtras", 1326},
        {"sprMainMenuModding", 1327},  {"sprMainMenuOptions", 1328}, {"sprMainMenuPlay", 1329},
        {"sprMainMenuRoadmap", 1330},  {"sprMainMenuCommunity", 1331}, {"sprMainMenuCredits", 1333},
        {"sprTextBox", 1266},          {"sprTextBoxDisabled", 1268}, {"sprSaveSlot", 1285},
        {"sprSaveSlotOverlay", 1286},  {"sprMainMenuButton", 1287},  {"sprMainMenuIcons", 1292},
        {"sprMenuTabWindow", 1222},    {"sprInventorySlot", 1243},   {"sprCheckbox", 1283},
        {"sprHeart", 1269},
    };
    for (const auto& [name, index] : sprites) {
        const double sprite = index;
        const int frames = static_cast<int>(gui::Call("sprite_get_number", {sprite}));
        const double w = gui::Call("sprite_get_width", {sprite}), h = gui::Call("sprite_get_height", {sprite});
        const double ox = gui::Call("sprite_get_xoffset", {sprite}), oy = gui::Call("sprite_get_yoffset", {sprite});
        Log("menu: sprite %s: %d frames, %gx%g, origin (%g, %g)", name, frames, w, h, ox, oy);
        for (int i = 0; i < frames; ++i) {
            const double surface = gui::Call("surface_create", {w, h});
            gui::Call("surface_set_target", {surface});
            gui::Call("draw_clear_alpha", {0, 0});
            gui::Call("draw_sprite", {sprite, double(i), ox, oy});
            gui::Call("surface_reset_target", {});
            const std::string file = std::string("coop_sprite_") + name + "_" + std::to_string(i) + ".png";
            yyc::RValue args[2] = {yyc::Real(surface), yyc::String(file.c_str())};
            yyc::RValue result{};
            yyc::CallBuiltin("surface_save", control, 2, args, &result);
            yyc::Free(&result);
            yyc::Free(&args[1]);
            gui::Call("surface_free", {surface});
        }
    }
    Log("menu: debug sprites saved");
}

bool JournalAvailable() {
    if (g_open || g_loadingWorld || !g_coopButtonId || session::CurrentRole()!=session::Role::kNone)
        return false;
    return gui::Call("instance_exists",{double(g_coopButtonId)}) != 0;
}

void JournalInput() {
    if (!JournalAvailable()) {
        g_journal = {};
        return;
    }
    const bool click = gui::MousePressed();
    if (!g_journal.Captures() && !click) return;
    const notes::JournalLayout layout(gui::GuiWidth(),gui::GuiHeight());
    const bool wasOpen=g_journal.open;
    int move=0;
    if (wasOpen) {
        if (gui::KeyPressed(VK_UP) || gui::KeyPressed(VK_LEFT) || gui::Call("mouse_wheel_up",{})) move=-1;
        if (gui::KeyPressed(VK_DOWN) || gui::KeyPressed(VK_RIGHT) || gui::Call("mouse_wheel_down",{})) move=1;
    }
    g_journal.Input(layout,gui::MouseX(),gui::MouseY(),click,gui::Call("mouse_check_button",{1})!=0,
                    gui::KeyPressed(VK_ESCAPE),move);
    if (!wasOpen && g_journal.open) g_noticeCard.Dismiss();
}

void Step(yyc::CInstance* control) {
    gui::Begin(control);
    steam::Init(GetCommandLineA());
    steam::DebugTick();
    if (const uint64_t host = steam::TakeJoinRequest()) StartJoinSteam(host);
    if (session::CurrentRole() == session::Role::kHost) lan::SetAnnouncement(false, "", 1, 2);  // back in the menu
    RemoveFanArt();
    EnsureCoopButton(control);
    DressCoopButton(control);
    // Back in the main menu after playing, the session is over: the host tells the guest, and both can start
    // a new one. A guest's working copy of the host's world (slot 99) goes, so it never sits in the player's
    // own save list.
    if (session::CurrentRole() != session::Role::kNone && session::PlayedWorld()) {
        if (session::CurrentRole() == session::Role::kGuest) {
            // "Save and exit" has just saved the guest's character into slot 99 (asynchronously): give it a
            // moment, then send it to the host, so nothing taken in the last seconds is lost (PLAYTEST.md #2).
            if (++g_guestLeaveSteps < kGuestLeaveSettleSteps) return;
            g_guestLeaveSteps = 0;
            character::GuestUploadNow();
            Log("menu: the guest's last save sent to the host");
            world::RemoveGuestSaveSlot();
        } else if (!session::HostFarewellDone()) {
            return;
        }
        session::Leave();
        g_loadingWorld = false;
        g_notice = session::TakeNotice();
        g_status = g_notice;
    }
    if (session::CurrentRole() == session::Role::kGuest && !g_loadingWorld) {
        const auto protocol = session::GuestHostProtocol();
        if (protocol == session::HostProtocol::kMismatch) {
            CancelUnplayedSession("incompatible host protocol");
            g_status = "Different co-op version. Use the host's build.";
            return;
        }
        if (world::GuestWorldFailed()) {
            CancelUnplayedSession("invalid world transfer");
            g_status = "Could not receive the world. Try again.";
            return;
        }
        if (character::GuestFailed()) {
            CancelUnplayedSession("could not restore the guest character");
            g_status = "Could not load your character. Try again.";
            return;
        }
        if (session::GuestLinkEnded()) {
            CancelUnplayedSession("connection closed while joining");
            g_status = "Connection lost. Try again.";
            return;
        }
        const bool replied = protocol == session::HostProtocol::kCompatible;
        const bool connected = replied && session::IsConnected();
        if (connected && world::GuestWorldReady() && character::GuestReady()) {
            LoadGuestWorld(control);
            return;
        }
        const uint64_t lastActivity = session::GuestJoinActivity();
        if (GetTickCount64() - lastActivity >= (replied ? kWorldIdleTimeoutMs : kHostReplyTimeoutMs)) {
            CancelUnplayedSession(replied ? "world transfer timed out" : "host reply timed out");
            g_status = replied ? "World transfer timed out. Try again." : "No reply from the host. Try again.";
            return;
        }
        if (replied) g_status = "Receiving the host's world...";
    }
    JournalInput();
    if (!g_open) return;
    g_servers = lan::Servers();
    HandleInput(control);
}

void __cdecl ControlStepHook(yyc::CInstance* self, yyc::CInstance* other) {
    if (!g_journal.Captures()) g_origControlStep(self, other);
    debugport::Tick(self);  // the query port answers in the menus too (`self` is the menu, not a player)
    __try {
        Step(self);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("menu: step crashed (code 0x%08lX)", GetExceptionCode());
        g_open = false;
        g_journal = {};
    }
}

// The compact note and the history button share a scale and a corner.
constexpr int kMint = gui::Rgb(129,230,173);

void DrawBook(const gui::Rect& box, bool hover) {
    const double s = (box.x2-box.x1)/28;
    auto px = [&](int x, int y, int w, int h, int tint) {
        gui::Fill({box.x1+x*s,box.y1+y*s,box.x1+(x+w)*s,box.y1+(y+h)*s},tint);
    };
    px(1,2,27,27,color::kButtonShadow);
    gui::Fill(box,hover ? color::kRowHover : color::kPanelFloor);
    gui::Frame(box,hover ? color::kText : color::kBorder);
    // A bound journal, a line on its cover and a ribbon in the page block.
    px(6,5,16,18,color::kButtonShadow);
    px(7,6,14,16,color::kText);
    px(6,5,15,14,color::kBorder);
    px(6,5,3,15,gui::Rgb(198,107,38));
    px(11,8,8,2,color::kPanelFloor);
    px(11,12,5,1,color::kPanelFloor);
    px(15,17,3,7,gui::Rgb(232,76,97));
}

void DrawHistory(const notes::JournalLayout& l, int page, bool ru, double mx, double my) {
    auto label = [&](gui::Rect r,const char* text,double scale,int tint,int align=gui::kAlignLeft) {
        gui::GameTextBox(r,text,scale*l.s*(ru ? 1.0 : 1.58),tint,align,ru);
    };
    gui::Fill({0,0,2*l.x+504*l.s,2*l.y+278*l.s},color::kShade,.6);
    gui::Fill(l.Box(3,4,507,282),color::kButtonShadow,.8);
    gui::Fill(l.panel,color::kPanelFloor);
    gui::Fill(l.Box(0,0,504,39),color::kPanel);
    gui::Frame(l.panel,color::kBorder);
    DrawBook(l.Box(8,6,36,34),false);
    label(l.Box(45,5,293,34),ru?u8"Журнал изменений":"Changelog",1.82,color::kBorder);
    label(l.Box(300,6,454,33),"Forager Co-op Plus",1.24,color::kText,gui::kAlignRight);
    const bool over = l.Close().Contains(mx,my);
    gui::Fill(l.Close(),over?color::kPurple:color::kRow);
    for (int i=0;i<7;++i) {
        const int x=476+i*2;
        gui::Fill(l.Box(x,13+2*i,x+2,15+2*i),color::kText);
        gui::Fill(l.Box(x,25-2*i,x+2,27-2*i),color::kText);
    }
    gui::Fill(l.Box(141,49,142,266),color::kRow);
    for (int i=0;i<notes::pageCount;++i) {
        const auto row = l.Row(i);
        const bool selected = page==i;
        if (selected || row.Contains(mx,my)) gui::Fill(row,selected?color::kRow:color::kPanel);
        if (selected) gui::Fill({row.x1,row.y1,row.x1+3*l.s,row.y2},kMint);
        label({row.x1+9*l.s,row.y1,row.x2-5*l.s,row.y2},notes::history[i].name,1.17,
              selected?kMint:color::kText);
    }
    const auto& release = notes::history[page];
    label(l.Box(158,47,490,77),release.title.Get(ru),1.65,kMint);
    gui::Fill(l.Box(158,80,488,81),color::kRow);
    int y=88;
    for (const auto& line : release.changes) {
        if (!line.en) break;
        gui::Fill(l.Box(159,y+10,162,y+13),color::kBorder);
        label(l.Box(169,y,490,y+23),line.Get(ru),1.17,color::kText);
        y+=25;
    }
    gui::Fill(l.Box(158,244,488,245),color::kRow);
    label(l.Box(158,247,378,271),ru?u8"Колёсико или стрелки":"Scroll or use arrow keys",1.02,color::kDim);
    label(l.Box(384,247,488,271),ru?u8"Esc   Закрыть":"Esc   Close",1.02,color::kDim,gui::kAlignRight);
}

void DrawChanges(double w, double h, const std::string& version, double alpha, bool ru) {
    const double s = notes::JournalLayout(w,h).s;
    const double x = w-268*s, y = 10*s;
    auto box = [=](double a,double b,double c,double d) -> gui::Rect {
        return {x+a*s,y+b*s,x+c*s,y+d*s};
    };
    const char* en[] = {"Drops bounce and show counts","Use keeps your stack selected","New guests get personal skills"};
    const char* russian[] = {u8"Полёт и счётчик предметов",u8"После еды выбор сохраняется",u8"Свои навыки у новых гостей"};

    gui::Fill(box(0,0,224,84),color::kPanelFloor,.94*alpha);
    gui::Frame(box(0,0,224,84),color::kBorder,alpha);
    gui::Fill(box(0,0,3,84),color::kBorder,alpha);
    gui::GameTextBox(box(11,4,111,22),ru?u8"Что нового":"What is new",
                     (ru?1.4:1.75)*s,color::kBorder,gui::kAlignLeft,ru,alpha);
    gui::GameTextBox(box(114,4,214,22),version,(ru?1.05:1.4)*s,kMint,gui::kAlignRight,ru,alpha);
    gui::Fill(box(11,24,214,24.5),color::kRow,alpha);
    for (int i=0;i<3;++i) {
        const double top=28+i*17;
        gui::Fill(box(12,top+6,15,top+9),kMint,alpha);
        gui::GameTextBox(box(21,top,215,top+16),ru?russian[i]:en[i],
                         (ru?1.12:1.42)*s,color::kText,gui::kAlignLeft,ru,alpha);
    }
}

bool ShowChanges(double w, double h) {
    auto& notice = g_noticeCard;
    static const std::string version = notes::Version(COOP_VERSION);
    const auto now=GetTickCount64();
    if (!notice.Started()) {
        wchar_t local[MAX_PATH]{};
        const DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",local,MAX_PATH);
        if (!length || length>=MAX_PATH) return false;
        notice.Begin(notes::Receipt(local,version),now);
    }
    const double alpha=notice.Opacity(now);
    if (alpha<=0) return false;
    static const auto badge = version.rfind("dev.14-",0)==0 ? version.substr(7) : version;
    DrawChanges(w,h,badge,alpha,localization::g_russian);
    if (alpha==1 && !notice.Displayed()) Log("menu: could not save the release notice receipt");
    return true;
}

// A function of its own: gui::Call's initializer_list is an object to destroy, which __try does not allow.
void DrawVersionLabel(yyc::CInstance* self) {
    gui::Begin(self);
    gui::Call("draw_set_alpha", {1});
    const double w = gui::GuiWidth(), h = gui::GuiHeight();
    const notes::JournalLayout l(w,h);
    if (w>0 && h>0 && JournalAvailable()) {
        localization::Refresh(self);
        const auto ru=localization::g_russian;
        const double mx=gui::MouseX(), my=gui::MouseY();
        if (g_journal.open) {
            DrawHistory(l,g_journal.page,ru,mx,my);
        } else {
            const bool hover=l.icon.Contains(mx,my);
            if (!ShowChanges(w,h)) {
                const double size=(std::min)(3.0,.82*l.s);
                gui::TextBox({8*l.s,13*l.s,w-46*l.s,35*l.s},hover ?
                             (ru?u8"Журнал изменений":"Changelog") : kMultiplayerVersionLabel,
                             size,color::kText,gui::kAlignRight,hover && ru);
            }
            DrawBook(l.icon,hover);
        }
    }
    gui::End();
}

void __cdecl ControlDrawGuiHook(yyc::CInstance* self, yyc::CInstance* other) {
    g_origControlDrawGui(self, other);
    DumpSprites(self);
    __try {
        if (!g_open) {
            DrawVersionLabel(self);
            return;
        }
        Draw(self);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("menu: draw crashed (code 0x%08lX)", GetExceptionCode());
        g_open = false;
        g_journal = {};
    }
}

// While the Coop screen is open the main menu buttons must not react.
void __cdecl ButtonStepHook(yyc::CInstance* self, yyc::CInstance* other) {
    if (!g_open && !g_journal.Captures()) g_origButtonStep(self, other);
}

// Without its sprite (it could not be loaded) the COOP button is drawn here instead: the menu buttons' words are
// part of their sprites (room coordinates, over the MODDING-sized collision box it inherited).
void DrawCoopButton(yyc::CInstance* self) {
    gui::Begin(self);
    const gui::Rect box{yyc::GetBuiltinReal(self, yyc::va::YYVar_bbox_left),
                        yyc::GetBuiltinReal(self, yyc::va::YYVar_bbox_top),
                        yyc::GetBuiltinReal(self, yyc::va::YYVar_bbox_right),
                        yyc::GetBuiltinReal(self, yyc::va::YYVar_bbox_bottom)};
    const bool hover = box.Contains(yyc::GetBuiltinReal(self, yyc::va::YYVar_mouse_x),
                                    yyc::GetBuiltinReal(self, yyc::va::YYVar_mouse_y));
    gui::Fill({box.x1 + 1, box.y1 + 2, box.x2 + 1, box.y2 + 2}, color::kButtonShadow);
    gui::Fill(box, hover ? color::kPurpleLight : color::kPurple);
    gui::Frame(box, color::kButtonShadow);
    gui::TextBox(box,"COOP",1.5*kCoopButtonTextScale,color::kText,gui::kAlignCenter,false);
    gui::End();
}

void __cdecl ButtonDrawHook(yyc::CInstance* self, yyc::CInstance* other) {
    if (!IsCoopButton(self)) {
        g_origButtonDraw(self, other);
        return;
    }
    if (g_coopSprite >= 0) {
        // Drawn by the game like the other buttons - once it wears our sprite (until then it would say MODDING).
        if (yyc::GetBuiltinReal(self, yyc::va::YYVar_sprite_index) == g_coopSprite) g_origButtonDraw(self, other);
        return;
    }
    __try {
        DrawCoopButton(self);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("menu: COOP button draw crashed (code 0x%08lX)", GetExceptionCode());
    }
}

void __cdecl ButtonUser0Hook(yyc::CInstance* self, yyc::CInstance* other) {
    if (g_journal.Captures()) return;
    if (!IsCoopButton(self)) {
        g_origButtonUser0(self, other);
        return;
    }
    g_open = true;
    if (!g_nameLoaded) {
        g_nameText = character::SavedGuestName();
        g_nameLoaded = true;
    }
    Log("menu: COOP screen opened");
    // Back here as a host that never got into a world: it backed out of the save screen.
    if (session::CurrentRole() == session::Role::kHost) CancelUnplayedSession("back in the menu after CREATE");
    g_ipFocused = false;
    g_status = g_notice;  // empty unless a session just ended for a reason worth telling
    g_notice.clear();
    lan::StartListening();
}

// COOP -> CREATE -> "+": coop worlds are Classic only (session.cpp sends a host of another mode back to the menu),
// so the mode screen (uiModeSelect) shows only Classic. Its other mode buttons - LUI nodes, which are instances - are
// faded out, shrunk to nothing and made inert. They stay on modeButtonList: taken off it, a click on Classic no
// longer opened its PLAY panel. Arrow keys can still land on a hidden mode; session.cpp then turns the world away.
constexpr uint32_t kModeSelectCreate = 0x00D47440;  // gml_Object_uiModeSelect_Create_0
constexpr int kSlotOtherModes[] = {0x7B2, 0x7F0, 0x556};  // singleIslandButton, speedRunButton, hardModeButton
constexpr int kSlotNodeHidden[] = {0x55, 0x815, 0x913, 0x91C, 0x820, 0x822, 0x5A3};  // alpha, startAlpha, xscale,
                                                                                    // yscale, startX/Yscale, interactable
yyc::EventFn g_origModeSelectCreate = nullptr;

void __cdecl ModeSelectCreateHook(yyc::CInstance* self, yyc::CInstance* other) {
    g_origModeSelectCreate(self, other);
    if (session::CurrentRole() != session::Role::kHost || Mutant("modes")) return;
    const int screen = static_cast<int>(yyc::GetBuiltinReal(self, yyc::va::YYVar_id));
    int hidden = 0;
    for (const int slot : kSlotOtherModes) {
        yyc::RValue nodeValue{};
        const bool haveNode = yyc::GetVar(screen, slot, &nodeValue) && yyc::IsNumber(nodeValue);
        const int node = haveNode ? static_cast<int>(yyc::ToReal(nodeValue)) : 0;
        yyc::Free(&nodeValue);
        if (yyc::FindInstance(node) == nullptr) continue;
        for (const int var : kSlotNodeHidden) {
            yyc::RValue zero = yyc::Real(0);
            yyc::SetVar(node, var, &zero);
        }
        ++hidden;
    }
    Log("menu: mode screen for a coop world - %d modes other than Classic hidden", hidden);
}

bool Hook(uint32_t va, void* detour, void* original) {
    const MH_STATUS status = MH_CreateHook(yyc::At<void*>(va), detour, static_cast<void**>(original));
    if (status != MH_OK) Log("menu: hook @ VA %08X failed: %s", va, MH_StatusToString(status));
    return status == MH_OK;
}

}  // namespace

bool MenuInstall() {
    bool ok = Hook(kControlStep, reinterpret_cast<void*>(&ControlStepHook), &g_origControlStep);
    ok = Hook(kControlDrawGui, reinterpret_cast<void*>(&ControlDrawGuiHook), &g_origControlDrawGui) && ok;
    ok = Hook(kButtonStep, reinterpret_cast<void*>(&ButtonStepHook), &g_origButtonStep) && ok;
    ok = Hook(kButtonDraw, reinterpret_cast<void*>(&ButtonDrawHook), &g_origButtonDraw) && ok;
    ok = Hook(kButtonUser0, reinterpret_cast<void*>(&ButtonUser0Hook), &g_origButtonUser0) && ok;
    ok = Hook(kModeSelectCreate, reinterpret_cast<void*>(&ModeSelectCreateHook), &g_origModeSelectCreate) && ok;
    return ok;
}

}  // namespace coop
