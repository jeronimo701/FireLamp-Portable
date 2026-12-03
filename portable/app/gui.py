"""Native Windows UI; every operation uses the bundled offline runtime."""
import json
import os
from pathlib import Path
import queue
import sys
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

sys.path.insert(0, str(Path(__file__).resolve().parent))
import backend


class Builder:
    def __init__(self, root):
        self.root = root
        root.title("FireLamp 3.8.1 · S2 Mini Builder")
        root.geometry("960x860")
        root.minsize(900, 810)
        self.messages = queue.Queue()
        self.busy = False
        self.last_image = None
        self.vars = {}
        self.buttons = []
        style = ttk.Style(root)
        if "vista" in style.theme_names():
            style.theme_use("vista")
        style.configure("Title.TLabel", font=("Segoe UI", 20, "bold"))
        style.configure("Hint.TLabel", foreground="#555b68")
        content = ttk.Frame(root, padding=22)
        content.pack(fill="both", expand=True)
        ttk.Label(content, text="FireLamp 3.8.1 / S2 Mini", style="Title.TLabel").pack(anchor="w")
        ttk.Label(content, text="Настроить → собрать образ → прошить. Интернет не требуется.",
                  style="Hint.TLabel").pack(anchor="w", pady=(4, 16))
        body = ttk.Frame(content)
        body.pack(fill="x")
        left = ttk.Frame(body)
        left.pack(side="left", fill="both", expand=True)
        matrix = ttk.LabelFrame(left, text="Лента или матрица WS2812", padding=12)
        matrix.pack(fill="x")
        self.field(matrix, 0, "Ширина, светодиодов", "width", 16)
        self.field(matrix, 1, "Высота (для ленты — 1)", "height", 16)
        self.field(matrix, 2, "GPIO данных", "led_gpio", 18, backend.GPIO)
        self.field(matrix, 3, "Порядок цветов", "color_order", "GRB", backend.COLORS)
        self.field(matrix, 4, "Лимит тока, мА", "current_ma", 2000)
        flags = ttk.Frame(matrix)
        flags.grid(row=5, column=0, columnspan=2, sticky="w", pady=(8, 0))
        self.check(flags, "Змейка", "snake", True).pack(side="left", padx=(0, 12))
        self.check(flags, "Вертикальная раскладка", "vertical", False).pack(side="left")
        flags2 = ttk.Frame(matrix)
        flags2.grid(row=6, column=0, columnspan=2, sticky="w", pady=(5, 0))
        self.check(flags2, "Отразить X", "hflip", False).pack(side="left", padx=(0, 12))
        self.check(flags2, "Отразить Y", "vflip", False).pack(side="left")

        controls = ttk.LabelFrame(left, text="Управление", padding=12)
        controls.pack(fill="x", pady=(10, 0))
        self.check(controls, "Кнопка", "button", True).grid(row=0, column=0, sticky="w")
        self.field(controls, 1, "GPIO кнопки (BOOT = 0)", "button_gpio", 0, backend.GPIO)
        self.check(controls, "Нажатие замыкает на GND", "button_active_low", True).grid(
            row=2, column=0, columnspan=2, sticky="w", pady=(4, 8))
        self.check(controls, "Энкодер", "encoder", False).grid(row=3, column=0, sticky="w")
        self.field(controls, 4, "GPIO A", "encoder_a", 35, backend.GPIO)
        self.field(controls, 5, "GPIO B", "encoder_b", 36, backend.GPIO)

        right = ttk.Frame(body, padding=(20, 0, 0, 0))
        right.pack(side="right", fill="y")
        ttk.Label(right, text="Wemos / LOLIN S2 Mini", font=("Segoe UI", 11, "bold")).pack(anchor="w")
        ttk.Label(right, text="ESP32-S2 · 4 МБ Flash\n78 эффектов · BOOT-кнопка",
                  style="Hint.TLabel").pack(anchor="w", pady=(5, 14))
        self.preview = tk.Canvas(right, width=225, height=170, background="#131b2c", highlightthickness=0)
        self.preview.pack()
        self.total = ttk.Label(right, text="", style="Hint.TLabel")
        self.total.pack(anchor="w", pady=(6, 12))
        ttk.Label(right, text="Исключены из прошивки:\nHUB75, MP3, TM1637,\nдатчики и внешние RTC.",
                  style="Hint.TLabel").pack(anchor="w")
        self.check(right, "Пересобрать исходники", "recompile", False).pack(anchor="w", pady=(18, 2))
        ttk.Label(right, text="Обычно готово за несколько секунд.\nПересборка исходников занимает дольше.",
                  style="Hint.TLabel").pack(anchor="w")
        presets = ttk.Frame(right)
        presets.pack(fill="x", pady=(14, 0))
        self.button(presets, "Открыть профиль", self.load).pack(side="left")
        self.button(presets, "Сохранить", self.save).pack(side="left", padx=(5, 0))

        self.button(right, "Схема подключения", lambda: os.startfile(backend.BUNDLE / "wiring-s2mini.svg")).pack(anchor="w", pady=(8, 0))

        modes = ttk.Frame(content)
        modes.pack(fill="x", pady=(12, 0))
        ttk.Label(modes, text="Что записать:").pack(side="left")
        self.mode_names = {"Только прошивку": "app", "Только LittleFS": "littlefs", "Полностью": "full"}
        self.mode = tk.StringVar(value="Только прошивку")
        mode_box = ttk.Combobox(modes, textvariable=self.mode, values=tuple(self.mode_names), state="readonly", width=22)
        mode_box.pack(side="left", padx=8)
        self.buttons.append(mode_box)
        self.preserve = tk.BooleanVar(value=True)
        preserve_box = ttk.Checkbutton(modes, text="LittleFS: сохранять настройки с платы", variable=self.preserve)
        preserve_box.pack(side="left")
        self.buttons.append(preserve_box)
        self.mode_hint = tk.StringVar()
        def update_hint(*_):
            mode = self.mode_names[self.mode.get()]
            self.mode_hint.set({
                "app": "Сохраняются LittleFS и NVS. Параметры профиля выше не применяются.",
                "littlefs": "Сохраняются приложение и NVS. " + ("Настройки LittleFS читаются с платы перед записью." if self.preserve.get() else "Файлы и настройки LittleFS заменяются профилем выше."),
                "full": "Стирается вся память. Записываются приложение, LittleFS и выбранный профиль."
            }[mode])
        self.mode.trace_add("write", update_hint)
        self.preserve.trace_add("write", update_hint)
        update_hint()
        ttk.Label(content, textvariable=self.mode_hint, style="Hint.TLabel", wraplength=860).pack(anchor="w", pady=(5, 0))

        actions = ttk.Frame(content)
        actions.pack(fill="x", pady=(16, 6))
        ttk.Label(actions, text="Плата:").pack(side="left")
        self.port = tk.StringVar()
        self.port_box = ttk.Combobox(actions, textvariable=self.port, width=20, state="readonly")
        self.port_box.pack(side="left", padx=(6, 5))
        self.buttons.append(self.port_box)
        self.button(actions, "Обновить", self.refresh_ports).pack(side="left")
        self.button(actions, "Собрать образ", lambda: self.start(False)).pack(side="right")
        self.button(actions, "Записать выбранное", lambda: self.start(True)).pack(side="right", padx=8)
        ttk.Label(content, text="Между 3.8.1 и 4.2 переходите через «Полностью». LittleFS сохраняет настройки только при записи из билдера.",
                  style="Hint.TLabel").pack(anchor="w", pady=(0, 8))
        self.status = tk.StringVar(value="Готов к работе")
        ttk.Label(content, textvariable=self.status).pack(anchor="w")
        self.progress = ttk.Progressbar(content, mode="indeterminate")
        self.progress.pack(fill="x", pady=(5, 7))
        self.log = tk.Text(content, height=8, wrap="word", font=("Consolas", 9),
                           state="disabled", relief="solid", borderwidth=1)
        self.log.pack(fill="both", expand=True)
        self.button(content, "Открыть папку результата", self.open_result).pack(anchor="e", pady=(6, 0))
        self.refresh_ports()
        for key in ("width", "height", "snake", "vertical", "hflip", "vflip"):
            self.vars[key].trace_add("write", lambda *_: self.draw_preview())
        self.draw_preview()
        root.after(100, self.drain)
        root.protocol("WM_DELETE_WINDOW", self.close)

    def field(self, parent, row, label, key, value, options=None):
        ttk.Label(parent, text=label).grid(row=row, column=0, sticky="w", pady=3, padx=(0, 14))
        var = tk.StringVar(value=str(value))
        self.vars[key] = var
        if options:
            widget = ttk.Combobox(parent, textvariable=var, values=tuple(map(str, options)), width=12, state="readonly")
        else:
            widget = ttk.Entry(parent, textvariable=var, width=15)
        widget.grid(row=row, column=1, sticky="ew", pady=3)
        self.buttons.append(widget)
        parent.columnconfigure(1, weight=1)

    def check(self, parent, text, key, default):
        self.vars[key] = tk.BooleanVar(value=default)
        widget = ttk.Checkbutton(parent, text=text, variable=self.vars[key])
        self.buttons.append(widget)
        return widget

    def button(self, parent, text, command):
        widget = ttk.Button(parent, text=text, command=command)
        self.buttons.append(widget)
        return widget

    def configuration(self):
        cfg = dict(backend.DEFAULT)
        for key in cfg:
            if key in self.vars:
                value = self.vars[key].get()
                cfg[key] = int(value) if type(cfg[key]) is int else value
        return backend.validate(cfg)

    def draw_preview(self):
        self.preview.delete("all")
        try:
            w, h = int(self.vars["width"].get()), int(self.vars["height"].get())
            if w < 1 or h < 1:
                return
        except ValueError:
            return
        self.total.config(text=f"{w} × {h} = {w*h} светодиодов")
        # Show the geometry without allocating a widget for every LED.
        sx, sy = min(w, 24), min(h, 18)
        step = min(205/sx, 145/sy)
        ox, oy = (225-sx*step)/2, (170-sy*step)/2
        for y in range(sy):
            for x in range(sx):
                color = "#ff9e55" if (x, y) == (0, 0) else "#449dc4"
                self.preview.create_rectangle(ox+x*step+1, oy+y*step+1,
                                              ox+(x+1)*step-1, oy+(y+1)*step-1,
                                              fill=color, outline="")

    def refresh_ports(self):
        current = self.port.get()
        values = [f"{port} · {desc}" for port, desc, _, _ in backend.ports()]
        self.port_box["values"] = values
        if current in values:
            self.port.set(current)
        else:
            likely = [value for value in values if "COM1 ·" not in value]
            self.port.set(likely[0] if len(likely) == 1 else "")

    def save(self):
        try:
            cfg = self.configuration()
            folder = backend.BUNDLE / "profiles"
            folder.mkdir(exist_ok=True)
            path = filedialog.asksaveasfilename(initialdir=folder, defaultextension=".json", filetypes=[("Профиль", "*.json")])
            if path:
                Path(path).write_text(json.dumps(cfg, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
        except (ValueError, OSError) as exc:
            messagebox.showerror("Профиль", str(exc))

    def load(self):
        path = filedialog.askopenfilename(filetypes=[("Профиль", "*.json")])
        if not path:
            return
        try:
            cfg = backend.validate(json.loads(Path(path).read_text(encoding="utf-8")))
            for key, value in cfg.items():
                if key in self.vars:
                    self.vars[key].set(value)
        except (ValueError, OSError) as exc:
            messagebox.showerror("Профиль", str(exc))

    def start(self, program):
        if self.busy:
            return
        try:
            mode = self.mode_names[self.mode.get()]
            cfg = dict(backend.DEFAULT) if mode == "app" else self.configuration()
            preserve = self.preserve.get()
            port = self.port.get().split(" · ")[0]
            if program and not port:
                raise ValueError("Выберите COM-порт платы")
        except ValueError as exc:
            messagebox.showerror("Проверьте настройки", str(exc))
            return
        self.busy = True
        self.status.set("Сборка и прошивка…" if program else "Сборка образа…")
        for widget in self.buttons:
            widget.state(["disabled"])
        self.progress.start(12)
        recompile = self.vars["recompile"].get()
        def work():
            try:
                image = backend.build_image(cfg, recompile, lambda line: self.messages.put(("log", line)), mode=mode)
                self.last_image = image
                if program:
                    backend.flash(image, port, lambda line: self.messages.put(("log", line)), mode=mode, preserve_settings=preserve)
                self.messages.put(("done", "Прошивка завершена" if program else "Образ готов"))
            except Exception as exc:
                self.messages.put(("error", str(exc)))
        threading.Thread(target=work, daemon=True).start()

    def drain(self):
        while not self.messages.empty():
            kind, text = self.messages.get_nowait()
            self.log.config(state="normal")
            self.log.insert("end", text+"\n")
            self.log.see("end")
            self.log.config(state="disabled")
            if kind in ("done", "error"):
                self.busy = False
                self.progress.stop()
                for widget in self.buttons:
                    widget.state(["!disabled"])
                self.status.set(text)
                if kind == "error":
                    messagebox.showerror("Операция не завершена", text)
        self.root.after(100, self.drain)

    def open_result(self):
        path = self.last_image.parent if self.last_image else backend.BUNDLE / "output"
        path.mkdir(exist_ok=True)
        os.startfile(path)

    def close(self):
        if self.busy:
            messagebox.showinfo("Операция выполняется", "Дождитесь окончания сборки или прошивки.")
            return
        self.root.destroy()


if __name__ == "__main__":
    os.environ.update(backend.environment())
    root = tk.Tk()
    if "--smoke-test" in sys.argv:
        root.withdraw()
    app = Builder(root)
    if "--smoke-test" in sys.argv:
        root.update_idletasks()
        assert app.configuration() == backend.DEFAULT
        root.after(100, root.destroy)
    root.mainloop()
