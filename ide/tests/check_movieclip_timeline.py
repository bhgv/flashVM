# Copyright (c) 2026 bhgv
# EN: Round-trip nested timelines and test the exported sprite in a standalone VM.
# RU: Проверить вложенные таймлайны после записи и в автономном проигрывателе.

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_movieclip_authoring import ARTWORK
from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import run_grid


# EN: Check independent scopes, authored links, and absence of deleted placements.
# RU: Проверить независимые области, переходы и отсутствие удалённых экземпляров.
def verify(path):
    failure = path.with_name("failure.txt")
    if failure.exists():
        raise RuntimeError(failure.read_text())
    metadata = ET.parse(path).getroot().find(SVG + "metadata")
    if metadata is None:
        raise RuntimeError("MovieClip timeline edits were not saved")
    records = metadata.text.strip().splitlines()
    begin = next(index for index, row in enumerate(records) if row.startswith("T|1|MovieClip1|"))
    end = records.index("E|1", begin)
    outer = records[begin + 1:end]
    stage = records[end + 1:]
    expected_source = "S|1|" + "this.first = this._name;\n".encode().hex()
    if expected_source not in outer or "N|3|arrival" not in outer or "L|Motion|1" not in outer:
        raise RuntimeError(f"scope metadata changed: {outer}")
    if not any(row.startswith("P|left|0|") and row.endswith("|5|R") for row in outer):
        raise RuntimeError("grouping lost the original stage button target")
    if not any(row.startswith("P|right|0|") and row.endswith("|3|1") for row in records[:begin]):
        raise RuntimeError("nested grouping lost the enclosing MovieClip button target")
    if not any(row.startswith("P|inside|2|") for row in outer):
        raise RuntimeError("nested grouping did not leave its instance in the parent timeline")
    if not any(row.startswith("S|3|") for row in outer) or not any(row.startswith("P|mark|0|") for row in outer):
        raise RuntimeError("third-frame code or artwork is missing")
    if any("MovieClip3" in row or (row.startswith("P|") and row.split("|")[2] == "3") for row in records):
        raise RuntimeError("confirmed deletion left a library definition or reference")
    if [row.split("|")[1:3] for row in stage if row.startswith("P|")] != [["bundle", "1"]]:
        raise RuntimeError("editing a clip changed the parent Stage")
    return path.read_bytes()


# EN: Compare both execution policies, including save, reopen and actual playback.
# RU: Сравнить режимы исполнения при записи, открытии и проигрывании.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "movie-check"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    with TemporaryDirectory(prefix="paired-clip-timeline-") as directory:
        root = Path(directory)
        vector = Path(__file__).with_name("paired-vector-authoring.as").resolve()
        observer = vector.with_name("paired-movieclip-timeline.as")
        skip = root / "skip-edits.as"
        skip.write_text("clipTimelineReopen = true;\n", encoding="ascii")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (vector, observer), fps=1)
        reopen = build_movie(root / "reopen.swf", args.as2, args.fir, args.swl, (vector, observer, skip), fps=1)
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, ARTWORK, "", ())
            saved = verify(drawing)
            export = drawing.with_name("artwork.swf")
            loaded = run_grid(args, root / (mode[2:] + "-reopened"), reopen, mode, saved.decode("ascii"), "", ())
            if verify(loaded) != saved or export.read_bytes() != loaded.with_name("artwork.swf").read_bytes():
                raise RuntimeError("Reopening changed authored MovieClip timelines or exported bytes")
            subprocess.run((args.movie_check, export, mode, "timeline"), check=True, timeout=20)
            outputs.append((saved, export.read_bytes()))
            print(f"PASS {mode}: close draft, nested scope, layers, keys, references, Undo and reopen")
        if outputs[0] != outputs[1]:
            raise RuntimeError("Interpreter and JIT authored different nested timelines")


if __name__ == "__main__":
    main()
