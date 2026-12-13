// The production station handler, with a host whose station is off-screen.
#include "../src/stations.cpp"
#include <cassert>
#include <cstdio>

namespace {
int relayed = 0;
coop::net::PeerId exceptPeer = 0;
uint8_t relayedType = 0;
}

namespace coop {
void Log(const char*, ...) {}
namespace net {
bool IsConnected() { return true; }
bool Send(uint8_t, const void*, size_t) { return true; }
bool SendTo(PeerId, uint8_t, const void*, size_t) { return true; }
void SendExcept(PeerId except, uint8_t type, const void*, size_t) {
    ++relayed;
    exceptPeer = except;
    relayedType = type;
}
}
}

namespace yyc {
uintptr_t g_imageDelta = 0;
RValue Real(double value) { RValue r{}; r.real = value; return r; }
double ToReal(const RValue& value) { return value.real; }
bool IsNumber(const RValue& value) { return value.kind == kReal; }
void Free(RValue*) {}
RValue String(const char*) { return {}; }
RValue ArrayElement(RValue*, int) { return {}; }
bool CallBuiltin(const char*, CInstance*, int, RValue*, RValue*) { return false; }
double CallReal(CInstance*, const char*, std::initializer_list<double>) { return 0; }
bool GetVar(int, int, RValue*) { return false; }
void SetVar(int, int, RValue*) {}
void SetVarAt(int, int, int, RValue*) {}
double GetBuiltinReal(CInstance*, uint32_t) { return 0; }
CInstance* FindInstance(int) { return nullptr; }
}

MH_STATUS WINAPI MH_CreateHook(LPVOID, LPVOID, LPVOID*) { return MH_OK; }
const char* WINAPI MH_StatusToString(MH_STATUS) { return ""; }

int main() {
    using namespace coop;
    using namespace coop::stations;
    net::Message state{kStationState, 1, std::vector<uint8_t>(13 + kStateSlotCount * 9)};
    const int32_t address[] = {72, 24, 48};
    memcpy(state.payload.data(), address, sizeof(address));
    const Key key{72, 24, 48};
    assert(Handle(state, nullptr) && relayed == 0);
    g_peerOwners[key] = 1;
    assert(Handle(state, nullptr) && relayed == 1 && exceptPeer == 1 && relayedType == kStationState);
    state.from = 2;
    assert(Handle(state, nullptr) && relayed == 1);
    state.from = 1;
    g_mine.insert(key);
    assert(Handle(state, nullptr) && relayed == 1);
    g_mine.clear();
    state.from = net::kHostPeer;
    assert(Handle(state, nullptr) && relayed == 1);
    std::puts("PASS only the accepted station owner is relayed to other guests");
}
