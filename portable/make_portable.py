"""Create the standalone Windows x64 3.8.1 directory from a verified build."""
from pathlib import Path
import argparse
import json
import shutil
import subprocess

SOURCE = Path(__file__).resolve().parents[1]


def copy(src, dst, excludes=()):
    shutil.copytree(src, dst, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc", *excludes))


def package(output, runtime_template):
    output, runtime_template = output.resolve(), runtime_template.resolve()
    if output == SOURCE or SOURCE in output.parents:
        raise ValueError("Output must be outside the source directory")
    if output.exists() and any(output.iterdir()):
        raise ValueError("Output must be a new or empty directory")
    output.mkdir(parents=True, exist_ok=True)
    print("Copying isolated Python runtime...", flush=True)
    copy(runtime_template / "runtime", output / "runtime")
    site = output / "runtime/python/Lib/site-packages"
    copy(SOURCE.parent / "FireLamp_JeeUI/.venv-pio/Lib/site-packages", site,
         ("__editable__*", "*.pth"))
    for p in site.rglob("direct_url.json"):
        p.unlink()
    esptool = output / "runtime/esptool"
    esptool.mkdir(exist_ok=True)
    shutil.copy2(runtime_template / "pio-core/penv/Scripts/esptool.exe", esptool / "esptool.exe")
    shutil.copy2(runtime_template / "pio-core/penv/Scripts/ESPTOOL-LICENSE.txt", esptool / "LICENSE.txt")

    print("Copying 3.8.1 source and libraries...", flush=True)
    firmware = output / "firmware"
    for name in ("src", "include", "lib", "extra", "boards", "resources", "data"):
        copy(SOURCE / name, firmware / name)
    for name in ("platformio.ini", "ci_envs.ini", "LICENSE", "README.md"):
        shutil.copy2(SOURCE / name, firmware / name)
    ini_path = firmware / "platformio.ini"
    ini = ini_path.read_text(encoding="utf-8").replace(
        "platform = https://github.com/tasmota/platform-espressif32/releases/download/2024.08.10/platform-espressif32.zip",
        "platform = espressif32@2024.8.10")
    ini = ini.replace("[env:s2mini]\n", "[env:s2mini]\nlib_deps =\nlib_extra_dirs = ../vendor\n")
    ini_path.write_text(ini, encoding="utf-8")
    copy(SOURCE / ".pio/libdeps/s2mini", output / "vendor",
         (".git", ".piopm", "integrity.dat", "examples", "tests", "test"))

    print("Copying Arduino Core 3.0.4 and S2 compiler...", flush=True)
    core = SOURCE / ".pio-core"
    copy(core / "platforms/espressif32", output / "pio-core/platforms/espressif32", (".git",))
    for package in (core / "packages").iterdir():
        if not package.is_dir():
            continue
        print("  " + package.name, flush=True)
        if package.name == "framework-arduinoespressif32":
            sdk = package / "tools/esp32-arduino-libs"
            def ignore(path, entries):
                excluded = {n for n in entries if n in (".git", "__pycache__") or n.endswith(".pyc")}
                if Path(path) == sdk:
                    excluded.update(n for n in entries if (Path(path)/n).is_dir() and n != "esp32s2")
                return excluded
            shutil.copytree(package, output / "pio-core/packages" / package.name, ignore=ignore)
        else:
            copy(package, output / "pio-core/packages" / package.name, (".git",))

    copy(SOURCE / "portable/app", output / "builder")
    copy(SOURCE / "dist/s2mini", output / "prebuilt")
    shutil.copy2(SOURCE / "portable/README.txt", output / "README.txt")
    shutil.copy2(SOURCE / "portable/CHECKED.txt", output / "CHECKED.txt")
    shutil.copy2(SOURCE / "LICENSE", output / "LICENSE")
    for name in ("wiring-s2mini.svg", "wiring-s2mini.png", "WIRING.txt", "partial-update-verification.json"):
        shutil.copy2(SOURCE / "portable" / name, output / name)
    (output / "Start Builder.cmd").write_bytes((
        '@echo off\r\nsetlocal\r\ncd /d "%~dp0"\r\n'
        'set FIRELAMP_OFFLINE=1\r\n'
        '"%~dp0runtime\\python\\pythonw.exe" "%~dp0builder\\gui.py" %*\r\n'
    ).encode("ascii"))
    profiles = output / "profiles"
    profiles.mkdir()
    default = dict(schema_version=1, board="lolin_s2_mini", width=16, height=16,
                   led_gpio=18, color_order="GRB", current_ma=2000, snake=True,
                   vertical=False, hflip=False, vflip=False, button=True,
                   button_gpio=0, button_active_low=True, encoder=False,
                   encoder_a=35, encoder_b=36)
    (profiles / "BOOT-16x16.json").write_text(json.dumps(default, indent=2)+"\n", encoding="utf-8")
    print("Ready: " + str(output), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--runtime-template", required=True, type=Path)
    args = parser.parse_args()
    package(args.output, args.runtime_template)
