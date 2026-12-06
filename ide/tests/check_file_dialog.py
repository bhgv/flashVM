# Copyright (c) 2026 bhgv
# EN: Check paired shelf Open/Save As and visual SVG geometry in both execution modes.
# RU: Проверить открытие и сохранение с полки и визуальную правку SVG в обоих режимах.

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_scene_timeline import run_grid
from check_vector_authoring import SVG, build_movie, source


def main():
    """Use the production paired player and compare the saved artifact across modes."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    with TemporaryDirectory(prefix="paired-file-dialog-") as temporary:
        root = Path(temporary)
        scripts = tuple(Path(__file__).with_name(name).resolve() for name in
                        ("paired-file-dialog.as", "paired-file-choices.as", "paired-file-dispatch.as"))
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, scripts, fps=1)
        results = []
        for mode in ("--no-jit", "--jit"):
            extra = (("Example.AS3", "var example:int = 3;\n"), ("Other.SVG", source()))
            drawing = run_grid(args, root / mode[2:], movie, mode, source(), "", (), extra)
            copied = drawing.parent / "Copies" / "Copy.svg"
            if drawing.read_text(encoding="ascii") != source():
                raise RuntimeError("Save As wrote to the original drawing")
            base = ET.parse(copied).getroot().find(f"{SVG}path[@id='base']")
            if base is None or base.get("d", "").strip() != "M 101 100 L 251 100 L 251 200 L 101 200 Z":
                raise RuntimeError("the file chooser lost the visual property edit")
            code = drawing.parent / "Copies" / "Source.txt"
            if code.read_text(encoding="utf-8") != "saved from editor four":
                raise RuntimeError("right-shelf Save As used the wrong document")
            results.append((copied.read_bytes(), code.read_bytes()))
            print(f"PASS {mode}: property stepper and right-shelf Save As/Open in the workspace")
        if results[0] != results[1]:
            raise RuntimeError("interpreter and JIT saved different drawings")


if __name__ == "__main__":
    main()
