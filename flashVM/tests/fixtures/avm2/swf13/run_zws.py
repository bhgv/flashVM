#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Generate independent raw LZMA1 and zlib streams; nothing is stored in Git.
Создать независимые потоки LZMA1 и zlib; в Git ничего не сохраняется.
"""
import argparse
import lzma
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "swf10"))
from run_asc_trace import build_imports, movie, asc_timeout


def zws(fws, dictionary=65536, lc=3, lp=0, pb=2):
    """SWF 13 uses raw LZMA1 after five properties. / Сырой LZMA1 после свойств."""
    body = lzma.compress(fws[8:], format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    props = struct.pack("<BI", (pb * 5 + lp) * 9 + lc, dictionary)
    return b"Z" + fws[1:8] + struct.pack("<I", len(body)) + props + body


def replace(data, offset, value):
    """Return a modified copy. / Вернуть изменённую копию."""
    return data[:offset] + value + data[offset + len(value):]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--encoder", type=Path, help="Optional SWL ZWS writer to verify")
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="flashvm-zws-") as work:
        directory = Path(work)
        jar, imports = build_imports(args.ruffle, directory)
        for optimized in (False, True):
            local = directory / args.source.name
            local.write_bytes(args.source.read_bytes())
            cmd = ["java", "-cp", jar, "macromedia.asc.embedding.Main",
                   "-AS3", "-md", "-import", imports]
            if optimized:
                cmd.append("-optimize")
            subprocess.run(cmd + [local.name], cwd=directory, check=True,
                           timeout=asc_timeout(45))
            fws = movie(local.with_suffix(".abc").read_bytes(), local.stem, 13)
            cws = b"C" + fws[1:8] + zlib.compress(fws[8:])
            compressed = zws(fws)
            # EN: Alter every boundary before a valid movie is loaded again.
            # RU: Изменить каждую границу перед повторной загрузкой фильма.
            n = len(compressed) - 17
            invalid = {
                "old": replace(compressed, 3, b"\x0c"),
                "short": compressed[:16],
                "size": replace(compressed, 8, struct.pack("<I", n - 1)),
                "props": replace(compressed, 12, b"\xff"),
                "truncate": replace(compressed[:-1], 8, struct.pack("<I", n - 1)),
                "trailing": replace(compressed + b"\0", 8, struct.pack("<I", n + 1)),
                "out-short": replace(compressed, 4, struct.pack("<I", len(fws) - 1)),
                "out-long": replace(compressed, 4, struct.pack("<I", len(fws) + 1)),
                "range-init": replace(compressed, 17, b"\xff"),
                "invalid-tag": zws(replace(fws, len(fws) - 2, b"\x01\0")),
            }
            valid = [fws, cws, compressed, zws(fws, 4096, 0, 0, 0),
                     zws(fws, 1048576, 2, 1, 4),
                     replace(compressed, 13, b"\xff\xff\xff\xff")]
            if args.encoder:
                original = directory / "linker-input.fws"
                encoded = directory / "linker-output.swf"
                original.write_bytes(fws)
                subprocess.run([str(args.encoder.resolve()), "zws", str(encoded), str(original)],
                               check=True, timeout=30)
                valid.append(encoded.read_bytes())
            # EN: Huge advertised dictionary must not allocate a huge buffer.
            # RU: Огромный объявленный словарь не должен выделить огромный буфер.
            paths = []
            for name, data in [("valid-%d" % i, x) for i, x in enumerate(valid)] + list(invalid.items()):
                path = directory / (name + ".swf")
                path.write_bytes(data)
                paths.append(str(path))
            huge = directory / "huge.swf"
            huge.write_bytes(replace(compressed, 4, struct.pack("<I", 0x7fffffff)))
            future = directory / "future.swf"
            future.write_bytes(replace(compressed, 3, b"\x0e"))
            subprocess.run([str(args.runner), str(len(valid)), str(len(invalid))] +
                           paths + [str(huge), str(future)], check=True, timeout=90)
            print("PASS independent SWF13 ZWS ASC optimize=%s" % optimized, flush=True)


if __name__ == "__main__":
    main()
