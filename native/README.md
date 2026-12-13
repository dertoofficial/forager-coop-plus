# Сборка Forager Co-op Plus

Нужны Git, Visual Studio Build Tools с компилятором C++ x86 и подмодуль MinHook.

```powershell
git submodule update --init --recursive
powershell -File native\build.ps1
```

Запускайте команды из корня репозитория. Готовая библиотека появится в `native/build/version.dll`. Параметр `-Version` задаёт версию в меню игры, а `-OutputDir` меняет каталог сборки.

Для установки из скрипта закройте игру и добавьте `-Install`. Скрипт ищет папку игры в настройках Steam. Если Steam её не находит, передайте путь через `-GameDir` или задайте `FORAGER_GAME_DIR`.

Закройте игру, скопируйте DLL рядом с `Forager.exe` и запустите Forager. Чтобы удалить мод, уберите `version.dll` из папки игры. Диагностический лог `coop_native_<pid>.log` создаётся там же.

Поддерживается Steam-версия Forager 4.1.9 для Windows. [Готовая DLL](https://github.com/dertoofficial/forager-coop-plus/releases) · [Установка и возможности](../README.md#русский)
