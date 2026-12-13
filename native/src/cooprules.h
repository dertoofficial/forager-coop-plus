#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace coop::rules {

constexpr int kDefaultGuests = 3;
constexpr int kExperimentalGuests = 7;
inline int GuestLimit(const char* value) {
    if (!value || value[0]<'1' || value[0]>'0'+kExperimentalGuests || value[1]) return kDefaultGuests;
    return value[0]-'0';
}

constexpr uint32_t kProtocol = 25;  // login rewards carry an explicit absence flag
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
