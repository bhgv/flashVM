# Copyright (c) 2026 bhgv
"""Verify acknowledged AS3 desktop shutdown after native window close events.
Проверить подтверждённое завершение AS3-стола по закрытию окна.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, paired_exchange


# EN: Run both Close paths against the supplied IDE package and its matching VM tools.
# RU: Проверить оба сценария закрытия в указанном пакете IDE с его инструментами VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--assets", type=lambda path: Path(path).resolve(),
                        help="Directory containing the installed desktop-paired.dis and companion modules")
    parser.add_argument("--timeout", type=int, default=45)
    args = parser.parse_args()
    modules = args.assets or args.disvm.parent
    if args.assets is None and not (modules / "desktop-paired.dis").is_file():
        modules = modules.parent / "desktop-ide-as3"
    if not (modules / "desktop-paired.dis").is_file():
        raise RuntimeError(f"No desktop-paired.dis in {modules}")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = b"trace(101);\n"
    with TemporaryDirectory(prefix="paired-as3-native-close-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in modules.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        for mode in ("--no-jit", "--jit"):
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)
            for tag in ("dialog", "dirty"):
                work = root / f"{mode[2:]}-{tag}"
                work.mkdir()
                (work / "Source.as3").write_bytes(source)
                option = ("FVM_CLOSE_DIRTY_SOURCE=1",) if tag == "dirty" else ()
                marker = ("PASS native close preserved the dirty draft after Cancel and asked before discarding"
                          if option else "PASS native close arrived while the file field was open")

                def desktop(connection):
                    return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Source.as3",
                            "--", "--native-spawn", mode, assets / "desktop-paired.dis")

                def player(connection):
                    return ("env", "LD_PRELOAD=" + str(args.native_events), *option,
                            args.player, *connection, mode, "--window")

                paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                (marker,), timeout=args.timeout)
                if (work / "Source.as3").read_bytes() != source:
                    raise RuntimeError(f"{mode}: native Close modified the disk source")
                print(f"PASS {mode}: native Close retired the {tag} session", flush=True)


if __name__ == "__main__":
    main()
