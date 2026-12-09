# Copyright (c) 2026 bhgv
"""Build a scene with authored, attached, created and duplicated MovieClips.
Собрать сцену с авторскими, присоединёнными, созданными и дублированными MovieClip.
"""

import struct

from movie_assets import function, method, movie, push, tag


# EN: Draw one solid patch in local stage coordinates.
# RU: Нарисовать однотонный прямоугольник в локальных координатах сцены.
def patch(receiver, rgb, x, y):
    return (method(receiver, "beginFill", rgb) +
            method(receiver, "moveTo", x, y) +
            method(receiver, "lineTo", x + 10, y) +
            method(receiver, "lineTo", x + 10, y + 10) +
            method(receiver, "lineTo", x, y + 10) +
            method(receiver, "lineTo", x, y) +
            method(receiver, "endFill"))


# EN: Return SWF8 and a matching source map for the placed sprite's current frame.
# RU: Вернуть SWF8 и карту исходника для текущего кадра авторского клипа.
def tree_source_pair(timeline=False, local_pose=False):
    identity = bytes(range(33, 49))
    authored = method("this", "createEmptyMovieClip", "nested", 1)
    authored += patch("this.nested", 0xff0000, 10, 10)
    if local_pose:
        for field, value in (("_x", 20), ("_y", 30), ("_xscale", 200), ("_rotation", 90), ("_alpha", 50)):
            authored += push("this.nested") + b"\x1c" + push(field, value) + b"\x4f"
    authored += method("this.nested", "duplicateMovieClip", "copy", 2)
    authored += push("this.copy") + b"\x1c" + push("_x", 50 if local_pose else 20) + b"\x4f"
    authored += b"\x07"
    setup = method("_root", "createEmptyMovieClip", "sibling", 99)
    setup += patch("_root.sibling", 0x00ff00, 65, 10)
    setup += method("_root", "attachMovie", "libraryItem", "linked", 15)
    setup += push("_root") + b"\x1c" + push("onEnterFrame")
    setup += function((), push(1) + b"\x17\0") + b"\x4f\x07"
    base = movie(setup, width=100, height=60, debug_id=identity)
    frames = tag(12, authored + b"\0") + tag(1)
    alternate = push("other clip frame") + b"\x26\x07"
    if timeline:
        frames += tag(43, b"other\0") + tag(12, alternate + b"\0") + tag(1)
    sprite = tag(39, struct.pack("<HH", 1, 1 + int(timeline)) + frames + tag(0))
    library = tag(39, struct.pack("<HH", 2, 1) + tag(1) + tag(0))
    exports = tag(56, struct.pack("<HH", 1, 2) + b"libraryItem\0")
    place = tag(26, b"\x26" + struct.pack("<HH", 1, 1) + b"\0authored\0")
    begin = 12 + (5 + 4 * (base[8] >> 3) + 7) // 8
    image = base[:begin] + sprite + library + exports + place + base[begin:]
    image = image[:4] + struct.pack("<I", len(image)) + image[8:]
    mapping = b"FWD\x08" + struct.pack("<I", 3) + identity
    mapping += struct.pack("<III", 0, 1, 0) + b"authored.as\0this.createEmptyMovieClip('nested', 1);\0"
    mapping += struct.pack("<IIII", 1, 1, 1, image.index(authored))
    mapping += struct.pack("<III", 0, 2, 0) + b"stage.as\0_root.createEmptyMovieClip('sibling', 99);\0"
    mapping += struct.pack("<IIII", 1, 2, 1, image.index(setup))
    if timeline:
        mapping += struct.pack("<III", 0, 3, 0) + b"alternate.as\0trace('other clip frame');\0"
        mapping += struct.pack("<IIII", 1, 3, 1, image.index(alternate))
    mapping += struct.pack("<I", 0xffffffff)
    return image, mapping
