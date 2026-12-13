# Copyright (c) 2026 bhgv
# EN: Verify the production Scene lists and the saved result in the paired IDE.
# RU: Проверить штатные списки Scene и сохранённый результат в парной IDE.

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import run_grid, stage

TRACE = (
    "PASS Layers shows front-to-back rows and toggles the addressed layer",
    "PASS Timeline list and Grid share frames, layers, labels and scripts",
    "PASS Library scrolled to and placed the selected MovieClip",
)  # EN/RU: Provider evidence / сообщения штатного плеера.


# EN: Extend the shared three-layer timeline with enough definitions to require scrolling.
# RU: Дополнить общий трёхслойный таймлайн определениями, для которых нужна прокрутка.
def scene_with_library():
    assets = [f"V|{slot}|Card_{slot}|14697540|0|1|~|M 0 0 L 80 0 L 80 60 L 0 60 Z "
              for slot in range(2, 12)]
    assets.extend(("T|12|Performer|1|performer_link|100|60", "L|Body|1", "K|1",
                   "P|part|0|2382532|0|1|~|M 0 0 L 100 0 L 100 60 L 0 60 Z ", "K|2", "E|12"))
    return stage().replace("L|Backdrop|1", "\n".join(assets) + "\nL|Backdrop|1", 1)


# EN: Require that the saved layer flags and placement use the exact row and frame.
# RU: Убедиться, что сохранённые флаги и размещение относятся к нужной строке и кадру.
def verify(drawing):
    metadata = ET.parse(drawing).getroot().find(SVG + "metadata")
    records = metadata.text.splitlines()
    if "L|Guide|1|1" not in records:
        raise RuntimeError("visibility or lock was applied to the wrong layer")
    actor = records[records.index("L|Actor|1") + 1:records.index("L|Guide|1|1")]
    selected = actor[actor.index("K|10") + 1:]
    if not any(row.startswith("P|") and row.split("|", 3)[2] == "12" for row in selected):
        raise RuntimeError("selected library definition is missing from Actor frame 10")


# EN: Build the observer with production AS and run both dispatch engines on the same input.
# RU: Собрать наблюдатель со штатным AS и прогнать один вход в обоих движках.
def main():
    parser = argparse.ArgumentParser(description="Exercise the Scene lists in both dispatch engines")
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    observer = Path(__file__).with_name("paired-scene-lists.as")
    with TemporaryDirectory(prefix="paired-scene-lists-") as directory:
        root = Path(directory)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=60)
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, scene_with_library(), "", TRACE)
            verify(drawing)
            print(f"PASS Scene layers, frames and library lists in {mode}", flush=True)


if __name__ == "__main__":
    main()
