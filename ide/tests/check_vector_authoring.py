# Copyright (c) 2026 bhgv
# EN: Verify selection, style, pen, symbols and animation through paired IDE save and export.
# RU: Проверить выделение, оформление, перо, символы и анимацию через запись и экспорт парной IDE.

import argparse
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import decode_cws, SVG
from check_scene_timeline import run_grid


# EN: Return a named scene with overlapping paths and two keys of a third path.
# RU: Вернуть именованную сцену с перекрывающимися путями и двумя ключами третьего.
def source():
    return """<svg xmlns="http://www.w3.org/2000/svg">
  <metadata id="flashvm-scene-v1">
V|1|Tile|13382451|0|1|~|M 20 20 L 60 20 L 60 60 L 20 60 Z\x20
L|Art|1
K|1
P|base|0|2382532|0|1|~|M 100 100 L 250 100 L 250 200 L 100 200 Z\x20
P|top|0|2267477|0|1|~|M 220 140 L 350 140 L 350 260 L 220 260 Z\x20
P|morph|0|15774499|0|1|~|M 570 190 L 620 190 L 620 235 L 570 235 Z\x20
P|tile|1|13382451|0|1|~|M 700 120 L 760 120 L 760 180 L 700 180 Z\x20
K|5
P|morph|0|15774499|0|1|~|M 610 190 L 650 190 L 680 190 L 680 235 L 610 235 Z\x20
P|transparent|0|8438912|3|1|~:8421376,0,100,-1|M 595 170 L 700 170 L 700 250 L 595 250 Z\x20
</metadata>
<path id="base" fill="#245ac4" d="M 100 100 L 250 100 L 250 200 L 100 200 Z"/>
</svg>
"""


# EN: Compute the signed area of the test's polygon commands.
# RU: Вычислить знаковую площадь по командам тестового многоугольника.
def area(path):
    words = path.split()
    vertices = [(int(words[i + 1]), int(words[i + 2])) for i in range(0, len(words) - 1, 3)]
    return sum(x * v - u * y for (x, y), (u, v) in zip(vertices, vertices[1:] + vertices[:1])) / 2


# EN: Confirm file metadata and ordinary SVG carry the same authored result.
# RU: Проверить совпадение результата в метаданных и обычном SVG.
def verify_svg(path):
    failure = path.with_name("failure.txt")
    if failure.exists():
        raise RuntimeError(failure.read_text())
    xml = ET.parse(path).getroot()
    records = xml.find(SVG + "metadata").text.strip("\n").splitlines()
    base = next(row for row in records if row.startswith("P|base|")).split("|")
    if base[3:7] != ["16711680", "3", "1", "~:255,80,40,65280"] or abs(area(base[7])) != 27600:
        raise RuntimeError(f"selection, alignment, transform, union or style differs: {base}")
    expected = (
        "V|1|Tile|13382451|0|1|~|M 32 29 L 72 29 L 72 69 L 32 69 Z ",
        "P|~|0|2382532|8|0|~|M 410 290 C 445 265 465 290 495 305 Z ",
        "L|Art|1|1",
        "K|1|4",
    )
    if not all(row in records for row in expected):
        raise RuntimeError(f"symbol, pen, lock or shape interpolation differs: {records}")
    if len([row for row in records if row.startswith("P|")]) != 6:
        raise RuntimeError("an edit passed the lock or union retained an operand")
    cover = xml.find(f"{SVG}path[@id='base']")
    gradient = xml.find(f"{SVG}defs/{SVG}linearGradient")
    if cover.get("stroke") != "#0000ff" or cover.get("stroke-opacity") != "0.4" or gradient is None:
        raise RuntimeError("ordinary SVG cover lost its gradient or independent stroke")
    return path.read_bytes()


# EN: Check both gradient stops, the stroke color and every emitted frame.
# RU: Проверить обе точки градиента, цвет обводки и все записанные кадры.
def verify_swf(path):
    packed = path.read_bytes()
    payload = decode_cws(packed)
    at = 8 + (5 + 4 * (payload[8] >> 3) + 7) // 8 + 4
    frames = 0
    gradient = False
    while at < len(payload):
        tag = struct.unpack_from("<H", payload, at)[0]
        at += 2
        size = tag & 63
        if size == 63:
            size = struct.unpack_from("<I", payload, at)[0]
            at += 4
        frames += tag >> 6 == 1
        if tag >> 6 == 32:
            shape = payload[at:at + size]
            gradient |= bytes.fromhex("0200ff0000ccff00ff00cc") in shape and bytes.fromhex("0000ff66") in shape
        at += size
    if frames != 5 or not gradient or at != len(payload):
        raise RuntimeError("SWF lacks the authored gradient, stroke or frames")
    return packed


# EN: Seed the overlap test with anonymous, named and separate blue fills.
# RU: Подготовить безымянную, именованную и отдельную синие заливки для слияния.
def overlapping_fills():
    return """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect x="100" y="100" width="100" height="100" fill="#245ac4"/>
  <rect id="keep" x="269" y="177" width="12" height="10" fill="#245ac4"/>
  <rect x="500" y="300" width="40" height="40" fill="#245ac4"/>
</svg>
"""


