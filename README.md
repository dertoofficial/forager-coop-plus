# Forager Co-op Plus

[![Forager Co-op Plus](assets/branding/cover.png)](https://dertoofficial.github.io/forager-coop-plus/)

**Play Forager with friends in one shared world. Up to 4 players over Steam or LAN.**

[![Download alpha.6 for Windows](https://img.shields.io/badge/DOWNLOAD-alpha.6%20%7C%20version.dll-2d684b?style=for-the-badge)](https://github.com/dertoofficial/forager-coop-plus/releases/download/v0.1.0-plus-dev.14-alpha.6/version.dll)

[Русский](#русский) · [Website & player guide](https://dertoofficial.github.io/forager-coop-plus/) · [Release notes and checksum](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6) · [Discord](https://discord.gg/v2qHvSBtUx)

## One world for your whole party

Invite friends into a Classic world over Steam or LAN. Build islands together, trade supplies and return to the same world with your own character.

| World rules | Item sharing | Returning players |
| --- | --- | --- |
| Choose shared or personal XP, skills, coins and resource drops before guests join. | Hand a friend part of a stack or leave supplies on the ground for pickup. | Catch up on shared levels and collect missed chest rewards when you rejoin. |

[See the interface](https://dertoofficial.github.io/forager-coop-plus/#showcase) · [Explore the 3D island](https://dertoofficial.github.io/forager-coop-plus/#world) · [Join the beta team](https://t.me/foragercoopbot?text=%5BBeta%5D%20I%20would%20like%20to%20test%20the%20next%20build.%0APlayers%3A%20%0ARole%3A%20%0ASteam%20or%20LAN%3A%20)

## Play together

Each player needs Forager 4.1.9 on Steam for Windows and the same Plus build. **Back up your world before upgrading.** This release is an alpha.

1. Close Forager. Download `version.dll` from **Assets** on the [dev.14-alpha.6 release page](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6).
2. In Steam, open **Forager → Manage → Browse local files**. Place the DLL next to `Forager.exe`.
3. Launch the game. The host selects **COOP → CREATE** and opens a Classic world.
4. Press **F2** in the world to invite friends through Steam. On LAN, guests can select the host from the **COOP** server list.

[Connection help](https://dertoofficial.github.io/forager-coop-plus/#troubleshooting) · [Report a bug](https://github.com/dertoofficial/forager-coop-plus/issues) · [Find a group on Discord](https://discord.gg/v2qHvSBtUx)

To uninstall, close the game and remove the `version.dll` you added.

## Controls

| Action | In the game |
| --- | --- |
| Drop one item | Click **Drop** at the bottom of the item card. |
| Drop a stack | Hold **Shift** and click **Drop**. |
| Give items | Click a nearby player, select an item and quantity, then choose **Give**. |
| Delete an item | Click **Delete** twice within three seconds. This destroys the item. |
| Check ping | Hold **Tab** for the roster or enable overhead ping in settings. |
| Change world rules | Open the gear in the top right as host before guests join. |

## Test the next alpha

[**Apply on Telegram**](https://t.me/foragercoopbot?text=%5BBeta%5D%20I%20would%20like%20to%20test%20the%20next%20build.%0APlayers%3A%20%0ARole%3A%20%0ASteam%20or%20LAN%3A%20) · [Ask the maintainer](https://t.me/foragercoopbot?text=%5BQuestion%5D%20Forager%20Co-op%20Plus%0A) · [Beta guide](https://dertoofficial.github.io/forager-coop-plus/#beta)

Test upcoming alphas with friends. Send your group size, role and connection type (Steam or LAN). We’ll reply in the same chat. Use a copy of your world and the same build on every PC. [Report a bug or contact the team](https://dertoofficial.github.io/forager-coop-plus/support/?lang=en&topic=bug) · [Discord](https://discord.gg/v2qHvSBtUx)

The [source preview](docs/multiplayer.md) uses protocol 26 and supports an experimental limit of seven guests. **Public alpha.6 uses protocol 25 and supports three guests.** The two builds cannot join the same session.

<details>
<summary>Alpha.8 preview · See the in-game changelog</summary>

Open the book in the upper right of the main menu to browse previous versions. Choose a release with the mouse, scroll wheel or arrow keys. Press Esc to return.

![In-game release history in English](assets/screenshots/changelog-en.png)

![A short update summary shown once in the main menu](assets/screenshots/updates-en.png)

</details>

## Development

[Build the DLL](native/README.md) · [Architecture](docs/multiplayer.md) · [Website](docs/site.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

[Changelog](CHANGELOG.md) · [Build history](https://github.com/dertoofficial/forager-coop-plus/actions) · [Telegram news](https://t.me/foragercoop)

Maintained by [dertoofficial](https://github.com/dertoofficial). Based on [Forager Co-op by melogo5](https://github.com/melogo5/forager-coop).

[MIT license](LICENSE) · [Credits](NOTICE.md) · [Project identity](BRANDING.md)

---

## Русский

**Играйте в Forager с друзьями в одном мире. До 4 игроков через Steam или локальную сеть.**

[![Скачать alpha.6 для Windows](https://img.shields.io/badge/%D0%A1%D0%9A%D0%90%D0%A7%D0%90%D0%A2%D0%AC-alpha.6%20%7C%20version.dll-2d684b?style=for-the-badge)](https://github.com/dertoofficial/forager-coop-plus/releases/download/v0.1.0-plus-dev.14-alpha.6/version.dll)

[English](README.md) · [Сайт и руководство](https://dertoofficial.github.io/forager-coop-plus/ru/) · [Релиз и контрольная сумма](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6) · [Discord](https://discord.gg/v2qHvSBtUx)

## Один мир для всей команды

Пригласите друзей в классический мир через Steam или локальную сеть. Вместе стройте острова, делитесь добычей и возвращайтесь в тот же мир со своим персонажем.

| Правила мира | Обмен предметами | Возвращение в игру |
| --- | --- | --- |
| Хост выбирает, как делить опыт, навыки, монеты и ресурсы. | Передайте часть стопки напарнику рядом или оставьте предметы на земле. | Получите пропущенные очки за общие уровни и награды из сундуков при входе. |

[Интерфейс](https://dertoofficial.github.io/forager-coop-plus/ru/#showcase) · [Остров в 3D](https://dertoofficial.github.io/forager-coop-plus/ru/#world) · [Стать тестировщиком](https://t.me/foragercoopbot?text=%5B%D0%91%D0%B5%D1%82%D0%B0%5D%20%D0%A5%D0%BE%D1%87%D1%83%20%D0%BF%D1%80%D0%BE%D0%B2%D0%B5%D1%80%D0%B8%D1%82%D1%8C%20%D0%BD%D0%BE%D0%B2%D1%83%D1%8E%20%D1%81%D0%B1%D0%BE%D1%80%D0%BA%D1%83.%0A%D0%98%D0%B3%D1%80%D0%BE%D0%BA%D0%BE%D0%B2%3A%20%0A%D0%A0%D0%BE%D0%BB%D1%8C%3A%20%0ASteam%20%D0%B8%D0%BB%D0%B8%20LAN%3A%20)

## Установка и подключение

Каждому игроку нужны Forager 4.1.9 из Steam для Windows и одинаковая версия Plus. Это альфа. **Перед обновлением сделайте резервную копию мира.**

1. Закройте Forager. Скачайте `version.dll` из раздела **Assets** на [странице dev.14-alpha.6](https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6).
2. В библиотеке Steam нажмите правой кнопкой на Forager и выберите **Управление → Просмотреть локальные файлы**. Поместите DLL рядом с `Forager.exe`.
3. Запустите игру. Хост выбирает **COOP → Создать** и открывает классический мир.
4. В мире нажмите **F2**, чтобы отправить приглашение через Steam. В локальной сети гости могут выбрать мир в списке серверов.

Чтобы удалить мод, закройте игру и уберите добавленную `version.dll` из папки Forager.

## Управление

| Действие | Как выполнить |
| --- | --- |
| Выбросить один предмет | Нажмите **«Выбросить»** внизу карточки предмета. |
| Выбросить стопку | Удерживайте **Shift** и нажмите **«Выбросить»**. |
| Передать предметы | Нажмите ЛКМ по игроку рядом, выберите предмет и количество, затем нажмите **«Передать»**. |
| Удалить предмет | Нажмите **«Удалить»** дважды за три секунды. Предмет исчезнет без возможности подбора. |
| Посмотреть пинг | Удерживайте **Tab**. В настройках можно включить пинг над игроками. |
| Изменить правила мира | До входа гостей хост открывает шестерёнку справа сверху и настраивает опыт, навыки, монеты и ресурсы. |

## Тестирование следующей альфы

[**Подать заявку в Telegram**](https://t.me/foragercoopbot?text=%5B%D0%91%D0%B5%D1%82%D0%B0%5D%20%D0%A5%D0%BE%D1%87%D1%83%20%D0%BF%D1%80%D0%BE%D0%B2%D0%B5%D1%80%D0%B8%D1%82%D1%8C%20%D0%BD%D0%BE%D0%B2%D1%83%D1%8E%20%D1%81%D0%B1%D0%BE%D1%80%D0%BA%D1%83.%0A%D0%98%D0%B3%D1%80%D0%BE%D0%BA%D0%BE%D0%B2%3A%20%0A%D0%A0%D0%BE%D0%BB%D1%8C%3A%20%0ASteam%20%D0%B8%D0%BB%D0%B8%20LAN%3A%20) · [Задать вопрос автору](https://t.me/foragercoopbot?text=%5B%D0%92%D0%BE%D0%BF%D1%80%D0%BE%D1%81%5D%20Forager%20Co-op%20Plus%0A) · [Условия теста](https://dertoofficial.github.io/forager-coop-plus/ru/#beta)

Попробуйте новую альфу с друзьями до выхода на GitHub. Напишите, сколько вас, кто будет хостом и как вы подключаетесь. Ответим в том же чате. Для теста возьмите копию мира и одну сборку на всех. [Сообщить об ошибке или связаться с командой](https://dertoofficial.github.io/forager-coop-plus/support/?lang=ru&topic=bug) · [Discord](https://discord.gg/v2qHvSBtUx)

В [тестовой сборке из исходников](docs/multiplayer.md#русский) действует протокол 26. Хост может увеличить лимит до семи гостей. **В публичной alpha.6 действует протокол 25 и лимит в три гостя.** Эти сборки несовместимы в одной сессии.

<details>
<summary>Тестовая alpha.8 · Журнал изменений в игре</summary>

Книга справа сверху в главном меню открывает историю версий. Выбирайте сборку мышью, колёсиком или стрелками. Нажмите Esc, чтобы вернуться.

![Журнал изменений Plus на русском языке](assets/screenshots/changelog-ru.png)

![Краткая карточка изменений при первом запуске версии](assets/screenshots/updates-ru.png)

</details>

## Для разработчиков

[Сборка DLL](native/README.md#русский) · [Архитектура](docs/multiplayer.md#русский) · [Сайт](docs/site.md#русский) · [Участие в разработке](CONTRIBUTING.md#русский) · [Безопасность](SECURITY.md#русский)

## Помощь и обновления

- [Решение проблем с подключением](https://dertoofficial.github.io/forager-coop-plus/ru/#troubleshooting) и [отчёты об ошибках](https://github.com/dertoofficial/forager-coop-plus/issues).
- [Discord](https://discord.gg/v2qHvSBtUx) для вопросов и поиска напарников. [Telegram](https://t.me/foragercoop) для новостей и обновлений.
- [Сборка из исходников](native/README.md) и [история изменений](CHANGELOG.md).

Проект поддерживает [dertoofficial](https://github.com/dertoofficial). В основе мода — [Forager Co-op автора melogo5](https://github.com/melogo5/forager-coop).

[Лицензия MIT](LICENSE) · [Авторы и компоненты](NOTICE.md) · [Название и графика](BRANDING.md)
