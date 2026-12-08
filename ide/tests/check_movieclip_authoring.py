# Copyright (c) 2026 bhgv
# EN: Verify MovieClip authoring, persisted library identity and standalone SWF behavior.
# RU: Проверить создание MovieClip, сохранение ID библиотеки и работу автономного SWF.

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import run_grid

ARTWORK = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect id="left" x="100" y="115" width="95" height="75" fill="#e04444"/>
  <rect id="right" x="245" y="157" width="80" height="80" fill="#245ac4"/>
  <rect x="595" y="108" width="85" height="65" fill="#189052"/>
</svg>
"""  # Two grouped shapes and a disposable third / две общие фигуры и отдельная третья.
SOURCE = 'this._x = 145;\nthis.proof = this._name;\nthis.left._x = 9;\ntrace("clip started: Привет");\n'


# EN: Verify the native-format definition and both placed instance names.
# RU: Проверить определение в формате IDE и имена двух экземпляров.
def verify_svg(path):
    failure = path.with_name("failure.txt")
    if failure.exists():
        raise RuntimeError(failure.read_text())
    scene = ET.parse(path).getroot().find(SVG + "metadata")
    if scene is None:
        raise RuntimeError("MovieClip edits did not reach the saved file")
    records = [row.split("|") for row in scene.text.strip().splitlines()]
    clips = [row for row in records if row[0] == "C"]
    expected = ["C", "1", "1", "LinkedPair", "225", "122", SOURCE.encode().hex()]
    if clips != [expected]:
        raise RuntimeError(f"saved MovieClip identity, bounds or source differ: {clips}")
    if ["G", "1", "Pair", "2"] not in records:
        raise RuntimeError("MovieClip library name is separate from its linkage ID")
    children = [row[-1] for row in records if row[0] == "A"]
    if children != ["left", "right"]:
        raise RuntimeError(f"grouping or artwork edit dropped named children: {children}")
    instances = [row[1:3] for row in records if row[0] == "P"]
    if instances != [["bundle", "1"], ["second", "1"]]:
        raise RuntimeError(f"placement, deletion or instance IDs differ: {instances}")
    return path.read_bytes()


# EN: Exercise both real SDL context gestures plus the chosen menu button.
# RU: Проверить реальные контекстные жесты SDL и выбранную команду меню.
def check_native_input(args, root, vector, mode):
    observer = vector.with_name("paired-movieclip-input.as")
    group = root / "expect-group.as"
    group.write_text("clipInputCode = false;\n", encoding="ascii")
    for gesture, observers, trace in (
        ("mouse", (vector, observer), "PASS SDL right click drew the MovieClip menu"),
        ("touch", (vector, observer, group), "PASS SDL long tap drew the MovieClip menu before release"),
    ):
        movie = build_movie(root / f"{gesture}.swf", args.as2, args.fir, args.swl, observers, fps=60)
        traces = (trace,)
        if gesture == "touch":
            traces += ("PASS SDL delivered a double tap to the displayed library row",)
        drawing = run_grid(args, root / f"{gesture}-{mode[2:]}", movie, mode, ARTWORK,
                           "FVM_PAIRED_TEST_MOVIECLIP_" + gesture.upper(), traces)
        expected = "MovieClip1|1|4|false" if gesture == "touch" else "MovieClip1|1|3|true"
        result = drawing.with_name("native-movieclip-ok.txt")
        if result.read_text() != expected:
            raise RuntimeError(f"{gesture} did not produce the expected native MovieClip result")
        proof = "native capture moved the source window" if gesture == "mouse" else "double tap placed a library item"
        print(f"PASS {mode}: {gesture} opened the MovieClip context menu and {proof}")


# EN: Compare saves and run the actual exported MovieClip in both execution modes.
# RU: Сравнить сохранения и запустить экспортированный MovieClip в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "movie-check"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--native-events", type=lambda path: Path(path).resolve(),
                        help="optional SDL injection library built from paired-sdl-movieclip.c")
    args = parser.parse_args()
    native_events = args.native_events
    args.native_events = None
    with TemporaryDirectory(prefix="paired-movieclip-") as directory:
        root = Path(directory)
        vector = Path(__file__).with_name("paired-vector-authoring.as").resolve()
        clips = vector.with_name("paired-movieclip-authoring.as")
        skip = root / "skip-edits.as"
        skip.write_text("clipTestReopen = true;\n", encoding="ascii")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (vector, clips), fps=1)
        reopen = build_movie(root / "reopen.swf", args.as2, args.fir, args.swl, (vector, clips, skip), fps=1)
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, ARTWORK, "", ())
            saved = verify_svg(drawing)
            export = drawing.with_name("artwork.swf")
            loaded = run_grid(args, root / (mode[2:] + "-reopened"), reopen, mode, saved.decode("ascii"), "", ())
            if verify_svg(loaded) != saved or loaded.with_name("artwork.swf").read_bytes() != export.read_bytes():
                raise RuntimeError("Saving and reopening changed a MovieClip or its export")
            subprocess.run((args.movie_check, export, mode, "clips"), check=True, timeout=20)
            outputs.append((saved, export.read_bytes()))
            print(f"PASS {mode}: MovieClip maximize, Accept and Test trace, library edits and save/reopen")
        if outputs[0] != outputs[1]:
            raise RuntimeError("Interpreter and JIT authored different MovieClips")
        if native_events:
            args.native_events = native_events
            check_native_input(args, root, vector, "--no-jit")
            check_native_input(args, root, vector, "--jit")


if __name__ == "__main__":
    main()
