# Copyright (c) 2026 bhgv
# EN: Check constrained node editing through the paired desktop and SVG file owner.
# RU: Проверить связанные узлы через парную IDE и владельца файлов SVG.

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import run_grid

OPEN = "M 100 200 C 150 200 240 200 300 200 C 400 200 450 250 500 260 C 550 260 590 250 660 200 L 740 200 "
CLOSED = "M 700 380 L 840 380 L 840 550 L 700 550 Z "
OPEN_CUT = "M 100 200 C 150 200 220 140 300 200 C 380 260 450 250 500 260 M 500 260 C 550 260 590 250 660 200 L 740 200 "
CLOSED_CUT = "M 840 380 L 840 550 L 700 550 L 700 380 L 840 380 "
REOPENED = OPEN_CUT.replace("220 140", "210 200").replace("380 260", "390 200")
PALETTE = ("PASS SDL observed the initially visible Scene palette",)


# EN: Seed two named paths in one scene and include its ordinary SVG cover.
# RU: Создать два именованных контура в сцене с обычным предпросмотром SVG.
def stage():
    return (
        '<svg xmlns="http://www.w3.org/2000/svg">\n'
        '  <metadata id="flashvm-scene-v1">\nL|Drawing|1\nK|1\n'
        f"P|curve|0|2382532|6|0|~|{OPEN}\n"
        f"P|loop|0|14697540|6|0|~|{CLOSED}\n"
        "</metadata>\n"
        f'<path id="curve" fill="none" stroke="#245ac4" stroke-width="6" d="{OPEN}"/>\n'
        f'<path id="loop" fill="none" stroke="#e04444" stroke-width="6" d="{CLOSED}"/>\n'
        "</svg>\n"
    )


# EN: Compare the exact editable paths, IDs and aligned handles in both views.
# RU: Сравнить точные пути, ID и связанные ручки в метаданных и предпросмотре.
def verify(drawing, curve):
    svg = ET.parse(drawing).getroot()
    metadata = svg.find(SVG + "metadata")
    if metadata is None or metadata.text.strip("\n").splitlines() != [
        "L|Drawing|1", "K|1", f"P|curve|0|2382532|6|0|020000|{curve}",
        f"P|loop|0|14697540|6|0|~|{CLOSED_CUT}",
    ]:
        raise RuntimeError(f"unexpected authored paths in {drawing}\n{drawing.read_text()}")
    paths = {path.get("id"): path for path in svg.findall(SVG + "path")}
    if set(paths) != {"curve", "loop"}:
        raise RuntimeError("cover lost a named path")
    if paths["curve"].get("data-flashvm-joins") != "020000" or paths["curve"].get("d") != curve:
        raise RuntimeError("cover changed the constrained open subpaths")
    if paths["loop"].get("d") != CLOSED_CUT:
        raise RuntimeError("cut lost a span of the originally closed loop")
    return drawing.read_bytes()


# EN: Run the identical authoring and reopen sequences with both native engines.
# RU: Повторить одинаковые действия и открытие в обоих режимах выполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--native-events", type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    traces = PALETTE if args.native_events else ()
    with TemporaryDirectory(prefix="paired-node-editing-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-node-editing.as").resolve()
        reopened = root / "node-editing-reopen.as"
        reopened.write_text("nodeEditingReopen = true;\n", encoding="ascii")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        reopened_movie = build_movie(root / "reopened.swf", args.as2, args.fir, args.swl, (observer, reopened), fps=1)
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, stage(), "FVM_PAIRED_TEST_NODE_EDITING", traces)
            saved = verify(drawing, OPEN_CUT)
            loaded = run_grid(args, root / (mode[2:] + "-reopened"), reopened_movie, mode,
                              saved.decode("ascii"), "FVM_PAIRED_TEST_NODE_EDITING", traces)
            outputs.append((saved, verify(loaded, REOPENED)))
            print(f"PASS {mode}: smooth and symmetric previews, rejected drag, history, Cut and editable SVG reopen")
        if outputs[0] != outputs[1]:
            raise RuntimeError("SVG paths differ by dispatch mode")


if __name__ == "__main__":
    main()
