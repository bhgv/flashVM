#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Place a two-frame symbol on frame two. / Разместить двухкадровый символ во втором кадре."""
import argparse
import struct
from pathlib import Path

from insert_player9_text import tag


def with_child(swf, seek=False, child="demo.WrapPlaybackChild"):
    """Expand a one-frame SWF 9 with the authored child on its second frame.

    Bind the child symbol by class name. Add an optional third frame for seeks.
    Расширить однокадровый SWF 9 потомком во втором кадре и, для теста
    переходов, третьим кадром, который удаляет потомка. Связать символ с классом child.
    """
    if swf[:4] != b"FWS\x09":
        raise ValueError("Expected uncompressed SWF 9")
    first = 8 + (5 + 4 * (swf[8] >> 3) + 7) // 8 + 4
    if swf[first - 2:first] != b"\x01\x00" or swf[-4:] != b"\x40\x00\x00\x00":
        raise ValueError("Expected a single frame")
    character = 8103
    sprite = struct.pack("<HH", character, 2) + tag(1, b"") + tag(1, b"") + tag(0, b"")
    symbol = struct.pack("<HH", 1, character) + child.encode("ascii") + b"\x00"
    place = struct.pack("<BHH", 0x26, 1, character) + b"\x00arrival\x00"
    frames = tag(39, sprite) + tag(76, symbol) + tag(1, b"") + tag(26, place) + tag(1, b"")
    count = 2
    if seek:
        frames += tag(28, struct.pack("<H", 1)) + tag(1, b"")
        count = 3
    body = swf[8:first - 2] + struct.pack("<H", count) + swf[first:-4] + frames + tag(0, b"")
    return swf[:4] + struct.pack("<I", len(body) + 8) + body


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--seek", action="store_true")
    parser.add_argument("--child", default="demo.WrapPlaybackChild")
    args = parser.parse_args()
    args.output.write_bytes(with_child(args.input.read_bytes(), args.seek, args.child))
