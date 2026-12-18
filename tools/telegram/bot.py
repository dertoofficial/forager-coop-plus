"""Private support inbox and opt-in testing for Forager Co-op Plus."""
import json
import re
import secrets
import sqlite3
import urllib.error
import urllib.request
from pathlib import Path


class TelegramError(Exception):
    def __init__(self, code, retry=0):
        self.code = code
        self.retry = retry
        super().__init__(f"Telegram HTTP {code}")


class Telegram:
    def __init__(self, token):
        if not re.fullmatch(r"[0-9]{5,20}:[A-Za-z0-9_-]{30,100}", token):
            raise ValueError("Check the BotFather token / Проверьте токен BotFather")
        self._base = "https://api.telegram.org/bot" + token + "/"

    def __call__(self, method, **params):
        req = urllib.request.Request(self._base + method, json.dumps(params).encode(),
                                     {"Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(req, timeout=40) as response:
                data = json.load(response)
        except urllib.error.HTTPError as exc:
            try:
                data = json.load(exc)
            except ValueError:
                raise TelegramError(exc.code) from None
        except (OSError, ValueError):
            raise TelegramError(0) from None
        if not data.get("ok"):
            raise TelegramError(data.get("error_code", 0), data.get("parameters", {}).get("retry_after", 0))
        return data["result"]


def button(label, action):
    return {"text": label, "callback_data": action}


def lang(user):
    return user.get("language_code", "").startswith("ru")


def name(user):
    handle = user.get("username")
    return ("@" + handle if handle else user.get("first_name", "Player")) + f" · {user['id']}"


class Desk:
    def __init__(self, api, db):
        self.api = api
        self.db = db
        self.db.row_factory = sqlite3.Row
        self.db.executescript("""
            CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL);
            CREATE TABLE IF NOT EXISTS tickets (
                id INTEGER PRIMARY KEY AUTOINCREMENT, uid INTEGER NOT NULL, label TEXT NOT NULL,
                ru INTEGER NOT NULL, kind TEXT NOT NULL, body TEXT NOT NULL, state TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS prompts (uid INTEGER PRIMARY KEY, action TEXT NOT NULL);
        """)
        self.owner = int(self.get("owner", 0))
        self.code = secrets.token_urlsafe(24) if not self.owner else None

    def get(self, key, default=""):
        row = self.db.execute("SELECT value FROM settings WHERE key=?", (key,)).fetchone()
        return row[0] if row else default

    def set(self, key, value):
        self.db.execute("INSERT OR REPLACE INTO settings VALUES (?,?)", (key, str(value)))

    def send(self, uid, text, *rows):
        params = {"chat_id": uid, "text": text, "link_preview_options": {"is_disabled": True}}
        if rows:
            params["reply_markup"] = {"inline_keyboard": rows}
        self.api("sendMessage", **params)

    def prompt(self, uid, action=""):
        self.db.execute("INSERT OR REPLACE INTO prompts VALUES (?,?)", (uid, action))

    def home(self, uid, ru):
        self.prompt(uid)
        if uid == self.owner:
            return self.send(uid, "Forager Co-op Plus · Панель автора",
                [button("Заявки", "list:beta:0"), button("Вопросы", "list:ask:0")],
                [button("Тестировщики", "list:team:0"), button("Загрузить альфу", "upload")],
                [button("Снять сборку с выдачи", "unpublish")])
        return self.send(uid, "Forager Co-op Plus\n" + (
            "Заявку или вопрос увидит автор вместе с вашим именем пользователя и ID Telegram. Ответ придёт сюда."
            if ru else "The maintainer receives your request, Telegram username and ID. Replies arrive here."),
            [button("Участвовать в бета-тесте" if ru else "Join the beta", "beta")],
            [button("Задать вопрос" if ru else "Ask a question", "ask"),
             button("Моя сборка" if ru else "My build", "build")],
            [button("Выйти из бета-теста" if ru else "Leave beta", "leave")])

    def ticket(self, number):
        return self.db.execute("SELECT * FROM tickets WHERE id=?", (number,)).fetchone()

    def card(self, t):
        n = t["id"]
        actions = [button("Ответить", f"reply:{n}")]
        if t["kind"] == "beta" and t["state"] == "open":
            actions += [button("Принять", f"approve:{n}"), button("Отклонить", f"decline:{n}")]
        elif t["state"] == "approved":
            actions += [button("Исключить", f"decline:{n}")]
        elif t["kind"] == "ask" and t["state"] == "open":
            actions += [button("Закрыть", f"close:{n}")]
        topic = "Бета-тест" if t["kind"] == "beta" else "Вопрос"
        self.send(self.owner, f"#{n} · {topic}\n{t['label']}\n\n{t['body']}", actions, [button("Меню", "home")])

    def inbox(self, kind, offset):
        tickets = self.db.execute(
            "SELECT * FROM tickets WHERE kind=? AND state=? ORDER BY id DESC LIMIT 6 OFFSET ?",
            ("ask" if kind == "ask" else "beta", "approved" if kind == "team" else "open", offset)
        ).fetchall()
        rows = [[button(f"#{t['id']} · {t['label']}"[:55], f"show:{t['id']}")] for t in tickets[:5]]
        if len(tickets) > 5:
            rows.append([button("Дальше", f"list:{kind}:{offset+5}")])
        rows.append([button("Меню", "home")])
        self.send(self.owner, "Выберите обращение" if tickets else "Список пуст", *rows)

    def admin(self, action, message, pending):
        uid = self.owner
        listing = re.fullmatch(r"list:(ask|team|beta):(\d{1,9})", action)
        if listing:
            self.prompt(uid)
            return self.inbox(listing[1], int(listing[2]))
        if action == "upload":
            self.prompt(uid, "upload")
            return self.send(uid, "Отправьте version.dll документом. Укажите версию в подписи. Сборку смогут получить принятые участники через /build.", [button("Отмена", "home")])
        if action == "unpublish":
            self.prompt(uid)
            self.set("build", "")
            return self.send(uid, "Выдача сборки остановлена.", [button("Меню", "home")])
        if not action and pending == "upload":
            document = message.get("document", {})
            if document.get("file_name") != "version.dll" or not message.get("caption", "").strip():
                return self.send(uid, "Нужен файл version.dll с версией в подписи.", [button("Отмена", "home")])
            self.set("build", document["file_id"])
            self.set("version", message["caption"].strip()[:150])
            self.prompt(uid)
            return self.send(uid, "Сборка доступна тестировщикам по /build.", [button("Меню", "home")])
        match = re.fullmatch(r"(show|reply|answer|approve|decline|close):(\d{1,12})", action or pending)
        if not match:
            return self.home(uid, True)
        task, number = match.groups()
        t = self.ticket(int(number))
        if not t:
            return self.home(uid, True)
        if task == "show":
            self.prompt(uid)
            return self.card(t)
        if task == "reply":
            self.prompt(uid, f"answer:{number}")
            return self.send(uid, f"Ответ для {t['label']} · #{number}\nНапишите одно сообщение.", [button("Отмена", "home")])
        if task == "answer" and not action:
            text = message.get("text", "").strip()
            if not 1 <= len(text) <= 3500:
                return self.send(uid, "Нужен текст до 3500 символов.")
            self.send(t["uid"], ("Ответ" if t["ru"] else "Reply") + f" #{number}\n\n{text}",
                      [button("Задать вопрос" if t["ru"] else "Ask a question", "ask")])
            if t["kind"] == "ask":
                self.db.execute("UPDATE tickets SET state='closed' WHERE id=?", (number,))
            self.prompt(uid)
            return self.send(uid, f"Отправлено · #{number}", [button("Меню", "home")])
        if task == "close" and t["kind"] == "ask":
            self.db.execute("UPDATE tickets SET state='closed' WHERE id=?", (number,))
            return self.home(uid, True)
        if task not in ("approve", "decline") or t["kind"] != "beta" or (
                t["state"] != "open" and not (task == "decline" and t["state"] == "approved")):
            return self.home(uid, True)
        approved = task == "approve"
        self.db.execute("UPDATE tickets SET state=? WHERE id=?", ("approved" if approved else "closed", number))
        self.prompt(uid)
        if approved:
            self.send(t["uid"], "Вы в команде! Для получения альфы нажмите /build." if t["ru"]
                      else "You’re on the team! Use /build to get the alpha.")
        else:
            self.send(t["uid"], "Заявка на бета-тест закрыта." if t["ru"] else "Your beta application was closed.")
        return self.home(uid, True)

    def player(self, user, action, message, pending):
        uid = user["id"]
        def tr(en, ru):
            return ru if lang(user) else en
        back = [button(tr("Menu", "Меню"), "home")]
        active = self.db.execute("SELECT * FROM tickets WHERE uid=? AND kind='beta' AND state IN ('open','approved')",
                                 (uid,)).fetchone()
        if action == "leave":
            if active:
                self.db.execute("UPDATE tickets SET state='closed' WHERE id=?", (active["id"],))
            self.prompt(uid)
            return self.send(uid, tr("Beta access is off.", "Участие в бета-тесте отключено."), back)
        if action == "build":
            if not active or active["state"] != "approved":
                return self.send(uid, tr("Builds are for approved testers.", "Сборки доступны после одобрения заявки."), back)
            if not self.get("build"):
                return self.send(uid, tr("No preview is available yet.", "Сейчас нет сборки для теста."), back)
            # Testers must be able to save the DLL locally. Check membership on every request.
            return self.api("sendDocument", chat_id=uid, document=self.get("build"),
                            caption=self.get("version") + "\n" + tr("Use a copy of a world. Match builds across all PCs.",
                            "Играйте на копии мира. У всех игроков должна быть одна сборка."))
        if action in ("beta", "ask"):
            if action == "beta" and active:
                return self.send(uid, tr("Approved. Use /build.", "Заявка принята. Нажмите /build.") if active["state"]=="approved"
                                 else tr("Your application is pending.", "Заявка уже у автора."), back)
            self.prompt(uid, action)
            tip = tr("Can you test as a host or guest? How many players?", "Сможете проверить хост или гостя? Сколько игроков?") if action == "beta" else tr("Write your question.", "Напишите вопрос.")
            return self.send(uid, tip + "\n" + tr("The maintainer will see your Telegram ID and username. Send text only.",
                "Автор увидит ваш ID и имя в Telegram. Отправьте одно текстовое сообщение."), back)
        if not action and pending in ("beta", "ask"):
            text = message.get("text", "").strip()
            if not 1 <= len(text) <= 3000:
                return self.send(uid, tr("Send 1–3000 characters.", "Нужен текст от 1 до 3000 символов."), back)
            count = self.db.execute("SELECT count(*) FROM tickets WHERE uid=? AND state='open' AND kind='ask'", (uid,)).fetchone()[0]
            if (pending == "beta" and active) or (pending == "ask" and count >= 3):
                return self.send(uid, tr("Please wait for a reply.", "Дождитесь ответа автора."), back)
            n = self.db.execute("INSERT INTO tickets(uid,label,ru,kind,body,state) VALUES(?,?,?,?,?,'open')",
                                (uid, name(user), lang(user), pending, text)).lastrowid
            self.prompt(uid)
            self.card(self.ticket(n))
            return self.send(uid, tr("Received", "Отправлено") + f" · #{n}", back)
        return self.home(uid, lang(user))

    def handle(self, update):
        callback = update.get("callback_query", {})
        msg = callback.get("message", {}) if callback else update.get("message", {})
        user = callback.get("from") if callback else msg.get("from")
        if not user or user.get("is_bot") or msg.get("chat", {}).get("type") != "private" or msg["chat"]["id"] != user["id"]:
            return
        uid = user["id"]
        text = msg.get("text", "").strip()
        if not self.owner:
            if not callback and text == "/start " + self.code:
                self.set("owner",uid)
                # A transient Telegram error sending the first menu must not undo pairing.
                self.db.commit()
                self.owner = uid
                self.code = None
                self.home(uid, True)
            elif not callback and text in ("/start beta", "/start ask", "/beta", "/ask", "/build"):
                # Public links may already be live while the owner is still pairing.
                # Collect no tickets or personal details before a private owner is linked.
                self.send(uid, ("Заявки и вопросы пока принимаем в Discord. Попробуйте снова позже."
                                if lang(user) else "Please use Discord for applications and questions until the bot is ready."),
                          [{"text": "Discord", "url": "https://discord.gg/v2qHvSBtUx"}])
            return
        if callback:
            try:
                self.api("answerCallbackQuery", callback_query_id=callback["id"])
            except TelegramError:
                pass
            action = callback.get("data", "home")
        else:
            action = text.split()[0][1:].split("@")[0] if text.startswith("/") else ""
            if text in ("/start beta", "/start ask"):
                action = text.split()[1]
        pending = self.db.execute("SELECT action FROM prompts WHERE uid=?", (uid,)).fetchone()
        pending = pending[0] if pending else ""
        if uid == self.owner:
            self.admin(action, msg, pending)
        else:
            self.player(user, action, msg, pending)


def serve(token, folder, status, stop):
    api = Telegram(token)
    bot = api("getMe")
    if api("getWebhookInfo").get("url"):
        raise ValueError("Webhook already in use / У этого бота уже есть webhook")
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(folder / f"{bot['id']}.sqlite3")
    try:
        desk = Desk(api, db)
        url = "https://t.me/" + bot["username"]
        if not desk.owner:
            status("Open the private owner link / Откройте личную ссылку владельца",url+"?start="+desk.code)
        else:
            status("Online / Бот работает",url)
        for locale, labels in [("",["Menu","Apply for beta","Ask a question","Get test build","Leave beta"]),
                               ("ru",["Меню","Участвовать в тесте","Задать вопрос","Скачать альфу","Выйти из теста"])]:
            api("setMyCommands", language_code=locale, commands=[
                {"command":cmd,"description":description}
                for cmd,description in zip(["start","beta","ask","build","leave"],labels)])
        while not stop.is_set():
            try:
                updates = api("getUpdates",offset=int(desk.get("offset",0)),timeout=20,
                              allowed_updates=["message","callback_query"])
                for update in updates:
                    if stop.is_set():
                        return
                    was_bound = desk.owner
                    with db:
                        try:
                            desk.handle(update)
                        except TelegramError as exc:
                            if exc.code not in (400,403):
                                raise
                            if desk.owner:
                                status(f"Telegram {exc.code} · Delivery failed / Ошибка доставки",url)
                                sender = update.get("callback_query") or update.get("message", {})
                                if sender.get("from", {}).get("id") == desk.owner:
                                    desk.prompt(desk.owner)
                                    try:
                                        desk.send(desk.owner, "Доставка не удалась. Проверьте, доступен ли получатель.",
                                                  [button("Меню", "home")])
                                    except TelegramError as notice:
                                        if notice.code not in (400, 403):
                                            raise
                        desk.set("offset",update["update_id"]+1)
                    if not was_bound and desk.owner:
                        status("Online / Бот работает",url)
            except TelegramError as exc:
                if exc.code not in (0,429,500,502,503,504):
                    raise
                stop.wait(max(3,exc.retry))
    finally:
        db.close()
