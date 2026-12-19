# Copyright (c) 2026 bhgv
# EN: Drive one complete authored scene through the paired IDE and reopen it.
# RU: Провести сцену через авторские действия парной IDE и открыть её снова.

import argparse
import base64
from pathlib import Path
from shutil import copy2, copytree
import struct
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET
import zlib

from check_paired_desktop import build_movie, paired_exchange

SVG = "{http://www.w3.org/2000/svg}"  # Namespace used by the external preview.
INK = bytes.fromhex("0d92da")        # Distinct exact colour of the imported image.


# EN: Decode the expected CWS export to its tag offsets and verify the full extent.
# RU: Распаковать экспорт CWS и проверить полный размер перед разбором тегов.
def decode_cws(data, version=8):
    if data[:4] != b"CWS" + bytes((version,)):
        raise RuntimeError(f"expected zlib-compressed SWF {version}")
    length = int.from_bytes(data[4:8], "little")
    stream = zlib.decompressobj()
    body = stream.decompress(data[8:])
    if not stream.eof or stream.unused_data or len(body) + 8 != length:
        raise RuntimeError("invalid zlib stream or uncompressed SWF length")
    return data[:8] + body


# EN: Produce a small real RGB PNG with a losslessly identifiable pixel.
# RU: Создать небольшой настоящий PNG с однозначным пикселем RGB.
def picture():
    def chunk(name, body):
        return (struct.pack(">I", len(body)) + name + body
                + struct.pack(">I", zlib.crc32(name + body)))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 96, 64, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress((b"\0" + INK * 96) * 64)) + chunk(b"IEND", b""))


# EN: Check both the authored metadata and the ordinary first-frame SVG preview.
# RU: Проверить метаданные автора и обычный предпоказ первого кадра SVG.
def verify_source(path, pixels):
    root = ET.parse(path).getroot()
    metadata = root.find(SVG + "metadata")
    if metadata is None or metadata.attrib.get("id") != "flashvm-scene-v1":
        raise RuntimeError("saved SVG lacks the scene metadata")
    records = metadata.text.strip().splitlines()
    expected = ("V|1|Plate|2382532|1|1|", "L|Layer_1|1", "P|plate|1|", "P|plate_copy|1|",
                "L|Foreground|1", "K|2", "P|badge|2|")
    for record in expected:
        if not any(row.startswith(record) for row in records):
            raise RuntimeError(f"saved scene lacks {record}")
    badges = [line for line in records if line.startswith("P|badge|2|")]
    if (len(badges) != 2 or "M 70 70 " not in badges[0] or "M 190 90 " not in badges[1]):
        raise RuntimeError("the two keyed bitmap placements were not preserved")
    first = root.find(SVG + "image")
    if first is None or first.attrib.get("id") != "badge" or first.attrib.get("transform") != "matrix(1 0 0 1 70 70)":
        raise RuntimeError("ordinary SVG preview must contain the first frame's image")
    prefix, data = first.attrib["href"].split(",", 1)
    if prefix != "data:image/png;base64" or base64.b64decode(data, validate=True) != pixels:
        raise RuntimeError("ordinary SVG preview lost or changed the embedded PNG")
    paths = [(node.attrib.get("id"), node.attrib.get("fill")) for node in root.findall(SVG + "path")]
    if paths != [("plate", "#245ac4"), ("plate_copy", "#245ac4")]:
        raise RuntimeError("SVG preview lost a named symbol placement or a shared definition update")


# EN: Run the real player and mounted Dis file owner twice in an isolated workspace.
# RU: Дважды запустить плеер и владельца файлов Dis в изолированном каталоге.
def check(args, root, movie, mode):
    root.mkdir()
    drawing = root / "drawing.svg"
    pixels = picture()
    (root / "scene-pixels.png").write_bytes(pixels)
    drawing.write_text('<svg><rect id="plate" x="100" y="100" width="220" height="180" fill="#e04444"/></svg>',
                       encoding="ascii")
    # Keep module and font lookup in the built package. Only the test movie
    # belongs to this isolated writable workspace.
    assets = root / "assets"
    assets.mkdir()
    for name in sorted(args.disvm.glob("*.dis")):
        copy2(name, assets / name.name)
    copytree(args.disvm / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")

    def desktop(connection):
        return [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                "--document", "/drawing.svg", "--", "--native-spawn", mode,
                args.disvm / "desktop-paired.dis"]

    capture = root / "scene.ppm"

    def player(connection):
        return ["env", f"LD_PRELOAD={args.native_events}", "FVM_PAIRED_TEST_SCENE_PALETTE=1",
                args.player, *connection, mode, "--window", "--capture", capture]

    for attempt in range(2):
        paired_exchange(root, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        provider_trace=("PASS SDL observed the initially visible Scene palette",), timeout=75)
        verify_source(drawing, pixels)
        encoded = capture.read_bytes()
        start = encoded.index(b"\n255\n") + 5
        if not any(encoded[at:at+3] == INK for at in range(start, len(encoded), 3)):
            raise RuntimeError(f"{mode}: no decoded bitmap pixels reached the scene on run {attempt+1}")
    print(f"PASS {mode}: shared symbol placements, two keyed layers, bitmap, playback, save and reopen")
    return drawing.read_bytes()


# EN: Link the observer at nominal 1 FPS and compare the two dispatch modes.
# RU: Связать наблюдателя при номинальном 1 кадре/с и сравнить режимы исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-scene-") as directory:
        root = Path(directory)
        sources = Path(__file__).resolve().parent
        observers = tuple(sources / f"paired-scene-{part}.as" for part in ("definition", "frames", "authoring"))
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, observers, fps=1)
        interpreted = check(args, root / "interpreter", movie, "--no-jit")
        compiled = check(args, root / "jit", movie, "--jit")
        if interpreted != compiled:
            raise RuntimeError("interpreter and JIT saved different scene snapshots")


if __name__ == "__main__":
    main()
