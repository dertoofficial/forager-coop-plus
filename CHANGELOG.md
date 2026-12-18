# Changelog

Player-facing changes in Forager Co-op Plus. Earlier entries describe the original Forager Co-op releases.

## Unreleased

### Alpha.8

**RC** means release candidate. These builds are available to testers before a public release. Use the same DLL on every PC, and test with a copy of a Classic world.

#### RC 3 · Inventory and guest progress

- Using an item keeps the remaining stack selected, even after a delayed inventory refresh. This works in solo play, as host and as a guest.
- A first-time guest starts with the four root skills when skills are personal. Personal levels start at 1. Returning guests still get points for missed shared levels. Saved progress is checked before the guest joins.
- Pile counts stay steady as items move. The Russian skill tree label no longer has stray pixels under the first letter.
- A short update card appears once per version. In **RC 3 + UI 1**, the book in the upper right of the main menu opens the Plus history. Select a version, scroll or use the arrow keys. Press Esc to close it. Protocol 26 is unchanged.

#### RC 2 · Save slots and thrown items

- The host stays bound to the selected world. A guest may write only to its own temporary slot. Existing saves are protected when temporary files are cleaned up.
- Dropped items fly in a short arc and bounce on landing. Counts use the Forager resource font. Identical items in one tile share a number, and single items have no label.
- Use the same build for everyone. The throw event changed between RC 1 and RC 2, even though both identify as protocol 26.

#### RC 1 · Islands

- The host supplies the land map. Invalid and all-water scans are rejected. Terrain changes are checked against the current zone, and pending map updates are cleared when the session ends.
- Protocol 26 replaces protocol 25. RC builds cannot connect to the original Preview or alpha.7.

#### Preview · Larger groups

- The host can test up to seven guests, eight players including the host. The default stays at three guests. Steam and LAN use the same limit. The original Preview used protocol 25.

### Альфа 8

**RC** означает «кандидат на выпуск». Эти сборки выходят для тестировщиков до публичного релиза. У всех игроков должна быть одинаковая DLL. Для теста используйте копию классического мира.

#### RC 3 · Инвентарь и прогресс гостей

- После использования предмета оставшаяся стопка остаётся выбранной, даже если карточка обновилась с задержкой. Исправление работает в одиночной игре, у хоста и у гостей.
- При личном дереве новому гостю доступны четыре начальных навыка. Личный уровень начинается с первого. При общем уровне вернувшийся игрок получает очки за пропущенные уровни. Сохранённый прогресс проверяется до входа в игру.
- Счётчики стопок больше не дрожат при движении предметов. Из подписи «Дерево навыков» убраны лишние точки под «Д».
- Краткие новости появляются один раз для каждой версии. В **RC 3 + UI 1** нажмите на книгу справа сверху в главном меню, чтобы открыть историю Plus. Версии можно выбирать мышью, колёсиком или стрелками. Esc закрывает журнал. Протокол остался прежним, 26.

#### RC 2 · Сохранения и выброс предметов

- Хост сохраняет мир в выбранном слоте. Гость может писать только в свой временный слот. При очистке временных файлов проверяется, принадлежит ли слот гостевой копии.
- Предмет летит по дуге и слегка подпрыгивает при падении. Число над одинаковыми предметами в клетке рисуется шрифтом добычи Forager. Над одиночным предметом цифры нет.
- Всем игрокам нужна одна сборка. Между RC 1 и RC 2 изменились данные о выбросе предметов, хотя обе версии используют протокол 26.

#### RC 1 · Острова

- Карту суши передаёт хост. Повреждённые карты и карты целиком из воды отклоняются. Изменения земли сверяются с текущей зоной, а отложенные обновления сбрасываются в конце сеанса.
- Протокол 26 сменил 25. Сборки RC несовместимы с первой Preview и alpha.7.

#### Preview · Больше игроков

- Хост может увеличить лимит до семи гостей. Вместе с хостом получится восемь игроков. По умолчанию гостевых мест три. Ограничение одинаковое для Steam и локальной сети. Первая Preview работала на протоколе 25.

### Alpha.7 · Item labels

- Drop uses Forager's outlined font. Delete shows a countdown. Identical items in one tile share a count. Nearby numbers are spaced apart where possible. Protocol 25.

### Альфа 7 · Подписи предметов

- У кнопки «Выбросить» игровой шрифт с контуром. На кнопке «Удалить» виден обратный отсчёт. Одинаковые предметы в клетке получают общий счётчик. Числа над соседними стопками по возможности разнесены. Протокол 25.

## v0.1.0-plus-dev.14-alpha.6

### Inventory

- **Drop** now sits below the other actions on the item card. Click once for one item or hold **Shift** and click for the whole stack. The same controls work in My Bag.
- Dropping the last item closes the card. You can still choose a quantity when giving items to a friend. **Delete** requires a second click within three seconds.
- Shortened the Russian resource label and adjusted Cyrillic rendering at fractional UI scales.

Network protocol 25 is unchanged.

### Инвентарь

- «Выбросить» теперь находится под основными действиями в карточке предмета. Нажмите один раз, чтобы выбросить один предмет, или удерживайте **Shift** при нажатии, чтобы выбросить всю стопку. В рюкзаке действуют те же правила.
- После выброса последнего предмета карточка закрывается. При передаче другу по-прежнему можно указать количество. «Удалить» требует второго нажатия в течение трёх секунд.
- В настройках мира сократили подпись до «Ресурсы» и изменили отрисовку русских букв на дробных масштабах.

