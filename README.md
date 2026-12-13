
<p align="center">
  <img src="assets/logo.png" width="600" alt="Forager Co-op Plus">
</p>

<h1 align="center">Forager Co-op Plus</h1>

<p align="center">
  An unofficial online co-op mod for Forager on Steam (Windows).
</p>

<p align="center">
  <a href="https://discord.gg/v2qHvSBtUx"><img src="https://img.shields.io/badge/Discord-Join%20our%20community-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Join the Forager Co-op Plus Discord"></a>
</p>

<p align="center">
  <b>Questions, ideas, bug reports or looking for players?</b><br>
  <b>Вопросы, идеи, ошибки или ищешь игроков?</b><br>
  <a href="https://discord.gg/v2qHvSBtUx"><b>Join our Discord · Присоединиться к Discord</b></a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-alpha-orange">
  <img src="https://img.shields.io/badge/release-dev.13-blue" alt="Release dev.13">
  <img src="https://img.shields.io/badge/main-dev.14--alpha.4-orange" alt="Development dev.14-alpha.4">
  <img src="https://img.shields.io/badge/platform-Windows-0078D6">
  <img src="https://img.shields.io/badge/language-C%2B%2B-00599C">
  <img src="https://img.shields.io/badge/license-MIT-green">
  <img src="https://img.shields.io/github/stars/dertoofficial/forager-coop-plus">
</p>

<p align="center">
  <a href="#english">English</a> •
  <a href="#русский">Русский</a> •
  <a href="https://dertoofficial.github.io/forager-coop-plus/">Project site</a> •
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases">Releases</a> •
  <a href="https://discord.gg/v2qHvSBtUx">Discord</a>
</p>

---

## English

**Forager Co-op Plus** is an open-source online multiplayer mod for Forager 4.1.9 on Steam for Windows. Plus improves the co-op menus with automatic English and Russian localization, a pixel font with Cyrillic support, and localized connection messages.

