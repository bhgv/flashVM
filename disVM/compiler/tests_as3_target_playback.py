#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Run native Coco/R/Dis compiler artifacts in real FlashVM engines.
Запустить результаты своего Coco/R/Dis в реальных режимах FlashVM.
"""
import argparse
import lzma
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib


def verify(fws, cws, zws, version=13):
    """Check exact decoded bytes with independent standard codecs.
    Сверить точные байты независимыми штатными кодеками.
    """
    if fws[:4] != b"FWS" + bytes([version]) or struct.unpack_from("<I", fws, 4)[0] != len(fws):
        raise RuntimeError("incorrect FWS header")
    if cws[:8] != b"C" + fws[1:8] or zlib.decompress(cws[8:]) != fws[8:]:
        raise RuntimeError("CWS differs from FWS")
    if zws[:8] != b"Z" + fws[1:8] or struct.unpack_from("<I", zws, 8)[0] != len(zws) - 17:
        raise RuntimeError("incorrect ZWS header")
    encoded, dictionary = struct.unpack_from("<BI", zws, 12)
    pb, hist = divmod(encoded, 45)
    lp, lc = divmod(hist, 9)
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    if decoder.decompress(zws[17:]) != fws[8:] or not decoder.eof or decoder.unused_data:
        raise RuntimeError("ZWS differs from FWS or lacks exact EOS")


def main():
    """Compile and play temporary exact target movies; no SDK binaries committed.
    Собрать и проиграть временные фильмы точных версий; без бинарников в Git.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    fixtures = Path(__file__).resolve().parent / "examples" / "as3-target"
    with tempfile.TemporaryDirectory(prefix="coco-as3-target-") as work:
        directory = Path(work)
        compile_and_play(args, fixtures, fixtures, directory, False)
        compile_and_play(args, fixtures, fixtures / "nullish", directory, True)


def compile_and_play(args, fixtures, sources, directory, nullish):
    """Compile the two source snapshots and check all encodings on both engines.
    Собрать пару снимков исходников и проверить все кодировки на обоих движках.
    """
    subprocess.run([str(args.compiler.resolve()), str(sources / "TargetDocument.as3"),
                    str(sources / "answer.as3"), str(fixtures / "TargetDocument.swlp"),
                    str(directory)], check=True, timeout=180)
    for version in ((13, 43) if nullish else range(13, 44)):
        for scene in (False, True):
            flags = ["--coco"] + (["--scene"] if scene else []) + (["--coalescing"] if nullish else [])
            for optimize in (0, 1):
                prefix = "%d-%s-%d-" % (version, "scene" if scene else "single", optimize)
                paths = [directory / (prefix + c + ".swf") for c in "FCZ"]
                fws, cws, compressed = (path.read_bytes() for path in paths)
                verify(fws, cws, compressed, version)
                malformed = directory / "short.swf"
                malformed.write_bytes(compressed[:16])
                huge = directory / "huge.swf"
                huge.write_bytes(compressed[:4] + struct.pack("<I", 0x7fffffff) + compressed[8:])
                future = directory / "future.swf"
                future.write_bytes(compressed[:3] + b"\x2c" + compressed[4:])
                subprocess.run([str(args.runner.resolve())] + flags + ["3", "1"] +
                               [str(path) for path in paths + [malformed, huge, future]],
                               check=True, timeout=90)
                print("PASS Coco/R compiled SWF%d scene=%s optimize=%d nullish=%s FWS/CWS/ZWS" %
                      (version, scene, optimize, nullish), flush=True)


if __name__ == "__main__":
    main()
