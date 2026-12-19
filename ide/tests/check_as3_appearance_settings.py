# Copyright (c) 2026 bhgv
"""Verify workspace appearance settings and their live SDL presentation.
Проверить настройки рабочей области и их отображение через SDL.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, paired_exchange


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-appearance-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        lines = b"constellationpaper;\n"
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "Source.as3").write_bytes(lines)
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Source.as3",
                        "--", "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection, reopen=False):
                option = ("FVM_REOPEN_AS3_APPEARANCE=1",) if reopen else ()
                return ("env", "LD_PRELOAD=" + str(args.native_events), *option,
                        args.player, *connection, mode, "--window")

            expected = "PASS MovieClip desktop: independent panes and acknowledged shutdown"
            paired_exchange(work, player, desktop, expected,
                            ("PASS AS3 applied theme, editor size and Russian interface through visible shelf controls",), timeout=22)
            if (work / ".flashvm-as3-appearance").read_bytes() != b"1 20":
                raise RuntimeError(f"{mode}: appearance was not saved to the workspace")
            if (work / ".flashvm-as3-language").read_bytes() != b"1":
                raise RuntimeError(f"{mode}: Russian interface was not saved")
            paired_exchange(work, lambda connection: player(connection, True), desktop, expected,
                            ("PASS AS3 restored the theme, editor size and Russian interface after reopening",), timeout=22)
            if (work / "Source.as3").read_bytes() != lines:
                raise RuntimeError(f"{mode}: changing appearance changed source bytes")
            print(f"PASS {mode}: persisted Ink theme, 20 px font and the Russian interface; source unchanged", flush=True)


if __name__ == "__main__":
    main()
