// Standalone x86 test, no game or save files. Build with cl /O2 /Gy /EHsc /std:c++17
// /DWIN32_LEAN_AND_MEAN /utf-8 native/tests/typography.cpp /link /OPT:REF
#include "../src/party_gui.cpp"
#include "../src/itempreview.cpp"
#include "../src/pixel_font.h"
#include "../src/overlay_input.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace coop;
double width, height, mx, my;
bool locked, tab, trace, click, shift;
int sent=0;
gui::Rect bounds;
std::vector<gui::Rect> occupied;
int screens, lines;
int dropIcons=0;
std::map<std::string,gui::Rect> counts;
void Record(char kind, const gui::Rect& r, int color, int u=0, int v=0, int w=0, int h=0) {
    if (trace) std::printf("%c %g %g %g %g %d %d %d %d %d\n",kind,r.x1,r.y1,r.x2,r.y2,color,u,v,w,h);
}
}

namespace yyc { double GetBuiltinReal(CInstance*,uint32_t) { return 0; } }
namespace coop {
namespace files { bool WriteAtomic(const std::filesystem::path&,const uint8_t*,size_t) { std::abort(); } }
namespace assets {
int AddSprite(yyc::CInstance*, const unsigned char*, size_t, const char*, int, double, double) { return 1; }
}
namespace party {
std::map<uint32_t,book::Drop> ground;
double ThrowProgress(uint32_t) { return 1; }
bool Toggle(rules::Option) { std::abort(); }
bool Offer(yyc::CInstance*,int recipient,int item,int count) {
    assert(recipient==-1 && item==2 && !sent);
    sent=count;
    return true;
}
bool inField = true;
std::map<net::PeerId,std::string> names{{net::PeerId{1},"Player_1234567890"},{net::PeerId{2},u8"Игрок_2"},{net::PeerId{3},"Test"}};
std::map<net::PeerId,int> latency{{net::PeerId{1},42},{net::PeerId{2},125},{net::PeerId{3},1234}};
bool Host() { return true; }
bool Shared(rules::Option key) { return key != rules::Tree; }
}
namespace net { bool IsConnected() { return locked; } }
namespace session {
bool PlayedWorld() { return true; }
Role CurrentRole() { return Role::kHost; }
}
namespace character { std::string OwnName() { return "Test"; } }
namespace inventory {
std::vector<Entry> Read(yyc::CInstance*) { return itempreview::g_entries; }
bool Change(yyc::CInstance*,int,int) { std::abort(); }
void Icon(yyc::CInstance*,int,double,double,double) { ++dropIcons; }
std::string Name(yyc::CInstance*,int item) {
    static const char* samples[] = {u8"Ягоды",u8"Железный слиток",u8"Большой волшебный свиток",u8"Пицца",u8"Ёж",u8"Уголь"};
    return localization::g_russian ? samples[item] : "Iron ingot";
}
}
namespace gui {
bool MousePressed() { return click; }
bool KeyPressed(int) { return false; }
void GameLabel(Rect,const std::string&,double,bool,double) { std::abort(); }
void ResourceCount(Rect box,const std::string& text,bool) { assert(counts.emplace(text,box).second); }
void Begin(yyc::CInstance*) {}
void End() {}
double GuiWidth() { return width; }
double GuiHeight() { return height; }
double MouseX() { return mx; }
double MouseY() { return my; }
double Call(const char*,std::initializer_list<double> args) {
    return args.size() && *args.begin()==VK_SHIFT ? shift : tab;
}
void Fill(const Rect& r,int color,double) { Record('F',r,color); }
void Frame(const Rect& r,int color,double) { Record('B',r,color); }
void SpritePart(int,int,double u,double v,double w,double h,double x,double y,double sx,double sy,int color,double) {
    const Rect r{x,y,x+w*sx,y+h*sy};
    assert(x >= bounds.x1-.501 && y >= bounds.y1-.501 && r.x2 <= bounds.x2+.501 && r.y2 <= bounds.y2+.501);
    assert(x>=0 && y>=0 && r.x2<=width+.001 && r.y2<=height+.001);
    for (auto& b : occupied)
        assert(r.x1 >= b.x2-.001 || r.x2 <= b.x1+.001 || r.y1 >= b.y2-.001 || r.y2 <= b.y1+.001);
    occupied.push_back(r);
    Record('G',r,color,int(u),int(v),int(w),int(h));
}
void Text(double x,double y,const std::string& text,double scale,int color,int align,bool,
          double w,bool outline,bool,bool caret,double h,double alpha,double padding) {
    assert(!outline && w>0 && h>0 && !caret && !text.empty() && alpha>0 && alpha<=1);
    const double left = align == kAlignCenter ? x-w*.5 : align == kAlignLeft ? x : x-w;
    bounds = {left,y-h*.5,left+w,y+h*.5};
    // Simulate a wide engine font (even UTF-8 continuation bytes add width).
    const double cell=32, span=18.*text.size();
    const double fit=FitScale(scale,span,cell,w,h);
    const double dx=span*fit, dy=cell*fit;
    const double x0=align==kAlignCenter ? x-dx*.5 : align==kAlignLeft ? x : x-dx;
    if (padding) {
        assert(dy+padding<=13*party::Layout{}.s && x0>=padding && x0+dx+padding<=width);
        assert(y-(dy+padding)*.5>=0 && y+(dy+padding)*.5<=height);
    }
    SpritePart(0,0,0,0,dx,dy,x0,y-dy*.5,1,1,color,1);
    ++lines;
}
}
}

