# Copyright (c) 2026 bhgv
"""Verify installed presentation selection before exercising real SDL input.
Проверить выбор установленного интерфейса перед проверкой ввода SDL.
"""
import os
from pathlib import Path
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
    print("PASS default SWF 9, paired menu, explicit and standalone SWF 8")


if __name__ == "__main__":
    main()
