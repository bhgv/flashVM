# Copyright (c) 2026 bhgv
"""Verify main and loadMovie source breakpoints through one paired connection."""

import argparse
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from movie_assets import load, method, movie, push
from run import compile_image, paired_exchange


# EN: Write two mapped AVM1 sequences using the same module number and path.
# RU: Записать два действия AVM1 с одним номером модуля и путём.
def write_pair(path, identity, first, second, source):
    image = movie(first + second, width=100, height=60, debug_id=identity)
    start = image.index(first + second)
    swd = b"FWD\x08" + struct.pack("<I", 3) + identity
    swd += struct.pack("<III", 0, 7, 0) + b"Main.as\0" + source + b"\0"
    swd += struct.pack("<IIII", 1, 7, 1, start)
    swd += struct.pack("<IIII", 1, 7, 2, start + len(first))
    path.with_suffix(".swf").write_bytes(image)
    path.with_suffix(".swd").write_bytes(swd + struct.pack("<I", 0xFFFFFFFF))


# EN: Exercise the production player and DisVM in both execution engines.
# RU: Проверить штатные плеер и DisVM в обоих движках.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "player", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flash-multiple-swd-") as directory:
        work = Path(directory)
        assets = work / "assets"
        assets.mkdir()
        write_pair(work / "main", bytes(range(1, 17)), push("main-source") + b"\x26",
                   method("_root", "createEmptyMovieClip", "child", 1) + load("assets/loaded.swf", "child") + b"\x07",
                   b"trace('main-source');\nloadMovie('assets/loaded.swf', child);")
        write_pair(assets / "loaded", bytes(range(17, 33)), push("child-source") + b"\x26",
                   push("child-step") + b"\x26\x07", b"trace('child-source');\ntrace('child-step');")
        image = compile_image(SimpleNamespace(limbo=args.limbo, source=ROOT / "disVM"),
                              work, ROOT / "ide/dis/tests/flash_multiple_swd.b", "check.dis")
        for mode, engine, tcp in (("--no-jit", 0, False), ("--jit", 1, True)):
            companion = ["--symbols-for", "assets/loaded.swf", "assets/loaded.swd"]
            traces = ("main-source", "child-source")
            if tcp:
                (work / "attach-late").touch()
                companion = []
                traces = ("main-source", "main-source", "child-source")
            paired_exchange(
                work,
                lambda connection: [args.player, *connection, mode, "--symbols", "main.swd", *companion],
                lambda connection: [args.runtime, *connection, "--at", "/rpc", "--",
                                    "--native-spawn", mode, image.name],
                f"PASS main and loaded SWD dispatch={engine}", traces, tcp=tcp,
            )


if __name__ == "__main__":
    main()
