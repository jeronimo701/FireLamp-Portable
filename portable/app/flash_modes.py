"""Partial updates for the fixed 4 MB S2 Mini partition layout."""
from pathlib import Path
import tempfile
import hashlib
import json

APP = 0x10000
APP_SIZE = 0x190000
FS = 0x330000
FS_SIZE = 0xD0000
MODES = {"app", "littlefs", "full"}


def files_from_image(data):
    from littlefs import LittleFS, UserContext
    fs = LittleFS(context=UserContext(buffer=bytearray(data)), block_size=4096,
                  block_count=FS_SIZE // 4096, read_size=1, prog_size=1,
                  cache_size=4096, lookahead_size=32, name_max=64, mount=False)
    fs.mount()
    result = {}
    def walk(directory):
        for entry in fs.scandir(directory):
            name = (directory.rstrip("/") + "/" + entry.name).lstrip("/")
            if entry.type == 2:
                walk(name)
            else:
                with fs.open(name, "rb") as handle:
                    result[name] = handle.read()
    try:
        walk("/")
    finally:
        fs.unmount()
    return result


def merge_settings(new_image, old_image):
    from littlefs import LittleFS
    files = files_from_image(new_image)
    for name, content in files_from_image(old_image).items():
        # Release assets are replaced; configuration and user content survive.
        asset = (name.split("/")[0] in {"js", "css", "locale", "login"}
                 or name in {"index.html", "index.html.gz", "index.htm", "index.htm.gz",
                             "favicon.ico", "favicon.ico.gz", "manifest.webmanifest"})
        if not asset:
            files[name] = content
    fs = LittleFS(block_size=4096, block_count=FS_SIZE // 4096, read_size=1,
                  prog_size=1, cache_size=4096, lookahead_size=32,
                  name_max=64, disk_version=0x20000, mount=False)
    fs.format()
    fs.mount()
    try:
        for name, content in sorted(files.items()):
            parent = str(Path(name).parent).replace("\\", "/")
            if parent != ".":
                fs.makedirs(parent, exist_ok=True)
            with fs.open(name, "wb") as handle:
                handle.write(content)
    finally:
        fs.unmount()
    return bytes(fs.context.buffer)


def write_image(image, port, mode, preserve_settings, base, command, execute, log):
    if mode not in MODES:
        raise ValueError("Неизвестный режим записи")
    image = Path(image)
    content = image.read_bytes()
    size = {"app": APP_SIZE, "littlefs": FS_SIZE, "full": 0x400000}[mode]
    if not content or len(content) > size or (mode != "app" and len(content) != size):
        raise ValueError("Размер файла не соответствует выбранному режиму записи")
    args = list(command) + ["--chip", "esp32s2", "--port", port, "--baud", "460800"]
    if mode == "full":
        execute(args + ["--after", "hard-reset", "write-flash", "--erase-all", "0x0", image], log)
        return
    # Refuse partial updates on an unknown layout; do not write even one sector.
    with tempfile.TemporaryDirectory(prefix="partial-", dir=image.parent) as folder:
        folder = Path(folder)
        table = folder / "partitions.bin"
        execute(args + ["--after", "no-reset", "read-flash", "0x8000", "0x1000", table], log)
        if table.read_bytes()[:0xC00] != base[0x8000:0x8C00]:
            raise RuntimeError("Разметка платы отличается. Нужна полная прошивка с применением профиля.")
        segments = []
        if mode == "app":
            selector = folder / "ota-select.bin"
            selector.write_bytes(base[0xE000:0x10000])
            # Reset only OTA selection so the newly written app0 actually boots.
            # User NVS at 0x9000 and all LittleFS sectors are untouched.
            segments = ["0xe000", selector, hex(APP), image]
            log("Записываю приложение; LittleFS и пользовательская NVS сохраняются.")
        else:
            if preserve_settings:
                old = folder / "device-littlefs.bin"
                execute(args + ["--before", "no-reset", "--after", "no-reset",
                                "read-flash", hex(FS), hex(FS_SIZE), old], log)
                log("Переношу настройки и пользовательские файлы из LittleFS платы…")
                try:
                    merged = merge_settings(content, old.read_bytes())
                except Exception as exc:
                    raise RuntimeError("Не удалось сохранить настройки LittleFS. Запись отменена: " + str(exc)) from exc
                image = image.parent / "littlefs-preserved.bin"
                image.write_bytes(merged)
                checksums = image.parent / "checksums.json"
                values = json.loads(checksums.read_text(encoding="utf-8")) if checksums.exists() else {}
                values[image.name] = hashlib.sha256(merged).hexdigest()
                checksums.write_text(json.dumps(values, indent=2) + "\n", encoding="utf-8")
            segments = [hex(FS), image]
            log("Записываю только LittleFS; приложение и NVS сохраняются.")
        execute(args + ["--before", "no-reset", "--after", "hard-reset", "write-flash"] + segments, log)
