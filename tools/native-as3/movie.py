# Copyright (c) 2026 bhgv
"""Build a native AS3 movie with its authored stage bounds. / Собрать AS3-ролик с границами сцены."""
from pathlib import Path
import struct
import subprocess


def stage(movie, width, height):
    """Replace the FWS stage rectangle. / Заменить прямоугольник сцены FWS."""
    if len(movie) < 14 or movie[:4] != b"FWS\x09" or int.from_bytes(movie[4:8], "little") != len(movie):
        raise ValueError("expected an uncompressed SWF 9 movie")
    xmax, ymax = width * 20, height * 20
    bits = max(xmax, ymax).bit_length() + 1
    if width <= 0 or height <= 0 or bits > 31:
        raise ValueError("invalid SWF stage bounds")
    old_rect_bytes = (5 + 4 * (movie[8] >> 3) + 7) // 8
    value = bits
    for coordinate in (0, xmax, 0, ymax):
        value = (value << bits) | coordinate
    count = 5 + bits * 4
    padding = (-count) % 8
    rect = (value << padding).to_bytes((count + padding) // 8, "big")
    body = rect + movie[8 + old_rect_bytes:]
    return movie[:4] + struct.pack("<I", 8 + len(body)) + body


def compile_movie(compiler, work, name, source, dependencies, width, height):
    """Compile separate source snapshots. / Собрать отдельные снимки исходников."""
    script = work / (name + ".as3")
    script.write_text(source, encoding="utf-8")
    inputs = []
    for path, text in dependencies:
        unit = work / Path(path).name
        unit.write_text(text, encoding="utf-8")
        inputs.append(unit.name)
    temporary = work / (name + ".swf")
    subprocess.run([compiler.resolve(), temporary.name, script.name, *inputs], cwd=work, check=True)
    return stage(temporary.read_bytes(), width, height)
