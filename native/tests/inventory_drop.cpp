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
yyc::CInstance menu{10}, player{20}, card{30}, grid{50}, buttons[]{{40},{41},{42},{43}};
std::map<std::pair<int,int>,double> fields;
bool open=true, pressed=false, shift=false, accepted=true;
int sent=0, count=7, countdown=0;
double mouseY=0;
session::Role role=session::Role::kHost;
double selectedCell[2]{}, cells[2][2]{{24,1},{9,2}};
}

MH_STATUS WINAPI MH_CreateHook(LPVOID,LPVOID,LPVOID*) { std::abort(); }
namespace yyc {
uintptr_t g_imageDelta=0;
RValue Array(double* pair) { RValue v{}; v.kind=kArray; v.ptr=pair; return v; }
RValue ArrayElement(RValue* v,int i) {
    assert(v->kind==kArray && i>=0 && i<2);
    return Real(static_cast<double*>(v->ptr)[i]);
}
void SetVarAt(int id,int key,int i,RValue* v) {
    assert(id==50 && key==kSlotSelected && i>=0 && i<2);
    selectedCell[i]=v->real;
}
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
    if (id==50) return &grid;
    return id>=40 && id<=43 ? &buttons[id-40] : nullptr;
}
bool IsDeactivated(const CInstance*) { return false; }
double GetBuiltinReal(CInstance* self,uint32_t) { return self->id; }
bool GetVar(int id,int key,RValue* out) {
    if (id==50 && key==kSlotSelected) { *out=Array(selectedCell); return true; }
    *out=(key==0x825 || key==kEvent) ? String(open ? "itemMenuOpen" : "itemMenuClose") : Real(fields.at({id,key}));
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
    if (std::string(name)=="array_length_1d") {
        assert(n==1 && args->kind==kArray);
        *out=Real(2);
        return true;
    }
    assert(std::string(name)=="ds_grid_get" && n==3);
    if (args[0].real==2) *out=Array(cells[int(args[2].real)]);
    else *out=Real(args[2].real ? count : 9);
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
Role CurrentRole() { return role; }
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
void TestUse(session::Role mode) {
    Reset();
    role=mode;
    open=true;
    shift=false;
    pressed=false;
    count=2;
    fields[{10,kSelected}]=9;
    fields[{10,kItemGrid}]=50;
    fields[{50,kGridData}]=2;
    selectedCell[1]=0;
    g_action=[](yyc::CInstance*,yyc::CInstance*) {
        assert(g_canDrop==(role!=session::Role::kNone));
        g_used=9;  // result of a successful vanilla UseItem
        --count;
    };
    g_refresh=[](yyc::CInstance*,yyc::CInstance*) {
        fields[{10,kSelected}]=open ? cells[int(selectedCell[1])][0] : -1;
    };
    g_step=[](yyc::CInstance*,yyc::CInstance*) {};
    pressed=true;
    Action(&menu,&menu);
    Step(&menu,&menu); // the same press can still be visible
    pressed=false;
    for (int i=0;i<12;++i) Step(&menu,&menu);
    assert(count==1 && selectedCell[1]==1);
    selectedCell[1]=0; // a delayed hover would switch the card to the other stack
    Refresh(&menu,&menu);
    assert(selectedCell[1]==1 && fields.at({10,kSelected})==9);
    pressed=true;
    selectedCell[1]=0; // a deliberate click must win
    Refresh(&menu,&menu);
    assert(selectedCell[1]==0 && fields.at({10,kSelected})==24 && focus.menu==-1);
    pressed=false;
    fields[{10,kSelected}]=9;
    Action(&menu,&menu);
    assert(!count && focus.menu==-1 && g_exhausted==10);
    open=false;
    Refresh(&menu,&menu);
    assert(fields.at({10,kSelected})==-1);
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
    for (auto mode : {session::Role::kNone,session::Role::kHost,session::Role::kGuest}) TestUse(mode);
    std::puts("PASS inventory Use survives delayed refresh, releases on click and empty stack in solo, host and guest");
}
