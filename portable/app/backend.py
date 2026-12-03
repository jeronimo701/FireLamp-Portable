"""Offline image builder and programmer for the verified ESP32-S2 layout."""
from pathlib import Path
import argparse
from contextlib import contextmanager
import ctypes
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time

BUNDLE = Path(__file__).resolve().parents[1]
FLASH_SIZE = 0x400000
APP_OFFSET = 0x10000
APP_SIZE = 0x190000
FS_OFFSET = 0x330000
FS_SIZE = 0xD0000
COLORS = ("RGB", "RBG", "GRB", "GBR", "BRG", "BGR")
# Exposed S2 Mini GPIOs, including the on-board BOOT button on GPIO0.
GPIO = (0, *range(1, 19), 21, *range(33, 41))
DEFAULT = dict(schema_version=1, board="lolin_s2_mini", width=16, height=16,
               led_gpio=18, color_order="GRB", current_ma=2000, snake=True,
               vertical=False, hflip=False, vflip=False, button=True,
               button_gpio=0, button_active_low=True, encoder=False,
               encoder_a=35, encoder_b=36)


def environment(root=None):
    root = Path(root) if root else BUNDLE
    env = dict(os.environ)
    for key in list(env):
        if key.startswith(("PLATFORMIO_", "PYTHON")) or key in ("VIRTUAL_ENV", "IDF_TOOLS_PATH", "IDF_PATH"):
            env.pop(key, None)
    runtime = root / "runtime/python"
    temp = root / "work-tmp"
    temp.mkdir(exist_ok=True)
    env.update(
        PLATFORMIO_CORE_DIR=str(root / "pio-core"),
        PLATFORMIO_OFFLINE="1", FIRELAMP_OFFLINE="1", UV_OFFLINE="1",
        PLATFORMIO_DISABLE_UPGRADE_CHECK="true",
        FIRELAMP_VENDOR_DIR=str(root / "vendor"),
        PLATFORMIO_SETTING_ENABLE_TELEMETRY="no",
        PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="365000",
        PLATFORMIO_SETTING_CHECK_PLATFORMS_INTERVAL="365000",
        PLATFORMIO_SETTING_CHECK_LIBRARIES_INTERVAL="365000",
        PYTHONUTF8="1", NO_COLOR="1",
        TEMP=str(temp), TMP=str(temp),
        TCL_LIBRARY=str(runtime / "tcl/tcl8.6"),
        TK_LIBRARY=str(runtime / "tcl/tk8.6"),
    )
    env["PATH"] = os.pathsep.join(map(str, (
        runtime, root / "runtime/git", root / "pio-core/penv/Scripts",
        Path(env.get("SystemRoot", "C:/Windows")) / "System32")))
    return env


def validate(config):
    if not isinstance(config, dict):
        raise ValueError("Профиль должен содержать JSON-объект")
    cfg = {**DEFAULT, **config}
    if cfg["schema_version"] != 1:
        raise ValueError("Неизвестная версия профиля")
    if cfg["board"] != "lolin_s2_mini":
        raise ValueError("Этот комплект поддерживает только Wemos/LOLIN S2 Mini")
    for key in ("width", "height"):
        if type(cfg[key]) is not int or not 1 <= cfg[key] <= 256:
            raise ValueError("Ширина и высота должны быть от 1 до 256")
    if cfg["width"] * cfg["height"] > 16384:
        raise ValueError("Максимум 16384 светодиода; большие матрицы требуют отдельной проверки памяти")
    if type(cfg["current_ma"]) is not int or not 100 <= cfg["current_ma"] <= 100000:
        raise ValueError("Лимит тока должен быть от 100 до 100000 мА")
    if cfg["color_order"] not in COLORS:
        raise ValueError("Неизвестный порядок цветов")
    for key in ("snake", "vertical", "hflip", "vflip", "button",
                "button_active_low", "encoder"):
        if type(cfg[key]) is not bool:
            raise ValueError(f"{key}: требуется логическое значение true/false")
    pins = [("Светодиоды", cfg["led_gpio"])]
    if cfg["button"]:
        pins.append(("Кнопка", cfg["button_gpio"]))
    if cfg["encoder"]:
        pins.extend((("Энкодер A", cfg["encoder_a"]), ("Энкодер B", cfg["encoder_b"])))
    seen = set()
    for name, pin in pins:
        if type(pin) is not int or pin not in GPIO:
            raise ValueError(f"{name}: GPIO {pin} отсутствует в списке выводов S2 Mini")
        if pin in seen:
            raise ValueError(f"GPIO {pin} назначен нескольким устройствам")
        seen.add(pin)
    return cfg


