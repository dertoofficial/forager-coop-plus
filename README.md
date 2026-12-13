
<p align="center">
  <img src="assets/logo.png" width="600" alt="Forager Co-op Plus">
</p>

<h1 align="center">Forager Co-op Plus</h1>

<p align="center">
  An unofficial online co-op mod for Forager on Steam (Windows).
</p>

<p align="center">
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.4"><b>Download dev.14-alpha.4 · Скачать dev.14-alpha.4</b></a>
  · <a href="https://github.com/dertoofficial/forager-coop-plus/releases">All releases · Все релизы</a>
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
  <img src="https://img.shields.io/badge/platform-Windows-0078D6">
  <img src="https://img.shields.io/badge/language-C%2B%2B-00599C">
  <img src="https://img.shields.io/badge/license-MIT-green">
  <img src="https://img.shields.io/github/stars/dertoofficial/forager-coop-plus">
</p>

<p align="center">
  <a href="#english">English</a> •
  <a href="#русский">Русский</a> •
  <a href="https://dertoofficial.github.io/forager-coop-plus/">Project site</a> •
  <a href="https://discord.gg/v2qHvSBtUx">Discord</a>
</p>

---

## English

**Forager Co-op Plus** is an open-source online multiplayer mod for Forager 4.1.9 on Steam for Windows. Plus improves the co-op menus with automatic English and Russian localization, a pixel font with Cyrillic support, and localized connection messages.

Host a Classic world for up to three guests and connect through Steam invites or LAN. [Online co-op guide](https://dertoofficial.github.io/forager-coop-plus/#play)

This repository is maintained by **dertoofficial**. Forager Co-op Plus is a community fork of [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop). The upstream MIT notice is preserved unchanged in [LICENSE](LICENSE). Project attributions are listed in [NOTICE](NOTICE.md), and Plus branding guidance is in [BRANDING](BRANDING.md).

### Community

Join the [Forager Co-op Plus Discord](https://discord.gg/v2qHvSBtUx) to ask questions, get help, report bugs, share ideas, and find people to play with.

### Plus features

- Choose shared or personal progression, skills, coins and resource drops before guests join.
- Give items to nearby players or drop items in the world for others to pick up.
- Returning players can receive missed shared skill points and chest rewards.
- Hold **Tab** to see player latency. Enable overhead ping in co-op settings.
- English and Russian co-op menus and connection messages. In-world labels use the game's font.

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

Download the compiled `version.dll` from the [dev.14-alpha.4 pre-release](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.4).

1. Close Forager.
2. Place `version.dll` next to `Forager.exe`.
3. Launch the game and select **COOP**.

Use the same Plus version on every PC. Back up your world before upgrading.

### Building from source

Requires Git and Visual Studio Build Tools with the C++ x86 toolset.

```powershell
git clone --recursive https://github.com/dertoofficial/forager-coop-plus.git
cd forager-coop-plus
powershell -File native\build.ps1
```

The DLL is written to `native/build/version.dll`. [Build options](native/README.md)

---

## Русский

**Forager Co-op Plus** — неофициальный мод для совместной игры по сети в Forager 4.1.9 для Steam на Windows. В Plus обновлено меню кооператива, добавлены русский и английский интерфейс, пиксельный шрифт с кириллицей и переводы сообщений о подключении.

В мире Classic могут играть хост и до трёх гостей. Подключайтесь через приглашение Steam или по локальной сети. [Как играть с друзьями](https://dertoofficial.github.io/forager-coop-plus/ru/#play)

Репозиторий поддерживает **dertoofficial**. Forager Co-op Plus — самостоятельная версия мода, созданная на основе [Forager Co-op автора melogo5](https://github.com/melogo5/forager-coop) и развиваемая сообществом. Уведомление исходного проекта MIT сохранено без изменений в [LICENSE](LICENSE). Атрибуции собраны в [NOTICE](NOTICE.md), правила использования названия и графики Plus — в [BRANDING](BRANDING.md).

### Сообщество

Заходите на [Discord-сервер Forager Co-op Plus](https://discord.gg/v2qHvSBtUx), чтобы задать вопрос, получить помощь, сообщить об ошибке, предложить идею или найти компанию для игры.

### Особенности Plus

- Хост выбирает общие и личные правила для опыта, навыков, монет и добычи до подключения гостей.
- Предметы можно передать игроку рядом или выбросить в мир, где их подберёт другой игрок.
- Вернувшиеся участники могут получить пропущенные очки за общие уровни и награды из сундуков.
- Удерживайте **Tab**, чтобы увидеть пинг. Пинг над игроками можно включить в настройках кооператива.
- Меню и сообщения о подключении доступны на русском и английском. Надписи в мире используют шрифт игры.

### Требования

- Windows
- Forager 4.1.9 в Steam
- Лицензионная копия игры у каждого игрока
- Классический режим игры

### Установка

Скачайте готовую `version.dll` из раздела **Assets** на странице [предрелиза dev.14-alpha.4](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.4).

1. Закройте Forager.
2. Поместите `version.dll` рядом с `Forager.exe`.
3. Запустите игру и выберите **COOP**.

Поставьте одинаковую версию Plus всем игрокам. Перед обновлением сделайте резервную копию мира. Для возврата на старую версию используйте сохранение, сделанное до обновления.
