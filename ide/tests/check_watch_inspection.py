# Copyright (c) 2026 bhgv
"""Exercise copied Watch paths and removed fields. / Проверить пути Watch и исчезнувшие поля."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

SCRIPT = """var rows = new Array();
rows[0] = new Object();
rows[0].value = 7;
rows[0]["a.b"] = "clock label";
rows[0].old = 41; rows[0].fraction = 429.5;
trace(rows[0].fraction);
delete rows[0].old;
rows[0].value = 8;
trace(rows[0]["a.b"]);
this.stop();
var bins = [];
var i = 0;
while (i < 64) { bins[i] = 1000 + i; i = i + 1; }
trace(bins[63]);
bins[63] = 1064;
trace(bins[63]);"""

CHECKS = ("PASS Watch resolved indexed source hits and rejected computed receivers",
          "PASS Watch searched by value and copied it from the card menu",
          "PASS stopped movie stopped polling the guest mailbox",
          "PASS Watch fitted and switched fractional decimal, hex and binary",
          "PASS Watch showed a deleted field and kept the changed sibling visible",
          "PASS Watch retired the deleted row after the following stop",
          "PASS Watch paged an uncopied array field without advancing the stop",
          "PASS Watch re-read the field and highlighted its change at the next stop")


# EN: Run the same real stopped source and snapshot assertions in both engines.
# RU: Проверить настоящие исходники и снимки остановок в обоих движках.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    test = Path(__file__).with_name("paired-watch-inspection.as")
    with TemporaryDirectory(prefix="paired-watch-inspection-") as directory:
        root = Path(directory)
        observer = (test.with_name("paired-watch-inspection-controls.as"),
                    test.with_name("paired-watch-inspection-pages.as"), test)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, observer, fps=1)
        for engine, mode in (("interpreter", "--no-jit"), ("JIT", "--jit")):
            run_grid(args, root / engine, movie, mode, scene(False, SCRIPT), "", CHECKS, capture=True)
            print(f"PASS Watch value inspection in {engine}", flush=True)


if __name__ == "__main__":
    main()
