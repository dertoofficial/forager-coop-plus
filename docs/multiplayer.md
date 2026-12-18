# Multiplayer architecture

[Player guide](https://dertoofficial.github.io/forager-coop-plus/) · [Русский](#русский) · [Build instructions](../native/README.md)

## Session capacity

| Build | Guests | Total players |
| --- | ---: | ---: |
| Published alpha.6 | 3 | 4 |
| Alpha.8 preview, default | 3 | 4 |
| Alpha.8 preview, extended capacity | 4–7 | 5–8 |

Use the same preview build on every PC and a copy of a Classic world. Set the host process environment variable `COOP_MAX_GUESTS` before launching Forager. Values 1–7 select the number of guests. Other values fall back to three. Leave it unset for regular sessions. The current alpha.8 RC builds use protocol 26. Published alpha.6 uses protocol 25. Each group needs the exact same build, including the RC revision.

## Where capacity is enforced

| Component | Responsibility |
| --- | --- |
| [Session](../native/src/session.cpp) | Reads the host limit once and adds the host to advertised capacity. |
| [Steam](../native/src/steam.cpp) and [LAN](../native/src/lan.cpp) | Create the friends lobby and announce occupancy. |
| [Transport](../native/src/net.cpp) | Manages connections, capacity and message delivery. |
| [Character](../native/src/character.cpp) and [party](../native/src/party.cpp) | Track guest characters, inventories, rewards and pending transfers. |
| [World](../native/src/world.cpp) and [puppets](../native/src/puppet.cpp) | Synchronize the shared world and display other players. |

## Performance and validation

Larger groups increase network traffic and host resource usage. The extended player limit is available in preview builds. It is covered by local connection and interface tests. Extended capacity remains in early access pending validation across separate PCs over Steam and LAN.

Run the automated checks from the repository root:

```powershell
./tools/gametest/dev14.ps1
```

[Network tests](../native/tests/network14.cpp) · [Interface tests](../native/tests/typography.cpp)

## Save boundaries

Each host world has its own co-op character data, skills and settings. Guest sessions use a separate working save. Switching worlds ends the current session. Plus checks map data and synchronizes terrain when players are in the appropriate area.

## Finding a world

The host keeps each Classic world under `%LOCALAPPDATA%\Forager\saveDataN`. Back up the entire folder, including `Zones` and `coop_guests`. A launch with a different `LOCALAPPDATA` has its own save list. If the same slot number already exists, restore a copy to a free slot and leave slot 99 for the guest. Keep every player's original co-op name.

Use a 4.1.9 save. A 5.0.0 world with a separate `Players` folder has a different character layout. Keep the original together with that folder and use its matching game version. Renaming the files does not convert the save.

## A guest’s first visit

Level and tree sharing are independent. In Classic, a new personal tree has four available roots and no purchases. Personal XP starts at level 1. Sharing levels grants a point for each level above 1. A returning guest restores their stored progress. Invalid saved skill data prevents the guest from joining until restored. Enabling the shared tree allows learned skills from returning players in that world to join the host’s tree.

## Русский

[Руководство игрока](https://dertoofficial.github.io/forager-coop-plus/ru/) · [Сборка](../native/README.md#русский)

### Вместимость сессии

| Версия | Гостей | Всего игроков |
| --- | ---: | ---: |
| Публичная alpha.6 | 3 | 4 |
| Alpha.8 по умолчанию | 3 | 4 |
| Alpha.8 с повышенным лимитом | 4–7 | 5–8 |

Используйте одинаковую сборку на всех компьютерах и копию классического мира. Перед запуском игры у хоста задайте переменную окружения `COOP_MAX_GUESTS`. Допустимы значения от 1 до 7. При неверном значении доступны три места.

В актуальных RC-сборках alpha.8 используется протокол 26. В публичной alpha.6 действует протокол 25. У всех участников группы должна быть одинаковая сборка, включая номер RC.

### Как устроена сессия

| Модуль | Задача |
| --- | --- |
| [Сессия](../native/src/session.cpp) | Считывает лимит при запуске и добавляет хоста к размеру группы. |
| [Steam](../native/src/steam.cpp) и [LAN](../native/src/lan.cpp) | Создают лобби и сообщают о свободных местах. |
| [Сеть](../native/src/net.cpp) | Управляет подключениями, вместимостью и передачей данных. |
| [Персонаж](../native/src/character.cpp) и [группа](../native/src/party.cpp) | Хранят данные гостей, инвентари, награды и незавершённые передачи предметов. |
| [Мир](../native/src/world.cpp) и [игроки](../native/src/puppet.cpp) | Передают мир хоста и отображают других персонажей. |

### Производительность и проверка

При увеличении группы растёт нагрузка на сеть и компьютер хоста. Повышенный лимит доступен в предварительных сборках. Сценарии подключения нескольких клиентов и интерфейс охвачены локальными проверками. Повышенный лимит остаётся в раннем доступе до завершения проверок на отдельных ПК через Steam и локальную сеть.

Запустите автоматические проверки из корня репозитория.

```powershell
./tools/gametest/dev14.ps1
```

[Сетевые проверки](../native/tests/network14.cpp) · [Проверки интерфейса](../native/tests/typography.cpp)

### Сохранения и карта

У каждого мира хоста отдельные данные персонажей, навыков и настроек кооператива. Для гостевой сессии используется отдельная рабочая копия. Смена мира завершает текущую сессию. Plus проверяет данные карты и синхронизирует изменения земли в соответствующей игровой области.

### Где найти мир

У хоста каждый классический мир находится в папке `%LOCALAPPDATA%\Forager\saveDataN`. Копируйте её целиком, включая `Zones` и `coop_guests`. При запуске с другим значением `LOCALAPPDATA` игра покажет другой список миров. Если номер занят, восстановите копию в свободный слот. Оставьте слот 99 для гостя. При повторном входе каждому игроку нужен прежний ник.

Для игры нужна версия сохранения 4.1.9. В мире из 5.0.0 персонаж хранится отдельно в папке `Players`. Сохраните оригинал вместе с этой папкой и открывайте его в совместимой версии игры. Переименование файлов не меняет формат сохранения.

### Первый вход гостя

Общие уровни и общее дерево настраиваются независимо. В классическом мире у нового гостя с личным деревом открыты четыре начальных навыка для покупки. Изученных навыков ещё нет. Личный уровень начинается с первого. При общем уровне начисляется по очку за каждый уровень выше первого. Вернувшийся гость получает сохранённый прогресс. При повреждении данных навыков вход гостя возможен после их восстановления. При включении общего дерева ранее изученные навыки вернувшегося игрока в этом мире могут добавиться к дереву хоста.