Сетевой протокол остался прежним, 25.

## v0.1.0-plus-dev.14-alpha.5

### Stability

- Keep separate character files when guests choose the same long name.
- Send crafting updates to other guests after the host accepts the station owner.
- Verify and capture the complete world before sending it to guests. A failed capture leaves the host's saves intact.
- Limit network work per game step and stop co-op startup if required game hooks cannot be installed.
- Keep the same network protocol, 25.

### Стабильность

- У гостей с одинаковыми длинными именами отдельные файлы персонажей.
- Остальные гости получают изменения крафта после подтверждения хостом, кто работает на станке.
- Перед отправкой проверяется полная копия мира. При ошибке чтения сохранения хоста остаются на месте.
- Обработка сетевых данных ограничена на каждом шаге. При сбое подключения обязательных функций игры кооператив не запускается.
- Сетевой протокол остался прежним, 25.

## v0.1.0-plus-dev.14-alpha.4

### First public Plus alpha

Requires Forager 4.1.9 on Steam for Windows.

- Choose shared or personal progression, skills, coins and resource drops before guests join. Returning players can catch up on shared levels and missed chest rewards.
- Click a nearby player to give items. Select an amount or the entire stack and choose Drop to leave items on the ground. Delete requires a second click during the three-second countdown.
- In-world controls use Forager's language font. Notices fade on a small translucent background. The drop controls capture clicks through release, including when the stack disappears.
- Hold Tab to check latency or enable overhead ping in settings. Keep the selected stack after using food while items remain.
- Use the same Plus version on every PC and back up your world before upgrading.

### Первая публичная альфа Plus

Нужна Forager 4.1.9 из Steam для Windows.

- До входа гостей можно выбрать личный или общий прогресс, навыки, монеты и добычу. При возвращении игрок получает очки за пропущенные общие уровни и награды из сундуков.
- Нажмите на игрока рядом, чтобы передать предметы. При выбросе можно выбрать количество или всю стопку. Для удаления подтвердите действие в течение трёх секунд.
- Интерфейс использует шрифт игры. Уведомления плавно исчезают. Кнопки выброса перехватывают нажатие до отпускания, даже когда стопка закончилась.
- Удерживайте Tab для просмотра пинга или включите его над игроками. После еды сохраняется выбор непустой стопки.
- Установите одну версию на всех компьютерах и заранее сделайте копию мира.

## v0.1.6

### Original Forager Co-op

All players need v0.1.6: it does not play with v0.1.5.

### New

- **Bonk.** Swing your pickaxe at another player up close: they are flattened for a moment, with stars over the head
  and a bonk sound. No damage.
- **/dance** in the chat: your character dances to a chiptune tune. Works alone too; any movement key stops it.
- **Friendly fire from bombs.** The blast of your bomb hurts the other players in its reach.
- **The Void together.** Every player goes into the host's Void level: the same islands and enemies, one timer, and
  the leaderboard for everyone at the end.

### Fixed

- **Puzzles work in co-op**: skull island (gem sockets, skull braziers), the sleeping princess, the eye statue, the
  gem puzzle, the three bells, the desert's battery and dig spot, the fire island's pillars and burning chests, the
  frozen chest. Each is solved once for everyone and gives one chest.
- A gem in a socket can be taken out only by the player who put it in.
- Sword aim and sword hits on the other players; fireballs and explosions are seen by everyone.
- Ice rod shots and what they freeze are seen by every player.
- Signs say the same thing to every player, each in their own game language.
- A guest's craft at a furnace or another station is no longer lost; a station is freed when its crafter walks away.
- In-game text no longer shows icons in place of some letters.
- The game checks the world the host sends before loading it.

### For testers (host only)

- `/puzzlereset <n>` sets a puzzle back; `/chestremove` removes a puzzle chest.

Thanks to @justberlim for the puzzle fixes and to @Caf3z1n for the world checks.

### Оригинальный Forager Co-op

Для совместной игры всем нужна v0.1.6. Подключение с v0.1.5 недоступно.

- Удар киркой по игроку рядом на мгновение сплющивает его со звёздочками и звуком без урона. Команда `/dance` включает танец до первого движения. Взрывы бомб задевают товарищей.
- В Пустоте у всех совпадают уровень хоста, острова, враги, таймер и итоговая таблица.
- Головоломки с черепами, спящей принцессой, глазом, камнями, колоколами, батареей, раскопками, огненными столбами, горящими и замёрзшим сундуками теперь решаются один раз на всех. Вынуть камень может только тот, кто его вставил.
- Исправлены прицеливание и попадания мечом, отображение огня, взрывов, ледяных выстрелов и заморозки. Надписи читаются на языке каждого игрока.
- Крафт гостя сохраняется, а станок освобождается при уходе игрока. Исправлены значки вместо букв и добавлена проверка полученного мира.
- Для проверок хост может сбросить головоломку через `/puzzlereset <n>` и убрать её сундук через `/chestremove`.

Спасибо @justberlim за головоломки и @Caf3z1n за проверки мира.
