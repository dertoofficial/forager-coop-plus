// Link the production party logic against deterministic game and transport adapters.
#include "party_internal.h"
#include "cooprules.h"
#include "skill_progress.h"
#include "release_notes.h"
#include "changelog.h"
#include "inventory.h"
#include "session.h"
#include "character.h"
#include "guest_name.h"
#include "puppet.h"
#include "coins.h"
#include "world.h"
#include <iostream>
#include <stdexcept>
namespace fs = std::filesystem;
using namespace coop;
namespace yyc {
struct CInstance { double x=0, y=0; int size=3; std::map<int,int> items; };
double GetBuiltinReal(CInstance* p,uint32_t f) {return f==va::YYVar_x?p->x:p->y;}
int granted = -1;
CInstance award;
double CallReal(CInstance*,const char* name,std::initializer_list<double>) {
    return std::string(name)=="instance_create_depth"?12345:0;
}
CInstance* FindInstance(int id) {return id==12345?&award:nullptr;}
RValue Real(double n) {RValue v{};v.real=n;return v;}
void SetVar(int id,int slot,RValue* v) {if (id==12345 && slot==0x5B8) granted=int(v->real);}
}
namespace {
using yyc::CInstance;
std::vector<net::PeerId> peers;
std::vector<net::Message> packets;
CInstance host, guest, other;
session::Role role = session::Role::kHost;
std::string notice;
std::set<int> owned;
int checks=0;
void Check(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
    ++checks;
    std::cout<<"PASS "<<what<<"\n";
}
void Steps(CInstance& p,int n=1) {while(n--) party::Tick(&p,true);}
void Join(net::PeerId n,const std::vector<uint8_t>& file={}) {
    peers.push_back(n);
    party::OnGuest(n,file);
}
void Restart() {
    party::Reset();
    peers.clear(); packets.clear();
    role=session::Role::kHost;
    Steps(host);
}
std::vector<net::Message> Incoming(int who) {
    std::vector<net::Message> msgs;
    for(auto m:packets) if(m.from==who) {m.from=0; msgs.push_back(m);}
    return msgs;
}
void Receive(const std::vector<net::Message>& msgs) {for(auto& m:msgs) party::Handle(m,&guest);}
void Client() {
    party::Reset(); role=session::Role::kGuest;
    peers={0}; packets.clear();
}
template<class T>
net::Message Msg(uint8_t type,uint8_t peer,const T& pod) {
    auto bytes=reinterpret_cast<const uint8_t*>(&pod);
    return {type,peer,{bytes,bytes+sizeof(pod)}};
}
void Bag(uint8_t peer,int slots,int item,int count) {
    int data[]={-1,slots,item,count};
    party::Handle(Msg(126,peer,data),&host);
}
std::vector<uint8_t> Bytes(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
}
}
namespace coop {
void Log(const char*,...) {}
namespace net {
bool IsConnected() {return !peers.empty();}
std::vector<PeerId> Peers() {return peers;}
int PingMs(PeerId) {return 65;}
void Probe() {}
bool SendTo(PeerId p,uint8_t type,const void* payload,size_t n) {
    const auto b=static_cast<const uint8_t*>(payload);
    packets.push_back({type,p,{b,b+n}}); return true;
}
bool Send(uint8_t type,const void* payload,size_t n) {
    for(auto p:peers) SendTo(p,type,payload,n);
    return IsConnected();
}
}
namespace character {
std::wstring WorldNoteFile(const char* name) {return (fs::path(L"slot/coop_guests")/name).wstring();}
std::string HostGuestName(net::PeerId id) {return id==1?"first":id==2?"second":"new";}
std::wstring GuestDataFile(const std::string& name,const char* ext) {return WorldNoteFile((name+ext).c_str());}
int OwnsGear(CInstance*,int item) {return int(owned.count(item));}
}
namespace inventory {
std::vector<Entry> Read(CInstance* p) {
    std::vector<Entry> result;
    for(auto [item,n]:p->items) if(n) result.push_back({int(result.size()),item,n});
    return result;
}
int Capacity(CInstance* p) {return p->size;}
int Count(CInstance* p,int item) {return p->items[item];}
bool Exists(CInstance*,int item) {return item>=0 && item<500;}
bool CanChange(CInstance* p,int item,int delta) {
    return Exists(p,item) && (delta<0?p->items[item]>=-delta:p->items[item]>0 || int(Read(p).size())<p->size);
}
bool Change(CInstance* p,int item,int delta) {
    if(!CanChange(p,item,delta)) return false;
    p->items[item]+=delta; return true;
}
std::string Name(CInstance*,int item) {return std::to_string(item);}
}
namespace puppet { CInstance* Instance(net::PeerId who) {return who==1?&guest:&other;} }
namespace world { std::wstring GuestSlotPath() {return L"guest";} }
namespace coins { void Reset() {} double Get(CInstance*) {return 0;} void Set(CInstance*,double) {} }
namespace interiors { bool IsInside() {return false;} }
namespace voidzone { int Place(CInstance*) {return yyc::kRoomGame;} }
namespace session { Role CurrentRole() {return role;} }
namespace party {
void ResetGui() {notice.clear();}
void UpdateGui() {}
void Notice(const std::string& text) {notice=text;}
void MissedChest() {notice="missed chest";}
}
}
void TestJournal() {
    for (auto wh : {std::pair<double,double>{640,360},{800,600},{1366,768},{2560,1080},{3840,2160}}) {
        const auto [w,h] = wh;
        const notes::JournalLayout layout(w,h);
        notes::Journal log;
        auto click = [&](gui::Rect r) {
            log.Input(layout,(r.x1+r.x2)/2,(r.y1+r.y2)/2,true,true,false,0);
        };
        auto verify = [](bool ok) { if (!ok) throw std::runtime_error("journal bounds or input"); };
        verify(layout.icon.x2<w && layout.icon.y1>0 && layout.panel.x1>0 && layout.panel.y2<h);
        click(layout.icon);
        verify(log.open && log.Captures() && log.page==0);
        for (int i=0;i<notes::pageCount;++i) {
            const auto row=layout.Row(i);
            verify(row.y2<layout.panel.y2 && row.y1>layout.Close().y2 && row.x2<layout.Close().x1);
            click(row);
            verify(log.page==i && notes::history[i].changes[0].ru && notes::history[i].changes[0].en);
            for (auto line : notes::history[i].changes) verify(bool(line.en)==bool(line.ru));
        }
        log.Input(layout,0,0,false,false,false,1);
        verify(log.page==notes::pageCount-1);
        log.Input(layout,0,0,false,false,false,-1);
        verify(log.page==notes::pageCount-2);
        click(layout.Close());
        verify(!log.open && log.Captures());
        log.Input(layout,0,0,false,true,false,0);
        verify(log.Captures());
        log.Input(layout,0,0,false,false,false,0);
        verify(!log.Captures());
        click(layout.icon);
        verify(log.open && log.page==0);
        log.Input(layout,0,0,false,false,true,0);
        verify(!log.open && log.Captures());
        log.Input(layout,0,0,false,false,false,0);
        click(layout.icon);
        click({0,0,1,1});
        verify(!log.open && log.Captures());
    }
    Check(true,"journal opens, paginates and blocks click-through until release at 5 resolutions");
}

