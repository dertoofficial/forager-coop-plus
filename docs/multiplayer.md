# Multiplayer architecture

[Player guide](https://dertoofficial.github.io/forager-coop-plus/) · [Русский](#русский) · [Build instructions](../native/README.md)

## Session capacity

| Build | Guests | Total players |
| --- | ---: | ---: |
| Published alpha.6 | 3 | 4 |
| Source preview, default | 3 | 4 |
| Source preview, experimental | 4–7 | 5–8 |

Use the same preview build on every PC and a copy of a Classic world. Set the host process environment variable `COOP_MAX_GUESTS` before launching Forager. Values 1–7 select the number of guests. Other values fall back to three. Leave it unset for regular sessions. The older debug variable remains a fallback. The preview uses protocol 26 for zone-aware terrain updates and item throw events. Public alpha.6 uses 25. Peers with different protocols cannot connect.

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

## Save boundaries

The host pins the world slot for a session. Guest characters, skills and world settings use that slot. A slot switch ends the session. A guest can save only to the temporary slot owned by Plus. An overworld map must contain 84 × 84 land or water cells and at least one land tile. Guests defer reconciliation while inside or while the local map is unavailable.

## Finding a world

The host keeps each Classic world under `%LOCALAPPDATA%\Forager\saveDataN`. Back up the entire folder, including `Zones` and `coop_guests`. A launch with a different `LOCALAPPDATA` has its own save list. If the same slot number already exists, restore a copy to a free slot and leave slot 99 for the guest. Keep every player's original co-op name.

Use a 4.1.9 save. A 5.0.0 world with a separate `Players` folder has a different character layout. Keep the original together with that folder and use its matching game version. Renaming the files does not convert the save.

## A guest’s first visit

Level and tree sharing are independent. In Classic, a new personal tree has four available roots and no purchases. Personal XP starts at level 1. Sharing levels grants a point for each level above 1. A returning guest restores their stored progress. An unreadable skills file blocks the join to preserve the file. Enabling the shared tree allows learned skills from returning players in that world to join the host’s tree.

## Русский

[Руководство игрока](https://dertoofficial.github.io/forager-coop-plus/ru/) · [Сборка](../native/README.md#русский)

### Вместимость сессии

| Версия | Гостей | Всего игроков |
| --- | ---: | ---: |
| Публичная alpha.6 | 3 | 4 |
| Тестовая по умолчанию | 3 | 4 |
| Тестовая с повышенным лимитом | 4–7 | 5–8 |

Используйте одинаковую сборку на всех компьютерах и копию классического мира. Перед запуском игры у хоста задайте переменную окружения `COOP_MAX_GUESTS`. Допустимы значения от 1 до 7. При неверном значении доступны три места. Если переменная отсутствует, учитывается старая отладочная настройка.

Тестовая сборка использует протокол 26. Он передаёт зону изменения земли и отличает выброс предмета от обычной добычи. В публичной alpha.6 действует протокол 25. Подключение между разными протоколами невозможно.

### Как устроена сессия

| Модуль | Задача |
| --- | --- |
| [Сессия](../native/src/session.cpp) | Считывает лимит при запуске и добавляет хоста к размеру группы. |
| [Steam](../native/src/steam.cpp) и [LAN](../native/src/lan.cpp) | Создают лобби и сообщают о свободных местах. |
| [Сеть](../native/src/net.cpp) | Резервирует место под блокировкой до завершения подключения. Хосту принадлежит номер 0. |
| [Персонаж](../native/src/character.cpp) и [группа](../native/src/party.cpp) | Хранят данные гостей, инвентари, награды и незавершённые передачи предметов. |
| [Мир](../native/src/world.cpp) и [игроки](../native/src/puppet.cpp) | Передают мир хоста и отображают других персонажей. |

### Нагрузка

Если отправлять координаты 20 раз в секунду, пересылка между тремя гостями даёт до 120 доставок в секунду, между семью — до 840. Расчёт исключает хоста, данные мира и служебный трафик. Сумма лимитов семи исходящих очередей по 96 МиБ составляет 672 МиБ. Рассылки могут использовать общую память. Игра работает в 32-битном процессе.

Перед увеличением стандартного лимита измерьте время кадра хоста, очереди, расход памяти при одновременном входе и время сохранения. При задержках можно объединять устаревшие координаты по отправителю и получателю и отправлять снимки мира по очереди. Важно сохранять порядок передач предметов, наград, изменений мира и сохранений.

### Проверка

Запустите `./tools/gametest/dev14.ps1` из корня репозитория. [Тест TCP](../native/tests/network14.cpp) подключает три и семь локальных клиентов, проверяет уникальность номеров, отказ при заполнении, повторное подключение и рассылку. [Проверки интерфейса](../native/tests/typography.cpp) охватывают список восьми игроков на двух языках. Обмен через Steam имитируется.

При проверке на нескольких ПК используйте Steam и смешанную группу Steam/LAN. Сверьте одновременный вход, список игроков, переподключение, сундуки, обмен, переходы и перезапуск хоста. После входа сравните персонажей и инвентари всех восьми игроков.

### Сохранения и карта

Сессия хоста закрепляется за одним слотом. К нему привязаны персонажи гостей, навыки и настройки мира. При смене слота сессия завершается. Гость может записывать игру только во временный слот под управлением Plus. Карта должна содержать 84 × 84 клетки и хотя бы один участок суши. В помещении или во время загрузки локальной карты гость откладывает сверку поверхности.

### Где найти мир

У хоста каждый классический мир находится в папке `%LOCALAPPDATA%\Forager\saveDataN`. Копируйте её целиком, включая `Zones` и `coop_guests`. При запуске с другим значением `LOCALAPPDATA` игра покажет другой список миров. Если номер занят, восстановите копию в свободный слот. Оставьте слот 99 для гостя. При повторном входе каждому игроку нужен прежний ник.

Для игры нужна версия сохранения 4.1.9. В мире из 5.0.0 персонаж хранится отдельно в папке `Players`. Сохраните оригинал вместе с этой папкой и открывайте его в совместимой версии игры. Переименование файлов не меняет формат сохранения.

### Первый вход гостя

Общие уровни и общее дерево настраиваются независимо. В классическом мире у нового гостя с личным деревом открыты четыре начальных навыка для покупки. Изученных навыков ещё нет. Личный уровень начинается с первого. При общем уровне начисляется по очку за каждый уровень выше первого. Вернувшийся гость получает сохранённый прогресс. Если файл навыков не читается, подключение прерывается для сохранности данных. При включении общего дерева ранее изученные навыки вернувшегося игрока в этом мире могут добавиться к дереву хоста.
