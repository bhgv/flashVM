#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Independent raw LZMA1 round-trip; no generated movies in Git.
Независимая распаковка сырого LZMA1; никаких созданных фильмов в Git.
"""
import lzma
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
import zlib


def verify(fws, zws):
    """Check all lengths and exact raw decoder consumption. / Сверить длины и расход."""
    assert zws[:8] == b"Z" + fws[1:8]
    assert struct.unpack_from("<I", zws, 8)[0] == len(zws) - 17
    encoded, dictionary = struct.unpack_from("<BI", zws, 12)
    pb, hist = divmod(encoded, 45)
    lp, lc = divmod(hist, 9)
    assert 4096 <= dictionary <= 1024 * 1024
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    assert decoder.decompress(zws[17:]) == fws[8:]
    assert decoder.eof and not decoder.unused_data


def main():
    encoder = str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory(prefix="swl-zws-") as directory:
        source = Path(directory) / "input.fws"
        output = Path(directory) / "out.swf"
        rng = random.Random(13)
        # EN: Conversion preserves any counted body; VM separately validates tags.
        # RU: Конверсия сохраняет любое тело; теги отдельно проверяет VM.
        for body in (b"\x08\x00\x00\x0c\x01\x00\x00\x00",
                     b"x", bytes(range(256)) * 4096,
                     bytes(rng.randrange(256) for _ in range(65536))):
            fws = b"FWS\x0d" + struct.pack("<I", len(body) + 8) + body
            source.write_bytes(fws)
            subprocess.run([encoder, "zws", str(output), str(source)], check=True, timeout=30)
            first = output.read_bytes()
            verify(fws, first)
            subprocess.run([encoder, "zws", str(output), str(source)], check=True, timeout=30)
            assert output.read_bytes() == first and source.read_bytes() == fws
        for version in range(14, 44):
            later = fws[:3] + bytes((version,)) + fws[4:]
            source.write_bytes(later)
            subprocess.run([encoder, "zws", str(output), str(source)], check=True, timeout=30)
            verify(later, output.read_bytes())
        for invalid in (b"", b"FWS\x0d", b"C" + fws[1:],
                        fws[:3] + b"\x0c" + fws[4:], fws[:3] + b"\x2c" + fws[4:], fws + b"x", fws[:-1]):
            source.write_bytes(invalid)
            output.write_bytes(b"untouched")
            assert subprocess.run([encoder, "zws", str(output), str(source)],
                                  timeout=30).returncode == 1
            assert output.read_bytes() == b"untouched"
        assert subprocess.run([encoder, "zws"], timeout=30).returncode == 2
        # EN: Run the real ABC command, not a header-promotion helper.
        # RU: Вызвать настоящую команду ABC, не замену версии заголовка.
        abc = bytes((16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0))
        source.write_bytes(abc)
        command = [encoder, "abc", str(output), str(source)]
        for version in list(range(9, 44)) + [44, 50, 51]:
            selector = "--swf-version" if version <= 43 else "--air-swf-version"
            args = [selector, str(version)]
            subprocess.run(command + args + ["--uncompressed"], check=True, timeout=30)
            fws = output.read_bytes()
            assert fws[:4] == b"FWS" + bytes((version,))
            assert struct.unpack_from("<I", fws, 4)[0] == len(fws)
            subprocess.run(command + args, check=True, timeout=30)
            cws = output.read_bytes()
            assert cws[:8] == b"C" + fws[1:8]
            assert zlib.decompress(cws[8:]) == fws[8:]
            if 13 <= version <= 43:
                subprocess.run(command + ["--zws"] + args, check=True, timeout=30)
                verify(fws, output.read_bytes())
        for args in (["--zws"], ["--swf-version", "12", "--zws"],
                     ["--air-swf-version", "51", "--zws"], ["--air-swf-version", "43"],
                     ["--air-swf-version", "45"], ["--air-swf-version", "49"],
                     ["--air-swf-version", "52"], ["--air-swf-version", "050"],
                     ["--swf-version", "43", "--air-swf-version", "44"],
                     ["--swf-version"], ["--swf-version", "44"], ["--swf-version", "020"],
                     ["--swf-version", "99999999999999"], ["--swf-version", "-20"],
                     ["--swf-version", "13", "--swf-version", "13"],
                     ["--uncompressed", "--zws", "--swf-version", "13"],
                     ["--document-class"], ["--size", "0", "240"],
                     ["--fps", "256"], ["--size", "320"]):
            output.write_bytes(b"untouched")
            assert subprocess.run(command + args, timeout=30).returncode == 2
            assert output.read_bytes() == b"untouched" and source.read_bytes() == abc
        print("SWL target CLI SWF9..43 FWS/CWS/ZWS raw round-trip: PASS")

        # EN: The explicit timeline target must not be upgraded silently.
        # RU: Явная версия таймлайна не повышается автоматически.
        scene = Path(directory) / "timeline.swlp"
        scene.write_text("SWLP1 12 2 W 1 16711680 255 -1 -1 255 0 M 0 0 L 10 0 L 10 10 Z ; F F E\n",
                         encoding="ascii")
        options = ["--scene", str(scene)]
        for version in list(range(10, 44)) + [44, 50, 51]:
            selector = "--swf-version" if version <= 43 else "--air-swf-version"
            args = [selector, str(version)] + options
            subprocess.run(command + args + ["--uncompressed"], check=True, timeout=30)
            fws = output.read_bytes()
            assert fws[:4] == b"FWS" + bytes((version,))
            subprocess.run(command + args, check=True, timeout=30)
            cws = output.read_bytes()
            assert cws[:8] == b"C" + fws[1:8] and zlib.decompress(cws[8:]) == fws[8:]
            if 13 <= version <= 43:
                subprocess.run(command + args + ["--zws"], check=True, timeout=30)
                verify(fws, output.read_bytes())
        output.write_bytes(b"untouched")
        assert subprocess.run(command + options, timeout=30).returncode == 1
        assert output.read_bytes() == b"untouched"
        for args in (["--scene"], options + options, options + ["--size", "320", "240"],
                     ["--fps", "12"] + options):
            assert subprocess.run(command + args, timeout=30).returncode == 2
            assert output.read_bytes() == b"untouched"
        print("SWL exact SWLP1 CLI and raw round-trip: PASS")


if __name__ == "__main__":
    main()
