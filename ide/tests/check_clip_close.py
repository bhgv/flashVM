# Copyright (c) 2026 bhgv
"""Check dirty MovieClip source close. / Проверить закрытие изменённого исходника MovieClip."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

TRACES = (
    "PASS MovieClip source appears on the shelf and minimap",
    "PASS empty rail space is a harmless mirror miss",
    "PASS closing the MovieClip source removed both mirrors",
    "PASS workspace close waited for a single dirty MovieClip",
    "PASS dirty MovieClip close painted the worker viewport",
    "PASS Keep Editing preserved the MovieClip draft",
    "PASS Discard retired the exact MovieClip source window",
    "PASS a missing attached source allowed the next VFS path",
    "PASS an unavailable attached source returned without a worker fault",
)  # EN/RU: Provider observations / наблюдения со стороны плеера.


# EN: Run the real close path from a persisted MovieClip with an existing script.
# RU: Выполнить штатное закрытие MovieClip с сохранённым скриптом.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = 'trace("saved code");\nthis.stop();'
    observer = Path(__file__).with_name("paired-clip-close.as").resolve()
    with TemporaryDirectory(prefix="paired-clip-close-") as directory:
        root = Path(directory)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=60)
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, scene(True, source), "", TRACES)
            if drawing.read_text(encoding="ascii") != scene(True, source):
                raise RuntimeError("Discard changed the saved MovieClip scene")
            print(f"PASS dirty MovieClip source close in {mode}", flush=True)


if __name__ == "__main__":
    main()
