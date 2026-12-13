#pragma once

#include <string>
#include <vector>
#include "yyc.h"

namespace coop::inventory {
struct Entry { int slot, item, count; };
std::vector<Entry> Read(yyc::CInstance* player);
int Capacity(yyc::CInstance* player);
int Count(yyc::CInstance* player, int item);
bool Exists(yyc::CInstance* context, int item);
bool CanChange(yyc::CInstance* player, int item, int delta);
bool Change(yyc::CInstance* player, int item, int delta);
std::string Name(yyc::CInstance* context, int item);
void Icon(yyc::CInstance* context, int item, double x, double y, double size);
bool InstallHooks();
void BeginOverlayFrame(bool modal);
bool BlocksPointer(yyc::CInstance* self);
void DrawDrop(yyc::CInstance* self);
bool InterceptDiscard(void* caller, int argc, yyc::RValue** args);
void Reset();
}  // namespace coop::inventory
