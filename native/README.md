# Build Forager Co-op Plus

[Русский](#русский) · [Download a release](https://github.com/dertoofficial/forager-coop-plus/releases) · [Player guide](https://dertoofficial.github.io/forager-coop-plus/)

Install Git and Visual Studio Build Tools with the x86 C++ compiler. Run these commands from the repository root to fetch MinHook, build and run the offline tests.

```powershell
git submodule update --init --recursive
powershell -File native\build.ps1
powershell -File tools\gametest\dev14.ps1
```

The output is `native/build/version.dll`. Use `-Version` for the menu version and `-OutputDir` for a separate build folder.

Close Forager and place the DLL next to `Forager.exe` or build with `-Install` to use Steam's installation path. Override the path with `-GameDir` or `FORAGER_GAME_DIR`. The mod writes `coop_native_<pid>.log` in the game folder. Remove the installed DLL with the game closed to uninstall.

Use Forager 4.1.9 on Steam for Windows and a copy of a Classic world. Check [network compatibility](../docs/multiplayer.md) before inviting guests.

## Update card

Keep the three short lines in `DrawChanges` in [menu.cpp](src/menu.cpp) in sync with the [changelog](../CHANGELOG.md). A fully displayed card leaves a per-version receipt in `%LOCALAPPDATA%\ForagerCoopPlus\updates`. It is independent of the selected world.

## Русский

Нужны Git, Visual Studio Build Tools с компилятором C++ x86 и подмодуль MinHook.

```powershell
git submodule update --init --recursive
powershell -File native\build.ps1
powershell -File tools\gametest\dev14.ps1
```

Запускайте команды из корня репозитория. Готовая библиотека появится в `native/build/version.dll`. Параметр `-Version` задаёт версию в меню игры, а `-OutputDir` меняет каталог сборки.

Для установки из скрипта закройте игру и добавьте `-Install`. Скрипт ищет папку игры в настройках Steam. Если Steam её не находит, передайте путь через `-GameDir` или задайте `FORAGER_GAME_DIR`.

Закройте игру, скопируйте DLL рядом с `Forager.exe` и запустите Forager. Чтобы удалить мод, уберите `version.dll` из папки игры. Диагностический лог `coop_native_<pid>.log` создаётся там же.

Поддерживается Steam-версия Forager 4.1.9 для Windows. [Готовая DLL](https://github.com/dertoofficial/forager-coop-plus/releases) · [Установка и возможности](../README.ru.md)

Проверяйте сборку на копии классического мира. Перед подключением сверьте [сетевые протоколы](../docs/multiplayer.md#русский).

### Карточка обновления

Перед выпуском обновите три короткие строки в `DrawChanges` в [menu.cpp](src/menu.cpp) по [истории изменений](../CHANGELOG.md). После показа карточки мод сохраняет отметку для текущей версии в `%LOCALAPPDATA%\ForagerCoopPlus\updates`. Выбранный мир на эту отметку не влияет.
