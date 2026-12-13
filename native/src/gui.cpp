#define NOMINMAX
#include "gui.h"
#include "pixel_font.h"

#include <cmath>
#include <vector>

namespace coop::gui {

namespace {

constexpr uint32_t kScriptGetFont = 0x007F9E00;    // GetFont() -> the UI font for the current language
constexpr uint32_t kScriptDrawReset = 0x00789460;  // DrawReset()
constexpr int kMouseLeft = 1;                      // mb_left
constexpr double kFontCellOffset = 9;              // measured: glyph centre is this far above the cell centre

yyc::CInstance* g_self = nullptr;

void CallScript(uint32_t va, yyc::RValue* result) {
    yyc::At<yyc::ScriptFn>(va)(g_self, g_self, result, 0, nullptr);
}

double CallWith(const char* builtin, std::vector<yyc::RValue>& args) {
    yyc::RValue result{};
    yyc::CallBuiltin(builtin, g_self, static_cast<int>(args.size()), args.data(), &result);
    const double value = yyc::ToReal(result);
    yyc::Free(&result);
    return value;
}

}  // namespace

void Begin(yyc::CInstance* self) { g_self = self; }

double Call(const char* builtin, std::initializer_list<double> args) {
    return yyc::CallReal(g_self, builtin, args);
}

double GuiWidth() { return Call("display_get_gui_width", {}); }
double GuiHeight() { return Call("display_get_gui_height", {}); }
double MouseX() { return Call("device_mouse_x_to_gui", {0}); }
double MouseY() { return Call("device_mouse_y_to_gui", {0}); }
bool MousePressed() { return Call("mouse_check_button_pressed", {kMouseLeft}) != 0; }
bool KeyPressed(int virtualKey) { return Call("keyboard_check_pressed", {static_cast<double>(virtualKey)}) != 0; }

void Fill(const Rect& r, int color, double alpha) {
    Call("draw_set_alpha", {alpha});
    Call("draw_set_colour", {static_cast<double>(color)});
    Call("draw_rectangle", {r.x1, r.y1, r.x2, r.y2, 0});
    Call("draw_set_alpha", {1});
}

void Frame(const Rect& r, int color, double alpha) {
    Call("draw_set_alpha", {alpha});
    Call("draw_set_colour", {static_cast<double>(color)});
    Call("draw_rectangle", {r.x1, r.y1, r.x2, r.y2, 1});
    Call("draw_set_alpha", {1});
}

void SpritePart(int sprite, int frame, double left, double top, double w, double h, double x, double y,
                double xscale, double yscale, int blend, double alpha) {
    if (w <= 0 || h <= 0 || xscale <= 0 || yscale <= 0) return;
    Call("draw_sprite_part_ext", {double(sprite), double(frame), left, top, w, h, x, y, xscale, yscale,
                                  double(blend), alpha});
}

void Box9(int sprite, int frame, const Rect& r, double corner, double scale, int blend) {
    const double sw = Call("sprite_get_width", {double(sprite)});
    const double sh = Call("sprite_get_height", {double(sprite)});
    const double c = corner * scale;  // a corner on screen
    const double midW = r.x2 - r.x1 - 2 * c, midH = r.y2 - r.y1 - 2 * c;
    const double xs = midW / (sw - 2 * corner), ys = midH / (sh - 2 * corner);
    const double cols[3][3] = {{0, r.x1, scale}, {corner, r.x1 + c, xs}, {sw - corner, r.x2 - c, scale}};
    const double rows[3][3] = {{0, r.y1, scale}, {corner, r.y1 + c, ys}, {sh - corner, r.y2 - c, scale}};
    for (int i = 0; i < 3; ++i) {
        const double partH = i == 1 ? sh - 2 * corner : corner;
        for (int j = 0; j < 3; ++j) {
            const double partW = j == 1 ? sw - 2 * corner : corner;
            SpritePart(sprite, frame, cols[j][0], rows[i][0], partW, partH, cols[j][1], rows[i][1], cols[j][2],
                       rows[i][2], blend);
        }
    }
}

void Bar3(int sprite, int frame, const Rect& r, double cap, int blend) {
    const double sw = Call("sprite_get_width", {double(sprite)});
    const double sh = Call("sprite_get_height", {double(sprite)});
    const double scale = (r.y2 - r.y1) / sh;
    const double c = cap * scale;
    const double xs = (r.x2 - r.x1 - 2 * c) / (sw - 2 * cap);
    SpritePart(sprite, frame, 0, 0, cap, sh, r.x1, r.y1, scale, scale, blend);
    SpritePart(sprite, frame, cap, 0, sw - 2 * cap, sh, r.x1 + c, r.y1, xs, scale, blend);
    SpritePart(sprite, frame, sw - cap, 0, cap, sh, r.x2 - c, r.y1, scale, scale, blend);
}

void Text(double x, double y, const std::string& mixedCase, double scale, int color, int align,
          bool russian, double maxWidth, bool outline, bool wide, bool reserveCaret, double maxHeight, double alpha,
          double noticePadding) {
    if (mixedCase.empty() || scale <= 0) return;
    if (outline && pixel::Draw(g_self, x, y, mixedCase, scale * 1.5, color, align,
                                            maxWidth, maxHeight, reserveCaret, alpha)) return;
    // The game font draws lowercase letters as capitals and uses the capital codes for icons (coins, timers...).
    std::string text = mixedCase;
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }

