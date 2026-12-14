# Copyright (c) 2026 bhgv
# EN: Exercise the real right-shelf Test command with a maximized scripted SVG pane.
# RU: Проверить штатную команду Test правой полки на развёрнутой SVG-панели со скриптом.

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

TRACE = (
    "PASS maximized SVG reaches the top of the desktop after layout acknowledgement",
    "PASS shelf Test returned before publishing the first guest frame",
    "PASS shelf Test displayed the scripted movie inside the visible desktop",
    "PASS maximized SVG moved with the committed desktop pan and scroll during Test",
    "PASS Test and its output used distinct window workers",
)  # EN/RU: Required owner-loop observations / обязательные наблюдения владельца.


# EN: Link one observer and test script dispatch on both a scene and a placed symbol.
# RU: Подключить наблюдателя и проверить скрипт кадра сцены и размещённого символа.
def main():
    parser = argparse.ArgumentParser(description="Exercise Test on the maximized paired SVG editor")
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    script = 'trace("MAXIMIZED SCENE SCRIPT");\nthis.stop();'
    observer = Path(__file__).with_name("paired-movie-test-maximize.as")
    with TemporaryDirectory(prefix="paired-maximized-test-") as temporary:
        root = Path(temporary)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=60)
        for label, nested in (("frame", False), ("symbol", True)):
            for mode in ("--no-jit", "--jit"):
                run_grid(args, root / (label + mode[1:]), movie, mode, scene(nested, script), "", TRACE)
                print(f"PASS maximized SVG shelf Test with AS2 {label} in {mode}", flush=True)


if __name__ == "__main__":
    main()