int main(int argc, char**) {
    using namespace coop;
    party::Piles piles;
    const auto firstFrame=party::ThrowPose(0,118);
    const auto peak=party::ThrowPose(.375,118);
    const auto landing=party::ThrowPose(.75,118);
    const auto bounce=party::ThrowPose(.875,118);
    const auto rest=party::ThrowPose(1,118);
    assert(firstFrame.x==100 && firstFrame.height==0 && peak.x==109 && peak.height==13);
    assert(landing.x==118 && landing.height==0 && bounce.x==118 && bounce.height<peak.height);
    assert(rest.x==118 && rest.height==0);
    party::AddPile(piles,{4,1,18,96});
    party::AddPile(piles,{4,2,30,97});
    party::AddPile(piles,{5,2,18,96});
    party::AddPile(piles,{4,1,32,96});
    assert(piles.size()==3 && piles.at({6,1,4}).count==3);
    const auto first=party::CountBox(18,96,3,{});
    const auto next=party::CountBox(18,96,2,{first});
    assert(next.y2<first.y1 && next.x1+next.x2==36);
    assert(party::CountBox(67,96,2,{first}).y1==first.y1);
    party::ground={{1,{1,1,32,96}},{2,{1,13,48,96}},{3,{1,10,49,96}},{4,{2,14,64,96}}};
    party::DrawDrops(nullptr,48,96,0);
    assert(party::ground.size()==4 && dropIcons==3 && counts.size()==2);
    const auto left=counts.at("x23"), right=counts.at("x14");
    assert(left.x2<right.x1 && left.y1==right.y1);
    counts.clear();
    party::DrawDrops(nullptr,48,96,920);
    assert(counts.at("x23").y1==left.y1 && counts.at("x14").y1==right.y1);
    party::ground.clear();
    counts.clear();
    std::vector<gui::Rect> crowded;
    for (int i=0;i<10;++i) {
        auto box=party::CountBox(100,180,3,crowded);
        assert(box.x1+box.x2==200 && box.y1>=0);
        for (auto other:crowded) assert(box.y2<other.y1);
        crowded.push_back(box);
    }
    using inventory::SecondsLeft;
    assert(SecondsLeft(4000,1000)==3 && SecondsLeft(4000,1999)==3);
    assert(SecondsLeft(4000,2000)==2 && SecondsLeft(4000,3000)==1);
    assert(SecondsLeft(4000,4000)==0 && SecondsLeft(4000,5000)==0);
    assert(inventory::DropCount(0,true)==0 && inventory::DropCount(0,false)==0);
    assert(inventory::DropCount(1,true)==1 && inventory::DropCount(12,false)==1);
    assert(inventory::DropCount(12,true)==12);
    for (int i=4;i<=rules::kExperimentalGuests;++i) {
        const auto peer=static_cast<net::PeerId>(i);
        party::names[peer]="Guest_"+std::to_string(i);
        party::latency[peer]=i*35;
    }
    const int sizes[][2] = {{320,180},{640,360},{800,600},{1024,768},{1280,720},{1366,768},
                            {1920,1080},{2560,1440},{3440,1440},{3840,2160}};
    for (auto& size : sizes) for (bool ru : {true,false}) for (int scene=0;scene<10;++scene) {
        width=size[0]; height=size[1]; localization::g_russian=ru;
        trace=argc>1 && ru && (width==1280 || width==640);
        if (trace) std::printf("S %d %d %d\n",size[0],size[1],scene);
        occupied.clear();
        if (scene==9) {
            using inventory::ItemActions;
            const double scale=std::min(width/960.,height/720.);
            const gui::Rect card{width*.6-220*scale,height*.5-280*scale,width*.6+220*scale,height*.5+280*scale};
            const auto r=ItemActions::Drop(card);
            assert(r.y1>height*.5+(ItemActions::Centre(1)+ItemActions::Height*.5)*scale);
            assert(r.x1>card.x1 && r.x2<card.x2 && r.y2<card.y2);
            for (bool all : {false,true}) {
                occupied.clear();
                inventory::PointerCapture p;
                assert(p.Sample(r.Contains(r.x2-.1,r.y2-.1),true,true,false));
                assert(p.Sample(false,false,false,false)); // another node in the same step
                p.NextFrame();
                assert(p.Sample(false,false,true,false));  // drag off, or entire stack gone
                p.NextFrame();
                assert(p.Sample(false,false,false,true));
                assert(p.Sample(false,false,false,true));
                p.NextFrame();
                assert(!p.Sample(false,true,true,false));
                p.NextFrame();
                assert(!p.Sample(true,false,false,true)); // vanilla drag ends over Plus
                p.NextFrame();
                assert(p.Sample(true,true,false,true));
                p.NextFrame();
                assert(!p.Sample(false,false,false,false));
                gui::GameTextBox(r,inventory::DropLabel(ru,all),3.4*scale,gui::kWhite,gui::kAlignCenter,ru);
            }
            ++screens;
            continue;
        }
        const party::Layout l;
        const auto row = l.Row(scene-1);
        mx = width/2; my = (row.y1+row.y2)*.5;
        party::open = scene<5;
        tab=scene==5;
        locked=scene%2;
        party::overhead=scene%2;
        itempreview::g_recipient=scene==6?-2:scene==7?1:-1;
        itempreview::g_entries={{1,0,123},{2,1,300},{3,2,100000000},{4,3,4},{5,4,6},{6,5,2},{7,5,1}};
        itempreview::g_selectedItem=0;
        itempreview::g_selectedSlot=1;
        if (scene==8) { mx=l.Gear().x1+1; my=l.Gear().y1+1; }
        party::Notice(ru?u8"Кто-то открыл сундук без вас…":"XP +1234");
        party::Draw(nullptr);
        itempreview::Draw(nullptr);
        assert(!occupied.empty());
        if (scene==6 || scene==7) {
            const auto layout = itempreview::Panel();
            auto press = [&](gui::Rect target) {
                mx=target.x2-1;
                my=(target.y1+target.y2)*.5;
                click=true;
                itempreview::Step(nullptr);
                click=false;
            };
            press(layout.Row(2));
            assert(itempreview::g_selectedItem==2);
            press(layout.Rect(153,210,183,234));
            assert(itempreview::g_amount==(scene==6 ? 1 : 2));
            press(layout.Rect(186,210,228,234));
            if (scene==6) {
                assert(itempreview::g_amount==1);
                shift=ru;
                sent=0;
                press(layout.Rect(104,244,228,270));
                assert(sent==(shift ? 100000000 : 1));
                shift=false;
            } else {
                assert(itempreview::g_amount==100000000);
                press(layout.Rect(208,8,228,30));
            }
            assert(!itempreview::IsOpen());
        }
        ++screens;
    }
    std::printf("OK %d screens, %d labels\n",screens,lines);
}
