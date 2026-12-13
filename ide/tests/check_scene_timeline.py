# Copyright (c) 2026 bhgv
# EN: Exercise the multilayer ruler through real SDL input on the paired desktop.
# RU: Проверить многослойную шкалу реальным вводом SDL в парной IDE.

import argparse
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie, paired_exchange
from check_scene_authoring import SVG

SOURCE = "// Timeline fixture\n_root.stop();\n"  # Live code opened by F9 after scrubbing.
SCRIPT = "S|9|" + SOURCE.encode().hex()               # Scene frame-source record.
LABEL = "N|9|arrival"                                # Label sharing the scripted frame.
MARKER = "N|5|middle"                                # Label on a frame without a script.


# EN: Make a valid scene with a held layer, a tween and a hidden track.
# RU: Создать допустимую сцену с экспозицией, интерполяцией и скрытым слоем.
def stage():
    records = (SCRIPT, MARKER, LABEL,
               "V|1|Card|14697540|0|1|~|M 0 0 L 80 0 L 80 60 L 0 60 Z ",
               "L|Backdrop|1", "K|1",
               "P|back|0|15853547|0|1|~|M 40 95 L 940 95 L 940 460 L 40 460 Z ",
               "K|6", "L|Actor|1", "K|1|1",
               "P|actor|1|14697540|0|1|~|M 120 140 L 200 140 L 200 200 L 120 200 Z ",
               "K|8|2", "P|actor|1|14697540|0|1|~|M 380 160 L 460 160 L 460 220 L 380 220 Z ",
               "L|Guide|0", "K|1", "P|guide|0|2269994|0|1|~|M 80 500 L 120 500 L 120 540 L 80 540 Z ")
    header = '<svg xmlns="http://www.w3.org/2000/svg">\n  <metadata id="flashvm-scene-v1">\n'
    cover = ("</metadata>\n<path id='back' d='M 40 95 L 940 95 L 940 460 L 40 460 Z' fill='#f1e7eb'/>\n"
             "<path id='actor' d='M 120 140 L 200 140 L 200 200 L 120 200 Z' fill='#e04444'/>\n</svg>\n")
    return header + "\n".join(records) + "\n" + cover


# EN: Check that the selected layer alone received a blank key at frame nine.
# RU: Проверить, что пустой ключ девятого кадра появился только в выбранном слое.
def verify(drawing):
    metadata = ET.parse(drawing).getroot().find(SVG + "metadata")
    records = metadata.text.splitlines()
    if not all(record in records for record in (SCRIPT, MARKER, LABEL)):
        raise RuntimeError("timeline edit lost the frame script or label")
    layer = None
    keys = {}
    for row in records:
        if row.startswith("L|"):
            layer = row.split("|")[1]
            keys[layer] = []
        if row.startswith("K|"):
            keys[layer].append(row)
    if keys != {"Backdrop": ["K|1", "K|6"], "Actor": ["K|1|1", "K|8|2", "K|9"], "Guide": ["K|1"]}:
        raise RuntimeError(f"the grid edited the wrong exposure: {keys}")
    if records[records.index("K|9") + 1] != "L|Guide|0":
        raise RuntimeError("the new actor key contains artwork")
    return drawing.read_bytes()


# EN: Mount the supplied SVG and wait for the fixture traces. Capture requests the final SDL raster.
# RU: Открыть переданный SVG и дождаться сообщений теста. Capture запрашивает итоговый растр SDL.
def run_grid(args, root, movie, mode, contents, fixture, traces, extra_files=(), *, capture=False, document="/drawing.svg"):
    root.mkdir()
    drawing = root / "drawing.svg"
    drawing.write_text(contents, encoding="ascii")
    for name, contents in extra_files:
        destination = root / name
        destination.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(contents, bytes):
            destination.write_bytes(contents)
        else:
            destination.write_text(contents, encoding="utf-8")
    assets = root / "assets"
    assets.mkdir(exist_ok=True)
    for module in args.disvm.glob("*.dis"):
        copy2(module, assets / module.name)
    copytree(args.disvm / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")

    def desktop(connection):
        command = [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets]
        if document:
            command += ["--document", document]
        return [*command, "--", "--native-spawn", mode, args.disvm / "desktop-paired.dis"]

    def player(connection):
        command = [args.player, *connection, mode, "--window"]
        symbols = movie.with_suffix(".swd")
        if symbols.is_file():
            command += ["--symbols", symbols]
        if capture:
            command += ["--capture", root / "final.ppm"]
        if args.native_events:
            command = ["env", f"LD_PRELOAD={args.native_events}", "FVM_PAIRED_TEST_SCENE_PALETTE=1",
                       f"{fixture}=1", *command]
        return command

    paired_exchange(root, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    provider_trace=traces, timeout=80)
    return drawing


# EN: Persist a blank key after selecting the layer and scrubbing to its frame.
# RU: Сохранить пустой ключ после выбора слоя и перехода к его кадру.
def check(args, root, movie, mode):
    drawing = run_grid(args, root, movie, mode, stage(), "FVM_PAIRED_TEST_SCENE_TIMELINE",
                       ("PASS SDL selected the layer and frame from one timeline cell",
                        "PASS SDL scrubbed the ruler and kept the selected layer"))
    payload = verify(drawing)
    print(f"PASS {mode}: layer cell, captured scrub, frame source and exact blank-key save")
    return payload


# EN: Compare each dispatch mode's saved scene after identical native input.
# RU: Сравнить сцены обоих режимов после одинакового нативного ввода.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-scene-timeline-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-scene-timeline.as").resolve()
        grid = observer.with_name("paired-scene-grid-view.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer, grid), fps=1)
        interpreted = check(args, root / "interpreter", movie, "--no-jit")
        compiled = check(args, root / "jit", movie, "--jit")
        if interpreted != compiled:
            raise RuntimeError("interpreter and JIT saved different timelines")


if __name__ == "__main__":
    main()
