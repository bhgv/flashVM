#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Give PlayheadMovie three labelled frames. / Добавить PlayheadMovie три кадра с метками."""
import argparse
import struct
from pathlib import Path

from insert_player9_text import tag


def with_frames(swf):
    """Replace the synthetic Flex frame with three labels. / Заменить кадр Flex тремя метками."""
    if swf[:4] != b"FWS\x09":
        raise ValueError("Expected uncompressed SWF 9")
    first = 8 + (5 + 4 * (swf[8] >> 3) + 7) // 8 + 4
    if swf[first - 2:first] != b"\x01\x00":
        raise ValueError("Expected one frame")

    body = bytearray(swf[8:first - 2] + b"\x03\x00")
    offset = first
    while offset < len(swf):
        header, = struct.unpack_from("<H", swf, offset)
        kind, length = header >> 6, header & 63
        end = offset + 2
        if length == 63:
            length, = struct.unpack_from("<I", swf, end)
            end += 4
        end += length
        if kind == 1:
            break
        if kind != 43:
            body.extend(swf[offset:end])
        offset = end
    else:
        raise ValueError("Expected ShowFrame")
    for label in (b"first", b"second", b"third"):
        body.extend(tag(43, label + b"\0") + tag(1, b""))
    body.extend(tag(0, b""))
    return swf[:4] + struct.pack("<I", len(body) + 8) + body


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    options = parser.parse_args()
    options.output.write_bytes(with_frames(options.input.read_bytes()))
