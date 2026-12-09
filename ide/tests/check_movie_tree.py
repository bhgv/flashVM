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
external._xscale = 200;
external._yscale = 150;
external._rotation = 90;
external._alpha = 50;
external.loadMovie("external.swf");
var pulses = 0;
this.onEnterFrame = function() {
    pulses = pulses + 1;
};
this.stop();"""  # EN/RU: Keep the timeline available for Pause / оставить таймлайн доступным для Pause.

LOADER_SCRIPT = """var loader = new MovieClipLoader();
var listener = new Object();
listener.onLoadStart = function(clip) {
    trace("loader-start");
};
listener.onLoadProgress = function(clip, loaded, total) {
    if (loaded == total && total > 0) {
        trace("loader-progress");
    }
};
listener.onLoadComplete = function(clip) {
    trace("loader-complete");
};
listener.onLoadInit = function(clip) {
    if (clip == external && clip.authored) {
        trace("loader-init");
    }
    if (clip == discard && clip.authored && loader.unloadClip(clip)) {
        trace("loader-unload-queued");
    }
};
listener.onLoadError = function(clip, error) {
    trace("loader-error:" + error);
};
loader.addListener(listener);
loader.loadClip("external.swf", external);
var missing = this.createEmptyMovieClip("missing", 92);
loader.loadClip("missing.swf", missing);
var discard = this.createEmptyMovieClip("discard", 93);
discard._x = 600;
loader.loadClip("plain.swf", discard);
"""  # EN/RU: Exercise the standard loader callbacks / проверить штатные события загрузчика.

TRACES = ("PASS loaded MovieClip ancestry and the selected instance outline",
          "PASS double-click opened the loaded MovieClip's exact SWD source",
          "PASS VM accepted a breakpoint in the loaded MovieClip script",
          "PASS previous and next MovieClip visits",
          "PASS paused frame picked the deepest painted MovieClip",
          "PASS focused MovieClip keeps its own pose and alpha")  # EN/RU: Required evidence / ожидаемые сообщения.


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
    child, swd = tree_source_pair(local_pose=True)
    assets = (("external.swf", child), ("external.swd", swd), ("plain.swf", child))
    with TemporaryDirectory(prefix="paired-movie-tree-") as directory:
        root = Path(directory)
        desktop = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        for engine in ("--no-jit", "--jit"):
            for kind, script in (("direct", ROOT_SCRIPT), ("loader", ROOT_SCRIPT.replace(
                    'external.loadMovie("external.swf");', LOADER_SCRIPT))):
                run_grid(args, root / f"{engine[2:]}-{kind}", desktop, engine, scene(False, script),
                         "", TRACES, extra_files=assets)
                print(f"PASS MovieClip tree {engine} {kind}", flush=True)


if __name__ == "__main__":
    main()
