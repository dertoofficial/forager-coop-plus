
<p align="center">
  <img src="assets/logo.png" width="600" alt="Forager Co-op Plus">
</p>

<h1 align="center">Forager Co-op Plus</h1>

<p align="center">
  An enhanced multiplayer experience for Forager.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-alpha-orange">
  <img src="https://img.shields.io/badge/version-dev.11-blue">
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

**Forager Co-op Plus** is a community-developed multiplayer modification for Forager, focused on improving the co-op experience, localization and user interface.

### Plus features

- Automatic English and Russian localization
- Custom pixel-art Cyrillic font
- Pixel-art button icons
- Improved text alignment
- Adaptive button text sizing
- Redesigned co-op menu typography

### Screenshots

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
powershell -File native\build.ps1 -Version "0.1.0-plus-dev.11"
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

**Forager Co-op Plus** — неофициальная модификация Forager, направленная на улучшение совместной игры, интерфейса и локализации.

### Особенности Plus

- Автоматическое переключение русского и английского языков
- Собственный пиксельный кириллический шрифт
- Пиксельные иконки кнопок
- Улучшенное выравнивание текста
- Автоматическая подгонка размеров надписей
- Обновлённое оформление меню кооператива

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

Forager Co-op Plus is an unofficial community project.

[MIT License](LICENSE)
