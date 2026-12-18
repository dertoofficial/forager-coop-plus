import sqlite3
import unittest

from bot import Desk, Telegram, TelegramError


class BotTest(unittest.TestCase):
    def setUp(self):
        self.db = sqlite3.connect(":memory:")
        self.addCleanup(self.db.close)
        self.events = []
        self.api = lambda method, **params: self.events.append((method,params))
        self.bot = Desk(self.api,self.db)
        self.invoke(1, "/start "+self.bot.code)
        self.assertEqual(self.bot.owner,1)

    def invoke(self, uid, text="", tap="", group=False, **extra):
        msg = {"from":{"id":uid,"language_code":"ru" if uid==1 else "en","username":f"test{uid}"},
               "chat":{"id":uid,"type":"group" if group else "private"},"text":text,**extra}
        with self.db:
            if tap:
                self.bot.handle({"callback_query":{"id":"c","from":msg["from"],"message":msg,"data":tap}})
            else:
                self.bot.handle({"message":msg})

    def apply(self):
        self.invoke(2,"/beta")
        self.invoke(2,"Two players")
        self.assertIn("@test2",self.events[-2][1]["text"])
        self.assertEqual(self.events[-2][1]["chat_id"],1)

    def test_binding(self):
        self.bot = Desk(self.api,self.db)
        self.invoke(2,"/start forged")
        self.assertEqual(self.bot.owner,1)
        self.assertIsNone(self.bot.code)

    def test_only_owner(self):
        self.apply()
        self.invoke(2,tap="approve:1")
        self.assertEqual(self.bot.ticket(1)["state"],"open")
        self.invoke(2,tap="list:beta:0")
        self.assertNotIn("Two players",self.events[-1][1]["text"])
        self.invoke(1,tap="approve:1",group=True)
        self.assertEqual(self.bot.ticket(1)["state"],"open")

    def test_reply_and_restart(self):
        self.invoke(4,tap="ask")
        self.invoke(4,"Can I host?")
        self.invoke(1,tap="reply:1")
        self.bot = Desk(self.api,self.db)
        self.invoke(1,"Yes")
        self.assertEqual(self.events[-2][1]["chat_id"],4)
        self.assertIn("Yes",self.events[-2][1]["text"])
        self.assertEqual(self.bot.ticket(1)["state"],"closed")

    def test_distribution(self):
        self.apply()
        self.invoke(1,tap="upload")
        self.invoke(1,document={"file_name":"version.dll","file_id":"preview"},caption="RC")
        self.invoke(2,"/build")
        self.assertNotEqual(self.events[-1][0],"sendDocument")
        self.invoke(1,tap="approve:1")
        self.invoke(2,tap="build")
        self.assertEqual(self.events[-1][0],"sendDocument")
        self.assertEqual(self.events[-1][1]["document"],"preview")
        self.assertFalse(self.events[-1][1].get("protect_content"))
        self.invoke(2,"/leave")
        self.invoke(1,tap="approve:1")
        self.invoke(2,"/build")
        self.assertNotEqual(self.events[-1][0],"sendDocument")

    def test_duplicate_and_cancel(self):
        self.apply()
        self.invoke(2,"/beta")
        self.invoke(2,"second")
        self.assertIsNone(self.bot.ticket(2))
        self.invoke(1,tap="reply:1")
        self.invoke(1,tap="home")
        self.invoke(1,"private")
        self.assertEqual(self.events[-1][1]["chat_id"],1)
        self.invoke(1,tap="decline:1")
        self.assertEqual(self.bot.ticket(1)["state"],"closed")

    def test_public_beta_link(self):
        self.invoke(3, "/start beta")
        self.assertIn("host or guest", self.events[-1][1]["text"])
        self.invoke(3, "Two players on LAN")
        self.assertEqual(self.bot.ticket(1)["kind"], "beta")
        self.assertEqual(self.events[-2][1]["chat_id"], 1)
        self.invoke(3, "/start beta")
        self.assertIn("pending", self.events[-1][1]["text"])

    def test_public_question_link(self):
        self.invoke(4, "/start ask")
        self.assertIn("Write your question", self.events[-1][1]["text"])
        self.invoke(4, "Can I play via LAN?")
        self.assertEqual(self.bot.ticket(1)["kind"], "ask")
        self.assertEqual(self.events[-2][1]["chat_id"], 1)

    def test_link_before_owner_setup(self):
        self.db.execute("DELETE FROM settings")
        self.db.commit()
        self.bot = Desk(self.api, self.db)
        for link in ("/start beta", "/start ask"):
            self.invoke(4, link)
            self.assertIn("Discord", self.events[-1][1]["text"])
            self.assertNotIn(self.bot.code, str(self.events[-1]))
        self.invoke(4, "a message")
        self.assertIsNone(self.bot.ticket(1))
        self.assertEqual(self.bot.owner, 0)
        self.invoke(1, "/start " + self.bot.code)
        self.assertEqual(self.bot.owner, 1)

    def test_missing_token(self):
        with self.assertRaises(ValueError):
            Telegram("")

    def test_pairing_survives_network_error(self):
        def offline(*args, **kwargs):
            raise TelegramError(503)
        self.db.execute("DELETE FROM settings")
        self.db.commit()
        self.bot = Desk(offline, self.db)
        self.invoke(2, "/start")
        self.invoke(2, "/start forged")
        self.invoke(2, "/start " + self.bot.code, group=True)
        self.assertEqual(self.bot.owner, 0)
        with self.assertRaises(TelegramError):
            self.invoke(1, "/start " + self.bot.code)
        self.assertEqual(Desk(self.api, self.db).owner, 1)

    def test_unpublish_cancels_pending_reply(self):
        self.apply()
        self.invoke(1, tap="reply:1")
        self.invoke(1, tap="unpublish")
        start = len(self.events)
        self.invoke(1, "unrelated")
        self.assertFalse(any(p.get("chat_id") == 2 for _, p in self.events[start:]))


if __name__ == "__main__":
    unittest.main()
