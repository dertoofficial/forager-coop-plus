#pragma once

#include <chrono>
#include <string>
#include <string_view>
#include "yyc.h"

namespace coop::localization {

inline bool g_russian = false;

inline void Refresh(yyc::CInstance* self) {
    using Clock = std::chrono::steady_clock;
    static Clock::time_point nextCheck{};

    const auto now = Clock::now();
    if (!self || now < nextCheck) return;
    nextCheck = now + std::chrono::seconds(1);

    auto key = yyc::String("uiPlay");
    yyc::RValue* args[] = {&key};
    yyc::RValue result{};

    auto localize = yyc::At<yyc::ScriptFn>(0x006A7D60);
    localize(self, self, &result, 1, args);

    g_russian = false;

    if (result.kind == yyc::kString) {
        std::string text = yyc::ToString(result);
        g_russian = (text == u8"играть");
    }

    yyc::Free(&result);
    yyc::Free(&key);
}

inline const char* Tr(const char* english) {
    if (!g_russian) return english;

    const std::string_view key(english);

    if (key == "CREATE") return u8"создать";
    if (key == "CONNECT") return u8"войти";
    if (key == "JOIN") return u8"войти";
    if (key == "FULL") return u8"занято";
    if (key == "BACK") return u8"назад";
    if (key == "NAME:") return u8"имя:";
    if (key == "Looking for servers in your network...")
        return u8"поиск серверов в локальной сети...";

    return english;
}

}
