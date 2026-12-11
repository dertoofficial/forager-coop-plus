
<p align="center">
  <img src="assets/logo.png" width="600" alt="Forager Co-op Plus">
</p>

<h1 align="center">Forager Co-op Plus</h1>

<p align="center">
  An enhanced multiplayer experience for Forager.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-alpha-orange">
  <img src="https://img.shields.io/badge/version-dev.13-blue">
  <img src="https://img.shields.io/badge/platform-Windows-0078D6">
  <img src="https://img.shields.io/badge/language-C%2B%2B-00599C">
  <img src="https://img.shields.io/badge/license-MIT-green">
  <img src="https://img.shields.io/github/stars/dertoofficial/forager-coop-plus">
</p>

<p align="center">
  <a href="#english">English</a> •
  <a href="#русский">Русский</a>
</p>

---

## English

Forager Co-op Plus is an unofficial Windows multiplayer mod for Forager, adding cooperative play with an improved interface and English and Russian localization.

This repository is maintained by **dertoofficial**. Forager Co-op Plus is a community fork of [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop). The upstream MIT notice is preserved unchanged in [LICENSE](LICENSE). Project attributions are listed in [NOTICE](NOTICE.md), and Plus branding guidance is in [BRANDING](BRANDING.md).

**Forager Co-op Plus** is a community-developed multiplayer modification for Forager, focused on improving the co-op experience, localization and user interface.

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

1. Build the mod from source.
2. Close Forager.
3. Place version.dll next to Forager.exe.
4. Launch the game and select COOP.

Back up your saves before testing.

### Building from source

Requires Git and Visual Studio Build Tools with the C++ x86 toolset.

```powershell
git clone --recursive https://github.com/dertoofficial/forager-coop-plus.git
cd forager-coop-plus
powershell -File native\build.ps1 -Version "0.1.0-plus-dev.13"
```

Output: `native/build/version.dll`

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

Репозиторий поддерживает **dertoofficial**. Forager Co-op Plus — общественный форк [Forager Co-op автора melogo5](https://github.com/melogo5/forager-coop). Уведомление исходного проекта MIT сохранено без изменений в [LICENSE](LICENSE). Атрибуции собраны в [NOTICE](NOTICE.md), правила использования названия и графики Plus — в [BRANDING](BRANDING.md).

**Forager Co-op Plus** — неофициальная модификация Forager, направленная на улучшение совместной игры, интерфейса и локализации.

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

1. Соберите мод из исходного кода.
2. Закройте Forager.
3. Поместите version.dll рядом с Forager.exe.
4. Запустите игру и выберите COOP.

Перед тестированием сделайте резервную копию сохранений.

### Статус разработки

Проект находится на стадии альфа-тестирования. Возможны ошибки, вылеты и проблемы синхронизации.

---

Forager Co-op Plus is an unofficial community project based on [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop).

[MIT License](LICENSE)

This repository is maintained by **dertoofficial**. The original Forager Co-op by melogo5 remains credited and its MIT license is preserved. See [BRANDING.md](BRANDING.md) for project identity and [NOTICE.md](NOTICE.md) for third-party attributions.
