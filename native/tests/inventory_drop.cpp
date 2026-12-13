// Exercise the inventory Step and Draw paths without launching Forager.
#include "../src/yyc.h"
#include <cassert>
#include <cstdio>
#include <map>

namespace yyc {
struct CInstance { int id; };
template<> ScriptFn At<ScriptFn>(uint32_t);
}
#include "../src/inventory.cpp"

namespace {
using namespace coop;
using namespace coop::inventory;
yyc::CInstance menu{10}, player{20}, card{30}, buttons[]{{40},{41},{42},{43}};
std::map<std::pair<int,int>,double> fields;
bool open=true, pressed=false, shift=false, accepted=true;
int sent=0, count=7, countdown=0;
double mouseY=0;
}

MH_STATUS WINAPI MH_CreateHook(LPVOID,LPVOID,LPVOID*) { std::abort(); }
namespace yyc {
uintptr_t g_imageDelta=0;
RValue ArrayElement(RValue*,int) { std::abort(); }
void SetVarAt(int,int,int,RValue*) { std::abort(); }
bool GetVarAt(int,int,int,RValue*) { std::abort(); }
RValue Real(double n) { RValue r{}; r.real=n; return r; }
bool IsNumber(const RValue& v) { return v.kind==kReal; }
double ToReal(const RValue& v) { return v.real; }
RValue String(const char* s) { RValue r{}; r.kind=kString; r.ptr=const_cast<char*>(s); return r; }
std::string ToString(const RValue& v) { return static_cast<const char*>(v.ptr); }
void Free(RValue*) {}
CInstance* FindInstance(int id) {
    if (id==10) return &menu;
    if (id==20) return &player;
    if (id==30) return &card;
    return id>=40 && id<=43 ? &buttons[id-40] : nullptr;
}
bool IsDeactivated(const CInstance*) { return false; }
double GetBuiltinReal(CInstance* self,uint32_t) { return self->id; }
bool GetVar(int id,int key,RValue* out) {
    *out=key==0x825 ? String(open ? "itemMenuOpen" : "itemMenuClose") : Real(fields.at({id,key}));
    return true;
}
void SetVar(int id,int key,RValue* v) { fields.at({id,key})=v->real; }
double CallReal(CInstance*,const char* name,std::initializer_list<double>) {
    const std::string n=name;
    if (n=="device_mouse_x_to_gui") return 500;
    if (n=="device_mouse_y_to_gui") return mouseY;
    if (n=="mouse_check_button_pressed" || n=="mouse_check_button") return pressed;
    if (n=="ds_grid_height") return 2;
    return n=="ds_exists" || n=="ds_grid_width";
}
bool CallBuiltin(const char* name,CInstance*,int n,RValue* args,RValue* out) {
    assert(std::string(name)=="ds_grid_get" && n==3);
    *out=Real(args[2].real ? count : 9);
    return true;
}
template<> ScriptFn At<ScriptFn>(uint32_t va) {
    if (va==va::Script_PlayerFind) return [](CInstance*,CInstance*,RValue* out,int,RValue**) {
        *out=Real(20);
        return out;
    };
    if (va==kDrawBoxExt) return [](CInstance*,CInstance*,RValue* out,int n,RValue** args) {
        assert(n==8);
        if (args[2]->real==510) {
            assert(args[3]->real==450 && args[4]->real==670 && args[5]->real==502);
            return out;
        }
        assert(args[2]->real==330 && args[3]->real==568);
        assert(args[4]->real==670 && args[5]->real==620);
        return out;
    };
    assert(va==kFireManagerEvent);
    return [](CInstance*,CInstance*,RValue* out,int n,RValue** args) {
        assert(n==3 && args[0]->real==10 && ToString(*args[1])=="itemMenuClose" && args[2]->real==-4);
        open=false;
        return out;
    };
}
}
namespace coop {
void Log(const char*,...) { std::abort(); }
namespace voidzone { int Place(yyc::CInstance*) { return yyc::kRoomGame; } }
namespace interiors { bool IsInside() { return false; } }
namespace session {
bool PlayedWorld() { return true; }
Role CurrentRole() { return Role::kHost; }
}
namespace itempreview { bool IsOpen() { return false; } }
namespace party {
bool IsOpen() { return false; }
void Notice(const std::string&) { assert(!accepted); }
bool Offer(yyc::CInstance* actor,int recipient,int item,int amount) {
    assert(actor==&player && recipient==-1 && item==9 && amount>0 && amount<=count);
    ++sent;
    if (accepted) count-=amount;
    return accepted;
}
}
namespace gui {
void SpritePart(int,int,double,double,double,double,double,double,double,double,int,double) { std::abort(); }
void Begin(yyc::CInstance*) {}
void End() {}
double GuiWidth() { return 1280; }
double GuiHeight() { return 720; }
double MouseX() { return 500; }
double MouseY() { return mouseY; }
bool MousePressed() { return pressed; }
double Call(const char*,std::initializer_list<double> keys) { return *keys.begin()==VK_SHIFT && shift; }
void GameLabel(Rect r,const std::string& label,double scale,bool,double alpha) {
    assert(scale==1.2 && alpha==1);
    if (r.x1>500) {
        assert(label=="delete "+std::to_string(countdown));
        countdown=0;
        return;
    }
    assert(label==(shift ? "drop all" : "drop"));
}
}
}
int main() {
    fields={{{10,kItemMenu},30},{{10,kSelected},9},{{20,kInventory},1},{{20,kSize},1},
        {{41,kTrueX},510},{{41,kTrueY},450},{{41,kTrueWidth},160},{{41,kTrueHeight},52},
        {{30,kTrueX},280},{{30,kTrueY},80},{{30,kTrueWidth},440},{{30,kTrueHeight},560},{{30,kTrueAlpha},1}};
    for (int i=0;i<4;++i) {
        fields[{10,kButtons[i]}]=40+i;
        fields[{40+i,kHeight}]=80;
        fields[{40+i,kVertOffset}]=130+90*(i/2);
    }
    const auto initial=fields;
    auto frame=[](bool press,double y,bool modal=false) {
        BeginOverlayFrame(modal);
        mouseY=y;
        DrawDrop(&menu);
        pressed=press;
        DropStep(&menu);
    };
    frame(true,600); // opening click
    assert(!sent && Metric(41,kHeight)==52 && Metric(43,kVertOffset)==175);
    g_menu=10;
    g_canDrop=true;
    auto item=yyc::Real(9);
    yyc::RValue* args[]{&item};
    assert(!InterceptDiscard(yyc::At<void*>(0x00D5F249),1,args));
    assert(InterceptDiscard(yyc::At<void*>(0x00D5F14D),1,args));
    for (int n=3;n>0;--n) {
        countdown=n;
        deleteUntil=GetTickCount64()+n*1000-200;
        frame(false,600);
        assert(countdown==0);
    }
    assert(!InterceptDiscard(yyc::At<void*>(0x00D5F14D),1,args));
    g_menu=-1;
    g_canDrop=false;
    frame(true,540); // vanilla row
    assert(!sent && !BlocksPointer(&menu));
    frame(true,600,true);
    assert(!sent);
    frame(true,600);
    assert(sent==1 && count==6 && open && BlocksPointer(&menu));
    frame(false,600);
    shift=true;
    accepted=false;
    frame(true,600);
    assert(sent==2 && count==6 && open);
    accepted=true;
    frame(false,600);
    frame(true,600);
    assert(sent==3 && count==0 && !open && BlocksPointer(&menu));
    assert(fields==initial);
    std::puts("PASS inventory card, single drop, Shift, rejected offer and empty stack");
}
