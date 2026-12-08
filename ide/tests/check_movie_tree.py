# Copyright (c) 2026 bhgv
"""Exercise loaded MovieClip browsing in Dis IDE. / Проверить просмотр загруженных MovieClip в Dis IDE."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid
from movie_tree_fixture import tree_source_pair

ROOT_SCRIPT = """var external = this.createEmptyMovieClip("external", 91);
external._x = 300;
external._y = 100;
external.loadMovie("external.swf");
var pulses = 0;
this.onEnterFrame = function() {
    pulses = pulses + 1;
};
this.stop();"""  # EN/RU: Keep the timeline available for Pause / оставить таймлайн доступным для Pause.

TRACES = ("PASS loaded MovieClip ancestry and the selected instance outline",
          "PASS double-click opened the loaded MovieClip's exact SWD source",
          "PASS VM accepted a breakpoint in the loaded MovieClip script",
          "PASS previous and next MovieClip visits",
          "PASS paused frame picked the deepest painted MovieClip")  # EN/RU: Required evidence / ожидаемые сообщения.


# EN: Mount a scene and a real SWF/SWD, then exercise the stock window in both engines.
# RU: Смонтировать сцену и пару SWF/SWD, затем проверить штатное окно в обоих движках.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    observer = Path(__file__).with_name("paired-movie-clip-tree.as").resolve()
    child, swd = tree_source_pair()
    assets = (("external.swf", child), ("external.swd", swd))
    with TemporaryDirectory(prefix="paired-movie-tree-") as directory:
        root = Path(directory)
        desktop = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        for engine in ("--no-jit", "--jit"):
            run_grid(args, root / engine[2:], desktop, engine, scene(False, ROOT_SCRIPT), "",
                     TRACES, extra_files=assets)
            print(f"PASS MovieClip tree {engine}", flush=True)


if __name__ == "__main__":
    main()