def execute(args, log=print, cwd=None, env=None):
    flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
    with subprocess.Popen(list(map(str, args)), cwd=cwd or BUNDLE,
                          env=env or environment(), stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True,
                          encoding="utf-8", errors="replace",
                          creationflags=flags) as process:
        for line in process.stdout:
            log(line.rstrip())
        status = process.wait()
    if status:
        raise RuntimeError(f"Команда завершилась с кодом {status}; подробности в журнале")


def python():
    return BUNDLE / "runtime/python/python.exe"


@contextmanager
def compiler_root():
    """MinGW GCC cannot open UTF-8 source paths on all Windows locales.

    Prefer an existing ASCII short path. If 8.3 names are disabled, temporarily
    map this directory to an unused drive without changing or copying its files.
    """
    if str(BUNDLE).isascii() or os.name != "nt":
        yield BUNDLE
        return
    kernel = ctypes.windll.kernel32
    short = ctypes.create_unicode_buffer(32768)
    size = kernel.GetShortPathNameW(str(BUNDLE), short, len(short))
    if 0 < size < len(short) and short.value.isascii():
        yield Path(short.value)
        return
    mask = kernel.GetLogicalDrives()
    letter = next((chr(65+n) for n in range(25, 3, -1) if not mask & (1 << n)), None)
    if not letter:
        raise RuntimeError("Для компиляции из папки с кириллицей нужна одна свободная буква диска")
    drive = letter + ":"
    subst = str(Path(os.environ.get("SystemRoot", "C:/Windows")) / "System32/subst.exe")
    hidden = subprocess.CREATE_NO_WINDOW
    subprocess.run([subst, drive, str(BUNDLE)], check=True, creationflags=hidden)
    try:
        yield Path(drive + "\\")
    finally:
        target = ctypes.create_unicode_buffer(32768)
        if kernel.QueryDosDeviceW(drive, target, len(target)):
            expected = "\\??\\" + str(BUNDLE)
            if target.value.casefold() == expected.casefold():
                subprocess.run([subst, drive, "/D"], check=False, creationflags=hidden)


def rebuild(log=print):
    log("Полная сборка исходников. Доступ к сети отключён.")
    with compiler_root() as root:
        execute([root / "runtime/python/python.exe", "-m", "platformio", "run", "-e", "s2mini"],
                log, root / "firmware", environment(root))
    result = BUNDLE / "firmware/.pio/build/s2mini/firmware.bin"
    if not result.is_file() or result.stat().st_size > APP_SIZE:
        raise RuntimeError("Прошивка отсутствует или превышает размер OTA-раздела")
    return result


