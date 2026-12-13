# Changelog

Player-facing changes in Forager Co-op Plus. Earlier entries describe the original Forager Co-op releases.

## v0.1.0-plus-dev.14-alpha.6

### Инвентарь

- «Выбросить» теперь находится под основными действиями в карточке предмета. Нажмите один раз, чтобы выбросить один предмет, или удерживайте **Shift** при нажатии, чтобы выбросить всю стопку. В рюкзаке действуют те же правила.
- После выброса последнего предмета карточка закрывается. При передаче другу по-прежнему можно указать количество. «Удалить» требует второго нажатия в течение трёх секунд.
- В настройках мира сократили подпись до «Ресурсы» и изменили отрисовку русских букв на дробных масштабах.

### Inventory

- **Drop** now sits below the other actions on the item card. Click once for one item or hold **Shift** and click for the whole stack. The same controls work in My Bag.
- Dropping the last item closes the card. You can still choose a quantity when giving items to a friend. **Delete** requires a second click within three seconds.
- Shortened the Russian resource label and adjusted Cyrillic rendering at fractional UI scales.

Network protocol 25 is unchanged.

## v0.1.0-plus-dev.14-alpha.5

Стабильность совместной игры: надёжнее сохраняются персонажи гостей, передаются действия на станках и загружается копия мира.

- Keep separate character files when guests choose the same long name.
- Send crafting updates to other guests after the host accepts the station owner.
- Verify and capture the complete world before sending it to guests. A failed capture leaves the host's saves intact.
- Limit network work per game step and stop co-op startup if required game hooks cannot be installed.
- Keep the same network protocol, 25.

## v0.1.0-plus-dev.14-alpha.4

Первая публичная альфа Forager Co-op Plus. В ней доступны передача и выброс предметов, настройки общего прогресса, список игроков с пингом по Tab и награды для вернувшихся игроков. Интерфейс в мире использует штатный шрифт Forager. Понадобится Steam-версия Forager 4.1.9 для Windows.

- Choose shared or personal progression, skills, coins and resource drops before guests join. Returning players can catch up on shared levels and missed chest rewards.
- Click a nearby player to give items. Select an amount or the entire stack and choose Drop to leave items on the ground. Delete requires a second click during the three-second countdown.
- In-world controls use Forager's language font. Notices fade on a small translucent background. The drop controls capture clicks through release, including when the stack disappears.
- Hold Tab to check latency or enable overhead ping in settings. Keep the selected stack after using food while items remain.
- Use the same Plus version on every PC and back up your world before upgrading.

## v0.1.6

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
