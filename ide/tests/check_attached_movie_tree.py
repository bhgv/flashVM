# Copyright (c) 2026 bhgv
"""Verify the live attached clip tree in real Dis IDE. / Проверить дерево клипов в Dis IDE."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import subprocess
from tempfile import TemporaryDirectory

from check_attached_catalog import ROOT, run
from check_paired_desktop import build_movie
from movie_tree_fixture import tree_source_pair

MARKERS = (
    "PASS attached MovieClip tree outlined the nested clip",
    "PASS attached MovieClip focused its own frame and opened its SWD source",
    "PASS attached MovieClip opened a later frame without moving its playhead",
    "PASS attached MovieClip traversed its back and forward history",
    "PASS attached MovieClip picked deepest paint by double-click without resuming",
    "PASS attached MovieClip toolbar paused and focused source keys stepped and resumed",
    "PASS attached source shortcuts toggled an acknowledged breakpoint and switched tabs",
)  # EN/RU: Exact reports from the editor / точные сообщения редактора.


# EN: Launch stock Dis IDE and a separate FlashVM with the nested movie in both engines.
# RU: Запустить штатную Dis IDE и отдельную FlashVM с вложенным роликом в обоих движках.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="attached-movie-tree-") as directory:
        root = Path(directory)
        tests = Path(__file__).parent
        observers = (tests / "paired-attached-movie-tree.as", tests / "paired-attached-movie-launch.as")
        desktop = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, observers)
        subprocess.run([args.limbo, "-I", ROOT / "disVM/upstream/module", "-o", root / "catalog-desktop.dis",
                        ROOT / "ide/dis/tests/attached_catalog_desktop.b"], check=True, timeout=15)
        image, symbols = tree_source_pair(timeline=True)
        for engine in ("--no-jit", "--jit"):
            work = root / engine[2:]
            assets = work / "assets"
            assets.mkdir(parents=True)
            copy2(root / "catalog-desktop.dis", work)
            for module in args.disvm.glob("*.dis"):
                copy2(module, assets / module.name)
            copytree(args.disvm / "fonts", assets / "fonts")
            copy2(desktop, assets / desktop.name)
            (work / "debug.swf").write_bytes(image)
            (work / "debug.swd").write_bytes(symbols)
            run(args, work, engine, MARKERS)


if __name__ == "__main__":
    main()
