# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the bundled FireLamp release using only bundled tools and libraries."""
from __future__ import annotations

import argparse
import configparser
import datetime
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT if (ROOT / "src").is_dir() else ROOT / "project"
PINS = {"D0": 16, "D1": 5, "D2": 4, "D3": 0, "D4": 2,
        "D5": 14, "D6": 12, "D7": 13, "D8": 15}


def pin_number(value: str) -> int:
    value = value.strip().upper()
    if value in PINS:
        return PINS[value]
    value = value.removeprefix("GPIO")
    pin = int(value)
    if pin not in range(17) or pin in range(6, 12):
        raise ValueError("GPIO must be 0..5 or 12..16; GPIO6..11 are used by flash.")
    return pin


def write_if_changed(path: Path, text: str) -> None:
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8")


def configure() -> dict:
    cfg = configparser.ConfigParser()
    with (ROOT / "settings.ini").open(encoding="utf-8-sig") as stream:
        cfg.read_file(stream)
    matrix, controller, button = cfg["matrix"], cfg["controller"], cfg["button"]
    width, height = matrix.getint("width"), matrix.getint("height")
    if not (1 <= width <= 255 and 1 <= height <= 255):
        raise ValueError("Matrix width and height must each be 1..255.")
    cpu = controller.getint("cpu_mhz")
    if cpu not in (80, 160):
        raise ValueError("cpu_mhz must be 80 or 160.")
    corner = matrix["first_corner"].strip().lower()
    direction = matrix["first_direction"].strip().lower()
    corners = {"bottom_left": 0, "top_left": 1, "top_right": 2, "bottom_right": 3}
    directions = {"right": 0, "up": 1, "left": 2, "down": 3}
    valid = {"bottom_left": ("right", "up"), "top_left": ("right", "down"),
             "top_right": ("left", "down"), "bottom_right": ("left", "up")}
    if corner not in valid or direction not in valid[corner]:
        raise ValueError("First direction must go into the matrix from the selected corner.")
    order = matrix["color_order"].strip().upper()
    if order not in ("RGB", "RBG", "GRB", "GBR", "BRG", "BGR"):
        raise ValueError("Unsupported color_order.")
    wiring = matrix["wiring"].strip().lower()
    if wiring not in ("zigzag", "parallel"):
        raise ValueError("wiring must be zigzag or parallel.")
    current = matrix.getint("current_limit_ma")
    if not 0 <= current <= 65535:
        raise ValueError("current_limit_ma must be 0..65535 (0 disables limiting).")
    led_pin = pin_number(matrix["led_pin"])
    has_button = button.getboolean("enabled")
    button_pin = pin_number(button["pin"])
    button_type = button["type"].strip().lower()
    if has_button and button_pin == led_pin:
        raise ValueError("Button and LEDs must use different GPIO pins.")
    if has_button and button_pin == 16:
        raise ValueError("The project's button handler does not support GPIO16 / D0.")
    if button_type not in ("mechanical", "touch"):
        raise ValueError("button.type must be mechanical or touch.")
    firmware_language = cfg.get("firmware", "language", fallback="ru").lower()
    language_files = {"ru": "text_res-RUS.h", "en": "text_res-EN.h", "ua": "text_res-UA.h", "es": "text_res-ES.h"}
    if firmware_language not in language_files:
        raise ValueError("firmware.language must be ru, en, ua or es.")
    header = (
        "#pragma once\n// Generated from ../settings.ini by build.py.\n"
        f'#define LANG_FILE "{language_files[firmware_language]}"\n'
        f"#define WIDTH ({width}U)\n#define HEIGHT ({height}U)\n"
        f"#define LAMP_PIN ({led_pin})\n#define COLOR_ORDER ({order})\n"
        f"#define MATRIX_TYPE ({int(wiring == 'parallel')}U)\n"
        f"#define CONNECTION_ANGLE ({corners[corner]}U)\n"
        f"#define STRIP_DIRECTION ({directions[direction]}U)\n"
        f"#define SEGMENTS (1U)\n#define CURRENT_LIMIT ({current}U)\n"
    )
    if has_button:
        header += (f"#define ESP_USE_BUTTON\n#define BTN_PIN ({button_pin}U)\n"
                   f"#define PULL_MODE ({'HIGH_PULL' if button_type == 'mechanical' else 'LOW_PULL'})\n")
    header += '\n// Optional advanced additions, preserved between builds.\n#include "user_extra.h"\n'
    write_if_changed(PROJECT / "include/user_config.h", header)
    write_if_changed(PROJECT / "user_portable.ini", (
        "[platformio]\ndefault_envs = portable\n\n[env:portable]\n"
        "extends = env:esp8266\nplatform = espressif8266@4.2.1\n"
        f"board_build.f_cpu = {cpu * 1000000}L\n"
        f"lib_deps =\nlib_extra_dirs = {os.path.relpath(ROOT / 'libraries', PROJECT)}\n"
    ))
    return {section: dict(cfg[section]) for section in cfg.sections()}


