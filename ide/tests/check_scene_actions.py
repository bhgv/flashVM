# Copyright (c) 2026 bhgv
# EN: Prove source persistence and execution across the real paired editor and exporter.
# RU: Проверить сохранение и исполнение скриптов через штатный редактор и экспорт.

import argparse
import json
from pathlib import Path
from shutil import copy2, copytree
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie, paired_exchange
from check_scene_authoring import SVG

FIRST = ('// Сцена + 🖌 в UTF-8\r\n_root["hero.card"]._x = 30;\n'
         '_root.phase = "first";\n'
         '_root.frameTestGuestProof = true;\n'
         '_root["hero.card"].onMouseUp = function() {\n'
         '    if (this.hitTest(_root._xmouse, _root._ymouse, true)) { _root.gotoAndStop("outro"); }\n'
         '};\n_root.stop();\n').encode()
LAST = ('// Финал 🖌\r\n_root["hero.card"]._x = 150;\n_root.phase = "last";\n'
        '_root["hero.card"].onMouseUp = function() {\n'
        '    if (this.hitTest(_root._xmouse, _root._ymouse, true)) { _root.gotoAndStop("intro"); }\n'
        '};\n'
        '_root.stop();\n').encode()
INVALID = b'_root["hero.card"]._x = 99;\n_root.phase = ;\n'
LOOP = b'while (true) { _root.phase = "loop"; }\n'


# EN: Read exact saved script bytes and the ordered label table from the SVG.
# RU: Прочитать исходные байты скриптов и упорядоченные метки из сохранённого SVG.
def frame_records(path):
    svg = ET.parse(path).getroot()
    metadata = svg.find(SVG + "metadata")
    if metadata is None or metadata.get("id") != "flashvm-scene-v1":
        raise RuntimeError("expected editable scene metadata")
    rows = [line.split("|") for line in metadata.text.splitlines()]
    scripts = [(int(row[1]), bytes.fromhex(row[2])) for row in rows if row[0] == "S"]
    labels = [(int(row[1]), row[2]) for row in rows if row[0] == "N"]
    return scripts, labels


# EN: Author and reopen a project in the matched pair, then run its SWF independently.
# RU: Записать и открыть проект в паре VM, затем запустить его SWF отдельно.
def check(args, root, movie, mode):
    root.mkdir()
    drawing = root / "drawing.svg"
    drawing.write_text('<svg><rect id="hero.card" x="100" y="110" width="80" height="60" '
                       'fill="#e04444"/></svg>', encoding="ascii")
    for name, source in (("last.as2", LAST), ("invalid.as2", INVALID), ("loop.as2", LOOP)):
        (root / name).write_bytes(source)
    assets = root / "assets"
    assets.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, assets / module.name)
    copytree(args.disvm / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")

    def desktop(connection):
        return [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets, "--document",
                "/drawing.svg", "--", "--native-spawn", mode, args.disvm / "desktop-paired.dis"]

    def player(connection):
        draft = ["FVM_PAIRED_TEST_FRAME_DRAFT=1"] if i == 0 else []
        return ["env", f"LD_PRELOAD={args.native_events}", "FVM_PAIRED_TEST_SCENE_PALETTE=1",
                "FVM_PAIRED_TEST_MOVIE_POINTER=1", *draft,
                args.player, *connection, mode, "--window"]

    for i in range(2):
        traces = ("PASS SDL observed the initially visible Scene palette", "PASS SDL clicked both scripted poses in Movie Test")
        if i == 0:
            traces += ("PASS SDL opened frame actions and entered multiline source",)
        paired_exchange(root, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        provider_trace=traces, timeout=80)
        scripts, labels = frame_records(drawing)
        if scripts != [(1, FIRST), (4, LAST)] or labels != [(1, "intro"), (4, "outro"), (6, "end")]:
            raise RuntimeError("scene changed its frame actions or labels")
        if i == 0:
            for name in ("last.as2", "invalid.as2", "loop.as2"):
                (root / name).unlink()

    movie_path = root / "actions.swf"
    exported = movie_path.read_bytes()
    if exported != (root / "reopened.swf").read_bytes() or (root / "recovered.as2").read_bytes() != LAST:
        raise RuntimeError("reopening changed the compiled movie or recovered source")
    subprocess.run((args.movie_check, movie_path, mode, "actions"), check=True, timeout=30)
    print(f"PASS {mode}: frame editor, label validation and undo, named jumps and byte-exact SWF export")
    return exported


# EN: Spell one source message using literals within the AS2 View token budget.
# RU: Записать строку исходника литералами в пределах лимита токена AS2 View.
def source_expression(text):
    return " + ".join(json.dumps(text[offset:offset + 48], ensure_ascii=False)
                      for offset in range(0, len(text), 48))


# EN: Link the observers and compare the two dispatch modes' exports byte for byte.
# RU: Связать наблюдателя и побайтово сравнить экспорты двух режимов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events", "movie-check"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-frame-actions-") as directory:
        root = Path(directory)
        sources = Path(__file__).resolve().parent
        payload = root / "frame-draft-payload.as"
        payload.write_text(f"frameTestTypedSource = {source_expression(FIRST.decode())};\n"
                           f"frameTestLastHex = {source_expression(LAST.hex())};\n", encoding="utf-8")
        observers = tuple(sources / f"paired-frame-{part}.as" for part in ("preview", "draft", "actions"))
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (payload, *observers), fps=1)
        interpreter = check(args, root / "interpreter", movie, "--no-jit")
        jit = check(args, root / "jit", movie, "--jit")
        if interpreter != jit:
            raise RuntimeError("scripted SWF differs between dispatch modes")


if __name__ == "__main__":
    main()