def _dump(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def build_image(config, recompile=False, log=print, mode="full"):
    if mode not in {"app", "littlefs", "full"}:
        raise ValueError("Неизвестный режим сборки")
    if mode == "app":
        return build_application(recompile, log)
    recompile = recompile and mode == "full"
    from littlefs import LittleFS

    cfg = validate(config)
    app = rebuild(log) if recompile else BUNDLE / "prebuilt/FireLamp-3.8.1-S2-mini-ota.bin"
    base = BUNDLE / "prebuilt/FireLamp-3.8.1-S2-mini-factory.bin"
    metadata = json.loads((BUNDLE / "prebuilt/build-info.json").read_text(encoding="utf-8"))
    # Detect a damaged or mismatched prebuilt before producing a flashable file.
    expected = metadata["files"][base.name]["sha256"]
    image = bytearray(base.read_bytes())
    if len(image) != FLASH_SIZE or hashlib.sha256(image).hexdigest() != expected:
        raise RuntimeError("Контрольная сумма базового образа не совпадает")
    if not recompile:
        expected_app = metadata["files"][app.name]["sha256"]
        if hashlib.sha256(app.read_bytes()).hexdigest() != expected_app:
            raise RuntimeError("Контрольная сумма готовой прошивки не совпадает")

    output = BUNDLE / "output" / (time.strftime("%Y%m%d-%H%M%S") + f"-{time.time_ns() % 1000000:06d}")
    data = output / "data"
    shutil.copytree(BUNDLE / "firmware/data", data)
    ws = dict(width=cfg["width"], height=cfg["height"], wcnt=1, hcnt=1,
              mx_gpio=cfg["led_gpio"], col_order=COLORS.index(cfg["color_order"]),
              CLmt=cfg["current_ma"], snake=cfg["snake"], vertical=cfg["vertical"],
              hflip=cfg["hflip"], vflip=cfg["vflip"], tsnake=False,
              tvertical=False, tvflip=False, thflip=False)
    _dump(data / "display.json", {"display_type": 0, "ws2812": ws})
    benc = json.loads((data / "benc.json").read_text(encoding="utf-8"))
    benc["btn_cfg"] = dict(enabled=cfg["button"], gpio=cfg["button_gpio"],
                            logicL=0 if cfg["button_active_low"] else 1,
                            debounce=True, lpresst=1500, mclickt=400,
                            encoder=cfg["encoder"])
    benc["encoder"] = dict(Active=cfg["encoder"], A=cfg["encoder_a"],
                           B=cfg["encoder_b"], pull=True, enctype=4)
    _dump(data / "benc.json", benc)
    log(f"Матрица: {cfg['width']} × {cfg['height']}, GPIO {cfg['led_gpio']}")
    fs = LittleFS(block_size=4096, block_count=FS_SIZE // 4096, read_size=1,
                  prog_size=1, cache_size=4096, lookahead_size=32,
                  block_cycles=500, name_max=64, disk_version=0x20000, mount=False)
    fs.format()
    fs.mount()
    for item in sorted(data.rglob("*")):
        rel = item.relative_to(data).as_posix()
        if item.is_dir():
            fs.makedirs(rel, exist_ok=True)
        else:
            parent = item.relative_to(data).parent
            if parent != Path("."):
                fs.makedirs(parent.as_posix(), exist_ok=True)
            with fs.open(rel, "wb") as handle:
                handle.write(item.read_bytes())
    fs.unmount()
    fs_data = bytes(fs.context.buffer)
    if len(fs_data) != FS_SIZE:
        raise RuntimeError("Неверный размер файловой системы")
    (output / "littlefs.bin").write_bytes(fs_data)
    image[FS_OFFSET:FS_OFFSET + FS_SIZE] = fs_data
    app_data = app.read_bytes()
    if len(app_data) > APP_SIZE:
        raise RuntimeError("Прошивка превышает размер OTA-раздела")
    image[APP_OFFSET:APP_OFFSET + APP_SIZE] = b"\xff" * APP_SIZE
    image[APP_OFFSET:APP_OFFSET + len(app_data)] = app_data
    if recompile:
        build = app.parent
        for name, start, stop in (("bootloader.bin", 0x1000, 0x8000),
                                   ("partitions.bin", 0x8000, 0x9000)):
            content = (build / name).read_bytes()
            if len(content) > stop - start:
                raise RuntimeError("Неожиданная разметка загрузчика или разделов")
            image[start:stop] = b"\xff" * (stop-start)
            image[start:start+len(content)] = content
    factory = output / "FireLamp-3.8.1-S2-mini-factory.bin"
    factory.write_bytes(image)
    shutil.copy2(app, output / "FireLamp-3.8.1-S2-mini-ota.bin")
    _dump(output / "settings.json", cfg)
    _dump(output / "checksums.json", {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                                      for p in output.glob("*.bin")})
    log("Готовый образ: " + str(factory))
    return output / "littlefs.bin" if mode == "littlefs" else factory



def build_application(recompile=False, log=print):
    app = rebuild(log) if recompile else BUNDLE / "prebuilt/FireLamp-3.8.1-S2-mini-ota.bin"
    content = app.read_bytes()
    if not content or len(content) > APP_SIZE:
        raise RuntimeError("Неверный размер приложения")
    if not recompile:
        metadata = json.loads((BUNDLE / "prebuilt/build-info.json").read_text(encoding="utf-8"))
        if hashlib.sha256(content).hexdigest() != metadata["files"][app.name]["sha256"]:
            raise RuntimeError("Контрольная сумма прошивки не совпадает")
    output = BUNDLE / "output" / (time.strftime("%Y%m%d-%H%M%S") + f"-{time.time_ns() % 1000000:06d}")
    output.mkdir(parents=True)
    result = output / app.name
    result.write_bytes(content)
    _dump(output / "checksums.json", {result.name: hashlib.sha256(content).hexdigest()})
    log("Готово приложение: " + str(result))
    return result


def ports():
    from serial.tools import list_ports
    return sorted([(p.device, p.description, p.vid, p.pid)
                   for p in list_ports.comports()])


def flash(image, port, log=print, mode="app", preserve_settings=True):
    if not port:
        raise ValueError("Выберите COM-порт платы")
    import serial
    selected = next((p for p in ports() if p[0] == port), None)
    if not selected:
        raise ValueError("Выбранный COM-порт больше не подключён")
    # Arduino USB CDC implements the 1200 baud touch. ROM uses another COM ID.
    if selected[2:] == (0x303A, 0x80C2):
        known_rom = {p[0] for p in ports() if p[2:] == (0x303A, 0x0002)}
        log("Перевожу S2 Mini в режим прошивки...")
        try:
            with serial.Serial(port, 1200, timeout=.2):
                pass
        except serial.SerialException:
            pass
        until = time.monotonic() + 8
        while time.monotonic() < until:
            new = [p[0] for p in ports() if p[2:] == (0x303A, 0x0002) and p[0] not in known_rom]
            if len(new) == 1:
                port = new[0]
                break
            time.sleep(.2)
        else:
            raise RuntimeError("Не появился порт загрузчика. Удерживайте BOOT, нажмите RESET, отпустите BOOT и обновите порты")
    from flash_modes import write_image
    base_path = BUNDLE / "prebuilt/FireLamp-3.8.1-S2-mini-factory.bin"
    base = base_path.read_bytes()
    metadata = json.loads((BUNDLE / "prebuilt/build-info.json").read_text(encoding="utf-8"))
    if hashlib.sha256(base).hexdigest() != metadata["files"][base_path.name]["sha256"]:
        raise RuntimeError("Контрольная сумма базового образа не совпадает")
    write_image(image, port, mode, preserve_settings, base, [BUNDLE / "runtime/esptool/esptool.exe"], execute, log)
    log("Запись и проверка данных завершены. Плата перезапущена.")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--settings", type=Path)
    parser.add_argument("--rebuild", action="store_true")
    parser.add_argument("--port")
    parser.add_argument("--flash", action="store_true")
    parser.add_argument("--mode", choices=("app", "littlefs", "full"), default="app")
    parser.add_argument("--replace-settings", action="store_true", help="Применить профиль вместо сохранения настроек LittleFS")
    parser.add_argument("--list-ports", action="store_true")
    args = parser.parse_args()
    if args.list_ports:
        print(json.dumps(ports(), ensure_ascii=False))
        return
    cfg = json.loads(args.settings.read_text(encoding="utf-8")) if args.settings else DEFAULT
    image = build_image(cfg, args.rebuild, mode=args.mode)
    if args.flash:
        flash(image, args.port, mode=args.mode, preserve_settings=not args.replace_settings)


if __name__ == "__main__":
    os.environ.update(environment())
    main()
