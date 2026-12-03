# Copyright (c) 2026 bhgv
# EN: Prove the SVG companion's default visibility, independent motion and lifecycle.
# RU: Проверить исходную видимость, независимое движение и закрытие палитры SVG.

import argparse
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie, paired_exchange


# EN: Open a clean SVG, exercise the production UI and keep the original file.
# RU: Открыть чистый SVG, проверить штатный интерфейс и сохранить исходный файл.
def check(args, root, movie, mode):
    root.mkdir()
    assets = root / "assets"
    assets.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, assets / module.name)
    copytree(args.disvm / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")
    drawing = root / "drawing.svg"
    source = '<svg><rect x="100" y="110" width="80" height="60" fill="#e04444"/></svg>'
    drawing.write_text(source, encoding="ascii")

    def desktop(connection):
        return [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                "--document", "/drawing.svg", "--", "--native-spawn", mode,
                args.disvm / "desktop-paired.dis"]

    def player(connection):
        return ["env", f"LD_PRELOAD={args.native_events}", "FVM_PAIRED_TEST_SCENE_PALETTE=1",
                "FVM_PAIRED_TEST_SCENE_PALETTE_DRAG=1", args.player, *connection, mode, "--window"]

    paired_exchange(root, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    provider_trace=("PASS SDL observed the initially visible Scene palette",
                                    "PASS SDL moved the Scene palette over its SVG window",
                                    "PASS SDL clicked Timeline above the drawing area"), timeout=80)
    if drawing.read_text(encoding="ascii") != source:
        raise RuntimeError("palette actions changed the source SVG")
    print(f"PASS {mode}: independent palette and SVG movement, hit order, two owners and exact retirement")


# EN: Run the same real SDL sequences with both AVM1 dispatch modes.
# RU: Проверить одинаковые последовательности SDL в обоих режимах AVM1.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-scene-palette-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-scene-palette.as").resolve()
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        for mode in ("--no-jit", "--jit"):
            check(args, root / mode[2:], movie, mode)


if __name__ == "__main__":
    main()
