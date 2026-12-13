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
  Сетевое расширение для Forager 4.1.9 · До 4 игроков · Steam для Windows
</p>

<p align="center">
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases/tag/v0.1.0-plus-dev.14-alpha.6"><b>Скачать version.dll</b></a> ·
  <a href="README.md">English</a> ·
  <a href="https://dertoofficial.github.io/forager-coop-plus/ru/">Руководство</a> ·
  <a href="CHANGELOG.md">Что нового</a> ·
  <a href="https://github.com/dertoofficial/forager-coop-plus/releases">Все версии</a>
</p>

<p align="center">
  <a href="https://discord.gg/v2qHvSBtUx"><img src="assets/branding/join-discord.svg" width="195" alt="Discord"></a>
  <a href="https://t.me/foragercoop"><img src="assets/branding/join-telegram.svg" width="195" alt="Telegram"></a>
</p>

## Один мир для всей команды

Пригласите друзей в классический мир через Steam или локальную сеть. Вместе стройте острова, делитесь добычей и возвращайтесь в тот же мир со своим персонажем.

| Правила мира | Обмен предметами | Возвращение в игру |
| --- | --- | --- |
| Хост выбирает, как делить опыт, навыки, монеты и ресурсы. | Передайте часть стопки напарнику рядом или оставьте предметы на земле. | Получите пропущенные очки за общие уровни и награды из сундуков при входе. |

## В игре

| Настройки кооператива · alpha.6 | Карточка предмета · alpha.6 |
| :---: | :---: |
| [![Шестерёнка справа сверху](assets/screenshots/gear-ru.jpg)](assets/screenshots/gear-ru.jpg) | [![Удаление и выброс](assets/screenshots/inventory-ru.png)](assets/screenshots/inventory-ru.png) |
| **Лобби на русском · dev.11** | **Лобби на английском · dev.11** |
| ![Русское меню](assets/screenshots/menu-ru.png) | ![Английское меню](assets/screenshots/menu-en.png) |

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
| Выбросить стопку | Удерживайте **Shift** и нажмите **«Выбросить всё»**. |
| Передать предметы | Нажмите ЛКМ по игроку рядом, выберите предмет и количество, затем нажмите **«Передать»**. |
| Удалить предмет | Нажмите **«Удалить»** дважды за три секунды. Предмет исчезнет без возможности подбора. |
| Посмотреть пинг | Удерживайте **Tab**. В настройках можно включить пинг над игроками. |
| Изменить правила мира | До входа гостей хост открывает шестерёнку справа сверху и настраивает опыт, навыки, монеты и ресурсы. |

## Экспериментальные сессии

В сборке из исходников хост может выбрать до семи гостей. По умолчанию доступно три места для гостей. В загружаемой alpha.6 лимит составляет четыре игрока вместе с хостом.

[Архитектура и запуск](docs/multiplayer.md) · [Участие в разработке](CONTRIBUTING.md)

## Помощь и обновления

- [Решение проблем с подключением](https://dertoofficial.github.io/forager-coop-plus/ru/#troubleshooting) и [отчёты об ошибках](https://github.com/dertoofficial/forager-coop-plus/issues).
- [Discord](https://discord.gg/v2qHvSBtUx) для вопросов и поиска напарников. [Telegram](https://t.me/foragercoop) для новостей и обновлений.
- [Сборка из исходников](native/README.md) и [история изменений](CHANGELOG.md).

Проект поддерживает [dertoofficial](https://github.com/dertoofficial). В основе мода — [Forager Co-op автора melogo5](https://github.com/melogo5/forager-coop).

[Лицензия MIT](LICENSE) · [Авторы и компоненты](NOTICE.md) · [Название и графика](BRANDING.md)
