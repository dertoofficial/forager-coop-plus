#include "party_internal.h"

#define NOMINMAX
#include <windows.h>
#include <deque>
#include <filesystem>
#include <utility>

#include "character.h"
#include "coins.h"
#include "interiors.h"
#include "inventory.h"
#include "localization.h"
#include "log.h"
#include "puppet.h"
#include "session.h"
#include "voidzone.h"
#include "world.h"

namespace coop::party {
using net::PeerId;
namespace fs = std::filesystem;
book::Store store;
uint8_t options = rules::kDefaults;
bool inField = false;
std::map<PeerId, std::string> names;
std::map<PeerId, int> latency;
std::map<uint32_t, book::Drop> ground;
bool Host() { return session::CurrentRole() == session::Role::kHost; }
bool Shared(rules::Option option) { return (options & option) != 0; }

namespace {
enum : uint8_t {
    kSettings = 120, kArtifact, kBalance, kGround, kTaken, kLatency,  // host only
    kInventory, kOffer, kPickup, kWallet                           // guest only
};
#pragma pack(push,1)
struct Settings { uint8_t mask; double wallet; };
struct ArtifactMsg { int32_t item; uint8_t missed; };
struct OfferMsg { uint32_t request; int32_t target, item, count; };
struct BalanceMsg { uint32_t request, id; int32_t item, delta; int32_t remaining = 0; };
enum class Source : uint8_t { Restored, Harvest, Throw };
struct GroundMsg { uint32_t id; book::Drop drop; Source source = Source::Restored; };
struct PingMsg { PeerId peer; int32_t ms; };
struct BagEntry { int32_t item, count; };
#pragma pack(pop)
struct Bag {
    int size = 0;
    std::map<int,int> items;
    int Remaining(int item) const {
        const auto it = items.find(item);
        return it == items.end() ? 0 : it->second;
    }
    bool Fits(int item, int count) const {
        const auto found = items.find(item);
        return found != items.end() ? found->second <= rules::kMaxAmount - count : int(items.size()) < size;
    }
};
struct Payment { uint32_t request = 0; int item = 0, count = 0; };
Payment paid;
std::map<PeerId, Bag> bags;
std::map<PeerId, uint32_t> lastRequest;
std::map<PeerId, uint32_t> lastReceipt;
std::map<PeerId, std::string> members;
std::map<uint32_t, unsigned> available;
std::map<uint32_t, unsigned> thrownAt;
std::map<int,bool> rewards;
int awaitingGear = -1;
int rewardObject = -1;
unsigned rewardStarted = 0;
bool announced = false;
std::deque<BalanceMsg> mail;
std::vector<uint8_t> lastBag;
bool loaded = false, configured = false, saveValid = false;
uint32_t requestId = 0, received = 0, applied = 0, saved = 0;
unsigned steps = 0;
double lastWallet = -1;
uint64_t preSaveStamp = 0;
bool firstWallet = false;
double wallet = 0;

const char* Say(const char* en, const char* ru) { return localization::g_russian ? ru : en; }

template<class T>
bool Read(const net::Message& m, T& result) {
    if (m.payload.size() != sizeof(result)) return false;
    std::memcpy(&result, m.payload.data(), sizeof(result));
    return true;
}
template<class T>
void To(PeerId peer, uint8_t type, const T& data) { net::SendTo(peer, type, &data, sizeof(data)); }

uint64_t SaveStamp() {
    std::error_code ec;
    const auto time = fs::last_write_time(fs::path(world::GuestSlotPath()) / L"Data.cin", ec);
    return ec ? 0 : static_cast<uint64_t>(time.time_since_epoch().count());
}

bool Commit(book::State next) {
    if (store.Commit(std::move(next))) return true;
    Log("party: world sidecar could not be saved");
    Notice(Say("Cannot save co-op data", u8"Не удалось записать данные коопа"));
    return false;
}
std::string Key(PeerId peer) {
    const auto it = members.find(peer);
    return it == members.end() ? std::string() : it->second;
}
bool Linked(PeerId peer) {
    if (!peer) return true;
    const auto peers = net::Peers();
    return !Key(peer).empty() && std::find(peers.begin(), peers.end(), peer) != peers.end();
}
double X(yyc::CInstance* p) { return yyc::GetBuiltinReal(p, yyc::va::YYVar_x); }
double Y(yyc::CInstance* p) { return yyc::GetBuiltinReal(p, yyc::va::YYVar_y); }
yyc::CInstance* Actor(yyc::CInstance* host, PeerId who) {
    return !who ? host : Linked(who) ? puppet::Instance(who) : nullptr;
}
bool CanGive(yyc::CInstance* host, PeerId who, int item, int count) {
    if (!who) return inventory::CanChange(host, item, count);
    return Linked(who) && bags.count(who) && bags.at(who).Fits(item, count);
}
void Deliver(PeerId who, uint32_t request, uint32_t id, int item, int delta) {
    if (!who) return;
    if (delta > 0) bags[who].items[item] += delta;
    To(who, kBalance, BalanceMsg{request, id, item, delta});
}
void ShowDrop(uint32_t id, book::Drop d, Source source) {
    if (!ground.emplace(id, d).second) return;
    available[id] = steps + (source == Source::Throw ? 75 : source == Source::Harvest ? 15 : 0);
    if (source == Source::Throw) thrownAt.emplace(id, steps);
    if (Host()) {
        GroundMsg msg{id, d, source};
        net::Send(kGround, &msg, sizeof(msg));
    }
}
void SendBag(yyc::CInstance* player, bool force) {
    const int slots = inventory::Capacity(player);
    if (slots <= 0 || slots > 256) return;
    std::vector<BagEntry> entries{{-1,slots}};
    for (const auto& e : inventory::Read(player)) entries.push_back({e.item, e.count});
    if (entries.size() > 257) return;
    std::vector<uint8_t> bytes(entries.size()*sizeof(BagEntry));
    std::memcpy(bytes.data(), entries.data(), bytes.size());
    if (force || bytes != lastBag) {
        if (net::Send(kInventory, bytes.data(), bytes.size())) lastBag = std::move(bytes);
    }
}
void ReceiveBag(const net::Message& m) {
    if (m.payload.empty() || m.payload.size() % sizeof(BagEntry) || m.payload.size() > 257*sizeof(BagEntry)) return;
    Bag bag;
    for (size_t offset = 0; offset < m.payload.size(); offset += sizeof(BagEntry)) {
        BagEntry entry;
        std::memcpy(&entry, m.payload.data() + offset, sizeof(entry));
        if (!offset) {
            if (entry.item != -1 || entry.count < 1 || entry.count > 256) return;
            bag.size = entry.count;
        } else {
            if (!rules::ValidStack(entry.item,entry.count) ||
                bag.items[entry.item] > rules::kMaxAmount - entry.count) return;
            bag.items[entry.item] += entry.count;
        }
    }
    if (int(bag.items.size()) > bag.size) return;
    bags[m.from] = std::move(bag);
    // First valid inventory is proof the client actually made it past the loading screen.
    const auto key = Key(m.from);
    const auto& p = store.Get().players.at(key);
    if (!p.visited || !p.missed.empty()) {
        auto next = store.Get();
        next.players.at(key).visited = true;
        next.players.at(key).missed.clear();
        Commit(std::move(next));
    }
}

// The sender has already reserved the stack. Guest deltas stay in the journal until a matching save arrives.
bool Transfer(yyc::CInstance* host, PeerId from, const OfferMsg& o) {
    if (!inField || !rules::ValidStack(o.item, o.count) || !inventory::Exists(host, o.item) ||
        o.target < -1 || o.target > 255 || o.target == from || !store.Ready()) return false;
    auto sender = Actor(host, from);
    if (!sender) return false;
    const bool dropping = o.target == -1;
    const PeerId to = dropping ? 0 : static_cast<PeerId>(o.target);
    if (!dropping) {
        auto receiver = Actor(host, to);
        if (!receiver || !rules::InReach(X(sender),Y(sender),X(receiver),Y(receiver),48) ||
            !CanGive(host,to,o.item,o.count)) return false;
    }
    auto next = store.Get();
    const uint32_t id = next.Move(Key(from), Key(to), o.item, o.count,
                                  from ? bags.at(from).Remaining(o.item) : 0);
    if (!id) return false;
    const book::Drop drop{o.item, o.count, float(X(sender)+kThrowDistance), float(Y(sender))};
    if (dropping) {
        if (!book::ValidDrop(drop) || next.drops.size() >= 2048) return false;
        next.drops.emplace(id, drop);
    }
    if (!Commit(std::move(next))) return false;
    if (!dropping && !to && !inventory::Change(host, o.item, o.count)) {
        auto undo = store.Get();
        undo.players.at(Key(from)).pending.pop_back();
        Commit(std::move(undo));
        return false;
    }
    Deliver(from,o.request,id,o.item,-o.count);
    if (dropping) ShowDrop(id, drop, Source::Throw);
    else Deliver(to,0,id,o.item,o.count);
    Log("party: transfer %u item %d x%d from %u to %d", id,o.item,o.count,from,o.target);
    return true;
}
bool Pickup(yyc::CInstance* host, PeerId who, uint32_t id) {
    const auto it = ground.find(id);
    if (!inField || it == ground.end() || steps < available[id]) return false;
    const auto d = it->second;
    const auto player = Actor(host, who);
    if (!player || !rules::InReach(X(player),Y(player),d.x,d.y,24) ||
        !CanGive(host,who,d.item,d.count)) return false;
    auto next = store.Get();
    if (!next.drops.erase(id)) return false;
    const uint32_t tx = next.Move({}, Key(who), d.item, d.count);
    if (!tx || !Commit(std::move(next))) return false;
    if (!who && !inventory::Change(host,d.item,d.count)) {
        auto undo = store.Get();
        undo.drops.emplace(id,d);
        Commit(std::move(undo));
        return false;
    }
    Deliver(who,0,tx,d.item,d.count);
    ground.erase(id);
    thrownAt.erase(id);
    available.erase(id);
    net::Send(kTaken,&id,sizeof(id));
    return true;
}
void DeliverMail(yyc::CInstance* player) {
    while (!mail.empty()) {
        const auto msg = mail.front();
        int delta = msg.delta;
        if (delta < 0 && !msg.request) {
            const int extra = std::max(0,inventory::Count(player,msg.item)-msg.remaining);
            delta = -std::min(extra,-delta);
        }
        if (delta && !inventory::Change(player,msg.item,delta)) {
            if (steps % 300 == 0) Notice(Say("Delivery pending. Check your bag", u8"Предмет ждёт выдачи. Проверь рюкзак"));
            return;
        }
        if (msg.id) applied = msg.id;
        mail.pop_front();
        if (msg.delta > 0) Notice(inventory::Name(player,msg.item) + "  +" + std::to_string(msg.delta));
    }
}
void GiveArtifact(yyc::CInstance* player) {
    if (rewards.empty() || !net::IsConnected()) return;
    if (awaitingGear >= 0) {
        if (character::OwnsGear(player,awaitingGear) == 1) {
            if (rewards.at(awaitingGear) && !announced) {
                MissedChest();
                announced = true;
            }
            Log("party: confirmed artifact %d",awaitingGear);
            rewards.erase(awaitingGear);
            awaitingGear = -1;
        } else if (steps-rewardStarted > 300 && !yyc::FindInstance(rewardObject)) {
            // An unconfirmed reward must not block later items or trigger a false toast.
            // The host still has the entitlement for the next character reconciliation.
            Log("party: artifact %d was not confirmed, deferring to next login",awaitingGear);
            rewards.erase(awaitingGear);
            awaitingGear = -1;
        }
        return;
    }
    if (yyc::CallReal(player,"instance_number",{289}) != 0 ||
        yyc::CallReal(player,"instance_number",{287}) != 0) return;
    const auto [item, missed] = *rewards.begin();
    const int owns = character::OwnsGear(player,item);
    if (owns < 0) return;
    if (!inventory::Exists(player,item)) {
        Log("party: cannot resolve chest item %d",item);
        rewards.erase(item);
        return;
    }
    if (owns) { rewards.erase(item); return; }
    // Use the same item-get object as the native chest. Never edit gear categories by hand.
    const int id = static_cast<int>(yyc::CallReal(player,"instance_create_depth",{X(player),Y(player),-Y(player),289}));
    if (id < 0 || !yyc::FindInstance(id)) return;
    auto value = yyc::Real(item);
    yyc::SetVar(id,0x5B8,&value);
    awaitingGear = item;
    rewardObject = id;
    rewardStarted = steps;
    Log("party: waiting for artifact %d, missed=%d",item,missed);
}
}  // namespace

double ThrowProgress(uint32_t id) {
    const auto start = thrownAt.find(id);
    if (start == thrownAt.end()) return 1;
    const unsigned elapsed = steps - start->second;
    if (elapsed < 24) return elapsed / 24.0;
    thrownAt.erase(start);
    return 1;
}

void HostLoad() {
    if (loaded || !Host()) return;
    const fs::path path = character::WorldNoteFile("world.dev14");
    if (path.empty()) return;
    loaded = true;
    if (!store.Load(path)) {
        Log("party: invalid world.dev14; kept original file, exchanges disabled");
        Notice(Say("Co-op data unreadable", u8"Не удалось прочитать данные коопа"));
        return;
    }
    options = store.Get().options;
    auto next = store.Get();
    std::error_code ec;
    const auto dir = path.parent_path();
    if (fs::exists(dir,ec)) {
        for (fs::directory_iterator it(dir,ec), end; !ec && it != end; it.increment(ec)) {
            const auto p = it->path();
            if (!it->is_regular_file(ec) || (p.extension() != ".cin" && p.extension() != ".skills")) continue;
            auto key = p.stem().u8string();
            for (auto& c : key) if (c >= 'A' && c <= 'Z') c += 'a'-'A';
            if (book::ValidKey(key)) {
                const auto [pos, inserted] = next.players.try_emplace(key);
                if (inserted) pos->second.visited = true;
            }
        }
    }
    if (next.players.size() != store.Get().players.size()) Commit(std::move(next));
    ground = store.Get().drops;
    configured = true;
}
bool OnGuest(PeerId peer, const std::vector<uint8_t>& data) {
    HostLoad();
    const auto name = character::HostGuestName(peer);
    const auto key = fs::path(character::GuestDataFile(name, ".cin")).stem().u8string();
    if (!book::ValidKey(key) || !store.Ready()) return false;
    auto next = store.Get();
    auto& player = next.players[key];
    player.Recover(data.empty() ? 0 : book::Fingerprint(data));
    if (!Commit(std::move(next))) return false;
    members[peer] = key;
    const auto& p = store.Get().players.at(key);
    To(peer,kSettings,Settings{options,p.wallet});
    for (const auto item : p.artifacts)
        To(peer,kArtifact,ArtifactMsg{item,static_cast<uint8_t>(p.missed.count(item))});
    for (const auto& c : p.pending) To(peer,kBalance,BalanceMsg{0,c.id,c.item,c.delta,c.remaining});
    for (const auto& [id,d] : ground) To(peer,kGround,GroundMsg{id,d});
    return true;
}
void OnSave() {
    if (Host()) return;
    saved = applied;
    saveValid = !paid.request && std::none_of(mail.begin(),mail.end(),[](const auto& m){return !m.id;});
    preSaveStamp = SaveStamp();
}
bool UploadReceipt(uint32_t* receipt) {
    const auto stamp = SaveStamp();
    if (!saveValid || paid.request || !stamp || preSaveStamp == stamp) return false;
    *receipt = saved;
    return true;
}
bool BeforeGuestWrite(PeerId peer, const std::vector<uint8_t>& data, uint32_t receipt) {
    if (receipt < lastReceipt[peer]) return false;
    if (!receipt) return true;
    const auto key = Key(peer);
    if (key.empty() || receipt > store.Get().serial) return false;
    auto next = store.Get();
    auto& p = next.players.at(key);
    if (p.pending.empty() || p.pending.front().id > receipt) return true;
    if (std::none_of(p.pending.begin(),p.pending.end(),[&](const auto& c) {return c.id == receipt;})) return false;
    p.through = receipt;
    p.fingerprint = book::Fingerprint(data);
    return Commit(std::move(next));
}
void AfterGuestWrite(PeerId peer, bool success) {
    const auto key = Key(peer);
    if (key.empty() || !store.Get().players.at(key).through) return;
    auto next = store.Get();
    auto& p = next.players.at(key);
    if (success) lastReceipt[peer] = p.through;
    p.Recover(success ? p.fingerprint : 0);
    Commit(std::move(next));
}
bool Toggle(rules::Option option) {
    if (!Host() || !store.Ready() || net::IsConnected()) return false;
    auto next = store.Get();
    next.options ^= option;
    if (!Commit(std::move(next))) return false;
    options = store.Get().options;
    coins::Reset();
    return true;
}
bool Prepay(yyc::CInstance* player, int item, int count, uint32_t& request) {
    if (!configured || paid.request || !mail.empty() || !rules::ValidStack(item,count) ||
        !inventory::CanChange(player,item,-count)) return false;
    if (!Host()) SendBag(player,true);
    if (!inventory::Change(player,item,-count)) return false;
    request = ++requestId;
    if (!Host()) paid = {request,item,count};
    return true;
}
bool AcceptPayment(PeerId peer, uint32_t request, int item, int count) {
    if (!Linked(peer) || !peer || !rules::ValidStack(item,count) || !bags.count(peer) ||
        !request || request <= lastRequest[peer]) return false;
    lastRequest[peer] = request;
    auto& items = bags[peer].items;
    if (!items.count(item) || items.at(item) < count) return false;
    if ((items.at(item) -= count) == 0) items.erase(item);
    return true;
}
bool PrepareChest(PeerId opener) {
    HostLoad();
    if (!store.Ready() || (opener && !Linked(opener))) return false;
    const auto& state = store.Get();
    if (opener && (state.serial >= 0x7fffffff || state.players.at(Key(opener)).pending.size() >= 1024))
        return false;
    // Test the actual atomic replace in this world before the native event can consume a key.
    return Commit(state);
}
void Reject(PeerId peer, uint32_t request) {
    if (Host()) To(peer,kBalance,BalanceMsg{request,0,0,0});
    else if (request && paid.request == request) {
        mail.push_back({0,0,paid.item,paid.count});
        paid = {};
        Notice(Say("Cancelled. Item returned", u8"Отменено. Предмет возвращён"));
    }
}
bool Offer(yyc::CInstance* player, int recipient, int item, int count) {
    if (!inField || !configured || (!Host() && !net::IsConnected())) return false;
    if (!rules::ValidStack(item,count) || recipient < -1 || recipient > 255) return false;
    if (Host() && recipient >= 0) {
        auto target = static_cast<PeerId>(recipient);
        auto receiver = Actor(player,target);
        if (!target || !receiver || !rules::InReach(X(player),Y(player),X(receiver),Y(receiver),48) ||
            !CanGive(player,target,item,count)) return false;
    }
    uint32_t request;
    if (!Prepay(player,item,count,request)) return false;
    const OfferMsg msg{request,recipient,item,count};
    if (Host()) {
        if (Transfer(player,0,msg)) return true;
        if (!inventory::Change(player,item,count)) mail.push_back({0,0,item,count});
    } else {
        if (net::Send(kOffer,&msg,sizeof(msg))) return true;
        Reject(0, request);
    }
    return false;
}
bool PublicDrop(int item, int count, float x, float y) {
    const book::Drop drop{item,count,x,y};
    if (!Host() || !inField || !Shared(rules::Loot) || !book::ValidDrop(drop) || !store.Ready()) return false;
    auto next = store.Get();
    const auto id = next.Move({}, {}, item, count);
    if (!id || next.drops.size() >= 2048) return false;
    next.drops.emplace(id, drop);
    if (!Commit(std::move(next))) return false;
    ShowDrop(id,drop,Source::Harvest);
    return true;
}
bool RecordArtifact(int item, PeerId opener, uint32_t request) {
    if (!store.Ready()) return false;
    auto next = store.Get();
    std::set<std::string> online;
    for (const auto peer : net::Peers()) if (!Key(peer).empty()) online.insert(Key(peer));
    if (!next.Reward(item,online)) return false;
    const auto id = opener ? next.Move(Key(opener),{},110,1,bags.at(opener).Remaining(110)) : 0;
    if (opener && !id) return false;
    if (!Commit(std::move(next))) return false;
    if (opener) Deliver(opener,request,id,110,-1);
    return true;
}
void QueueArtifact(int item, bool missed) {
    if (rules::ValidStack(item,1)) rewards.emplace(item,missed);
}

void Name(PeerId peer, const std::string& name) { names[peer] = name.substr(0, 16); }
void Left(PeerId peer) {
    names.erase(peer);
    latency.erase(peer);
    bags.erase(peer);
    lastRequest.erase(peer);
    // Members remain until the last queued character upload has been processed.
}
void Tick(yyc::CInstance* player, bool inWorld) {
    ++steps;
    inField = inWorld && !interiors::IsInside() && voidzone::Place(player) == yyc::kRoomGame;
    UpdateGui();
    if (Host()) HostLoad();
    if (!configured) return;
    if (Host() && steps % 60 == 1) {
        net::Probe();
        for (auto peer : net::Peers()) {
            const PingMsg ping{peer,net::PingMs(peer)};
            latency[peer] = ping.ms;
            for (auto other : net::Peers()) To(other,kLatency,PingMsg{peer == other ? PeerId(0) : peer,ping.ms});
        }
    }
    if (!Host() && net::IsConnected()) {
        if (steps % 15 == 1 || lastBag.empty()) SendBag(player,steps%300 == 1);
        if (!Shared(rules::Money)) {
            if (firstWallet) { coins::Set(player,wallet); lastWallet = wallet; firstWallet = false; }
            const double now = coins::Get(player);
            if (now >= 0 && now != lastWallet && net::Send(kWallet,&now,sizeof(now))) lastWallet = now;
        }
    }
    if (steps % 15 == 0) {
        DeliverMail(player);
    }
    if (inField && !Host() && steps >= 90 && (awaitingGear >= 0 || steps%15 == 0)) GiveArtifact(player);
    if (!inField || steps % 6 || !mail.empty() || paid.request) return;
    for (const auto& [id,d] : ground) {
        if (steps < available[id] || !rules::InReach(X(player),Y(player),d.x,d.y,14) ||
            !inventory::CanChange(player,d.item,d.count)) continue;
        if (Host()) Pickup(player,0,id);
        else { net::Send(kPickup,&id,sizeof(id)); available[id] = steps+60; }
        break;
    }
}
bool Handle(const net::Message& m, yyc::CInstance* player) {
    if (m.type < kSettings || m.type > kWallet) return false;
    if (Host()) {
        if (!m.from || Key(m.from).empty()) return true;
        if (m.type == kInventory) ReceiveBag(m);
        if (m.type == kOffer) {
            OfferMsg msg{};
            if (Read(m,msg) && msg.request > lastRequest[m.from] &&
                (!AcceptPayment(m.from,msg.request,msg.item,msg.count) || !Transfer(player,m.from,msg)))
                Reject(m.from,msg.request);
        } else if (m.type == kPickup) {
            uint32_t id;
            if (Read(m,id)) Pickup(player,m.from,id);
        } else if (m.type == kWallet && !Shared(rules::Money)) {
            double amount;
            if (Read(m,amount) && amount >= 0 && amount <= 1e9) {
                auto next = store.Get();
                next.players.at(Key(m.from)).wallet = amount;
                Commit(std::move(next));
            }
        }
        return true;
    }
    if (m.from) return true;
    if (m.type == kSettings) {
        Settings cfg{};
        if (!configured && Read(m,cfg) && rules::Valid(cfg.mask) && cfg.wallet >= 0 && cfg.wallet <= 1e9) {
            options = cfg.mask;
            wallet = cfg.wallet;
            configured = firstWallet = true;
        }
    } else if (m.type == kArtifact) {
        ArtifactMsg msg{};
        if (configured && Read(m,msg) && msg.missed <= 1) QueueArtifact(msg.item,msg.missed != 0);
    } else if (m.type == kBalance) {
        BalanceMsg msg{};
        if (!Read(m,msg)) return true;
        if (!msg.id) { Reject(0,msg.request); return true; }
        if (msg.id <= received || !msg.delta || msg.delta < -rules::kMaxAmount || msg.delta > rules::kMaxAmount ||
            msg.remaining < 0 || msg.remaining > rules::kMaxAmount || !rules::ValidStack(msg.item,1)) return true;
        if (msg.request && msg.request == paid.request && paid.item == msg.item && -paid.count == msg.delta) {
            paid = {};
            if (mail.empty()) applied = msg.id;
            else mail.push_back({0,msg.id,msg.item,0});
        } else mail.push_back(msg);
        received = msg.id;
    } else if (m.type == kGround) {
        GroundMsg g{};
        if (Read(m,g) && g.id && g.source <= Source::Throw && book::ValidDrop(g.drop) && ground.size() < 2048)
            ShowDrop(g.id,g.drop,g.source);
    } else if (m.type == kTaken) {
        uint32_t id;
        if (Read(m,id)) { ground.erase(id); available.erase(id); thrownAt.erase(id); }
    } else if (m.type == kLatency) {
        PingMsg ping{};
        if (Read(m,ping) && ping.ms >= -1 && ping.ms <= 10000) latency[ping.peer] = ping.ms;
    }
    return true;
}
void Reset() {
    store = {};
    options = rules::kDefaults;
    inField = loaded = configured = firstWallet = saveValid = false;
    steps = requestId = received = applied = saved = 0;
    preSaveStamp = 0;
    paid = {};
    names.clear(); latency.clear(); ground.clear(); available.clear();
    thrownAt.clear();
    bags.clear(); members.clear(); lastRequest.clear(); lastReceipt.clear();
    rewards.clear(); mail.clear(); lastBag.clear();
    awaitingGear = rewardObject = -1;
    rewardStarted = 0;
    announced = false;
    lastWallet = -1;
    ResetGui();
}
}  // namespace coop::party
