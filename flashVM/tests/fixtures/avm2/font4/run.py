# Copyright (c) 2026 bhgv
"""EN: Package an authored CFF face with actual ASC output and compare two engines.
RU: Упаковать собственный CFF с выводом ASC и сравнить два движка.
"""
import argparse
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

HERE = Path(__file__).resolve().parent  # Fixture / Фикстура.
sys.path.insert(0, str(HERE.parent / "swf10"))
from run_asc_trace import build_imports, check_source, movie, tag

SOURCE = HERE.parents[3] / "examples/actionscript/swf10_font4/Font4Movie.as"  # AS3 / Исходник.


def package(abc, body):
    """Insert a supplied DefineFont4 body after FileAttributes and update FWS size.
    Вставить тело DefineFont4 после FileAttributes и пересчитать длину FWS.
    """
    image = movie(abc, SOURCE.stem, 10)
    offset = 8 + (5 + 4 * (image[8] >> 3) + 7) // 8 + 4 + 6
    data = image[8:offset] + tag(91, body) + image[offset:]
    original = tag(76, struct.pack("<HH", 1, 0) + b"Font4Movie\0")
    linked = tag(76, struct.pack("<HH", 2, 0) + b"Font4Movie\0" + struct.pack("<H", 42) + b"ShapesFont\0")
    if not data.endswith(original + tag(1) + tag(0)):
        raise ValueError("Unexpected SymbolClass layout")
    data = data[:-len(original) - 4] + linked + tag(1) + tag(0)
    return image[:4] + struct.pack("<I", len(data) + 8) + data


def main():
    """Compile both ASC variants, retain output only when requested, fail on any trace mismatch.
    Собрать два варианта ASC, сохранить по запросу, остановиться при несовпадении трассы.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", required=True, type=Path)
    parser.add_argument("--runner", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    codes = re.findall(r"0x([0-9a-f]{2})", (HERE / "face.inc").read_text(encoding="utf-8"))
    body = struct.pack("<HB", 42, 7) + b"FVM Shapes\0" + bytes(int(v, 16) for v in codes)
    with tempfile.TemporaryDirectory() as work:
        path = Path(work)
        jar, imports = build_imports(args.ruffle.resolve(), path)
        shutil.copyfile(SOURCE, path / SOURCE.name)
        for optimized in (False, True):
            check_source(HERE / "Font4GateMovie.as", args.runner.resolve(), 9, (jar, imports), optimized)
            command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
            if optimized:
                command.append("-optimize")
            subprocess.run(command + [SOURCE.name], cwd=path, check=True, timeout=60)
            image = package((path / SOURCE.with_suffix(".abc").name).read_bytes(), body)
            swf = path / "Font4Movie.swf"
            if args.output and not optimized:
                args.output.write_bytes(image)
            for data in (image, b"CWS" + image[3:8] + zlib.compress(image[8:])):
                swf.write_bytes(data)
                subprocess.run([args.runner.resolve(), "--reference", swf, SOURCE.with_suffix(".trace.txt"), "2"],
                               check=True, timeout=45)


if __name__ == "__main__":
    main()
