# Contributing to Forager Co-op Plus

[Русский](#русский)

[Development setup](native/README.md) · [Multiplayer architecture](docs/multiplayer.md) · [Website](docs/site.md) · [Security reports](SECURITY.md)

## Reproduce a gameplay issue

Use a copy of a Classic world. Include the Plus build, game version, Steam or LAN, player count and which screen showed the issue. Describe what the host saw and what the guest saw. For UI problems, include the window size and language. Remove names, addresses and chat from screenshots before sharing.

## Work on the native client

Clone with submodules and install the Visual Studio x86 C++ tools. Run from the repository root.

```powershell
./native/build.ps1
./tools/gametest/dev14.ps1
```

Keep gameplay changes focused. Add a regression test under [native/tests](native/tests) and register new executables in the offline test script. For visible changes, include English and Russian examples. Document protocol compatibility changes in [the changelog](CHANGELOG.md).

## Send a change

Describe the player-facing result, how to reproduce it and which checks you ran. Keep game binaries, save files, generated DLLs and personal logs out of commits. Write player and developer documentation in English first, followed by Russian. Report sensitive issues through [the security process](SECURITY.md).

## Русский

[Сборка](native/README.md#русский) · [Сетевая архитектура](docs/multiplayer.md#русский) · [Сайт](docs/site.md#русский) · [Безопасность](SECURITY.md#русский)

### Как описать ошибку

Используйте копию классического мира. Укажите версию Plus и игры, число игроков и способ подключения. Распишите действия по порядку и отдельно укажите, что увидели хост и гость. Если проблема в интерфейсе, укажите язык и разрешение окна. Перед отправкой снимка скройте имена, адреса и переписку.

### Изменения в коде

Клонируйте репозиторий с подмодулями. Установите инструменты Visual Studio для C++ x86. Из корня проекта выполните команды сборки и автономной проверки.

```powershell
./native/build.ps1
./tools/gametest/dev14.ps1
```

Сосредоточьтесь на одной задаче. Добавьте проверку в [native/tests](native/tests) и подключите новые тестовые программы к скрипту. Для изменений интерфейса покажите примеры на английском и русском. Изменения сетевой совместимости отметьте в [истории версий](CHANGELOG.md).

### Перед отправкой

Опишите, что изменилось для игроков, как повторить сценарий и какие проверки пройдены. Сохранения, файлы игры, DLL и личные журналы оставляйте на своём компьютере. Пользовательские и технические руководства пишите сначала на английском, затем на русском. Для сообщений об уязвимостях используйте [закрытый канал](SECURITY.md#русский).
