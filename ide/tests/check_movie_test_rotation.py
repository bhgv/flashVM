# Copyright (c) 2026 bhgv
"""Check Run → Test rotation for a one-frame MovieClip with an open source window.

Проверить вращение однокадрового MovieClip через Run → Test при открытом исходнике.
"""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

ROTATION = (  # EN/RU: Exact operations plus a sampled angle / операции и измерение угла.
    'this._rotation += 2;\n\nthis.gotoAndPlay(1);\n'
    'trace("ROTATE " + Math.round(this._rotation));'
)
TRACES = (  # EN/RU: Required guest and presentation observations / наблюдения гостя и показа.
    "PASS Run Test advanced the one-frame MovieClip rotation",
    "PASS Run Test presented a changed raster",
    "PASS Run Test preserved the open MovieClip source",
)
DRAFT_TRACES = (  # EN/RU: Additional draft and replacement checks / смена и сохранность черновика.
    "PASS Run Test restarted with the latest draft and preserved accepted source",
    "PASS Run Test reported the invalid draft instead of running the old movie",
)


# EN: Remove the second key and script from the shared SVG fixture; return one exposed frame.
# RU: Удалить второй ключ и код из общего SVG и вернуть один видимый кадр.
def one_frame(source):
    return "\n".join(line for line in scene(True, source).split("\n")
                     if line not in ("K|2", "S|1|") and not line.startswith("S|2|"))


# EN: Use the paired application's production build and compare both guest execution modes.
# RU: Собрать штатную парную IDE и проверить оба режима исполнения гостя.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--case", choices=("accepted", "draft", "both"), default="both")
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    observer = Path(__file__).with_name("paired-movie-test-rotation.as").resolve()
    cases = {"accepted": ROTATION, "draft": ""}
    with TemporaryDirectory(prefix="paired-test-rotation-") as temporary:
        root = Path(temporary)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=60)
        for case, source in cases.items():
            if args.case in (case, "both"):
                for mode in ("--no-jit", "--jit"):
                    svg = one_frame(source)
                    traces = TRACES + DRAFT_TRACES if case == "draft" else TRACES
                    path = run_grid(args, root / (case + mode[1:]), movie, mode, svg, "", traces)
                    if path.read_text(encoding="utf-8") != svg:
                        raise RuntimeError(f"{case} {mode}: Run Test rewrote the project")
                    print(f"PASS Run Test rotated the {case} MovieClip in {mode}", flush=True)


if __name__ == "__main__":
    main()
