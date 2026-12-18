# Changelog

Player-facing changes in Forager Co-op Plus. Earlier entries describe the original Forager Co-op releases.

## Unreleased

### Alpha.8 preview · RC 3

- Using an item keeps the remaining stack selected even if the inventory refreshes late. This applies to solo play, hosts and guests.
- A short update card appears once per Plus version in the main menu. It fades automatically.
- New guests with personal skills start with the four available roots. A personal level starts at 1. Shared levels still grant missed points.
- The Russian skill tree label keeps its full name without the stray pixels. Counts over nearby piles stay in place as the sprites move.
- World saves stay tied to the host slot. A guest can save only in its temporary working slot. Invalid or all-water terrain snapshots are ignored.
- Thrown items follow a short arc and bounce on landing. Nearby stacks of the same item share a count in each tile, using Forager's resource font. Single items keep a clear view.
- The host can test up to seven guests. The default stays at three. The preview uses **protocol 26**. Use the same preview build on every PC and a copy of your world.

### Тестовая alpha.8 · RC 3

- После еды инвентарь сохраняет выбор стопки, даже если карточка обновилась с задержкой. Исправление действует в одиночной игре, у хоста и у гостей.
- Краткий список изменений появляется в главном меню один раз для каждой версии Plus и плавно исчезает.
- При личном дереве у нового гостя доступны четыре начальных навыка. Личный уровень начинается с первого. При общем уровне игроку по-прежнему начисляются пропущенные очки.
- Подпись «Дерево навыков» снова полная. Лишние точки под «Д» убраны. Счётчики соседних стопок остаются на месте при движении предметов.
- Сохранения закреплены за слотом хоста. Гость сохраняет игру только в своём временном слоте. Повреждённые карты и карты целиком из воды отклоняются.
- Предмет летит по дуге и слегка подпрыгивает при падении. Число над одинаковыми предметами в одной клетке суммируется и рисуется шрифтом добычи Forager. У одиночного предмета цифры нет.
- Хост может увеличить лимит с трёх до семи гостей. В сборке действует **протокол 26**. Для теста используйте копию мира и одинаковые сборки.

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
