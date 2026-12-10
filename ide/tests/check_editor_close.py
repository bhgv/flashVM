# Copyright (c) 2026 bhgv
"""Verify the paired editor close lifecycle. / Проверить закрытие редактора в парной IDE."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

from check_paired_desktop import build_movie, paired_exchange

ROOT = Path(__file__).resolve().parents[2]  # Repository assets / ресурсы репозитория.


# EN: Run the installed modules and editor observer in both execution modes.
# RU: Запустить штатные модули и наблюдатель редактора в обоих режимах выполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-editor-close-") as directory:
        root = Path(directory)
        package = root / "assets"
        package.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(ROOT / "ide/assets/fonts", package / "fonts")
        subprocess.run(
            (sys.executable, ROOT / "ide/build_desktop_help.py", package / "help",
             "--install", args.disvm / "help-volumes"), check=True, timeout=30
        )
        build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl,
                    (Path(__file__).with_name("paired-editor-close.as"),), symbols=True)
        os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
        for mode in ("--jit", "--no-jit"):
            verify(args, package, root / mode[2:], mode)


# EN: Check both confirmations followed by a normal acknowledged process exit.
# RU: Проверить оба подтверждения и штатное завершение с ответом от DisVM.
def verify(args, package, workspace, mode):
    workspace.mkdir()
    reports = workspace.parent / (workspace.name + "-reports")
    reports.mkdir()

    # EN/RU: Stock player with the matched SWD / штатный плеер с соответствующим SWD.
    def player(connection):
        return (args.player, *connection, mode, "--window", "--symbols", package / "desktop-view.swd")

    # EN/RU: Open a fresh workspace without a saved document / запустить без сохранённого документа.
    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", package,
                "--", "--native-spawn", mode, package / "desktop-paired.dis")

    marker = "PASS Limbo prefixes and dirty close after the editor worker stopped"
    with patch.dict(os.environ, {"FVM_IDE_CRASH_DIR": str(reports)}):
        paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", (marker,), timeout=25)
    if any(workspace.iterdir()):
        raise RuntimeError(f"{mode}: the test created a file in the workspace")
    for report in reports.glob("*.txt"):
        raise RuntimeError(f"{mode}: close generated a crash report\n{report.read_text(errors='replace')}")
    print(f"{mode} {marker}", flush=True)


if __name__ == "__main__":
    main()
