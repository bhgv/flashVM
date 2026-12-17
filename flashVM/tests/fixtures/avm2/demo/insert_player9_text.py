#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Add a two-line DefineText character to an uncompressed Flex SWF 9.

Добавить двухстрочный DefineText в несжатый SWF 9 из Flex.
"""
import argparse
import struct
from pathlib import Path


def bits(*values):
    """Pack (number, width) pairs in SWF order, padding the last byte.
    Записать пары (число, длина) в порядке SWF, дополнив последний байт.
    """
    packed = "".join(f"{value & ((1 << width) - 1):0{width}b}" for value, width in values)
    packed += "0" * (-len(packed) % 8)
    return int(packed, 2).to_bytes(len(packed) // 8, "big")


def tag(code, payload):
    """Return a SWF tag with the given code and payload.
    Вернуть тег SWF с заданным кодом и содержимым.
    """
    if len(payload) < 63:
        return struct.pack("<H", (code << 6) | len(payload)) + payload
    return struct.pack("<HI", (code << 6) | 63, len(payload)) + payload


def add_text(swf):
    """Copy the input SWF with a font, text and placement before ShowFrame.
    Скопировать SWF, вставив перед ShowFrame шрифт, текст и его размещение.
    """
    if swf[:4] != b"FWS\x09":
        raise ValueError("Expected uncompressed SWF 9")
    first = 8 + (5 + 4 * (swf[8] >> 3) + 7) // 8 + 4
    font_id, text_id = 8100, 8101
    shape = bits((1, 4), (0, 4), (5, 6), (1, 5), (0, 1), (0, 1), (1, 1),
                 (3, 2), (9, 4), (0, 1), (1, 1), (-512, 11),
                 (3, 2), (9, 4), (0, 1), (0, 1), (256, 11),
                 (3, 2), (9, 4), (0, 1), (1, 1), (512, 11),
                 (3, 2), (9, 4), (0, 1), (0, 1), (-256, 11), (0, 6))
    glyphs = [shape] * 4
    table = struct.pack("<5H", *(10 + len(shape) * i for i in range(5)))
    font = struct.pack("<HBBB", font_id, 128, 0, 4) + b"Demo" + struct.pack("<H", 4)
    font += table + b"".join(glyphs) + b"AbCd"
    glyph_rect = bits((11, 5), (0, 11), (256, 11), (-512, 11), (0, 11))
    font += struct.pack("<3h4h", 512, 0, 0, 307, 307, 307, 307) + glyph_rect * 4 + b"\x00\x00"
    rect = bits((12, 5), (0, 12), (1100, 12), (0, 12), (1000, 12))
    matrix = b"\x00"
    text = struct.pack("<H", text_id) + rect + matrix + b"\x02\x08"
    text += struct.pack("<BH3BhhhB", 0x8F, font_id, 0, 0, 0, 0, 360, 300, 2)
    text += bits((0, 2), (90, 8), (1, 2), (90, 8))
    text += struct.pack("<BhhB", 0x83, 0, 720, 2)
    text += bits((2, 2), (90, 8), (3, 2), (90, 8)) + b"\x00"
    placement = struct.pack("<BHH", 0x06, 1, text_id) + matrix

    # Place after the document class and original definitions, before ShowFrame.
    # Разместить после класса документа и исходных определений, перед ShowFrame.
    at = first
    while at < len(swf):
        header, = struct.unpack_from("<H", swf, at)
        code, size = header >> 6, header & 63
        if code == 1:
            break
        if size == 63:
            size, = struct.unpack_from("<I", swf, at + 2)
            at += 4
        at += 2 + size
    else:
        raise ValueError("SWF has no ShowFrame tag")
    additions = tag(48, font) + tag(11, text) + tag(26, placement)
    return swf[:4] + struct.pack("<I", len(swf) + len(additions)) + swf[8:at] + additions + swf[at:]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_bytes(add_text(args.input.read_bytes()))
