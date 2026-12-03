"""Package the verified Windows x64 S2 Mini toolchain without user settings.

Run with Python 3.13 after building firmware and LittleFS in the source project.
The result is a directory, not an archive. Third-party licenses are preserved.
"""
from pathlib import Path
import argparse
import json
import os
import shutil
import subprocess
import sys

SOURCE = Path(__file__).resolve().parents[1]


def copy_tree(src, dst, exclude=()):
    src, dst = Path(src), Path(dst)
    if not src.is_dir():
        raise FileNotFoundError(src)
    shutil.copytree(src, dst, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc", *exclude))


def package(output, core):
    if os.name != "nt" or sys.version_info[:2] != (3, 13) or sys.maxsize <= 2**32:
        raise RuntimeError("Packaging requires Windows x64 and Python 3.13")
    output, core = output.resolve(), core.resolve()
    if output == SOURCE or SOURCE in output.parents:
        raise ValueError("Choose an output directory outside the source repository")
    if output.exists() and any(output.iterdir()):
        raise ValueError("The output directory must be new or empty")
    output.mkdir(parents=True, exist_ok=True)

    print("Copying source and vendored libraries...", flush=True)
    firmware = output / "firmware"
    tracked = subprocess.check_output(["git", "-C", str(SOURCE), "ls-files", "-z"])
    files = {Path(os.fsdecode(p)) for p in tracked.split(b"\0") if p}
    files.add(Path("extra/pre_s2_compat.py"))
    for rel in files:
        if rel.parts[0] in (".github", "test", "profiles", "portable"):
            continue
        src = SOURCE / rel
        if src.is_file():
            dst = firmware / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
    # Some data defaults are ignored by the upstream gitignore.
    copy_tree(SOURCE / "data", firmware / "data", ("sensors.json",))
    copy_tree(SOURCE / ".pio/libdeps/s2mini", output / "vendor",
              (".git", ".piopm", "integrity.dat", "examples", "test", "tests"))
    ini = (firmware / "platformio.ini").read_text(encoding="utf-8")
    ini = ini.replace(
        "platform = https://github.com/tasmota/platform-espressif32/releases/download/2026.05.50/platform-espressif32.zip",
        "platform = espressif32@2026.5.50")
    ini += "\n; Bundled libraries only; never fetch dependencies.\n"
    # Add overrides to the existing section instead of defining it twice.
    ini = ini.replace("[env:s2mini]\n", "[env:s2mini]\nlib_deps =\nlib_extra_dirs = ../vendor\n")
    (firmware / "platformio.ini").write_text(ini, encoding="utf-8")
    readme = firmware / "README.md"
    readme.write_text(readme.read_text(encoding="utf-8").replace(
        "(portable/README.md)", "(../README.md)"), encoding="utf-8")

    print("Copying portable Python...", flush=True)
    runtime = output / "runtime/python"
    base = Path(sys.base_prefix)
    runtime.mkdir(parents=True, exist_ok=True)
    for name in ("python.exe", "pythonw.exe", "python3.dll", "python313.dll",
                 "vcruntime140.dll", "vcruntime140_1.dll", "LICENSE.txt"):
        shutil.copy2(base / name, runtime / name)
    copy_tree(base / "Lib", runtime / "Lib", ("site-packages", "test", "idlelib"))
    copy_tree(base / "DLLs", runtime / "DLLs")
    copy_tree(base / "tcl", runtime / "tcl")
    site = runtime / "Lib/site-packages"
    for src in (core / "penv/Lib/site-packages", SOURCE / ".venv-pio/Lib/site-packages"):
        copy_tree(src, site, ("__editable__*", "*.pth"))
    shutil.copy2(SOURCE / "portable/offline_sitecustomize.py", runtime / "Lib/sitecustomize.py")
    (runtime / "python313._pth").write_text(
        ".\nLib\nDLLs\nLib/site-packages\n../../pio-core/packages/tool-esptoolpy\nimport site\n",
        encoding="utf-8")

    print("Copying compiler and ESP32-S2 SDK...", flush=True)
    pio = output / "pio-core"
    copy_tree(core / "platforms/espressif32", pio / "platforms/espressif32", (".git",))
    names = ("framework-arduinoespressif32", "toolchain-xtensa-esp-elf",
             "tool-esp_install", "tool-esptoolpy", "tool-scons",
             "tool-xtensa-esp-elf-gdb", "tool-esp-rom-elfs", "contrib-piohome")
    for name in names:
        print("  " + name, flush=True)
        exclude = [".git"]
        if name == "framework-arduinoespressif32":
            exclude += ["esp32", "esp32c2", "esp32c3", "esp32c5", "esp32c6",
                        "esp32c61", "esp32h2", "esp32p4", "esp32p4_es", "esp32s3", "esp32u"]
            # Only apply chip exclusions inside the SDK, never to cores/esp32.
            sdk = core / "packages" / name / "tools/esp32-arduino-libs"
            def ignore(path, entries):
                dropped = {e for e in entries if e in ("__pycache__", ".git") or e.endswith(".pyc")}
                if Path(path) == sdk:
                    dropped.update(e for e in entries if (Path(path)/e).is_dir() and e != "esp32s2")
                return dropped
            shutil.copytree(core / "packages" / name, pio / "packages" / name,
                            dirs_exist_ok=True, ignore=ignore)
        else:
            copy_tree(core / "packages" / name, pio / "packages" / name, exclude)
    # Tool metadata sometimes records the original machine's file:// source.
    # This bundle has no package installation step; all versions are fixed.
    for metadata in (pio / "packages").glob("*/.piopm"):
        obj = json.loads(metadata.read_text(encoding="utf-8"))
        spec = obj.get("spec", {})
        if str(spec.get("uri", "")).startswith("file:"):
            spec["uri"] = None
        metadata.write_text(json.dumps(obj), encoding="utf-8")

    # The platform expects this layout; use real Python binaries plus relative
    # ._pth paths, not a venv launcher tied to the packaging computer.
    penv_scripts = pio / "penv/Scripts"
    penv_scripts.mkdir(parents=True, exist_ok=True)
    for p in runtime.iterdir():
        if p.suffix in (".exe", ".dll"):
            shutil.copy2(p, penv_scripts / p.name)
    shutil.copy2(core / "packages/tool-esptool/esptool.exe", penv_scripts / "esptool.exe")
    shutil.copy2(core / "packages/tool-esptool/LICENSE", penv_scripts / "ESPTOOL-LICENSE.txt")
    (penv_scripts / "python313._pth").write_text(
        "../../../runtime/python/Lib\n../../../runtime/python/DLLs\n"
        "../../../runtime/python/Lib/site-packages\n../../packages/tool-esptoolpy\nimport site\n",
        encoding="utf-8")
    (pio / "penv/pyvenv.cfg").write_text("version = 3.13.0\ninclude-system-site-packages = false\n", encoding="utf-8")
    # Only local executables used by the build are included.
    git = Path(shutil.which("git")).resolve()
    git_bin = git.parents[1] / "mingw64/bin" if git.parent.name == "cmd" else git.parent
    copy_tree(git_bin, output / "runtime/git", ("*.pdb",))
    git_license = git.parents[1] / "LICENSE.txt"
    if git_license.exists():
        shutil.copy2(git_license, output / "runtime/git/LICENSE.txt")
    for prefix in ("mingw64", "usr"):
        licenses = git.parents[1] / prefix / "share/licenses"
        if licenses.is_dir():
            copy_tree(licenses, output / "runtime/git/licenses" / prefix)

    copy_tree(SOURCE / "portable/app", output / "builder")
    copy_tree(SOURCE / "dist/s2mini", output / "prebuilt")
    shutil.copy2(SOURCE / "LICENSE", output / "LICENSE")
    for name in ("wiring-s2mini.svg", "wiring-s2mini.png", "WIRING.txt", "partial-update-verification.json"):
        shutil.copy2(SOURCE / "portable" / name, output / name)
    shutil.copy2(SOURCE / "portable/README.md", output / "README.md")
    shutil.copy2(SOURCE / "portable/THIRD_PARTY.md", output / "THIRD_PARTY.md")
    shutil.copy2(SOURCE / "portable/VALIDATION.md", output / "VALIDATION.md")
    (output / ".gitignore").write_text(
        "/runtime/\n/pio-core/\n/vendor/\n/output/\n/profiles/\n/prebuilt/\n"
        "/firmware/.pio/\n/work-tmp/\n*.log\n__pycache__/\n", encoding="utf-8")
    # Editable installs and pip source metadata must not retain packaging paths.
    for direct_url in site.rglob("direct_url.json"):
        direct_url.unlink()
    (output / "Start Builder.cmd").write_bytes((
        '@echo off\r\nsetlocal\r\ncd /d "%~dp0"\r\n'
        'set FIRELAMP_OFFLINE=1\r\n'
        '"%~dp0runtime\\python\\pythonw.exe" "%~dp0builder\\gui.py" %*\r\n'
    ).encode("ascii"))
    print("Portable directory: " + str(output), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--core", type=Path, default=Path.home()/".platformio")
    args = parser.parse_args()
    package(args.output, args.core)