Playing with friends? See the [online co-op guide](https://dertoofficial.github.io/forager-coop-plus/#play) for hosting a Classic world, inviting Steam friends, and joining over LAN. The inherited mode is designed for one host and up to three guests and is still being tested in Plus.

This repository is maintained by **dertoofficial**. Forager Co-op Plus is a community fork of [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop). The upstream MIT notice is preserved unchanged in [LICENSE](LICENSE). Project attributions are listed in [NOTICE](NOTICE.md), and Plus branding guidance is in [BRANDING](BRANDING.md).

### Community

Join the [Forager Co-op Plus Discord](https://discord.gg/v2qHvSBtUx) to ask questions, get help, report bugs, share ideas, and find people to play with.

### Plus features

- Automatic English and Russian localization
- Custom pixel-art Cyrillic font
- Pixel-art button icons
- Improved text alignment
- Adaptive button text sizing
- Redesigned co-op menu typography
- Connection status and errors in English and Russian

### Screenshots from dev.11

| English | Russian |
| :---: | :---: |
| ![English UI](assets/screenshots/menu-en.png) | ![Russian UI](assets/screenshots/menu-ru.png) |

### Requirements

- Windows
- Forager 4.1.9 on Steam
- A legitimate copy of Forager for each player
- Classic game mode

### Installation

Check [GitHub Releases](https://github.com/dertoofficial/forager-coop-plus/releases) for published Plus builds. To try the development version, follow the build instructions below.

1. Build the mod from source.
2. Close Forager.
3. Place version.dll next to Forager.exe.
4. Launch the game and select COOP.

Back up your saves before testing.

### Building from source

The `main` branch builds **dev.14-alpha.4** (protocol 25). Use the same build for everyone and a copy of your world. Downgrading an updated save to dev.13 has not been verified. See the [test matrix](docs/coop/DEV14-TESTS.md).

Requires Git and Visual Studio Build Tools with the C++ x86 toolset.

```powershell
git clone --recursive https://github.com/dertoofficial/forager-coop-plus.git
cd forager-coop-plus
powershell -File native\build.ps1 -Version dev.14-alpha.4
powershell -File tools\gametest\dev14.ps1
```

The DLL is written to `native/build/version.dll`. The second command runs offline tests without launching Forager.

### Roadmap

- [x] Project rebranding
- [x] Automatic Russian localization
- [x] Custom pixel font
- [x] Improved UI and button icons
- [ ] Multiplayer playtesting
- [ ] Complete in-game localization
- [ ] Synchronization improvements
- [ ] Connection stability improvements
- [ ] First public alpha release

> This project is in active alpha development. The inherited multiplayer functionality has not yet been fully tested in Plus.

---

## Русский

**Forager Co-op Plus** — неофициальный мод для совместной игры по сети в Forager 4.1.9 для Steam на Windows. В Plus обновлено меню кооператива, добавлены русский и английский интерфейс, пиксельный шрифт с кириллицей и переводы сообщений о подключении.

[Как играть в Forager с друзьями](https://dertoofficial.github.io/forager-coop-plus/ru/#play): создание мира Classic, приглашения через Steam и подключение по локальной сети. Унаследованный режим рассчитан на хоста и до трёх гостей и ещё проверяется в Plus.

Репозиторий поддерживает **dertoofficial**. Forager Co-op Plus — самостоятельная версия мода, созданная на основе [Forager Co-op автора melogo5](https://github.com/melogo5/forager-coop) и развиваемая сообществом. Уведомление исходного проекта MIT сохранено без изменений в [LICENSE](LICENSE). Атрибуции собраны в [NOTICE](NOTICE.md), правила использования названия и графики Plus — в [BRANDING](BRANDING.md).

### Сообщество

Заходите на [Discord-сервер Forager Co-op Plus](https://discord.gg/v2qHvSBtUx), чтобы задать вопрос, получить помощь, сообщить об ошибке, предложить идею или найти компанию для игры.

### Особенности Plus

- Автоматическое переключение русского и английского языков
- Собственный пиксельный кириллический шрифт
- Пиксельные иконки кнопок
- Улучшенное выравнивание текста
- Автоматическая подгонка размеров надписей
- Обновлённое оформление меню кооператива
- Статусы и ошибки подключения на русском и английском

### Требования

- Windows
- Forager 4.1.9 в Steam
- Лицензионная копия игры у каждого игрока
- Классический режим игры

### Установка

Опубликованные сборки Plus ищите в [релизах GitHub](https://github.com/dertoofficial/forager-coop-plus/releases). Для тестирования версии в разработке используйте инструкцию по сборке. [Страница проекта на русском](https://dertoofficial.github.io/forager-coop-plus/ru/).

1. Соберите мод из исходного кода.
2. Закройте Forager.
3. Поместите version.dll рядом с Forager.exe.
4. Запустите игру и выберите COOP.

Перед тестированием сделайте резервную копию сохранений.

### Статус разработки

Ветка `main` содержит **dev.14-alpha.4** с протоколом 25. В ней есть выброс и передача предметов, настройки общего прогресса, пинг по Tab и выдача пропущенных наград из сундуков. В игре используется штатный шрифт Forager. Нажатие «Всё» выбирает стопку, «Выбросить» кладёт её в мир. Для удаления нажмите «Удалить» повторно до конца отсчёта.

Поставьте одинаковую сборку всем игрокам и используйте копию мира. Возврат обновлённого сохранения на dev.13 пока не проверен. [Сборка и автономные тесты](#building-from-source) · [Результаты и сценарии](docs/coop/DEV14-TESTS.md) · [План разработки](docs/coop/GDD.md)

---

Forager Co-op Plus is an unofficial community project based on [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop).

[MIT License](LICENSE)

This repository is maintained by **dertoofficial**. The original Forager Co-op by melogo5 remains credited and its MIT license is preserved. See [BRANDING.md](BRANDING.md) for project identity and [NOTICE.md](NOTICE.md) for third-party attributions.