void TestAnnouncement() {
    TestJournal();
    const auto build=notes::Version("0.1.0-plus-dev.14-alpha.8-rc.3");
    Check(build==notes::Version("dev.14-alpha.8-rc.3") && notes::Version("../bad").empty(),
          "versioned receipt uses a safe canonical release name");
    const auto path=notes::Receipt("profile",build);
    notes::Announcement first;
    first.Begin(path,500);
    Check(first.Opacity(500)==0 && first.Opacity(600)>0 && first.Opacity(600)<1 &&
          first.Opacity(1000)==1 && !fs::exists(path),"release notes fade in before recording a receipt");
    Check(first.Displayed() && fs::is_regular_file(path) &&
          path.parent_path()==fs::path("profile/ForagerCoopPlus/updates"),"receipt is separate from saved worlds");
    Check(first.Opacity(10800)<1 && first.Opacity(10800)>0 && first.Opacity(11000)==0,
          "release notes fade out on time");
    notes::Announcement again, updated;
    again.Begin(path,10);
    updated.Begin(notes::Receipt("profile","dev.14-alpha.9"),10);
    Check(again.Opacity(900)==0 && updated.Opacity(900)==1 && updated.Displayed(),
          "same version stays silent and next version appears once");
    updated.Dismiss();
    Check(updated.Opacity(1000)==0,"opening the history dismisses the first-run notice");
    notes::Announcement rollback;
    rollback.Begin(path,20);
    Check(rollback.Opacity(900)==0,"switching back to an already seen version stays silent");
}

