# Copyright (c) 2026 bhgv
# EN: Author, save, reopen and export the same movie under both VM dispatch modes.
# RU: Создать, сохранить, открыть и экспортировать ролик в обоих режимах VM.

import argparse
from pathlib import Path
from shutil import copy2, copytree
import struct
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

from check_paired_desktop import build_movie, paired_exchange
from check_scene_authoring import picture, SVG


# EN: Verify the editable metadata, SVG cover and the deterministic SWF header.
# RU: Проверить метаданные, первый кадр SVG и детерминированный заголовок SWF.
def verify(drawing, exported):
    svg = ET.parse(drawing).getroot()
    metadata = svg.find(SVG + "metadata")
    if metadata is None or metadata.get("id") != "flashvm-scene-v1":
        raise RuntimeError("expected editable scene metadata")
    records = metadata.text.strip().splitlines()
    for prefix in ("N|5|destination", "B|1|", "G|2|Card|2", "A|0|", "A|1|", "L|Layer_1|1", "K|1|3",
                   "P|card|2|", "K|5", "L|Controls|1", "P|jump|0|"):
        if not any(row.startswith(prefix) for row in records):
            raise RuntimeError(f"saved scene lacks {prefix}")
    if not any(row.startswith("P|jump|") and row.endswith("|5") for row in records):
        raise RuntimeError("saved button lost its target")
    group = svg.find(SVG + "g")
    if group is None or group.get("id") != "card" or group.find(SVG + "image") is None:
        raise RuntimeError("cover lost the combined artwork or its instance ID")
    if group.find(SVG + "path") is None:
        raise RuntimeError("cover lost the group's vector artwork")
    payload = exported.read_bytes()
    if not payload.startswith(b"FWS\x08") or int.from_bytes(payload[4:8], "little") != len(payload):
        raise RuntimeError("invalid uncompressed SWF 8 header")
    rect_bits = payload[8] >> 3
    rate_at = 8 + (5 + 4 * rect_bits + 7) // 8
    if struct.unpack_from("<HH", payload, rate_at) != (12 * 256, 5):
        raise RuntimeError("export lacks five authored frames at 12 FPS")
    return payload


# EN: Use a new workspace for each mode and restart from the saved SVG.
# RU: Использовать отдельный каталог для каждого режима и перезапускать сохранённый SVG.
def check(args, root, movie, mode):
    root.mkdir()
    drawing = root / "drawing.svg"
    drawing.write_text('<svg><path fill="#e04444" d="M 130 140 C 170 100 300 100 350 140 '
                       'L 350 260 L 130 260 Z"/></svg>', encoding="ascii")
    (root / "pixels.png").write_bytes(picture())
    assets = root / "assets"
    assets.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, assets / module.name)
    copytree(args.disvm / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")

    def desktop(connection):
        return [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                "--document", "/drawing.svg", "--", "--native-spawn", mode,
                args.disvm / "desktop-paired.dis"]

    def player(connection):
        return ["env", f"LD_PRELOAD={args.native_events}", "FVM_PAIRED_TEST_SCENE_PALETTE=1",
                args.player, *connection, mode, "--window"]

    for _ in range(2):
        paired_exchange(root, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        provider_trace=("PASS SDL observed the initially visible Scene palette",), timeout=80)
    original = verify(drawing, root / "card.swf")
    if original != (root / "card-reopened.swf").read_bytes():
        raise RuntimeError("reopen changed the exported movie")
    if args.movie_check:
        subprocess.run((args.movie_check, root / "card.swf", mode), check=True, timeout=30)
    print(f"PASS {mode}: mixed symbol group, tween midpoint, button assigned by label, save/reopen and SWF export")
    return original


# EN: Build the real IDE plus its observer and compare both exported byte streams.
# RU: Собрать штатную IDE с наблюдателем и сравнить потоки обоих экспортов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--movie-check", type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-movie-") as directory:
        root = Path(directory)
        sources = Path(__file__).resolve().parent
        observers = tuple(sources / f"paired-movie-{part}.as" for part in ("art", "controls", "authoring"))
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, observers, fps=1)
        interpreted = check(args, root / "interpreter", movie, "--no-jit")
        compiled = check(args, root / "jit", movie, "--jit")
        if interpreted != compiled:
            raise RuntimeError("interpreter and JIT exported different SWFs")


if __name__ == "__main__":
    main()
