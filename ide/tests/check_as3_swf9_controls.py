# Copyright (c) 2026 bhgv
"""Export a timeline with AS3 controls, then open it in a separate FlashVM.
Экспортировать таймлайн с контролами AS3 и открыть в отдельной FlashVM.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_as3_scene_export import read_movie, records
from check_paired_run_console import ROOT, paired_exchange
from paired_as3_svg_scenes import NESTED


def control_scene():
    source = b"this.x = this.x + 5;".hex()
    nested_buttons = (
        "L|ClipButtons|1\nK|1\n"
        "P|inside|0|12371367|0|1|~|M 10 10 L 25 10 L 25 30 L 10 30 Z|2\n"
        "P|toRoot|0|12371367|0|1|~|M 65 10 L 85 10 L 85 30 L 65 30 Z|3|R\n"
    )
    root_button = "L|Buttons|1\nK|1\nP|jump|0|2267477|0|1|~|M 90 200 L 310 200 L 310 310 L 90 310 Z|2\n"
    return (NESTED.replace("L|PulseArt|1\nK|1\n", "L|PulseArt|1\nK|1|2\n")
            .replace("E|2\n", nested_buttons + f"E|2\nU|2|3|{source}\n")
            .replace("L|Back|1\nK|1\n", "L|Back|1\nK|1|2\n")
            .replace("</metadata>", root_button + "</metadata>"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events", "movie-check"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    scene = control_scene().encode()
    prior = b"keep existing SWF"
    with TemporaryDirectory(prefix="paired-swf9-controls-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        previous = None
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "Scene.svg").write_bytes(scene)
            (work / "Taken.swf").write_bytes(prior)
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
                        "--", "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events), args.player, *connection, mode, "--window")

            paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 exported a new SWF after refusing to overwrite the previous file",), timeout=24)
            if (work / "Scene.svg").read_bytes() != scene or (work / "Taken.swf").read_bytes() != prior:
                raise RuntimeError(f"{mode}: export modified an existing file")
            movie = work / "Экспорт.swf"
            packed, decoded, at = read_movie(movie, 4, 9)
            tags = list(records(decoded, at))
            if not any(tag == 82 for tag, _ in tags) or any(tag in (12, 59) for tag, _ in tags):
                raise RuntimeError(f"{mode}: expected ABC timeline controls")
            subprocess.run((args.movie_check, movie, mode), check=True, timeout=15)
            if previous is not None and packed != previous:
                raise RuntimeError("SWF 9 bytes differ between the interpreter and JIT")
            previous = packed
            print(f"PASS {mode}: exported SWF 9 timeline", flush=True)


if __name__ == "__main__":
    main()
