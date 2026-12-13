"""Small local launcher. The token only lives in this process."""
import os
import queue
import threading
import tkinter as tk
from tkinter import ttk
import webbrowser
from pathlib import Path

from bot import serve, TelegramError


def main():
    root = tk.Tk()
    root.title("Forager Co-op Plus · Telegram")
    root.resizable(False, False)
    layout = ttk.Frame(root, padding=22)
    layout.grid()
    status = tk.StringVar(value="Paste the BotFather token here / Вставьте токен BotFather в это окно")
    ttk.Label(layout, text="Forager Co-op Plus", font=("Segoe UI",16,"bold")).grid(sticky="w")
    ttk.Label(layout, textvariable=status, wraplength=485).grid(sticky="w",pady=(8,12))
    entry = ttk.Entry(layout, width=62, show="•")
    entry.grid(sticky="ew")
    ttk.Label(layout, text="The token stays in memory. Keep the window open while the bot runs.\n"
                          "Токен хранится в памяти. Оставьте окно открытым для работы бота.").grid(sticky="w",pady=10)
    actions = ttk.Frame(layout)
    actions.grid(sticky="ew")
    messages = queue.Queue()
    stop = threading.Event()
    folder = Path(os.environ.get("LOCALAPPDATA", Path.home()))/"ForagerCoopPlusBot"

    def work(token):
        try:
            serve(token,folder,lambda note,url: messages.put((note,url)),stop)
        except TelegramError as exc:
            messages.put((f"Telegram {exc.code} · Check connection and token / Проверьте сеть и токен",""))
        except ValueError:
            messages.put(("Check the token and webhook / Проверьте токен и webhook",""))
        except Exception:
            messages.put(("Cannot start the bot / Не удалось запустить бота",""))

    def start():
        token = entry.get().strip()
        if not token:
            entry.focus_set()
            return
        entry.delete(0,tk.END)
        entry.configure(state="disabled")
        go.configure(state="disabled")
        status.set("Connecting / Подключение…")
        threading.Thread(target=work,args=(token,),daemon=True).start()

    def update():
        while not messages.empty():
            note,url = messages.get()
            status.set(note)
            if url:
                open_button.configure(text="Link owner / Привязать владельца" if "?start=" in url
                                      else "Open bot / Открыть бота",state="normal",
                                      command=lambda link=url:webbrowser.open(link))
                if "?start=" not in url:
                    public.set(url)
            else:
                open_button.configure(state="disabled",command=lambda:None)
                go.configure(state="normal")
                entry.configure(state="normal")
                public.set("")
        root.after(250,update)

    go = ttk.Button(actions,text="Start / Запустить",command=start)
    go.grid(row=0,column=0)
    open_button = ttk.Button(actions,text="Link owner / Привязать владельца",state="disabled")
    open_button.grid(row=0,column=1,padx=10)
    ttk.Button(actions,text="BotFather",command=lambda:webbrowser.open("https://t.me/BotFather")).grid(row=0,column=2)
    public = tk.StringVar()
    ttk.Label(layout,text="Public link after setup / Публичная ссылка после привязки").grid(sticky="w",pady=(15,4))
    ttk.Entry(layout,textvariable=public,state="readonly",width=62).grid(sticky="ew")
    entry.focus_set()
    root.bind("<Return>", lambda event: go.invoke())
    root.protocol("WM_DELETE_WINDOW",lambda:(stop.set(),root.destroy()))
    update()
    root.mainloop()


if __name__ == "__main__":
    main()
