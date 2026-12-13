// Treasure chests in a session. One player opens a key chest (objTreasureChest) with one key, and every connected
// player gets the same artifact; a keyless one opened by anyone opens for everyone, each
// with their own loot (playtest 5: with each player's own chest, a rejoin brought back the host's world, where the
// host had opened it). Their spawns are the host's, and so is where a new one comes to rest.
#pragma once

#include "net.h"
#include "yyc.h"

namespace coop::chests {

// Creates the hooks (enabled by the caller).
bool InstallHooks(bool (*isHost)());

// objTreasureChest and its kin: each side destroys its own copy as it opens - no destroys are sent for them, no
// reconciling.
bool IsTreasureChest(int object);

// Game thread, every local player step while connected: the host sends where new chests came to rest.
void Tick(yyc::CInstance* localPlayer);

// Testing aid: COOP_DEBUG_CHEST=1 opens the nearest treasure chest ~10 s into the world.
void DebugTick(yyc::CInstance* localPlayer);

// Game thread: handles a chest message; false if `message` is not one.
bool Handle(const net::Message& message, yyc::CInstance* localPlayer);

// Used by the existing RemoveItem hook while running the native opening on behalf of the player who paid.
bool IsFreeChestKey(int argc, yyc::RValue** args);

void Reset();

}  // namespace coop::chests