void TestProgress() {
    const auto personal = skills::FirstVisit(27,false,false);
    Check(personal.personal.Valid() && personal.personal.level==1 && personal.personal.cap==80 &&
          personal.earned==0 && personal.learned==0,"new personal guest does not inherit host level 27");
    Check(personal.skills.size()==64 && skills::ValidTree(personal.skills) &&
          std::count(personal.skills.begin(),personal.skills.end(),1)==4 &&
          std::count(personal.skills.begin(),personal.skills.end(),-1)==60 &&
          personal.skills[0]==1 && personal.skills[16]==1 && personal.skills[32]==1 && personal.skills[48]==1,
          "personal tree starts with four available roots and no purchases");
    const auto levelOnly = skills::FirstVisit(27,true,false);
    Check(levelOnly.earned==26 && !levelOnly.personal.Valid() && levelOnly.skills==personal.skills,
          "shared level grants catch-up points without copying the host tree");
    const auto treeOnly = skills::FirstVisit(27,false,true);
    Check(treeOnly.skills.empty() && treeOnly.personal.level==1 && treeOnly.earned==0,
          "shared tree does not grant personal XP");
    const auto shared = skills::FirstVisit(27,true,true);
    Check(shared.earned==26 && shared.skills.empty() && !shared.personal.Valid(),
          "shared tree and level keep the original catch-up behavior");
    Check(!skills::ValidTree({}) && !skills::ValidTree({1,2,3}) && skills::ValidTree({-1,1,2}),
          "malformed skill states rejected");
    // File fixtures live under the isolated directory created by the test runner.
    const fs::path sp = "progress/guest.skills", xp = "progress/guest.xp";
    fs::create_directories(sp.parent_path());
    skills::State stored;
    auto load = [&](bool shared=false, size_t count=64) {
        return skills::ReadProgress(sp,xp,shared,count,&stored);
    };
    Check(load() && stored.skills.empty(),"no progress files means first visit");
    const skills::PersonalXp xp27{27, 14, 1234, 0};
    std::ofstream(xp,std::ios::binary).write(reinterpret_cast<const char*>(&xp27),sizeof(xp27));
    Check(!load() && !load(true),"orphan guest XP never starts a new character");
    std::vector<uint8_t> bytes(10);
    bytes[0]=26;
    bytes[8]=64;
    bytes.insert(bytes.end(),personal.skills.begin(),personal.skills.end());
    for (size_t n=0;n<bytes.size();++n) {
        std::ofstream(sp,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),n);
        if (load()) throw std::runtime_error("accepted truncated skills");
    }
    std::ofstream(sp,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    Check(load() && stored.personal==xp27 && stored.earned==26 && stored.skills==personal.skills,
          "all truncated skill files rejected, complete file restores level 27");
    Check(!load(false,63) && stored.personal==xp27 && Bytes(sp)==bytes,
          "wrong tree length leaves current progress intact");
    std::ofstream(xp,std::ios::binary).write("bad",3);
    Check(!load() && stored.personal==xp27 && Bytes(xp)==std::vector<uint8_t>({'b','a','d'}),
          "corrupt personal XP fails without replacing the last valid progress");
    Check(load(true) && !stored.personal.Valid() && stored.earned==26,
          "shared levels ignore inactive personal XP");
    const fs::path oldXp = "progress/old.xp";
    Check(skills::ReadProgress(sp,oldXp,false,64,&stored) && stored.earned==26 && !stored.personal.Valid(),
          "pre-XP guest file is still readable");
    Check(rules::FreePoints(rules::PointsEarned(10),3)==6,"three personal purchases at level 10");
    for(int i=0;i<2;++i) Check(rules::FreePoints(rules::PointsEarned(13),3)==9,"offline catch-up and repeated join at 13");
    Check(rules::FreePoints(rules::PointsEarned(1),9)==0,"points never negative");
    Check(rules::KeepEarned(8,11)==11 && rules::KeepEarned(15,11)==14,"mode switch retains points and catch-up");
    Check(rules::Digit(100000000,9,100000000)==100000000 && rules::Digit(1,5,14)==14,"bounded numeric input");
    Check(!rules::ValidStack(5,-1) && !rules::ValidStack(5,0) && !rules::ValidStack(1024,7),"invalid amounts and IDs rejected");
    Check(!rules::InReach(NAN,0,0,0,48) && rules::InReach(0,0,3,4,5),"finite range checks");
}
void TestWorld() {
    fs::create_directories("slot/coop_guests");
    std::ofstream("slot/coop_guests/first.skills")<<"existing guest";
    Restart();
    Check(party::options==rules::kDefaults && party::store.Get().players.count("first"),"legacy defaults and guest import");
    Check(party::Toggle(rules::Money) && party::Toggle(rules::Loot),"host changes rules alone");
    Restart();
    Check(!party::Shared(rules::Money) && party::Shared(rules::Loot),"world rules survive restart");
    Join(2);
    Bag(2,3,110,1);
    Check(!party::Toggle(rules::Tree),"cannot switch while guests play");
    peers.clear();
    Check(party::PrepareChest(0) && party::RecordArtifact(183,0,0) && party::RecordArtifact(183,0,0),
          "host alone opens chest for absent guests");
    Restart(); Join(1); Join(2); Join(3);
    const auto& players=party::store.Get().players;
    Check(players.at("first").artifacts.size()==1 && players.at("second").artifacts.count(183) &&
          players.at("new").artifacts.empty(),"two returnees, no retroactive award for new guest");
    auto msgs=Incoming(1);
    Client(); Receive(msgs); Receive(msgs); Steps(guest,105);
    Check(yyc::granted==183 && notice.empty(),"no notification before gear is actually granted");
    owned.insert(183); Steps(guest);
    Check(notice=="missed chest","notice after confirmed grant on rejoin");
    yyc::granted=-1;
    Client(); Receive(msgs); Steps(guest,105);
    Check(yyc::granted==-1 && notice.empty(),"saved gear prevents second grant");
    Restart(); Join(1); Join(2);
    Bag(1,3,110,1);
    Check(party::AcceptPayment(1,1,110,1) && !party::AcceptPayment(1,1,110,1) &&
          !party::AcceptPayment(1,2,110,1),"one key reservation, replay refused");
    Check(party::RecordArtifact(184,1,1),"record winning guest key charge");
    Check(party::store.Get().players.at("first").missed.empty() &&
          !party::store.Get().players.at("second").missed.count(184),"live chest is not an offline notice");
    const auto keyid=party::store.Get().serial;
    Check(party::store.Get().players.at("first").pending.back().delta==-1 &&
          party::store.Get().players.at("second").pending.empty(),"only opener is debited");
    const std::vector<uint8_t> file{1,2,3,4};
    Check(party::BeforeGuestWrite(1,file,keyid),"prepare save receipt");
    Restart(); Join(1,{1,2,3});
    Check(party::store.Get().players.at("first").pending.size()==1,"failed character replacement keeps pending change");
    const auto replay=Incoming(1);
    Client(); Receive(replay); Steps(guest,30);
    guest.items[110]=1;
    uint32_t keyRequest=0;
    Check(party::Prepay(&guest,110,1,keyRequest) && !guest.items[110],"unsaved key does not become new debt");
    party::Reject(0,keyRequest);
    party::Reject(0,keyRequest);
    Steps(guest,30);
    Check(guest.items[110]==1,"losing the chest race refunds once");
    Restart(); Join(1,{1,2,3});
    Check(party::BeforeGuestWrite(1,file,keyid),"prepare again");
    Restart(); Join(1,file);
    Check(party::store.Get().players.at("first").pending.empty(),"restart after replacement confirms receipt");
}
void TestTrade() {
    Restart(); Join(1); Join(2);
    host.items={{5,20}};
    Bag(1,1,8,9);
    Check(!party::Offer(&host,1,5,4) && host.items[5]==20,"full recipient keeps sender's stack");
    Bag(1,2,8,9);
    guest.x=90;
    Check(!party::Offer(&host,1,5,4) && host.items[5]==20,"out-of-range rejected");
    guest.x=0;
    Check(party::Offer(&host,1,5,4) && host.items[5]==16,"host to guest transfer");
    const auto tx=party::store.Get().serial;
    auto msgs=Incoming(1);
    Client(); Receive(msgs); Receive(msgs); Steps(guest,30);
    Check(guest.items[5]==4,"duplicate delivery does not duplicate inventory");
    fs::create_directories("guest");
    uint32_t receipt=0;
    party::OnSave();
    Check(!party::UploadReceipt(&receipt),"stale save cannot acknowledge delivery");
    std::ofstream("guest/Data.cin")<<"test";
    Check(party::UploadReceipt(&receipt) && receipt==tx,"fresh save carries receipt");
    Restart(); Join(1);
    Check(party::BeforeGuestWrite(1,{5,6},tx),"prepare completed transfer");
    party::AfterGuestWrite(1,true);
    Check(!party::BeforeGuestWrite(1,{1,2},0),"stale upload cannot undo confirmed delivery");
    Restart(); Join(1); Join(2);
    Check(party::store.Get().players.at("first").pending.empty(),"successful save clears delivery");
    Bag(1,2,5,4); Bag(2,2,7,1);
    const int offer[]={1,2,5,3};
    const auto m=Msg(127,1,offer);
    party::Handle(m,&host); party::Handle(m,&host);
    const auto& p=party::store.Get().players;
    Check(p.at("first").pending.size()==1 && p.at("first").pending.front().delta==-3 &&
          p.at("second").pending.size()==1 && p.at("second").pending.front().delta==3,"guest to guest request replay");
    Check(party::Offer(&host,-1,5,6) && host.items[5]==10 && party::ground.size()==1,"drop moves six into one stack");
    auto drop=party::ground.begin()->first;
    Check(party::ThrowProgress(drop)==0,"fresh player throw starts at sender");
    Steps(host,9);
    Check(party::ThrowProgress(drop)==.375 && party::ground.at(drop).count==6,"flight preserves pickup data");
    Steps(host,15);
    Check(party::ThrowProgress(drop)==1,"throw comes to rest before pickup");
    Restart(); Join(1); Join(2); Steps(host,90);
    Check(party::ground.count(drop)!=0 && party::ThrowProgress(drop)==1,"restored stack does not replay throw");
    Bag(1,3,5,1); Bag(2,3,5,1);
    const auto before=party::store.Get().serial;
    party::Handle(Msg(128,1,drop),&host); party::Handle(Msg(128,2,drop),&host);
    Check(party::ground.empty() && party::store.Get().serial==before+1,"two simultaneous pickups, exactly one winner");
    Check(party::PublicDrop(5,2,0,0),"shared resources enter same pickup path");
    Check(party::ThrowProgress(party::ground.begin()->first)==1,"harvested drops skip the throw");
    Steps(host,30);
    Check(host.items[5]==12 && party::ground.empty(),"nearby player picks up resource once");
    Check(!party::PublicDrop(5,1,NAN,0),"invalid drop ignored");
    Restart(); Join(2);
    const auto pending=Incoming(2);
    Client(); Receive(pending); other.items.clear();
    guest.size=1;
    guest.items={{8,1}};
    Steps(guest,30);
    Check(!guest.items[5],"recipient fills last slot before delivery");
    guest.items.erase(8);
    Steps(guest,30);
    Check(guest.items[5]==3,"queued delivery after space becomes available");
    guest.size=3;
    uint32_t request=0;
    Check(party::Prepay(&guest,5,1,request),"reserve a guest stack");
    party::OnSave();
    Check(!party::UploadReceipt(&request),"an unconfirmed payment cannot replace a character");
    Restart();
}
void TestGuestNames() {
    const std::string name(character::kMaxName, 'A');
    std::set<std::string> used;
    const auto taken = [&](const std::string& key) { return used.count(key) != 0; };
    used.insert(character::FileKey(name));
    const auto second = character::AvailableName(name, taken);
    Check(second.size() == character::kMaxName && second.substr(second.size() - 2) == "_2" &&
          used.insert(character::FileKey(second)).second, "full-length duplicate gets a separate save key");
    Check(used.insert(character::FileKey(character::AvailableName(name, taken))).second,
          "third guest gets a different save key");
    used.insert(character::FileKey("CON"));
    Check(character::FileKey("con") == "_con" &&
          used.insert(character::FileKey(character::AvailableName("_Con", taken))).second,
          "reserved Windows alias and case use the final save key");
    Check(character::FileKey("Longer_Name") == "longer_name", "existing named save keeps its key");
}

