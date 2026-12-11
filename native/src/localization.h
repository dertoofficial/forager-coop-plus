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
    if (key == "Leave your current session first.") return u8"сначала выйдите из текущей игры.";
    if (key == "Enter your name first.") return u8"сначала введите имя.";
    if (key == "Enter a valid IPv4 address.") return u8"проверьте адрес хоста.";
    if (key == "Port must be between 1 and 65535.") return u8"проверьте номер порта.";
    if (key == "Connecting to the host...") return u8"подключение к хосту...";
    if (key == "Joining through Steam...") return u8"подключение через Steam...";
    if (key == "Steam is unavailable.") return u8"Steam недоступен.";
    if (key == "Receiving the host's world...") return u8"загрузка мира хоста...";
    if (key == "Connection lost. Try again.") return u8"связь прервалась. попробуйте ещё раз.";
    if (key == "Could not load your character. Try again.") return u8"не удалось загрузить персонажа. попробуйте ещё раз.";
    if (key == "No reply from the host. Try again.") return u8"хост не ответил. попробуйте ещё раз.";
    if (key == "World transfer timed out. Try again.") return u8"загрузка мира остановилась. попробуйте ещё раз.";
    if (key == "Could not receive the world. Try again.") return u8"не удалось получить мир. попробуйте ещё раз.";
    if (key == "Different co-op version. Use the host's build.") return u8"версии мода различаются. установите версию хоста.";
    if (key == "Coop needs a Classic world") return u8"для кооператива нужен классический мир.";

    return english;
}

}
