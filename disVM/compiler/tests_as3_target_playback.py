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


def verify(fws, cws, zws):
    """Check exact decoded bytes with independent standard codecs.
    Сверить точные байты независимыми штатными кодеками.
    """
    assert fws[:4] == b"FWS\x0d" and struct.unpack_from("<I", fws, 4)[0] == len(fws)
    assert cws[:8] == b"C" + fws[1:8] and zlib.decompress(cws[8:]) == fws[8:]
    assert zws[:8] == b"Z" + fws[1:8]
    assert struct.unpack_from("<I", zws, 8)[0] == len(zws) - 17
    encoded, dictionary = struct.unpack_from("<BI", zws, 12)
    pb, hist = divmod(encoded, 45)
    lp, lc = divmod(hist, 9)
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    assert decoder.decompress(zws[17:]) == fws[8:]
    assert decoder.eof and not decoder.unused_data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    fixtures = Path(__file__).resolve().parent / "examples" / "as3-target"
    with tempfile.TemporaryDirectory(prefix="coco-as3-target-") as work:
        directory = Path(work)
        subprocess.run([str(args.compiler.resolve()), str(fixtures / "TargetDocument.as3"),
                        str(fixtures / "answer.as3"), str(fixtures / "TargetDocument.swlp"),
                        str(fixtures / "GeometryDocument.as3"),
                        str(directory)], check=True, timeout=180)
        for kind in ("single", "scene", "geometry"):
            flags = ["--coco"] + (["--scene"] if kind == "scene" else [])
            for optimize in (0, 1):
                prefix = kind + "-%d-" % optimize
                paths = [directory / (prefix + c + ".swf") for c in "FCZ"]
                fws, cws, compressed = (path.read_bytes() for path in paths)
                verify(fws, cws, compressed)
                malformed = directory / "short.swf"
                malformed.write_bytes(compressed[:16])
                huge = directory / "huge.swf"
                huge.write_bytes(compressed[:4] + struct.pack("<I", 0x7fffffff) + compressed[8:])
                future = directory / "future.swf"
                future.write_bytes(compressed[:3] + b"\x0e" + compressed[4:])
                subprocess.run([str(args.runner.resolve())] + flags + ["3", "1"] +
                               [str(path) for path in paths + [malformed, huge, future]],
                               check=True, timeout=90)
                print("PASS Coco/R compiled SWF13 kind=%s optimize=%d FWS/CWS/ZWS" %
                      (kind, optimize), flush=True)


if __name__ == "__main__":
    main()
