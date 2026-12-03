# Copyright (c) 2026 bhgv
# EN: Set timing through the real desktop, reopen the SVG and compare its exports.
# RU: Задать темп в штатном редакторе, открыть сохранённый SVG и сравнить экспорт.

import argparse
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import SCRIPT, run_grid, stage

JUMP = "S|1|" + b'_root.gotoAndStop(17);\n'.hex()  # First-frame action exercises the extended hold.
SDL_TIMING = "PASS SDL entered FPS and minimum frames in Scene Movie"  # Observed native fields.
SDL_PALETTE = "PASS SDL observed the initially visible Scene palette"  # Observed on reload.


# EN: Check both the header and the actual number of frames emitted by the writer.
# RU: Проверить заголовок и фактическое число кадров, записанных в ролик.
def verify_movie(movie):
    payload = movie.read_bytes()
    if not payload.startswith(b"FWS\x08") or int.from_bytes(payload[4:8], "little") != len(payload):
        raise RuntimeError("expected a complete uncompressed SWF 8")
    rect_bits = payload[8] >> 3
    at = 8 + (5 + 4 * rect_bits + 7) // 8
    if struct.unpack_from("<HH", payload, at) != (6 * 256, 18):
        raise RuntimeError("SWF header must carry 6 FPS and 18 frames")
    at += 4
    frames = 0
    while at < len(payload):
        tag = struct.unpack_from("<H", payload, at)[0]
        at += 2
        size = tag & 63
        if size == 63:
            size = struct.unpack_from("<I", payload, at)[0]
            at += 4
        frames += tag >> 6 == 1
        at += size
    if frames != 18 or at != len(payload):
        raise RuntimeError("the writer failed to emit all held frames")
    return payload


# EN: Verify exact timing, preserved scripts and label and layer edits on the SVG.
# RU: Проверить точный темп, исходные скрипты, новую метку и слой в SVG.
def verify_scene(drawing, original):
    initial = ET.fromstring(original).find(SVG + "metadata").text.strip("\r\n").splitlines()
    updated = ET.parse(drawing).getroot().find(SVG + "metadata").text.strip("\r\n").splitlines()
    initial.insert(initial.index("N|9|arrival"), "N|7|hold")
    if updated != ["M|6|18", *initial, "L|Overlay|1", "K|1"]:
        raise RuntimeError("saving timing or editing the scene changed unrelated metadata")


# EN: Exercise both dispatch modes and reload the exact saved scene in each mode.
# RU: Проверить оба режима исполнения и повторно открыть точный снимок SVG в каждом.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    source = stage().replace(SCRIPT, JUMP + "\n" + SCRIPT)
    with TemporaryDirectory(prefix="paired-movie-timing-") as temporary:
        root = Path(temporary)
        observer = Path(__file__).with_name("paired-movie-timing.as").resolve()
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, source,
                               "FVM_PAIRED_TEST_MOVIE_TIMING", (SDL_TIMING,))
            verify_scene(drawing, source)
            exported = verify_movie(drawing.with_name("timing.swf"))
            reopened = run_grid(args, root / (mode[2:] + "-reopened"), movie, mode, drawing.read_text(encoding="ascii"),
                                "FVM_PAIRED_TEST_MOVIE_TIMING_REOPEN", (SDL_PALETTE,))
            if verify_movie(reopened.with_name("reopened-timing.swf")) != exported:
                raise RuntimeError("reopening changed the timing or export")
            outputs.append((drawing.read_bytes(), exported))
            print(f"PASS {mode}: native movie settings, validation, Undo/Redo, playback, save/reopen and held SWF frames")
        if outputs[0] != outputs[1]:
            raise RuntimeError("scene or SWF differs between dispatch modes")


if __name__ == "__main__":
    main()
