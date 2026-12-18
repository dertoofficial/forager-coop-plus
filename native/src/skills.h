// With shared skills enabled, the host distributes skill purchases and their item or structure unlocks.
// With personal skills enabled, each player keeps their own tree. Skill points stay personal in both modes.
// The host restores a guest's progress when that guest rejoins.
#pragma once

#include <string>

#include "net.h"
#include "skill_progress.h"
#include "yyc.h"

namespace coop::skills {

// Creates the hooks (enabled by the caller): ItemEdit and StructureEdit, recorded while a skill is bought.
bool InstallHooks();

// From the objSkill Step_0 hook: a skill bought now is bought in a coop session; record what it does.
void RecordPurchases(bool on);

// Validate existing progress before party membership, then send the same validated data.
bool PrepareGuest(const std::string& name, yyc::CInstance* localPlayer, State* state);
bool HostOnGuest(const std::string& name, net::PeerId peer, yyc::CInstance* localPlayer, const State& state);

// Game thread, every local player step while connected (both sides).
void Tick(yyc::CInstance* localPlayer, bool host);

// Game thread: handles a skills message; false if not one.
bool Handle(const net::Message& message, yyc::CInstance* localPlayer);

// Forgets the session (the guest re-applies on joining again).
void Reset();

}  // namespace coop::skills
