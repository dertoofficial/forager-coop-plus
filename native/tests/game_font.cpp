// Exercise gui.cpp itself. Only engine calls are replaced in this executable.
#include "../src/gui.h"
#include <cassert>
#include <cstring>

namespace {
int draws=0, fontCalls=0, backgrounds=0, sprites=0;
double opacity=1;
bool filtering=true;
int switches=0;
int outlined=0;
bool resourceFont=false;
int resourceDraws=0;
}
namespace yyc {
RValue* GlobalVar(int slot) {
    assert(slot==0x436);
    static RValue font = Real(7);
    return &font;
}
bool IsNumber(const RValue& v) { return v.kind==kReal; }
bool GetBuiltinVar(CInstance*,uint32_t,RValue*) { return false; }
void SetBuiltinVar(CInstance*,uint32_t,RValue*) {}
std::string ToString(const RValue&) { return {}; }
RValue Real(double n) { RValue v{}; v.real=n; return v; }
double ToReal(const RValue& v) { return v.real; }
RValue String(const char* s) {
    RValue v{};
    v.kind=kString;
    v.ptr=_strdup(s);
    return v;
}
void Free(RValue* v) { if (v->kind==kString) std::free(v->ptr); *v={}; }
RValue* __cdecl Font(CInstance*,CInstance*,RValue* out,int,RValue**) {
    ++fontCalls;
    *out=Real(17);
    return out;
}
RValue* __cdecl Outline(CInstance*,CInstance*,RValue* out,int n,RValue** args) {
    assert(n==8 && args[0]->real==170 && args[1]->real==26);
    assert(args[2]->kind==kString && args[3]->real==coop::gui::kWhite && args[4]->real==1);
    assert(args[5]->real==args[6]->real && args[5]->real>0 && args[5]->real*524<=340.001);
    ++outlined;
    return out;
}
template<> ScriptFn At<ScriptFn>(uint32_t va) {
    if (va==0x00795EB0) return &Outline;
    assert(va==0x007F9E00);
    return &Font;
}
double CallReal(CInstance*,const char* name,std::initializer_list<double> args) {
    if (!std::strcmp(name,"draw_set_font")) resourceFont = *args.begin()==7;
    if (!std::strcmp(name,"gpu_get_texfilter")) return filtering;
    if (!std::strcmp(name,"gpu_set_texfilter")) {
        filtering=*args.begin()!=0;
        ++switches;
    }
    if (!std::strcmp(name,"draw_set_alpha")) opacity=*args.begin();
    if (!std::strcmp(name,"draw_rectangle")) {
        ++backgrounds;
        const auto a=args.begin();
        assert(a[0]>=0 && a[1]>=0 && a[2]<=220 && a[3]<=20);
        assert(opacity>0 && opacity<.5);
    }
    if (!std::strcmp(name,"draw_sprite_part_ext")) ++sprites;
    return 0;
}
bool CallBuiltin(const char* name,CInstance*,int n,RValue* args,RValue* out) {
    if (!std::strcmp(name,"draw_set_font")) { assert(args[0].real==17); resourceFont=false; }
    else if (!std::strcmp(name,"string_width")) *out=Real(520);
    else if (!std::strcmp(name,"string_height")) *out=Real(30);
    else if (!std::strcmp(name,"draw_text_transformed")) {
        if (resourceFont) {
            assert(!std::strcmp(static_cast<const char*>(args[2].ptr),"x123456789"));
            assert(args[3].real*520<=84 && args[3].real==args[4].real);
            ++resourceDraws;
            return true;
        }
        ++draws;
        assert(n==6 && args[2].kind==kString && args[0].real==110);
        if (static_cast<const unsigned char*>(args[2].ptr)[0]>=128) {
            assert(!filtering && args[1].real==10);
        }
        const double s=args[3].real;
        assert(s>0 && s==args[4].real && 520*s<=200.001 && 30*s<=10.001);
        assert(args[1].real-15*s>=5 && args[1].real+15*s<=15);
        assert(opacity==.5);
    } else assert(false);
    return true;
}
}
#include "../src/gui.cpp"
namespace coop::assets {
int AddSprite(yyc::CInstance*,const unsigned char*,size_t,const char*,int,double,double) { return 1; }
}
int main() {
    using namespace coop;
    for (bool ru : {true,false}) {
        gui::GameTextBox({10,5,210,15},ru?u8"Всё":"All",1,gui::kWhite,gui::kAlignCenter,ru,.5);
        gui::GameTextBox({10,5,210,15},ru?u8"Кто-то открыл сундук без вас…":"Someone opened a chest without you...",
                         .8,gui::kWhite,gui::kAlignCenter,ru,.5,4);
    }
    assert(draws==4 && fontCalls==4 && backgrounds==2 && opacity==1 && sprites==0);
    assert(filtering && switches==4);
    filtering=false;
    gui::GameTextBox({10.2,5.2,210.2,15.2},u8"Добыча ресурсов",1,gui::kWhite,gui::kAlignCenter,true,.5);
    assert(!filtering && switches==4);
    gui::TextBox({10,5,210,25},u8"Играть",1,gui::kWhite,gui::kAlignCenter,true);
    assert(sprites>0 && fontCalls==5);
    gui::GameLabel({0,0,340,52},u8"выбросить всё",1.2,true);
    assert(outlined==1 && fontCalls==6);
    gui::ResourceCount({20,30,104,41},"x123456789",true);
    assert(resourceDraws==1 && !resourceFont && fontCalls==7);
    std::puts("PASS native game font, fitting, notice alpha, separate lobby font");
}
