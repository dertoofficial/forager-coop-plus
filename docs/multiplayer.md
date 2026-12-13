# Multiplayer architecture

[Player guide](https://dertoofficial.github.io/forager-coop-plus/) · [Русский](../README.ru.md) · [Build instructions](../native/README.md)

## Session capacity

| Build | Guests | Total players |
| --- | ---: | ---: |
| Published alpha.6 | 3 | 4 |
| Source preview, default | 3 | 4 |
| Source preview, experimental | 4–7 | 5–8 |

Use the same preview build on every PC and a copy of a Classic world. Set the host process environment variable `COOP_MAX_GUESTS` before launching Forager. Values 1–7 select the number of guests. Other values fall back to three. Leave it unset for regular sessions. The older debug variable remains a fallback. Protocol 25 and the save format are unchanged.

В сборке из исходников задайте на компьютере хоста переменную окружения `COOP_MAX_GUESTS=7` перед запуском игры. Это семь гостей и один хост. Используйте копию мира и одинаковые сборки. У опубликованной alpha.6 лимит остаётся прежним.

## Where capacity is enforced

| Component | Responsibility |
| --- | --- |
| [Session](../native/src/session.cpp) | Reads the host limit once and adds the host to advertised capacity. |
| [Steam](../native/src/steam.cpp) and [LAN](../native/src/lan.cpp) | Create the friends lobby and announce occupancy. |
| [Transport](../native/src/net.cpp) | Reserves a shared slot under a lock before the handshake. Pending connections count towards the limit. Peer zero is the host. |
| [Character](../native/src/character.cpp) and [party](../native/src/party.cpp) | Track guest characters, inventories, rewards and pending transfers. |
| [World](../native/src/world.cpp) and [puppets](../native/src/puppet.cpp) | Replicate the host world and display remote players. |

## Scaling beyond four

At 20 position updates per second, forwarding each guest update to every other guest costs up to 120 deliveries per second for three guests and 840 for seven. This estimate excludes host updates, world data and transport overhead. Seven 96 MiB outbound queue limits add up to 672 MiB of queue accounting. Broadcast frames can share storage. The DLL runs inside a 32-bit process.

Before raising the default, measure host frame times, queued bytes per peer, memory during simultaneous joins and time to save on shutdown. If motion packets accumulate, coalesce superseded positions per sender and recipient. Preserve ordering for inventory transfers, rewards, world changes and saves. Stagger world snapshot sends when several players join together.

## Validation

Run `./tools/gametest/dev14.ps1` from the repository root. [The TCP test](../native/tests/network14.cpp) opens three and seven simultaneous loopback connections, checks unique peer IDs, refuses a further slot, reconnects and verifies broadcast delivery. [UI tests](../native/tests/typography.cpp) exercise the eight-player roster in both languages. Steam framing is simulated.

Live acceptance requires a Steam session and a mixed LAN/Steam session. Check simultaneous joins, roster, reconnects, chest rewards, item transfers, transitions and a host restart. Compare all eight characters and inventories after rejoining.
