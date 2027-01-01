# Copyright (c) 2026 bhgv
"""Verify installed presentation selection before exercising real SDL input.
Проверить выбор установленного интерфейса перед проверкой ввода SDL.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
from unittest.mock import patch

from menu.products import launch_product, product_entries

ROOT = Path(__file__).resolve().parents[1]  # EN/RU: Source checkout / каталог репозитория.


# EN: Capture the launcher's exact engine arguments and check both movie and SWD selection.
# RU: Получить аргументы VM из скрипта и проверить выбор фильма и символов SWD.
def verify(argv, assets, version, probe):
    env = dict(os.environ, DISVM_EXECUTABLE=str(probe), FLASHVM_STYX_PLAYER=str(probe),
               FVM_IDE_CRASH_DIR=str(probe.parent / "reports"))
    args = subprocess.check_output([*argv, "--local-pair"], env=env, text=True).splitlines()
    actual = Path(args[args.index("--assets") + 1])
    if actual != assets or args[-1] != str(assets / "desktop-paired.dis"):
        raise RuntimeError(f"Incorrect launcher arguments: {args}")
    if (actual / "desktop-view.swf").read_bytes()[3] != version:
        raise RuntimeError(f"Incorrect SWF in {actual}")
    if ("--symbols" in args) != (version == 8):
        raise RuntimeError(f"Incorrect AS2 symbol selection: {args}")
    if "--renderer" in argv and args[args.index("--renderer") + 1] != argv[argv.index("--renderer") + 1]:
        raise RuntimeError(f"Incorrect renderer selection: {args}")


# EN: Inspect the private daemon argv without binding a socket. The fake
# daemon records the request and exits before the launcher connects.
# RU: Проверить аргументы частного сервера без сокета. Заглушка пишет
# параметры и завершается до подключения клиента.
def verify_renderer(command, probe):
    daemon = probe.with_name("daemon")
    record = probe.with_name("arguments")
    daemon.write_text('#!/bin/sh\nprintf "%s\\n" "$@" >"$RECORD"\nexit 2\n', encoding="utf-8")
    daemon.chmod(0o700)
    env = dict(os.environ, DISVM_EXECUTABLE=str(probe), FLASHVM_STYX_PLAYER=str(daemon),
               RECORD=str(record), FVM_IDE_CRASH_DIR=str(probe.parent / "reports"),
               XDG_RUNTIME_DIR=str(probe.parent))
    result = subprocess.run([*command, "--renderer", "cpu"], env=env, capture_output=True, timeout=10)
    args = record.read_text().splitlines()
    if not result.returncode or args[0] != "--daemon" or args[args.index("--renderer") + 1] != "cpu":
        raise RuntimeError(f"Unexpected daemon command {args}")
    record.unlink()
    for params in (["--renderer"], ["--renderer", "bad"], ["--renderer", "cpu", "--renderer", "auto"],
                   ["--renderer", "gles3", "--socket", str(probe.parent / "socket")]):
        result = subprocess.run([*command, *params], env=env, capture_output=True, timeout=10)
        if result.returncode != 2 or record.exists():
            raise RuntimeError(f"Invalid arguments reached a player: {params}")


# EN: Verify menu, direct launch, explicit override and a relocated standalone AS2 package.
# RU: Проверить меню, прямой запуск, явный выбор и отдельно перенесённый пакет AS2.
def main():
    prefix = Path(sys.argv[1]).resolve()
    legacy = prefix / "desktop-ide"
    modern = prefix / "desktop-ide-as3"
    entries = product_entries(prefix)
    with tempfile.TemporaryDirectory() as temp:
        probe = Path(temp) / "engine"
        probe.write_text("#!/bin/sh\nprintf '%s\\n' \"$@\"\n", encoding="utf-8")
        probe.chmod(0o700)
        common = ["sh", ROOT / "8.sh", "--out", prefix]
        verify(common, modern, 9, probe)
        verify_renderer(common, probe)
        for driver in ("auto", "gles3", "gles3-software", "cpu"):
            verify([*common, "--renderer", driver], modern, 9, probe)
        verify([*common, "--as2"], legacy, 8, probe)
        verify([*common, "--as3"], modern, 9, probe)
        verify([*common, "--assets", legacy], legacy, 8, probe)
        for key, assets, version in (("8", modern, 9), ("8a", legacy, 8)):
            with patch("menu.products.subprocess.call", return_value=0) as run:
                launch_product(entries[key], SimpleNamespace(document="test Я.b"), "sh", False)
            verify(run.call_args.args[0], assets, version, probe)
        standalone = Path(temp) / "desktop-ide"
        standalone.mkdir()
        for name in ("run-desktop-ide.sh", "desktop-view.swf", "desktop-view.swd", "default-as3"):
            (standalone / name).symlink_to(legacy / name)
        verify(["sh", standalone / "run-desktop-ide.sh"], standalone, 8, probe)
        # EN/RU: Exercise ./8.sh without options after a manual copy / запуск после ручного переноса.
        root = Path(temp) / "copy Я"
        out = root / "out"
        copied = out / modern.name
        copied.mkdir(parents=True)
        shutil.copy(ROOT / "8.sh", root)
        command = ["sh", root / "8.sh"]
        for name in ("run-desktop-ide.sh", "desktop-view.swf", "desktop-ide.dis", "desktop-paired.dis"):
            (copied / name).symlink_to(modern / name)
        verify(command, copied, 9, probe)
        if set(product_entries(out)) != {"8"} or "AS3" not in product_entries(out)["8"][1]:
            raise RuntimeError("Incorrect AS3-only menu")
        older = out / legacy.name
        older.mkdir()
        for name in ("run-desktop-ide.sh", "desktop-view.swf", "desktop-view.swd"):
            (older / name).symlink_to(legacy / name)
        verify(command, copied, 9, probe)
        verify([*command, "--as3", "--as2"], older, 8, probe)
        if "8a" not in product_entries(out):
            raise RuntimeError("Missing opt-in AS2")
        (older / "as2-only").touch()
        verify(command, older, 8, probe)
        verify([*command, "--as3"], copied, 9, probe)
        (older / "as2-only").unlink()
        (copied / "desktop-ide.dis").unlink()
        verify(command, older, 8, probe)
        if "8a" in product_entries(out) or "AS2" not in product_entries(out)["8"][1]:
            raise RuntimeError("Incomplete package advertised as AS3")
    print("PASS default SWF 9, paired menu, explicit and standalone SWF 8")


if __name__ == "__main__":
    main()
