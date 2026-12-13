// In shared skill mode, players exchange unlocked buildings and recipes. The receiving side uses
// StructureEdit and ItemEdit to apply any missing unlocks.
#pragma once

#include "net.h"
#include "yyc.h"

namespace coop::unlocks {

// Game thread, every local player step while connected (both sides).
void Tick(yyc::CInstance* localPlayer);

// Game thread: applies an unlocks message; false if `message` is not one.
bool Handle(const net::Message& message, yyc::CInstance* localPlayer);

// Forgets what was last sent (the session is over).
void Reset();

}  // namespace coop::unlocks
