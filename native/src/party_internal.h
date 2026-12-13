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
bool Host();
bool Toggle(rules::Option option);
void ResetGui();
void MissedChest();
void UpdateGui();
}  // namespace coop::party