# EN: Confirm the saved rectangle and brush fused, leaving independent paths.
# RU: Проверить слияние прямоугольника и мазка с сохранением отдельных путей.
def verify_overlapping_fills(drawing):
    shapes = ET.parse(drawing).getroot().findall(SVG + "path")
    if len(shapes) != 3 or not all(shape.get("fill") == "#245ac4" for shape in shapes):
        raise RuntimeError("overlapping fills did not produce one path alongside the independent paths")
    named, separate, combined = shapes
    if named.get("id") != "keep" or abs(area(named.get("d"))) != 120 or abs(area(separate.get("d"))) != 1600:
        raise RuntimeError("union changed a named or disjoint shape")
    outline = combined.get("d")
    vertices = outline.split()
    right = max(int(vertices[index + 1]) for index in range(0, len(vertices) - 1, 3))
    if outline.count("M") != 1 or right != 298 or not 15800 < abs(area(outline)) < 16500:
        raise RuntimeError(f"rectangle and brush did not form one filled boundary: {outline}")
    return drawing.read_bytes()


# EN: Move and rotate one figure, then compare the persisted result across both modes.
# RU: Переместить центр и повернуть фигуру, затем сравнить результат обоих режимов.
def check_pivot(args, root, observer):
    source = ('<svg xmlns="http://www.w3.org/2000/svg"><rect id="marker" '
              'x="100" y="100" width="100" height="60" fill="#245ac4"/></svg>')
    pivot = observer.with_name("paired-vector-pivot.as")
    movie = build_movie(root / "pivot.swf", args.as2, args.fir, args.swl, (observer, pivot), fps=1)
    results = []
    for mode in ("--no-jit", "--jit"):
        drawing = run_grid(args, root / mode[2:], movie, mode, source, "", (), capture=True)
        failure = drawing.with_name("failure.txt")
        if failure.exists():
            raise RuntimeError(failure.read_text())
        xml = ET.parse(drawing).getroot()
        records = xml.find(SVG + "metadata").text.splitlines()
        expected = "P|marker|0|2382532|0|1|~;300,176|M 138 38 L 138 138 L 78 138 L 78 38 Z "
        if expected not in records:
            raise RuntimeError(f"{mode}: the saved path or its rotation center is wrong")
        header = b"P6\n960 640\n255\n"
        with drawing.with_name("final.ppm").open("rb") as raster:
            if raster.read(len(header)) != header:
                raise RuntimeError(f"{mode}: missing final desktop raster")
        results.append((drawing.read_bytes(), decode_cws(drawing.with_name("artwork.swf").read_bytes())))
        print(f"PASS {mode}: off-center grab, return without edit, rotation handle and saved SVG")
    if results[0] != results[1]:
        raise RuntimeError("Interpreter and JIT authored different rotation centers")


# EN: Run the same save, reopen and export through both native dispatch modes.
# RU: Прогнать одинаковое сохранение, открытие и экспорт в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--pivot", action="store_true", help="run the rotation-center gesture regression only")
    args = parser.parse_args()
    args.native_events = None
    with TemporaryDirectory(prefix="paired-vector-authoring-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-vector-authoring.as").resolve()
        if args.pivot:
            check_pivot(args, root, observer)
            return
        style_input = observer.with_name("paired-vector-style-input.as")
        opener = root / "vector-authoring-reopen.as"
        opener.write_text(
            'vectorAuthoringSteps = [["scene", "seek", 3], ["morph"], ["scene", "seek", 1]];\n',
            encoding="ascii",
        )
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (style_input, observer), fps=1)
        reopen = build_movie(root / "reopen.swf", args.as2, args.fir, args.swl, (style_input, observer, opener), fps=1)
        merging = Path(__file__).with_name("paired-vector-merge-fills.as").resolve()
        merge_movie = build_movie(root / "merge.swf", args.as2, args.fir, args.swl, (style_input, observer, merging), fps=1)
        controls = observer.with_name("paired-vector-coordinates.as")
        controls_movie = build_movie(root / "controls.swf", args.as2, args.fir, args.swl,
                                     (style_input, observer, controls), fps=1)
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, source(), "", ())
            saved = verify_svg(drawing)
            exported = verify_swf(drawing.with_name("artwork.swf"))
            loaded = run_grid(args, root / (mode[2:] + "-reopened"), reopen, mode, saved.decode("ascii"), "", ())
            if verify_svg(loaded) != saved or verify_swf(loaded.with_name("artwork.swf")) != exported:
                raise RuntimeError("SVG reopen changed artwork or exported SWF")
            merged = run_grid(args, root / (mode[2:] + "-merged"), merge_movie, mode, overlapping_fills(), "", ())
            controlled = run_grid(args, root / (mode[2:] + "-controls"), controls_movie, mode, source(), "", ())
            failure = controlled.with_name("failure.txt")
            if failure.exists():
                raise RuntimeError(failure.read_text())
            controlled_xml = ET.parse(controlled).getroot()
            base = controlled_xml.find(f"{SVG}path[@id='base']")
            if base is None or base.get("d", "").strip() != "M 350 260 L 550 260 L 550 410 L 350 410 Z":
                raise RuntimeError(f"incorrect saved ruler and numeric geometry in {controlled}")
            outputs.append((saved, exported, verify_overlapping_fills(merged), controlled.read_bytes()))
            print(f"PASS {mode}: ruler zero with optional snapping, exact geometry and separate guide and node snapping")
            print(f"PASS {mode}: marquee, alignment, Boolean paths, paint, pen, join, shape tween, layer lock and symbol edit")
            print(f"PASS {mode}: same-color brush and rectangle union preserves named and disjoint fills")
        if outputs[0] != outputs[1]:
            raise RuntimeError("interpreter and JIT authored different output")


if __name__ == "__main__":
    main()
