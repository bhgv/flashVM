# Copyright (c) 2026 bhgv
"""Verify IDE debugger state across real file I/O. / Проверить состояние отладки с реальным вводом-выводом."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import SCRIPT, scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid


# EN: Run the paused source and save/restore test in both executable VM modes.
# RU: Выполнить тест со снимком остановки в обоих режимах исполнения VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-debug-state-") as directory:
        root = Path(directory)
        probe = Path(__file__).with_name("paired-debug-state.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (probe,), fps=1)
        drawing = scene(False, SCRIPT + ("\n// retained in the viewport" * 75))
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            traces = ("PASS debug state restored source viewport, Watch display and conditional point",)
            run_grid(args, work, movie, mode, drawing, "", traces)
            payload = (work / "session.fvmdebug").read_text(encoding="utf-8")
            if not payload.startswith("flashvm-debug-state 1\nK|movie\n") or not payload.endswith("\nE\n"):
                raise RuntimeError(f"{mode} did not write the complete debugger state")
            print(f"PASS debugger state with {mode}", flush=True)


if __name__ == "__main__":
    main()
