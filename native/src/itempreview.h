#pragma once

#include "yyc.h"

namespace coop::itempreview {

void OpenDrop(yyc::CInstance* player, int item = -1);
bool IsOpen();
int Recipient();
void Close();
bool Open(yyc::CInstance* player, int recipient);
// Returns true for a step whose inputs belong to the preview.
bool Step(yyc::CInstance* player);
void Draw(yyc::CInstance* context);

}  // namespace coop::itempreview
