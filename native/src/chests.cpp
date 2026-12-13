#include "chests.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

#include "MinHook.h"
#include "log.h"
#include "mutant.h"
#include "party.h"
#include "puppet.h"
#include "inventory.h"
#include "sync.h"

namespace coop::chests {

namespace {

constexpr uint8_t kChestOpened = 93;   // ChestMsg, any -> host -> the rest: a keyless chest opened; open yours
constexpr uint8_t kChestMoved = 97;    // host -> guest: ChestMoveMsg, where a new chest came to rest
constexpr uint8_t kChestKey = 98;      // guest -> host: ChestMsg, a guest with a key wants to open it
constexpr uint8_t kChestReward = 100;  // host -> each guest: RewardMsg, shared artifact and who pays
// The chests' Other_11 (opening: loot, animation; the chest destroys itself afterwards).
constexpr uint32_t kOpenEvents[] = {
    0x00C3CC20,  // objTreasureChest: needs a key (item 110), gives a gear item (objItemGet)
    0x00C47C10,  // objTreasureChestSmall
    0x00C53AA0,  // objTreasureChestVoid
};
constexpr int kOpenEventCount = sizeof(kOpenEvents) / sizeof(kOpenEvents[0]);
constexpr int kFirstChest = 150, kLastChest = 153;  // objTreasureChest .. objTreasureChestSmallFrozen
constexpr int kObjKeyChest = 150;
// A dungeon's reward chest is an objTreasureChest too, but blue: its Other_11 opens it without a key (it checks
// sprite_index == sprTreasureChestBLue first). Taken for a key chest, it waited for the other players' keys and
// took the host's key (playtest 9).
constexpr double kSprKeylessChest = 1090;
constexpr int kObjItemGet = 289;      // the reward the key chest makes: its `item` is what the player gets
constexpr double kKeyItem = 110;      // what objTreasureChest Other_11 counts and removes (ItemCount/RemoveItem)
constexpr uint32_t kScriptItemCount = 0x006AB090;
constexpr int kSlotUsable = 0x8CA;    // decompiled/code/var_slots.tsv: false once the chest has opened
constexpr int kSlotGrounded = 0x54D;  // true once the chest has stopped sliding off what it landed on
constexpr int kSlotItem = 0x5B8;
constexpr unsigned kEverySteps = 60;
constexpr double kSameSpot = 4;

#pragma pack(push, 1)
struct ChestMsg {
    int32_t hostId;  // -1 when the sender does not know it
    int32_t object;
    float x, y;
};
struct ChestMoveMsg {
    int32_t hostId;
    int32_t object;
    float fromX, fromY;  // where the guest's copy was spawned
    float x, y;
};
struct RequestMsg {
    ChestMsg chest;
    uint32_t request;
};
struct RewardMsg {
    ChestMsg chest;
    float item;
};
#pragma pack(pop)

yyc::EventFn g_orig[kOpenEventCount] = {};
bool (*g_isHost)() = nullptr;
unsigned g_steps = 0;
bool g_opening = false;                          // we run a chest's own opening: not news
bool g_openingForFree = false;
yyc::ScriptFn g_origItemCount = nullptr;
// Host: where each treasure chest was when the guests last heard of it.
struct Spot {
    double x, y;
    bool sent;  // its resting place went out (or it was there from the start)
};
std::map<int, Spot> g_spots;

bool IsHost() { return g_isHost != nullptr && g_isHost(); }

double ReadNumber(int id, int slot) {
    yyc::RValue value{};
    const double number = yyc::GetVar(id, slot, &value) && yyc::IsNumber(value) ? yyc::ToReal(value) : 0;
    yyc::Free(&value);
    return number;
}

using yyc::CallReal;

double CallScript(uint32_t va, yyc::CInstance* player, double arg) {
    yyc::RValue value = yyc::Real(arg);
    yyc::RValue* args[1] = {&value};
    yyc::RValue result{};
    yyc::At<yyc::ScriptFn>(va)(player, player, &result, 1, args);
    const double number = yyc::ToReal(result);
    yyc::Free(&result);
    return number;
}

ChestMsg Describe(yyc::CInstance* chest, int id) {
    return {sync::HostIdOf(id), static_cast<int32_t>(yyc::GetBuiltinReal(chest, yyc::va::YYVar_object_index)),
            static_cast<float>(yyc::GetBuiltinReal(chest, yyc::va::YYVar_x)),
            static_cast<float>(yyc::GetBuiltinReal(chest, yyc::va::YYVar_y))};
}

// kOpenEvents' index for a hooked chest kind (150, 151, 152; the frozen small chest is not hooked).
int EventIndex(int object) { return object == kObjKeyChest ? 0 : object == 151 ? 1 : 2; }

bool NeedsKeys(yyc::CInstance* chest) {
    return yyc::GetBuiltinReal(chest, yyc::va::YYVar_object_index) == kObjKeyChest &&
           yyc::GetBuiltinReal(chest, yyc::va::YYVar_sprite_index) != kSprKeylessChest;
}

bool Opened(int id) { return yyc::FindInstance(id) == nullptr || ReadNumber(id, kSlotUsable) == 0; }

yyc::RValue* __cdecl ItemCountHook(yyc::CInstance* self, yyc::CInstance* other, yyc::RValue* result, int argc,
                                   yyc::RValue** args) {
    if (IsFreeChestKey(argc, args)) {
        yyc::Free(result);
        *result = yyc::Real(1);
        return result;
    }
    return g_origItemCount(self, other, result, argc, args);
}

// The chest's own opening, run here for `player` (as if it pressed E).
void OpenHere(yyc::CInstance* chest, yyc::CInstance* player) {
    const int object = static_cast<int>(yyc::GetBuiltinReal(chest, yyc::va::YYVar_object_index));
    g_opening = true;
    g_orig[EventIndex(object)](chest, player);
    g_opening = false;
}

// The newest objItemGet (the one an opening just made: ids only grow), or 0.
int NewestReward(yyc::CInstance* self) {
    int newest = 0;
    const int count = static_cast<int>(CallReal(self, "instance_number", {double(kObjItemGet)}));
    for (int i = 0; i < count; ++i) {
        newest = (std::max)(newest, static_cast<int>(CallReal(self, "instance_find", {double(kObjItemGet), double(i)})));
    }
    return newest;
}

// The key chest's opening for `player`, and the reward it made (0 if none).
int OpenForReward(yyc::CInstance* chest, yyc::CInstance* player, bool payKey) {
    const int before = NewestReward(player);
    // For a copy being opened on behalf of the opener, authorize the key check inside the event and
    // skip its RemoveItem call. A temporary physical key can overflow into the world if the inventory is full.
    g_openingForFree = !payKey;
    OpenHere(chest, player);
    g_openingForFree = false;
    const int after = NewestReward(player);
    return after > before ? after : 0;
}

// The host serializes openings. A guest has already reserved its key, before making the request.
bool OpenForEveryone(yyc::CInstance* localPlayer, int chestId, net::PeerId opener, uint32_t request = 0) {
    yyc::CInstance* chest = yyc::FindInstance(chestId);
    if (chest == nullptr || Opened(chestId) || !NeedsKeys(chest)) return false;
    const ChestMsg msg = Describe(chest, chestId);
    if (opener) {
        auto who = puppet::Instance(opener);
        if (!who || !rules::InReach(yyc::GetBuiltinReal(who,yyc::va::YYVar_x),
            yyc::GetBuiltinReal(who,yyc::va::YYVar_y), msg.x, msg.y, 64)) return false;
    }
    if (!party::PrepareChest(opener)) return false;
    const int reward = OpenForReward(chest, localPlayer, opener == net::kHostPeer);
    if (reward == 0 || !Opened(chestId)) return false;
    const float item = static_cast<float>(ReadNumber(reward, kSlotItem));
    if (!(item >= 0 && item < rules::kMaxItems) || item != std::floor(item)) return false;
    const bool recorded = party::RecordArtifact(static_cast<int>(item), opener, request);
    if (!recorded) Log("chests: failed to record artifact %.0f",item);
    for (const net::PeerId peer : net::Peers()) {
        const RewardMsg out{msg, item};
        net::SendTo(peer, kChestReward, &out, sizeof(out));
    }
    Log("chests: player %u opened chest %d at (%.0f, %.0f) - opened for everyone, reward item %.0f",
        opener, msg.object, msg.x, msg.y, item);
    return recorded;
}

void OpenKeyChest(yyc::CInstance* self, yyc::CInstance* player, int id) {
    if (Opened(id)) return;
    if (CallScript(kScriptItemCount, player, kKeyItem) < 1) {
        g_orig[0](self, player);  // the game says a key is needed
        return;
    }
    if (IsHost()) {
        OpenForEveryone(player, id, net::kHostPeer);
    } else {
        RequestMsg msg{Describe(self, id),0};
        if (!party::Prepay(player, static_cast<int>(kKeyItem),1,msg.request)) return;
        if (!net::Send(kChestKey, &msg, sizeof(msg))) party::Reject(0,msg.request);
    }
}

template <int N>
void __cdecl OpenHook(yyc::CInstance* self, yyc::CInstance* other) {
    if ((!net::IsConnected() && !(N == 0 && IsHost())) || self == nullptr || g_opening || Mutant("chests")) {
        g_orig[N](self, other);
        return;
    }
    const int id = static_cast<int>(yyc::GetBuiltinReal(self, yyc::va::YYVar_id));
    if (N == 0 && NeedsKeys(self)) {
        OpenKeyChest(self, other, id);
        return;
    }
    // Keyless: opened here, then at every other player too (each gets its own loot).
    const ChestMsg msg = Describe(self, id);
    const bool wasUsable = !Opened(id);
    g_orig[N](self, other);
    if (!wasUsable || !Opened(id)) return;
    net::Send(kChestOpened, &msg, sizeof(msg));
    Log("chests: opened chest %d at (%.0f, %.0f) here - it opens for everyone", msg.object, msg.x, msg.y);
}

constexpr yyc::EventFn kHooks[] = {&OpenHook<0>, &OpenHook<1>, &OpenHook<2>};
static_assert(sizeof(kHooks) / sizeof(kHooks[0]) == kOpenEventCount, "one hook per chest");

// The local copy of a chest a message is about (woken first if asleep), then `action` with it.
template <typename Action>
void WithChest(yyc::CInstance* self, const ChestMsg& msg, Action action, bool woken = false) {
    const int local = sync::Resolve(self, msg.hostId, msg.object, msg.x, msg.y);
    if (local == 0 && !woken) {
        sync::WakeThen(self, msg.object, [self, msg, action] { WithChest(self, msg, action, true); });
        return;
    }
    if (local == 0) {
        Log("chests: chest %d at (%.0f, %.0f) is not here", msg.object, msg.x, msg.y);
        action(0);
        return;
    }
    action(local);
}

// Calls `visit(instance, id)` for every active treasure chest.
template <typename Visit>
void ForEachChest(yyc::CInstance* self, Visit visit) {
    for (int object = kFirstChest; object <= kLastChest; ++object) {
        const int count = static_cast<int>(CallReal(self, "instance_number", {double(object)}));
        for (int i = 0; i < count; ++i) {
            const int id = static_cast<int>(CallReal(self, "instance_find", {double(object), double(i)}));
            if (yyc::CInstance* chest = yyc::FindInstance(id)) visit(chest, id);
        }
    }
}

// Host: a new chest slides off whatever it landed on (its Collision events) before it is `grounded`; the guests
// only heard where it was spawned, so they get where it came to rest (playtest 4, bug 2).
void SendRestingPlaces(yyc::CInstance* self) {
    std::map<int, Spot> seen;
    ForEachChest(self, [&seen](yyc::CInstance* chest, int id) {
        const double x = yyc::GetBuiltinReal(chest, yyc::va::YYVar_x);
        const double y = yyc::GetBuiltinReal(chest, yyc::va::YYVar_y);
        const auto known = g_spots.find(id);
        Spot spot = known != g_spots.end() ? known->second : Spot{x, y, false};
        if (!spot.sent && ReadNumber(id, kSlotGrounded) != 0) {
            if (std::hypot(x - spot.x, y - spot.y) > kSameSpot) {
                const ChestMoveMsg msg{id, static_cast<int32_t>(yyc::GetBuiltinReal(chest, yyc::va::YYVar_object_index)),
                                       static_cast<float>(spot.x), static_cast<float>(spot.y), static_cast<float>(x),
                                       static_cast<float>(y)};
                net::Send(kChestMoved, &msg, sizeof(msg));
                Log("chests: chest %d came to rest at (%.0f, %.0f), spawned at (%.0f, %.0f)", msg.object, x, y, spot.x,
                    spot.y);
            }
            spot = {x, y, true};
        }
        seen[id] = spot;
    });
    for (const auto& [id, spot] : g_spots) {
        if (seen.count(id) == 0 && yyc::FindInstance(id) != nullptr) seen[id] = spot;  // asleep, not gone
    }
    g_spots = std::move(seen);
}

void ApplyMove(yyc::CInstance* self, const ChestMoveMsg& msg) {
    const int local = sync::Resolve(self, msg.hostId, msg.object, msg.fromX, msg.fromY);
    yyc::CInstance* chest = local != 0 ? yyc::FindInstance(local) : nullptr;
    if (chest == nullptr) return;
    yyc::SetBuiltinReal(chest, yyc::va::YYVar_x, msg.x);
    yyc::SetBuiltinReal(chest, yyc::va::YYVar_y, msg.y);
    yyc::RValue grounded = yyc::Real(1);
    yyc::SetVar(local, kSlotGrounded, &grounded);
    Log("chests: chest %d moved to (%.0f, %.0f) as at the host", msg.object, msg.x, msg.y);
}

template <typename T>
bool Read(const net::Message& message, T* out) {
    if (message.payload.size() != sizeof(T)) return false;
    memcpy(out, message.payload.data(), sizeof(T));
    return true;
}

}  // namespace

bool IsTreasureChest(int object) { return object >= kFirstChest && object <= kLastChest; }

bool IsFreeChestKey(int argc, yyc::RValue** args) {
    return g_openingForFree && argc >= 1 && yyc::IsNumber(*args[0]) && yyc::ToReal(*args[0]) == kKeyItem;
}

void Tick(yyc::CInstance* localPlayer) {
    if (!net::IsConnected() || ++g_steps % kEverySteps != 0) return;
    if (IsHost()) SendRestingPlaces(localPlayer);
}

void DebugTick(yyc::CInstance* localPlayer) {
    constexpr int kObjTreasureChest = 150;
    static const bool enabled = GetEnvironmentVariableA("COOP_DEBUG_CHEST", nullptr, 0) > 0;
    static unsigned steps = 0;
    if (!enabled || ++steps != 600) return;
    yyc::RValue args[3] = {yyc::Real(yyc::GetBuiltinReal(localPlayer, yyc::va::YYVar_x)),
                           yyc::Real(yyc::GetBuiltinReal(localPlayer, yyc::va::YYVar_y)), yyc::Real(kObjTreasureChest)};
    yyc::RValue result{};
    yyc::CallBuiltin("instance_nearest", localPlayer, 3, args, &result);
    yyc::CInstance* chest = yyc::FindInstance(static_cast<int>(yyc::ToReal(result)));
    yyc::Free(&result);
    if (chest == nullptr) {
        Log("chests: debug: no chest here");
        return;
    }
    yyc::PerformEvent(chest, localPlayer, yyc::kEvOther, yyc::kEvUser0 + 1);
}

bool InstallHooks(bool (*isHost)()) {
    g_isHost = isHost;
    bool ok = MH_CreateHook(yyc::At<void*>(kScriptItemCount), reinterpret_cast<void*>(&ItemCountHook),
                           reinterpret_cast<void**>(&g_origItemCount)) == MH_OK;
    for (int i = 0; i < kOpenEventCount; ++i) {
        ok = MH_CreateHook(yyc::At<void*>(kOpenEvents[i]), reinterpret_cast<void*>(kHooks[i]),
                           reinterpret_cast<void**>(&g_orig[i])) == MH_OK &&
             ok;
    }
    if (!ok) Log("chests: hooks failed");
    return ok;
}

bool Handle(const net::Message& message, yyc::CInstance* localPlayer) {
    switch (message.type) {
        case kChestMoved: {
            ChestMoveMsg msg{};
            if (Read(message, &msg) && !IsHost()) ApplyMove(localPlayer, msg);
            return true;
        }
        case kChestOpened: {  // a keyless chest someone opened: ours opens too
            ChestMsg msg{};
            // The session already passes this on to the others.
            if (!Read(message, &msg) || !IsTreasureChest(msg.object)) return true;
            WithChest(localPlayer, msg, [localPlayer, msg](int local) {
                if (!local || Opened(local) || NeedsKeys(yyc::FindInstance(local))) return;
                OpenHere(yyc::FindInstance(local), localPlayer);
                Log("chests: the other player opened chest %d at (%.0f, %.0f) - opened here too", msg.object, msg.x,
                    msg.y);
            });
            return true;
        }
        case kChestKey: {
            RequestMsg msg{};
            if (!Read(message, &msg) || !IsHost() || msg.chest.object != kObjKeyChest ||
                !std::isfinite(msg.chest.x) || !std::isfinite(msg.chest.y)) return true;
            const net::PeerId from = message.from;
            if (!party::AcceptPayment(from,msg.request,110,1)) {
                party::Reject(from,msg.request);
                return true;
            }
            WithChest(localPlayer, msg.chest, [localPlayer, from, msg](int local) {
                if (!local || !OpenForEveryone(localPlayer, local, from,msg.request)) party::Reject(from,msg.request);
            });
            return true;
        }
        case kChestReward: {  // open this copy and show the same artifact the host rolled
            RewardMsg msg{};
            if (IsHost() || !Read(message, &msg) || msg.chest.object != kObjKeyChest ||
                !(msg.item >= 0 && msg.item < rules::kMaxItems) || msg.item != std::floor(msg.item) ||
                !std::isfinite(msg.chest.x) || !std::isfinite(msg.chest.y) ||
                !inventory::Exists(localPlayer,static_cast<int>(msg.item))) return true;
            WithChest(localPlayer, msg.chest, [localPlayer, msg](int local) {
                auto chest = local ? yyc::FindInstance(local) : nullptr;
                const int reward = chest && !Opened(local) && NeedsKeys(chest) ?
                    OpenForReward(chest, localPlayer, false) : 0;
                if (reward != 0) {
                    yyc::RValue item = yyc::Real(msg.item);
                    yyc::SetVar(reward, kSlotItem, &item);
                } else {
                    party::QueueArtifact(static_cast<int>(msg.item),false);
                }
                Log("chests: chest %d at (%.0f, %.0f) opened for everyone - reward item %.0f", msg.chest.object,
                    msg.chest.x, msg.chest.y, msg.item);
            });
            return true;
        }
        default:
            return false;
    }
}

void Reset() {
    g_spots.clear();
    g_steps = 0;
    g_opening = false;
    g_openingForFree = false;
}

}  // namespace coop::chests
