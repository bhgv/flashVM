#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Adapt three pinned visual video fixtures to SWF 9 while keeping media and pixel oracles intact.
# RU: Адаптировать три закреплённых видео к SWF 9 с сохранением медиа и эталонных пикселей.
from pathlib import Path
import shutil
import struct
import sys


FILE_ATTRIBUTES = 69  # Movie flags preceding timeline tags.
DO_ABC = 82  # AVM2 script tag with flags and name.
TAG_CODE_SHIFT = 6  # Tag selector position in a short record header.
AVM2_FILE_ATTRIBUTES = b"\x08\x00\x00\x00"  # FileAttributes with ActionScript 3 enabled.
EMPTY_SCRIPT_ABC = bytes((  # ABC 46.16 with one script whose initializer returns void.
    16, 0, 46, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 3, 0xD0, 0x30, 0x47, 0, 0,
))


# EN: Encode a short SWF tag with the supplied selector and byte payload.
# RU: Записать короткий тег SWF с заданным селектором и байтовым содержимым.
def short_tag(code, payload):
    return struct.pack("<H", (code << TAG_CODE_SHIFT) | len(payload)) + payload


# EN: Enable AVM2 in a pinned uncompressed movie. Leave stage and media tags byte for byte.
# RU: Включить AVM2 в закреплённом несжатом фильме. Побайтно сохранить сцену и теги медиа.
def version_nine(movie):
    if len(movie) < 14 or movie[:4] not in (b"FWS\x06", b"FWS\x08"):
        raise ValueError("Expected an uncompressed SWF 6 or SWF 8 video fixture")
    if struct.unpack_from("<I", movie, 4)[0] != len(movie):
        raise ValueError("Video fixture length does not match the SWF header")
    stage_width_bits = movie[8] >> 3
    movie_header_size = 8 + (5 + 4 * stage_width_bits + 7) // 8 + 4
    tags = movie[movie_header_size:]
    if len(tags) < 2:
        raise ValueError("Missing video fixture timeline")
    if struct.unpack_from("<H", tags)[0] >> TAG_CODE_SHIFT == FILE_ATTRIBUTES:
        old_attributes = short_tag(FILE_ATTRIBUTES, bytes(4))
        if not tags.startswith(old_attributes):
            raise ValueError("Unexpected FileAttributes in pinned video fixture")
        tags = tags[len(old_attributes):]
    body = (movie[8:movie_header_size] + short_tag(FILE_ATTRIBUTES, AVM2_FILE_ATTRIBUTES)
            + short_tag(DO_ABC, bytes(5) + EMPTY_SCRIPT_ABC) + tags)
    return b"FWS\x09" + struct.pack("<I", 8 + len(body)) + body


# EN: Create one SWF 9 and copy the upstream PNG for each named codec subdirectory.
# RU: Создать по фильму SWF 9 и скопировать оригинальный PNG из каждого каталога кодека.
def build(source, output):
    for codec in ("h263", "vp6", "vp6a"):
        upstream = source / codec
        fixture = output / f"video_colorconversion_{codec}"
        fixture.mkdir(parents=True, exist_ok=True)
        (fixture / "Test-v9.swf").write_bytes(version_nine((upstream / "test.swf").read_bytes()))
        shutil.copyfile(upstream / "output.expected.png", fixture / "output.expected.png")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: build-video-reference.py PINNED_VIDEO_COLORCONVERSION_DIRECTORY OUTPUT_DIRECTORY")
    build(Path(sys.argv[1]), Path(sys.argv[2]))