def run_pio(args: list[str], log: Path, env: dict) -> None:
    command = [sys.executable, "-m", "platformio", "run", "-e", "portable", *args]
    with log.open("w", encoding="utf-8") as target:
        proc = subprocess.Popen(command, cwd=PROJECT, env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        assert proc.stdout is not None
        compiled = 0
        for raw in proc.stdout:
            line = raw.decode("utf-8", errors="replace").rstrip("\r\n")
            target.write(line + "\n")
            if line.startswith("Compiling "):
                compiled += 1
                if compiled % 25 == 1:
                    print(f"Compiling... {compiled} files", flush=True)
            elif (line.startswith(("Processing ", "HARDWARE:", "RAM:", "Flash:",
                                   "Building ", "Linking ", "*** ", "Error:", "ERROR:"))
                  or "[SUCCESS]" in line or "[FAILED]" in line
                  or "error:" in line.lower()):
                print(line, flush=True)
        result = proc.wait()
    if result:
        raise RuntimeError(f"Build failed ({result}). See {log}. Output files were not updated.")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--configure-only", action="store_true")
    parser.add_argument("--menu", action="store_true", help="Open the interactive settings wizard")
    options = parser.parse_args()
    if options.menu:
        sys.path.insert(0, str(ROOT))
        from builder_menu import run_menu
        if not run_menu(ROOT, pin_number):
            return
    if os.name == "nt" and (ROOT / "project").is_dir() and len(str(ROOT)) > 80:
        raise RuntimeError("Path is too long for this GCC. Move the COMPLETE folder to a short path, e.g. E:\\FireLamp (root path max 80 characters).")
    settings = configure()
    print(json.dumps(settings, ensure_ascii=False, indent=2), flush=True)
    if options.configure_only:
        return
    env = {key: value for key, value in os.environ.items()
           if not key.upper().startswith(("PYTHON", "PLATFORMIO_", "SCONS"))}
    env["PYTHONIOENCODING"] = "utf-8"
    env["PYTHONUTF8"] = "1"
    env["PYTHONNOUSERSITE"] = "1"
    core = ROOT / "tools/platformio"
    if not core.is_dir():
        # Source checkout may use a neighbouring complete portable kit.
        core = ROOT.parent / "FireLamp_Portable_ESP8266/tools/platformio"
    if (ROOT / "project").is_dir() and not core.is_dir():
        raise RuntimeError("Portable tools are missing. Extract the COMPLETE release ZIP.")
    if core.is_dir():
        env["PLATFORMIO_CORE_DIR"] = str(core)
        env["PLATFORMIO_PACKAGES_DIR"] = str(core / "packages")
        env["PLATFORMIO_PLATFORMS_DIR"] = str(core / "platforms")
        env["PLATFORMIO_CACHE_DIR"] = str(core / ".cache")
        env["PLATFORMIO_BUILD_DIR"] = str(PROJECT / ".pio/build")
        env["PLATFORMIO_LIBDEPS_DIR"] = str(PROJECT / ".pio/libdeps")
        env["PLATFORMIO_SETTING_ENABLE_TELEMETRY"] = "no"
        env["PLATFORMIO_DISABLE_UPGRADE_CHECK"] = "true"
        env["PATH"] = str(Path(sys.executable).parent) + os.pathsep + str(Path(os.environ["SystemRoot"]) / "System32")
        temp = ROOT / "tools/temp"
        temp.mkdir(exist_ok=True)
        env["TEMP"] = env["TMP"] = str(temp)
    else:
        # Developer-only source mode: PlatformIO can install dependencies online.
        env["PLATFORMIO_SETTING_ENABLE_TELEMETRY"] = "no"
    logs = ROOT / "logs"
    logs.mkdir(exist_ok=True)
    run_pio([], logs / "firmware.log", env)
    run_pio(["-t", "buildfs"], logs / "littlefs.log", env)
    output = ROOT / "output"
    output.mkdir(exist_ok=True)
    hashes = {}
    for name in ("firmware.bin", "littlefs.bin"):
        source = PROJECT / ".pio/build/portable" / name
        shutil.copy2(source, output / name)
        hashes[name] = hashlib.sha256(source.read_bytes()).hexdigest()
    manifest = {"built_at": datetime.datetime.now().astimezone().isoformat(),
                "source": "FireLamp_JeeUI v3.2.0 / 3035c068814236bf585397a73592af85de3fd734",
                "settings": settings, "sha256": hashes,
                "flash_addresses": {"firmware.bin": "0x000000", "littlefs.bin": "0x200000"}}
    (output / "build-info.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"\nSUCCESS. Firmware and filesystem: {output}", flush=True)


if __name__ == "__main__":
    try:
        main()
    except (EOFError, KeyboardInterrupt):
        print("\nCancelled / Отменено.", flush=True)
        sys.exit(130)
    except (ValueError, KeyError, configparser.Error, OSError, RuntimeError) as error:
        print(f"\nERROR: {error}", file=sys.stderr, flush=True)
        sys.exit(1)
