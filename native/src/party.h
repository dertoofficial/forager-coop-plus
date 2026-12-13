#pragma once
#include "cooprules.h"
#include "net.h"
#include "yyc.h"
#include <string>
#include <vector>

namespace coop::party {
bool Shared(rules::Option option);
void HostLoad();
bool OnGuest(net::PeerId peer, const std::vector<uint8_t>& saved);
bool BeforeGuestWrite(net::PeerId peer, const std::vector<uint8_t>& data, uint32_t receipt);
void AfterGuestWrite(net::PeerId peer, bool success);
void OnSave();
bool UploadReceipt(uint32_t* receipt);
void Left(net::PeerId peer);
void Reset();
void Tick(yyc::CInstance* player, bool inWorld);
bool Handle(const net::Message& message, yyc::CInstance* player);
void Name(net::PeerId peer, const std::string& name);
bool Input(yyc::CInstance* player, bool menu);
bool IsOpen();
void Close();
void Draw(yyc::CInstance* context);
void DrawWorld(yyc::CInstance* self);
void DrawPing(net::PeerId peer, double x, double y);
void Notice(const std::string& text);
bool Offer(yyc::CInstance* player, int recipient, int item, int count);
bool PublicDrop(int item, int count, float x, float y);
bool Prepay(yyc::CInstance* player, int item, int count, uint32_t& request);
bool AcceptPayment(net::PeerId peer, uint32_t request, int item, int count);
bool PrepareChest(net::PeerId opener);
void Reject(net::PeerId peer, uint32_t request);
bool RecordArtifact(int item, net::PeerId opener, uint32_t request);
void QueueArtifact(int item, bool missed);
}  // namespace coop::party
