# Copyright (c) 2026 bhgv
"""Exercise the paired cold-start screen. / Проверить стартовый экран парной IDE."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie
from check_scene_timeline import run_grid


# EN: Build once and launch separate empty workspaces with the same recent fixture.
# RU: Собрать один раз и открыть отдельные рабочие области с одинаковой историей.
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
        for mode in ("--no-jit", "--jit"):
            run_grid(args, root / mode[2:], movie, mode, "", "", traces,
                     extra_files=(*paths, (".flashvm-recent", recents)), document=None)
            print(f"PASS {mode}: welcome screen and saved-file shortcut", flush=True)


if __name__ == "__main__":
    main()
