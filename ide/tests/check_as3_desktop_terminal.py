# Copyright (c) 2026 bhgv
"""Exercise the AS3 terminal with a native Limbo program and rendered output.
Проверить терминал AS3 штатной программой Limbo и отрисованным выводом.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, SOURCE, paired_exchange


# EN: Launch the paired desktop and exercise all three console streams and EOF.
# RU: Запустить парный рабочий стол и проверить три потока консоли и EOF.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-terminal-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(args.disvm.parent / "shell", assets / "shell")
        for library in (assets / "shell/lib").glob("*.dis"):
            shutil.copyfile(library, assets / library.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "console.b").write_text(SOURCE, encoding="utf-8")

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        args.player, *connection, mode, "--window")

            paired_exchange(work, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 Limbo Run painted stdout and stderr",
                             "PASS AS3 Limbo Run printed a reply to the submitted line",
                             "PASS AS3 Limbo Run delivered EOF and retired its input",
                             "PASS AS3 Term opened the interactive Inferno shell",
                             "PASS AS3 closed the active shell and returned to the source"),
                            timeout=30)
            if (work / "console.b").read_text(encoding="utf-8") != SOURCE:
                raise RuntimeError(f"{mode}: desktop compilation wrote to the workspace")
            print(f"PASS {mode}: AS3 terminal with Limbo input, output and EOF", flush=True)


if __name__ == "__main__":
    main()