void TestFiles(int argc,char** argv) {
    std::vector<uint8_t> sample{'c','n','d','r',3,0,1,0,0,0,'C','H','A',0xD2,1,0,0,0,22,0,0,0,1};
    Check(files::HasCharacter(sample.data(),sample.size()),"compressed CHAR tag recognized");
    const fs::path snapshotSource = "snapshot-source.cin";
    std::vector<uint8_t> snapshot;
    const auto before = sample;
    Check(files::WriteAtomic(snapshotSource, sample.data(), sample.size()) &&
          files::ReadCinder(snapshotSource, sample.size(), snapshot) && snapshot == before,
          "capture a complete immutable copy");
    sample.back() = 2;
    Check(files::WriteAtomic(snapshotSource, sample.data(), sample.size()) && snapshot == before,
          "changing slot bytes leaves a captured file untouched");
    Check(!files::ReadCinder(snapshotSource, sample.size() - 1, snapshot) && snapshot == before,
          "over-budget file never replaces the captured copy");
    Check(files::WriteAtomic(snapshotSource, sample.data(), sample.size() - 1) &&
          !files::ReadCinder(snapshotSource, sample.size(), snapshot) && snapshot == before,
          "incomplete slot file never replaces the captured copy");
    sample[14] = 0;
    Check(!files::HasCharacter(sample.data(),sample.size()),"empty CHAR rejected");
    sample[14]=1; sample[10]='Z';
    Check(files::IsCompleteCinder(sample.data(),sample.size()) && !files::HasCharacter(sample.data(),sample.size()),
          "valid container without character cannot overwrite a guest");
    if (argc==2) {
        int slots=0, filesChecked=0, characters=0;
        const fs::path copy = "world-copy";
        for (const auto& entry:fs::recursive_directory_iterator(argv[1])) {
            if (entry.path().extension()!=".cin") continue;
            const auto file=Bytes(entry.path());
            if (!files::IsCompleteCinder(file.data(),file.size())) throw std::runtime_error("backup integrity: "+entry.path().string());
            const auto dest = copy / entry.path().lexically_relative(argv[1]);
            fs::create_directories(dest.parent_path());
            fs::copy_file(entry.path(),dest);
            if (entry.path().filename()=="Data.cin") {
                ++slots;
                if (files::HasCharacter(file.data(),file.size())) ++characters;
                else std::cout<<"INFO no character chunk in "<<entry.path().parent_path().filename()<<"\n";
                const auto note=dest.parent_path()/"coop_guests"/"world.dev14";
                book::Store side;
                if(!side.Load(note) || !side.Commit(side.Get()) || !side.Load(note))
                    throw std::runtime_error("failed to stage rules on copy");
            }
            ++filesChecked;
        }
        Check(slots>0,"backup headers and chunk boundaries, "+std::to_string(slots)+" slots, "+std::to_string(filesChecked)+" files");
        std::cout<<"INFO "<<characters<<" of "<<slots<<" world files have a nonempty CHAR chunk\n";
        for (const auto& f:fs::recursive_directory_iterator(copy)) {
            if(f.path().extension()==".cin" && Bytes(f.path())!=Bytes(fs::path(argv[1])/f.path().lexically_relative(copy)))
                throw std::runtime_error("staging changed original bytes");
        }
        Check(true,"sidecars on isolated copies leave the game files byte-identical");
    }
    auto original=party::store.Get();
    auto text=original.Encode();
    book::State state;
    std::istringstream good(text);
    Check(book::State::Decode(good,state) && state.Encode()==text,"sidecar lossless round trip");
    for(size_t i=0;i+4<text.size();++i) {
        std::istringstream bad(text.substr(0,i));
        if (book::State::Decode(bad,state) || state.Encode()!=text) throw std::runtime_error("truncated input");
    }
    Check(true,"every truncated prefix rejected without losing last good state");
    std::ofstream("broken")<<"FCP14 99 corrupt";
    book::Store bad;
    Check(!bad.Load("broken") && !bad.Commit(original) && Bytes("broken").size()==16,"unrecognized sidecar remains untouched");
}
int main(int argc,char** argv) {
    try {
        constexpr size_t tiles = 84 * 84;
        Check(rules::ValidTerrainChange(8,8,0,1336,1) && rules::ValidTerrainChange(1001,1001,8,8,0),
              "accept same-zone land changes");
        Check(!rules::ValidTerrainChange(8,1001,256,512,1) && !rules::ValidTerrainChange(1002,1001,256,512,0),
              "discard delayed changes after a zone switch");
        Check(!rules::ValidTerrainChange(8,8,1344,0,1) && !rules::ValidTerrainChange(8,8,NAN,8,1) &&
              !rules::ValidTerrainChange(8,8,8,8,2), "reject invalid tile operations before relaying");
        Check(rules::IsGuestMarker(rules::kGuestWorking) && rules::IsGuestMarker(rules::kGuestReceived) &&
              !rules::IsGuestMarker("") && !rules::IsGuestMarker("coop_world.txt") &&
              !rules::IsGuestMarker(std::string(rules::kGuestReceived) + "extra"),
              "only known temporary world markers permit startup cleanup");
        Check(rules::CheckedSlot(0)==0 && rules::CheckedSlot(15)==15, "preserve save slot numbers");
        Check(rules::CheckedSlot(-1)<0 && rules::CheckedSlot(NAN)<0 && rules::CheckedSlot(2.5)<0 &&
              rules::CheckedSlot(1e30)<0, "reject invalid slots before path construction");
        Check(!rules::CanWriteGuestSlot(2,world::kGuestSlot,true) &&
              !rules::CanWriteGuestSlot(world::kGuestSlot,world::kGuestSlot,false) &&
              rules::CanWriteGuestSlot(world::kGuestSlot,world::kGuestSlot,true), "restrict guest saves to owned working slot");
        std::vector<uint8_t> map(tiles, '1');
        Check(!rules::ValidLandMap(map, tiles), "reject all-water snapshot");
        map[42 * 84 + 42] = '0';
        Check(rules::ValidLandMap(map, tiles), "accept a small island");
        Check(rules::ValidLandMap(std::string(tiles, '0'), tiles), "accept fully filled world");
        map.back() = 0;
        Check(!rules::ValidLandMap(map, tiles), "reject non-ASCII tile at end of snapshot");
        map.pop_back();
        Check(!rules::ValidLandMap(map, tiles), "reject truncated snapshot");
        TestAnnouncement(); TestProgress(); TestWorld(); TestTrade(); TestGuestNames(); TestFiles(argc,argv);
        std::cout<<checks<<" checks passed\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}
