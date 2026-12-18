# Telegram support and beta team

[Русский](#русский) · [Apply in @foragercoopbot](https://t.me/foragercoopbot?start=beta) · [Beta testing](https://dertoofficial.github.io/forager-coop-plus/#beta) · [Telegram Bot API](https://core.telegram.org/bots/api)

This optional tool runs on the maintainer's PC. Players only need Telegram. In a private chat, use **Join the beta** (`/beta`), **Ask a question** (`/ask`), **My build** (`/build`) or **Leave beta** (`/leave`). Use `/start` to return to the menu. The maintainer sees your username or display name, Telegram ID and message. Replies arrive in the same chat.

## Maintainer setup

1. Create a dedicated bot with `/newbot` in [@BotFather](https://t.me/BotFather). Use Python 3.10+ with Tk on Windows. From the project root run `py -3 -B tools/telegram/start.pyw`.
2. Paste the token into the masked field. Click **Start**, then **Link owner** and press **Start** in your private Telegram chat. Keep the first link private. The launcher shows the public address after pairing.
3. Leave the launcher open. Each launch needs the token again. Keep one copy running and use a bot without an active webhook. Publish the public address with `?start=beta` to open the application directly. Use `?start=ask` to open the question form. Until an owner is linked both forms direct players to Discord without accepting a ticket.
4. The owner's menu is in Russian. Use **Заявки** to approve or decline applications, **Вопросы → Ответить** to reply and **Тестировщики** to review or revoke access.
5. Select **Загрузить альфу**, then send the verified `version.dll` as a document with its version in the caption. Approved members can retrieve it with `/build`. **Снять сборку с выдачи** stops future downloads. Previously downloaded copies remain with recipients.

SQLite stores the owner ID, tickets, request status, current build reference and update offset under `%LOCALAPPDATA%\ForagerCoopPlusBot`. Protect this folder and keep it out of Git. The launcher keeps the token in memory. Run `py -3 -B tools/telegram/test_bot.py` to check the message flow offline.

## Русский

[Заявка через @foragercoopbot](https://t.me/foragercoopbot?start=beta) · [Бета-тест](https://dertoofficial.github.io/forager-coop-plus/ru/#beta) · [Интерфейс Telegram Bot API](https://core.telegram.org/bots/api)

Бот запускается на компьютере автора. Игроку достаточно Telegram. В личной переписке доступны **Участвовать в бета-тесте** (`/beta`), **Задать вопрос** (`/ask`), **Моя сборка** (`/build`) и **Выйти из бета-теста** (`/leave`). Вернуться в меню можно командой `/start`. Автор увидит имя пользователя или отображаемое имя, ID Telegram и текст обращения. Ответ придёт в этот же чат.

### Настройка для владельца

1. Создайте отдельного бота командой `/newbot` в [@BotFather](https://t.me/BotFather). Понадобится Python 3.10 или новее с Tk для Windows. Из корня репозитория запустите `py -3 -B tools/telegram/start.pyw`.
2. Вставьте токен в скрытое поле. Нажмите **Запустить → Привязать владельца**, затем **Start** в личной переписке. Первую ссылку никому не передавайте. После привязки приложение покажет публичный адрес.
3. Оставьте окно открытым. При каждом запуске токен вводится заново. Используйте один экземпляр бота без активного webhook. Добавьте `?start=beta` к публичному адресу, чтобы открывать сразу форму заявки. Для вопроса используйте `?start=ask`. До привязки владельца бот направляет игроков в Discord и не сохраняет обращения.
4. В разделе **Заявки** принимайте и отклоняйте заявки. В **Вопросах** нажмите **Ответить** и напишите сообщение. В разделе **Тестировщики** можно просмотреть команду и отозвать доступ.
5. Нажмите **Загрузить альфу** и отправьте проверенный файл `version.dll` документом с версией в подписи. Участники команды смогут получить его по `/build`. Кнопка **Снять сборку с выдачи** прекращает новые загрузки. Уже полученные копии останутся у участников.

В папке `%LOCALAPPDATA%\ForagerCoopPlusBot` хранится база SQLite с ID владельца, обращениями, статусами, ссылкой на файл в Telegram и номером следующего обновления. Ограничьте доступ к папке и держите её вне Git. Токен хранится в памяти программы. Команда `py -3 -B tools/telegram/test_bot.py` проверяет работу меню без подключения к Telegram.
