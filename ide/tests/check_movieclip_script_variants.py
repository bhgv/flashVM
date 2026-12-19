# Copyright (c) 2026 bhgv
"""Check the real context menu, three source editors and SVG persistence.
Проверить штатное контекстное меню, три редактора кода и сохранение SVG.
"""

import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_movieclip_authoring import ARTWORK
from check_paired_desktop import build_movie
from check_scene_authoring import SVG
from check_scene_timeline import run_grid

SOURCES = {
    1: 'trace(101);\n',
    2: 'this._x = 123;\ntrace("AS2 Привет");\n',
    3: 'this.x = 130;\ntrace("AS3 Привет");\n',
}  # EN/RU: Exact accepted UTF-8 bytes / точные принятые байты UTF-8.


# EN: Read the legacy AS2 code and the additional language records from one definition.
# RU: Прочитать старое поле AS2 и дополнительные записи языков одного определения.
def verify(path):
    metadata = ET.parse(path).getroot().find(SVG + "metadata")
    rows = [line.split("|") for line in metadata.text.splitlines()]
    clips = [row for row in rows if row[0] == "C"]
    if len(clips) != 1 or clips[0][1] != "1":
        raise RuntimeError(f"expected exactly one MovieClip, got {clips}")
    profiles = {2: clips[0][6]}
    for row in rows:
        if row[0] == "U":
            profile = int(row[2])
            if row[1] != clips[0][1] or profile in profiles:
                raise RuntimeError(f"invalid language identity {row[:3]}")
            profiles[profile] = row[3]
    if profiles != {profile: text.encode().hex() for profile, text in SOURCES.items()}:
        raise RuntimeError(f"saved profiles differ: {profiles}")
    return path.read_bytes()


# EN: Build with the repository tools and pair real interpreter/JIT desktops twice.
# RU: Собрать штатными инструментами и дважды запустить рабочий стол в двух режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    with TemporaryDirectory(prefix="paired-clip-variants-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-movieclip-variants.as")
        reopen = root / "reopen.as"
        reopen.write_text("variantReopen = true;\n", encoding="ascii")
        desktop = build_movie(root / "edit.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        reopened = build_movie(root / "reopen.swf", args.as2, args.fir, args.swl, (observer, reopen), fps=1)
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], desktop, mode, ARTWORK, "",
                               ("PASS all MovieClip profiles saved independently",))
            saved = verify(drawing)
            again = run_grid(args, root / (mode[2:] + "-reopen"), reopened, mode,
                             saved.decode("ascii"), "", ("PASS all MovieClip profiles reopened independently",))
            if verify(again) != saved:
                raise RuntimeError(f"{mode}: reopen changed the saved SVG")
            print(f"PASS {mode}: AS3 menu selection, independent AS1/AS2/AS3 drafts and save/reopen", flush=True)


if __name__ == "__main__":
    main()
