# Copyright (c) 2026 bhgv
"""Exercise brush playback in the AS2 desktop in both execution modes.
Проверить воспроизведение мазков рабочим столом AS2 в обоих режимах.
"""
import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_as3_scene_art import AS2_TEST_MOVIE
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid


# EN: Require the stock AS2 scene builder to preserve paint and publish animated frames.
# RU: Проверить сохранение заливки и выдачу кадров штатным сборщиком сцены AS2.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    observer = Path(__file__).with_name("paired-as2-brush-preview.as")
    with TemporaryDirectory(prefix="as2-brush-preview-") as directory:
        root = Path(directory)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=20)
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, AS2_TEST_MOVIE, "",
                               ("PASS AS2 shell brush coverage and intentional hole",
                                "PASS AS2 shell movie kept publishing during pointer movement"))
            if drawing.read_text(encoding="ascii") != AS2_TEST_MOVIE:
                raise RuntimeError(f"{mode} Test Movie modified the scene")
            print(f"PASS {mode} AS2 desktop guest paint, intentional hole and animation", flush=True)


if __name__ == "__main__":
    main()
