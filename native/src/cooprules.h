#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace coop::rules {

inline int CheckedSlot(double value) {
    return value >= 0 && value <= INT32_MAX && value == std::floor(value)
        ? static_cast<int>(value) : -1;
}

inline bool CanWriteGuestSlot(int active, int temporary, bool owned) {
    return owned && active == temporary;
}

constexpr char kGuestReceived[] = "Forager coop: world received from the host. Overwritten on join.\n";
constexpr char kGuestWorking[] = "Forager coop: the guest's working copy. Removed automatically.\n";
inline bool IsGuestMarker(std::string_view contents) {
    return contents == kGuestReceived || contents == kGuestWorking;
}

inline bool ValidTerrainTile(double x, double y, double remove) {
    return x >= 0 && x < 1344 && y >= 0 && y < 1344 && (remove == 0 || remove == 1);
}

inline bool ValidTerrainChange(int source, int current, double x, double y, double remove) {
    return source == current && ValidTerrainTile(x, y, remove);
}

// A complete overworld snapshot contains at least one land tile ('0').
// Reject a failed all-water scan before it can erase an entire guest map.
template<class Buffer>
inline bool ValidLandMap(const Buffer& map, size_t expected) {
    if (map.size() != expected) return false;
    bool land = false;
    for (auto cell : map) {
        if (cell == '0') land = true;
        else if (cell != '1') return false;
    }
    return land;
}

constexpr int kDefaultGuests = 3;
constexpr int kExperimentalGuests = 7;
inline int GuestLimit(const char* value) {
    if (!value || value[0]<'1' || value[0]>'0'+kExperimentalGuests || value[1]) return kDefaultGuests;
    return value[0]-'0';
}

constexpr uint32_t kProtocol = 26;  // zone-aware landfill and throw events
constexpr uint8_t kVersionFrame = 1;
inline bool Compatible(const uint8_t* body, size_t size, uint32_t ours) {
    return size == 1 + sizeof(ours) && body[0] == kVersionFrame && !std::memcmp(body + 1, &ours, sizeof(ours));
}

inline uint32_t PointsEarned(double level) {
    return level >= 1 && level <= 1000000 ? static_cast<uint32_t>(level - 1) : 0;
}
inline uint32_t KeepEarned(double level, uint32_t previous) {
    return (std::max)(previous, PointsEarned(level));
}
inline double FreePoints(uint32_t earned, double spent) {
    return spent >= 0 && earned > spent ? earned - spent : 0;
}

enum Option : uint8_t { Level = 1, Tree = 2, Money = 4, Loot = 8 };
constexpr uint8_t kAll = Level | Tree | Money | Loot;
constexpr uint8_t kDefaults = Level | Tree | Money;
inline bool Valid(uint8_t bits) { return (bits & ~kAll) == 0; }

constexpr int kMaxItems = 1024;
constexpr int kMaxAmount = 100000000;
inline bool ValidStack(int item, int count) {
    return item >= 0 && item < kMaxItems && count > 0 && count <= kMaxAmount;
}
inline int Digit(int amount, int digit, int limit) {
    return static_cast<int>((std::min)(int64_t(limit), int64_t(amount) * 10 + digit));
}
inline bool InReach(double x, double y, double px, double py, double range) {
    return std::hypot(x - px, y - py) <= range;
}
}  // namespace coop::rules