    yyc::RValue font{};
    CallScript(kScriptGetFont, &font);
    std::vector<yyc::RValue> fontArg{font};
    CallWith("draw_set_font", fontArg);
    yyc::Free(&font);
    Call("draw_set_halign", {static_cast<double>(align)});
    Call("draw_set_valign", {1});  // fa_middle
    Call("draw_set_colour", {static_cast<double>(color)});
    // fa_middle centres the font's full cell; the glyphs sit in its upper part.
    double fontScale = scale * (russian ? (wide ? 0.95 : 0.85) : 1.0);

    if (maxWidth > 0 || maxHeight > 0) {
        const std::string measuredText = reserveCaret ? text + "_" : text;
        std::vector<yyc::RValue> measure{yyc::String(measuredText.c_str())};

        const double width = CallWith("string_width", measure) + (outline ? 3 : 0);
        const double height = maxHeight > 0 ? CallWith("string_height", measure) +
                              (russian ? 0 : 2*kFontCellOffset) + (outline ? 5 : 0) : 0;
        yyc::Free(&measure[0]);

        fontScale = FitScale(fontScale,width,height,maxWidth,maxHeight);
        if (noticePadding > 0) {
            const double half = width * fontScale * .5 + noticePadding;
            const double dy = height * fontScale * .5 + noticePadding * .5;
            Fill({x-half,y-dy,x+half,y+dy},Rgb(0,0,0),.64*alpha);
        }
        if (outline && align != kAlignCenter) x += (align == kAlignLeft ? 1.5 : -1.5) * fontScale;
    }

    // Keep scaled Cyrillic cells on pixel boundaries. Linear filtering can
    // sample neighbouring glyphs from the game's tightly packed font atlas.
    if (!outline && russian) {
        x = std::round(x);
        y = std::round(y);
    }
    const double glyphY = y + (russian ? 0.0 : kFontCellOffset * fontScale);

    std::vector<yyc::RValue> args{
        yyc::Real(x),
        yyc::Real(glyphY),
        yyc::String(text.c_str()),
        yyc::Real(fontScale),
        yyc::Real(fontScale),
        yyc::Real(0)
    };

    auto drawAt = [&](double dx, double dy) {
        args[0] = yyc::Real(x + dx);
        args[1] = yyc::Real(glyphY + dy);
        CallWith("draw_text_transformed", args);
    };

