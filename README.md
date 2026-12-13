<p align="center">
  <img src="assets/logo.png" width="480" alt="Forager Co-op Plus">
</p>

<h1 align="center">Forager Co-op Plus</h1>

<p align="center">
  <a href="https://github.com/dertoofficial/forager-coop-plus/actions/workflows/native-checks.yml"><img src="https://github.com/dertoofficial/forager-coop-plus/actions/workflows/native-checks.yml/badge.svg?branch=main" alt="Windows build and tests"></a>
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6"><img src="https://img.shields.io/badge/Plus-dev.14--alpha.6-d78b32" alt="dev.14-alpha.6"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-25845d" alt="MIT license"></a>
</p>

<p align="center">
  Multiplayer expansion for Forager 4.1.9 · Up to 4 players · Steam for Windows
</p>

<p align="center">
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6"><b>Download version.dll</b></a> ·
  <a href="README.ru.md"><b>Русский</b></a> ·
  <a href="https://dertoofficial.github.io/forager-coop-plus/">Player guide</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases">Releases</a>
</p>

<p align="center">
  <a href="https://discord.gg/v2qHvSBtUx"><img src="assets/branding/join-discord.svg" width="195" alt="Discord"></a>
  <a href="https://t.me/foragercoop"><img src="assets/branding/join-telegram.svg" width="195" alt="Telegram"></a>
</p>

## One world for your whole party

Invite friends into a Classic world over Steam or LAN. Build islands together, trade supplies and return to the same world with your own character.

| World rules | Item sharing | Returning players |
| --- | --- | --- |
| Choose shared or personal XP, skills, coins and resource drops before guests join. | Hand a friend part of a stack or leave supplies on the ground for pickup. | Catch up on shared levels and collect missed chest rewards when you rejoin. |

## In the game

| Co-op settings shortcut · alpha.6 | Inventory actions · alpha.6 |
| :---: | :---: |
| [![Settings gear in the top right](assets/screenshots/gear-ru.jpg)](assets/screenshots/gear-ru.jpg) | [![Separate delete and drop actions](assets/screenshots/inventory-ru.png)](assets/screenshots/inventory-ru.png) |
| **English lobby · dev.11** | **Russian lobby · dev.11** |
| ![English menu](assets/screenshots/menu-en.png) | ![Russian menu](assets/screenshots/menu-ru.png) |

## Play together

Each player needs Forager 4.1.9 on Steam for Windows and the same Plus build. **Back up your world before upgrading.** This release is an alpha.

1. Close Forager. Download `version.dll` from **Assets** on the [dev.14-alpha.6 release page](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6).
2. In Steam, open **Forager → Manage → Browse local files**. Place the DLL next to `Forager.exe`.
3. Launch the game. The host selects **COOP → CREATE** and opens a Classic world.
4. Press **F2** in the world to invite friends through Steam. On LAN, guests can select the host from the **COOP** server list.

[Connection help](https://dertoofficial.github.io/forager-coop-plus/#troubleshooting) · [Report a bug](https://github.com/dertoofficial/forager-coop-plus/issues) · [Find a group on Discord](https://discord.gg/v2qHvSBtUx)

## Controls

| Action | In the game |
| --- | --- |
| Drop one item | Click **Drop** at the bottom of the item card. |
| Drop a stack | Hold **Shift** and click **Drop all**. |
| Give items | Click a nearby player, select an item and quantity, then choose **Give**. |
| Delete an item | Click **Delete** twice within three seconds. This destroys the item. |
| Check ping | Hold **Tab** for the roster or enable overhead ping in settings. |
| Change world rules | Open the gear in the top right as host before guests join. |

## Русский

[Скачать мод](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6) · [Установка и управление](README.ru.md) · [Как играть с друзьями](https://dertoofficial.github.io/forager-coop-plus/ru/#play)

В одном мире могут играть хост и до трёх гостей. В карточке предмета нажмите **«Выбросить»** для одной штуки или **Shift + ЛКМ** для всей стопки.

## Development

The source preview supports an experimental host limit of seven guests. The downloadable alpha.6 release supports four players including the host.

[Architecture and capacity](docs/multiplayer.md) · [Contributing](CONTRIBUTING.md) · [Build history](https://github.com/dertoofficial/forager-coop-plus/actions)


Install Git and Visual Studio Build Tools with the x86 C++ toolset. Run these commands in PowerShell.

```powershell
git clone --recursive https://github.com/dertoofficial/forager-coop-plus.git
cd forager-coop-plus
./native/build.ps1
./tools/gametest/dev14.ps1
```

The build writes `native/build/version.dll`. The offline suite runs without starting the game. See [build options](native/README.md), [native tests](native/tests) and [security reporting](SECURITY.md).

## Credits

Maintained by [dertoofficial](https://github.com/dertoofficial). Based on [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop).

[MIT license](LICENSE) · [Third-party notices](NOTICE.md) · [Project identity](BRANDING.md)
