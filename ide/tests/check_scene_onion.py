# Copyright (c) 2026 bhgv
# EN: Exercise the onion skin with real SDL pixels and compare the exported scene.
# RU: Проверить соседние кадры по пикселям SDL и сравнить экспорт сцены.

import argparse
import base64
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET
import zlib

from check_paired_desktop import build_movie
from check_scene_authoring import decode_cws, SVG
from check_scene_timeline import run_grid


# EN: Make a 64-pixel RGBA image with opaque neutral art and a transparent rim.
# RU: Сделать RGBA-изображение шириной 64 пикселя с непрозрачным центром и прозрачными краями.
def sprite():
    # EN/RU: Pack one PNG chunk with its CRC / Записать блок PNG и его CRC.
    def chunk(name, body):
        return struct.pack(">I", len(body)) + name + body + struct.pack(">I", zlib.crc32(name + body))

    clear = b"\x00\x00\x00\x00"
    ink = b"\x20\x20\x20\xff"
    rim = b"\0" + clear * 64
    stripe = b"\0" + clear * 8 + ink * 48 + clear * 8
    pixels = rim * 8 + stripe * 48 + rim * 8
    data = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 64, 64, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(pixels)) + chunk(b"IEND", b""))
    return base64.b64encode(data).decode("ascii")


# EN: Give frame two a solid current path and a tween whose next pose is a
# nested bitmap. The first frame supplies a separate vector and a hidden layer.
# RU: Дать второму кадру контур и интерполяцию с вложенным растром.
# Первый кадр содержит отдельный контур и скрытый слой.
def stage():
    records = (f"B|1|Sprite|png|64|64|{sprite()}",
               "G|2|Album|1", "A|1|0|0|1|~|M 0 0 L 64 0 L 64 64 L 0 64 Z ",
               "L|Backdrop|1", "K|1",
               "P|back|0|15790320|0|1|~|M 40 60 L 940 60 L 940 520 L 40 520 Z ",
               "L|Actor|1", "K|1",
               "P|before|0|14697540|0|1|~|M 160 160 L 280 160 L 280 280 L 160 280 Z ",
               "K|2|1", "P|current|0|2267477|0|1|~|M 440 160 L 540 160 L 540 280 L 440 280 Z ",
               "P|badge|2|0|0|1|~|M 560 160 L 680 160 L 680 280 L 560 280 Z ",
               "K|4", "P|badge|2|0|0|1|~|M 840 160 L 960 160 L 960 280 L 840 280 Z ",
               "L|Guide|0", "K|1", "P|guide|0|16340992|0|1|~|M 560 340 L 680 340 L 680 440 L 560 440 Z ")
    prefix = '<svg xmlns="http://www.w3.org/2000/svg">\n  <metadata id="flashvm-scene-v1">\n'
    cover = ("</metadata>\n<path id='back' d='M 40 60 L 940 60 L 940 520 L 40 520 Z' fill='#f0f0f0'/>\n"
             "<path id='before' d='M 160 160 L 280 160 L 280 280 L 160 280 Z' fill='#e04444'/>\n</svg>\n")
    return prefix + "\n".join(records) + "\n" + cover


# EN: Compare editable metadata and actual export bytes, irrespective of the view.
# RU: Сравнить авторские метаданные и байты экспорта при разных режимах просмотра.
def verify(drawing, source):
    initial = ET.fromstring(source).find(SVG + "metadata")
    actual = ET.parse(drawing).getroot().find(SVG + "metadata")
    if actual is None or actual.text != initial.text:
        raise RuntimeError("adjacent exposure preview changed the authored scene")
    plain = drawing.with_name("without-onion.swf").read_bytes()
    tinted = drawing.with_name("with-onion.swf").read_bytes()
    decode_cws(plain)
    if plain != tinted:
        raise RuntimeError("changing the editing view changed the exported SWF")
    return drawing.read_bytes(), plain


# EN: Run the production editor with its native event fixture in both modes.
# RU: Запустить штатный редактор с нативным вводом в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    traces = ("PASS SDL showed tinted vector and nested bitmap exposures with transparent edges",
              "PASS SDL selected current artwork and passed through adjacent artwork",
              "PASS SDL kept both onion exposures aligned with the zoomed page",
              "PASS SDL removed the zoomed raster when restoring the camera",
              "PASS SDL suspended onion skin during playback and restored it for editing")
    with TemporaryDirectory(prefix="paired-scene-onion-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-scene-onion.as").resolve()
        grid = observer.with_name("paired-scene-grid-view.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer, grid), fps=1)
        source = stage()
        outputs = []
        for mode in ("--no-jit", "--jit"):
            drawing = run_grid(args, root / mode[2:], movie, mode, source, "FVM_PAIRED_TEST_SCENE_ONION", traces)
            outputs.append(verify(drawing, source))
            print(f"PASS {mode}: adjacent vector and tween bitmap pixels, zoom, playback, picking and exact SWF")
        if outputs[0] != outputs[1]:
            raise RuntimeError("onion workflow produced different files in interpreter and JIT")


if __name__ == "__main__":
    main()
