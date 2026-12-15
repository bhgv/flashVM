#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Give LateSeekMovie a second frame containing an authored MovieClip.

Добавить LateSeekMovie второй кадр с авторским MovieClip.
"""
import argparse
import struct
from pathlib import Path

from insert_player9_text import tag


def add_child(swf, chained):
    """Append one frame with a child and an optional third seek target.
    Добавить кадр с потомком и при chained третий кадр для перехода.
    """
    if swf[:4] != b"FWS\x09":
        raise ValueError("Expected uncompressed SWF 9")
    first = 8 + (5 + 4 * (swf[8] >> 3) + 7) // 8 + 4
    if swf[first - 2:first] != b"\x01\x00" or swf[-4:] != b"\x40\x00\x00\x00":
        raise ValueError("Expected exactly one movie frame")

    character = 8102
    sprite = struct.pack("<HH", character, 1) + tag(1, b"") + tag(0, b"")
    symbol = struct.pack("<HH", 1, character) + b"demo.LateSeekChild\x00"
    placement = struct.pack("<BHH", 0x26, 1, character) + b"\x00lateChild\x00"
    timeline = tag(39, sprite) + tag(76, symbol) + tag(1, b"")
    timeline += tag(26, placement) + tag(1, b"")
    if chained:
        timeline += tag(1, b"")
    frame_count = struct.pack("<H", 3 if chained else 2)
    body = swf[8:first - 2] + frame_count + swf[first:-4] + timeline + tag(0, b"")
    return swf[:4] + struct.pack("<I", 8 + len(body)) + body


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--chained", action="store_true")
    args = parser.parse_args()
    args.output.write_bytes(add_child(args.input.read_bytes(), args.chained))
