#pragma once
#include "party.h"
#include "worldbook.h"

namespace coop::party {
extern book::Store store;
extern uint8_t options;
extern bool inField;
extern std::map<net::PeerId, std::string> names;
extern std::map<net::PeerId, int> latency;
extern std::map<uint32_t, book::Drop> ground;
// 0..1 for a newly thrown stack. Restored and harvested drops are already at rest.
double ThrowProgress(uint32_t id);
constexpr double kThrowDistance = 18;
bool Host();
bool Toggle(rules::Option option);
void ResetGui();
void MissedChest();
void UpdateGui();
}  // namespace coop::party
