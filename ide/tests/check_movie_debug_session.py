# Copyright (c) 2026 bhgv
"""Exercise the shelf debugger through palette, camera and breakpoint changes.

Проверить отладчик с правой полки при смене вкладки, камеры и точек.
"""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

SOURCE = (  # EN/RU: Known executable lines and one empty row / исполняемые строки и пустая строка.
    'this._rotation += 2;\n\ntrace("DEBUG TURN " + Math.round(this._rotation));\nthis.gotoAndPlay(1);'
)
TRACES = (  # EN/RU: Required paired observations / обязательные парные проверки.
    "PASS Scene Movie kept the right-shelf debug session and its windows",
    "PASS paused debugger and editor returned with the desktop viewport",
    "PASS rejected empty line cleared the pending breakpoint",
    "PASS debug gutter acknowledged set and clear",
    "PASS Debug Movie Continue stopped at the requested line",
    "PASS Debug Movie Step reached a new action",
)


# EN: Use a single-frame authored symbol and pair the production desktop in both modes.
# RU: Использовать авторский символ с одним кадром и парную штатную IDE в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = "\n".join(line for line in scene(True, SOURCE).split("\n")
                       if line != "K|2" and not line.startswith("S|2|"))
    observer = Path(__file__).with_name("paired-movie-debug-session.as").resolve()
    with TemporaryDirectory(prefix="paired-debug-session-") as temporary:
        root = Path(temporary)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=60)
        for mode in ("--no-jit", "--jit"):
            run_grid(args, root / mode[2:], movie, mode, source, "", TRACES)
            print(f"PASS shelf debug session in {mode}", flush=True)


if __name__ == "__main__":
    main()