    const bool filtered = !outline && russian && Call("gpu_get_texfilter",{}) != 0;
    if (filtered) Call("gpu_set_texfilter",{0});
    if (alpha != 1) Call("draw_set_alpha",{alpha});
    if (outline) {
        const double d = fontScale * 1.25;
        Call("draw_set_colour", {double(Rgb(48, 43, 38))});
        drawAt(0, 2*d);
        Call("draw_set_colour", {double(Rgb(30, 22, 25))});

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx || dy)
                    drawAt(dx * d, dy * d);
            }
        }
    }

    Call("draw_set_colour", {double(color)});
    drawAt(0, 0);
    if (alpha != 1) Call("draw_set_alpha",{1});
    if (filtered) Call("gpu_set_texfilter",{1});
    yyc::Free(&args[2]);
}

void GameLabel(Rect cell,const std::string& label,double scale,bool russian,double alpha) {
    if (label.empty() || scale<=0 || alpha<=0) return;
    yyc::RValue font{};
    CallScript(kScriptGetFont,&font);
    std::vector<yyc::RValue> arg{font};
    CallWith("draw_set_font",arg);
    yyc::Free(&font);
    Call("draw_set_halign",{kAlignCenter});
    Call("draw_set_valign",{1});
    arg[0]=yyc::String(label.c_str());
    const double width=CallWith("string_width",arg)+4;
    const double height=CallWith("string_height",arg)+4;
    const double s=FitScale(scale,width,height,cell.x2-cell.x1,cell.y2-cell.y1);
    // DrawTextOutline(x,y,str,colour,alpha,xscale,yscale,angle).
    yyc::RValue values[]{yyc::Real(std::round((cell.x1+cell.x2)*.5)),
        yyc::Real(std::round((cell.y1+cell.y2)*.5+(russian ? 0 : kFontCellOffset*s))),
        arg[0],yyc::Real(kWhite),yyc::Real(alpha),yyc::Real(s),yyc::Real(s),yyc::Real(0)}, result{};
    yyc::RValue* args[8];
    for (int i=0;i<8;++i) args[i]=&values[i];
    yyc::At<yyc::ScriptFn>(0x00795EB0)(g_self,g_self,&result,8,args);
    yyc::Free(&result);
    yyc::Free(&arg[0]);
}

void ResourceCount(Rect cell, const std::string& label, bool russian) {
    // parResource Draw_0 selects this font for the "xN" line, then restores GetFont().
    constexpr int kResourceFont = 0x436;
    const auto* font = yyc::GlobalVar(kResourceFont);
    if (!font || !yyc::IsNumber(*font) || !(yyc::ToReal(*font) >= 0)) {
        GameLabel(cell,label,.36,russian);
        return;
    }
    Call("draw_set_font",{yyc::ToReal(*font)});
    Call("draw_set_halign",{kAlignCenter});
    Call("draw_set_valign",{1});
    Call("draw_set_colour",{kWhite});
    std::vector<yyc::RValue> text{yyc::String(label.c_str())};
    const double width = CallWith("string_width",text);
    const double height = CallWith("string_height",text);
    const double scale = FitScale(1./3.5,width,height,cell.x2-cell.x1,cell.y2-cell.y1);
    std::vector<yyc::RValue> args{
        yyc::Real(std::round((cell.x1+cell.x2)*.5)),yyc::Real(std::round((cell.y1+cell.y2)*.5)),
        text[0],yyc::Real(scale),yyc::Real(scale),yyc::Real(0)};
    CallWith("draw_text_transformed",args);
    yyc::Free(&text[0]);
    yyc::RValue ui{};
    CallScript(kScriptGetFont,&ui);
    std::vector<yyc::RValue> restore{ui};
    CallWith("draw_set_font",restore);
    yyc::Free(&ui);
}

void End() {
    yyc::RValue result{};
    CallScript(kScriptDrawReset, &result);
    yyc::Free(&result);
}

std::string TypedText() {
    yyc::RValue value{};
    yyc::GetBuiltinVar(g_self, yyc::va::YYVar_keyboard_string, &value);
    std::string text = yyc::ToString(value);
    yyc::Free(&value);
    return text;
}

void SetTypedText(const std::string& text) {
    yyc::RValue value = yyc::String(text.c_str());
    yyc::SetBuiltinVar(g_self, yyc::va::YYVar_keyboard_string, &value);
    yyc::Free(&value);
}

}  // namespace coop::gui
