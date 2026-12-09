# Copyright (c) 2026 bhgv
"""Exercise the paired cold-start screen. / Проверить стартовый экран парной IDE."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie
from check_scene_timeline import run_grid


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    paths = ("/first.as2", "/second.as2", "/third.as2", "/fourth.as2", "/fifth.as2")
    recents = "".join(f"{len(path)}:{path}" for path in paths)
    paths = tuple((path[1:], "var recent = true;") for path in paths)
    with TemporaryDirectory(prefix="paired-welcome-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-welcome.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1, symbols=True)
        traces = ("PASS welcome draws the supplied vector mark and signature",
                  "PASS welcome fits both one-third bounds and closes without opening a file",
                  "PASS welcome offered the fifth saved file without startup panes",
                  "PASS welcome opened only the selected source")
        run_grid(args, root / "cold", movie, "--no-jit", "", "", traces,
                 extra_files=((*paths, (".flashvm-recent", recents))), document=None)
    print("PASS welcome screen and saved-file shortcut")


if __name__ == "__main__":
    main()
