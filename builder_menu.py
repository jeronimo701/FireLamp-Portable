# SPDX-License-Identifier: GPL-3.0-or-later
"""Interactive settings wizard. Uses the Python standard library only."""
import configparser
from pathlib import Path
import shutil


def run_menu(root, validate_pin):
    path = Path(root) / "settings.ini"
    cfg = configparser.ConfigParser()
    with path.open(encoding="utf-8-sig") as stream:
        cfg.read_file(stream)
    language = cfg.get("builder", "language", fallback="ru")

    def tr(ru, en):
        return ru if language == "ru" else en

    def choose(title, items, current):
        print("\n" + title)
        values = [value for value, label in items]
        default = values.index(current) + 1 if current in values else 1
        for i, (value, label) in enumerate(items, 1):
            print(f"  {i}. {label}" + (" *" if i == default else ""))
        while True:
            answer = input(f"[{default}]: ").strip()
            if not answer:
                return values[default - 1]
            if answer.isdigit() and 1 <= int(answer) <= len(items):
                return values[int(answer) - 1]
            print(tr("Введите номер пункта.", "Enter an option number."))

    language = choose("Язык меню / Menu language", [("ru", "Русский"), ("en", "English")], language)

    def number(title, current, low, high):
        while True:
            answer = input(f"{title} [{current}]: ").strip() or str(current)
            if answer.isdigit() and low <= int(answer) <= high:
                return str(int(answer))
            print(tr(f"Введите число от {low} до {high}.", f"Enter a number from {low} to {high}."))

    def pin(title, current, excluded=(), button=False):
        while True:
            value = input(f"{title} [{current}]: ").strip() or current
            try:
                gpio = validate_pin(value)
                if gpio in excluded or (button and gpio == 16):
                    raise ValueError()
                return value.upper()
            except ValueError:
                print(tr("Недопустимый или занятый вывод. Используйте D0–D8 или GPIO-номер; D0 для кнопки недоступен.",
                         "Invalid or occupied pin. Use D0–D8 or a GPIO number; D0 is unavailable for a button."))

    def save():
        if not cfg.has_section("builder"):
            cfg.add_section("builder")
        cfg["builder"]["language"] = language
        temporary = path.with_suffix(".ini.tmp")
        with temporary.open("w", encoding="utf-8") as stream:
            cfg.write(stream)
        shutil.copy2(path, path.with_suffix(".ini.bak"))
        temporary.replace(path)

    def summary():
        m, c, b = cfg["matrix"], cfg["controller"], cfg["button"]
        enabled = b.getboolean("enabled")
        print("\n" + tr("Текущие настройки", "Current settings"))
        print(f"  ESP8266 {c['cpu_mhz']} MHz | WS2812 {m['width']} x {m['height']} | {m['led_pin']} | {m['color_order']}")
        corner_labels = {"bottom_left": tr("слева снизу", "bottom left"), "top_left": tr("слева сверху", "top left"),
                         "top_right": tr("справа сверху", "top right"), "bottom_right": tr("справа снизу", "bottom right")}
        direction_labels = {"up": tr("вверх", "up"), "down": tr("вниз", "down"),
                            "left": tr("влево", "left"), "right": tr("вправо", "right")}
        print("  " + tr("Разводка: ", "Wiring: ") + (tr("зигзаг", "zigzag") if m['wiring'] == 'zigzag' else tr("параллельная", "parallel")))
        print("  " + tr("Начало: ", "Start: ") + corner_labels.get(m['first_corner'], m['first_corner']) + ", " + direction_labels.get(m['first_direction'], m['first_direction']))
        print("  " + tr("Кнопка: ", "Button: ") + (b['pin'] + " / " + b['type'] if enabled else tr("нет", "none")))
        print("  " + tr("Лимит тока: ", "Current limit: ") + m['current_limit_ma'] + " mA")
        print("  " + tr("Язык прошивки: ", "Firmware language: ") + cfg.get("firmware", "language", fallback="ru"))

    while True:
        summary()
        action = choose(tr("Действие", "Action"), [
            ("build", tr("Собрать с этими настройками", "Build with these settings")),
            ("wizard", tr("Настроить пошагово", "Configure step by step")),
            ("exit", tr("Выйти без сборки", "Exit without building"))], "build")
        if action == "exit":
            return False
        if action == "build":
            save()
            return True
        m, c, b = cfg["matrix"], cfg["controller"], cfg["button"]
        print("\n" + tr("ESP8266 с флеш-памятью 4 МБ. Лента WS2812/WS2812B.", "ESP8266 with 4 MB flash. WS2812/WS2812B LEDs."))
        c['cpu_mhz'] = choose(tr("1. Устройство", "1. Device"), [("80", "ESP8266 (80 MHz)"), ("160", "ESP8266 160 (160 MHz)")], c['cpu_mhz'])
        b['enabled'] = choose(tr("2. Есть кнопка?", "2. Is there a button?"), [("no", tr("Нет", "No")), ("yes", tr("Да", "Yes"))], "yes" if b.getboolean('enabled') else "no")
        if b.getboolean('enabled'):
            b['type'] = choose(tr("Тип кнопки", "Button type"), [("mechanical", tr("Обычная, между GPIO и GND", "Mechanical, GPIO to GND")), ("touch", "TTP223 (active HIGH)")], b['type'])
            b['pin'] = pin(tr("Вывод кнопки", "Button pin"), b['pin'], button=True)
        print("\n" + tr("3. Размеры при взгляде на матрицу спереди", "3. Dimensions viewed from the front"))
        m['width'] = number(tr("Ширина, светодиодов", "Width, LEDs"), m['width'], 1, 255)
        m['height'] = number(tr("Высота, светодиодов", "Height, LEDs"), m['height'], 1, 255)
        m['wiring'] = choose(tr("4. Разводка", "4. Wiring"), [("zigzag", tr("Зигзаг / змейка", "Zigzag / serpentine")), ("parallel", tr("Параллельная", "Parallel"))], m['wiring'])
        m['first_corner'] = choose(tr("5. Угол первого светодиода, вид спереди", "5. First LED corner, front view"), [
            ("bottom_left", tr("Слева снизу", "Bottom left")), ("top_left", tr("Слева сверху", "Top left")),
            ("top_right", tr("Справа сверху", "Top right")), ("bottom_right", tr("Справа снизу", "Bottom right"))], m['first_corner'])
        directions = {"bottom_left": ("right", "up"), "top_left": ("right", "down"), "top_right": ("left", "down"), "bottom_right": ("left", "up")}
        labels = {"right": tr("Вправо", "Right"), "left": tr("Влево", "Left"), "up": tr("Вверх", "Up"), "down": tr("Вниз", "Down")}
        m['first_direction'] = choose(tr("6. Направление от первого светодиода", "6. Direction from the first LED"), [(d, labels[d]) for d in directions[m['first_corner']]], m['first_direction'])
        m['led_pin'] = pin(tr("7. Вывод сигнала ленты", "7. LED data pin"), m['led_pin'], (validate_pin(b['pin']),) if b.getboolean('enabled') else ())
        m['color_order'] = choose(tr("8. Порядок цветов", "8. Color order"), [(v, v) for v in ('GRB', 'RGB', 'RBG', 'GBR', 'BRG', 'BGR')], m['color_order'])
        m['current_limit_ma'] = number(tr("9. Лимит тока, мА (0 — без ограничения)", "9. Current limit, mA (0 disables limiting)"), m['current_limit_ma'], 0, 65535)
        if not cfg.has_section('firmware'):
            cfg.add_section('firmware')
        cfg['firmware']['language'] = choose(tr("10. Язык прошивки", "10. Firmware language"), [("ru", "Русский"), ("en", "English"), ("ua", "Українська"), ("es", "Español")], cfg.get('firmware', 'language', fallback='ru'))
        # Display the resulting configuration before the user chooses to build.
        # The original settings file is preserved until 'Build' is selected.
