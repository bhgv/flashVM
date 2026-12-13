# Copyright (c) 2026 bhgv
# EN: Verify native timeline retiming and its exact persisted scene in both dispatch modes.
# RU: Проверить нативный перенос ключей и сохранённую сцену в обоих режимах.

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import LABEL, MARKER, SCRIPT, run_grid, stage

RETIMED_SCRIPT = SCRIPT.replace("S|9|", "S|8|", 1)  # Script at the source key's original frame.
RETIMED_LABEL = "N|8|arrival"                        # Movie label independent of the moved key.


# EN: Confirm all layer positions, stops, unchanged paths and absolute frame metadata.
# RU: Проверить позиции слоёв, остановки, исходные контуры и метаданные номеров кадров.
def verify(drawing, source):
    metadata = ET.parse(drawing).getroot().find(SVG + "metadata")
    if metadata is None or metadata.get("id") != "flashvm-scene-v1":
        raise RuntimeError("key retiming lost the editable scene")
    records = metadata.text.strip("\r\n").splitlines()
    marks = [record for record in records if record.startswith(("N|", "S|"))]
    if marks != [RETIMED_SCRIPT, MARKER, RETIMED_LABEL]:
        raise RuntimeError(f"key retiming shifted a frame annotation: {marks}")

    original = source.splitlines()
    actor = [record for record in original if record.startswith("P|actor|")]
    backdrop = next(record for record in original if record.startswith("P|back|"))
    guide = next(record for record in original if record.startswith("P|guide|"))
    library = next(record for record in original if record.startswith("V|1|"))
    wanted = [library,
              "L|Backdrop|1", "K|1", backdrop, "K|3", backdrop, "K|7",
              "L|Actor|1", "K|1|1", actor[0], "K|4|2", actor[1], "K|10|2", actor[1],
              "L|Guide|0", "K|1", guide]
    if records[len(marks):] != wanted:
        raise RuntimeError("retiming changed artwork, flags, key order or a different layer:\n" + "\n".join(records))
    return drawing.read_bytes()


# EN: Link the production controls plus the save observer, then compare native runs.
# RU: Собрать штатные элементы и наблюдатель сохранения, затем сравнить нативные прогоны.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    observer = Path(__file__).with_name("paired-key-retime.as").resolve()
    source = stage().replace(SCRIPT, RETIMED_SCRIPT).replace(LABEL, RETIMED_LABEL)
    traces = ("PASS SDL previewed a timeline key drag before changing the scene",
              "PASS SDL marked an occupied key as a refused destination",
              "PASS SDL duplicated a key across timeline pages with Ctrl",
              "PASS SDL undo and redo revealed the restored key on its page")
    with TemporaryDirectory(prefix="paired-key-retime-") as directory:
        root = Path(directory)
        grid = observer.with_name("paired-scene-grid-view.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer, grid), fps=1)
        saved = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, source, "FVM_PAIRED_TEST_SCENE_KEY_RETIME", traces)
            saved.append(verify(drawing, source))
            print(f"PASS {mode}: timeline move, duplicate, cancellation, collision, history and exact key save")
        if saved[0] != saved[1]:
            raise RuntimeError("interpreter and JIT saved different retimed scenes")


if __name__ == "__main__":
    main()
