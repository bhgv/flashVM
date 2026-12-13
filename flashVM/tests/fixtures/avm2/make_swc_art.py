# Copyright (c) 2026 bhgv
# EN: Author a two-frame sprite with a lossless bitmap fill as Flex Embed input.
# RU: Собрать двухкадровый спрайт с растровой заливкой для Flex Embed.
from pathlib import Path
import struct
import sys
import zlib


# EN: Pack SWF's most-significant-bit-first fields, padding the last byte.
# RU: Упаковать битовые поля SWF от старшего бита с дополнением последнего байта.
def bits(fields):
    data = "".join(f"{value & ((1 << width) - 1):0{width}b}" for value, width in fields if width)
    data += "0" * (-len(data) % 8)
    return int(data or "0", 2).to_bytes(len(data) // 8, "big")


# EN: Encode one standard short or long SWF record with its exact payload.
# RU: Записать короткую или длинную запись SWF с точной длиной данных.
def tag(code, payload=b""):
    length = len(payload)
    header = struct.pack("<H", (code << 6) | min(length, 63))
    return header + (struct.pack("<I", length) if length >= 63 else b"") + payload


# EN: Encode a bounding rectangle with origin zero and twip extents.
# RU: Записать прямоугольник с нулевым началом и размерами в твипах.
def rect(width, height):
    width *= 20
    height *= 20
    count = max(width, height).bit_length() + 1
    return bits(((count, 5), (0, count), (width, count), (0, count), (height, count)))


# EN: Encode one horizontal placement or a bitmap pixel-to-twip transform.
# RU: Записать перенос по горизонтали или преобразование пикселей растра в твипы.
def matrix(x, bitmap=False):
    scale = ((1, 1), (22, 5), (20 << 16, 22), (20 << 16, 22)) if bitmap else ((0, 1),)
    delta = 20 * x
    width = delta.bit_length() + 1
    return bits((*scale, (0, 1), (width, 5), (delta, width), (0, width)))


# EN: Encode a rectangle in wire units with one fill selected at the origin.
# RU: Закодировать прямоугольник в единицах формата с заливкой от начала координат.
def outline(width, height):
    path = [(1, 4), (0, 4), (0, 1), (3, 5), (1, 5), (0, 1), (0, 1), (1, 1)]
    for delta, vertical in ((width, 0), (height, 1), (-width, 0), (-height, 1)):
        limit = max(2, abs(delta).bit_length() + 1)
        path.extend(((1, 1), (1, 1), (limit - 2, 4), (0, 1), (vertical, 1), (delta, limit)))
    path.append((0, 6))
    return bits(path)


# EN: Encode one clipped bitmap fill and the edges of its rectangle.
# RU: Закодировать обрезанную растровую заливку и рёбра прямоугольника.
def shape(width, height, image):
    return struct.pack("<H", 1) + rect(width, height) + bytes((1, 0x41)) + \
        struct.pack("<H", image) + matrix(0, bitmap=True) + b"\0" + outline(20 * width, 20 * height)


# EN: Emit an original one-glyph font and one positioned blue glyph using it.
# RU: Выпустить шрифт с одним глифом и разместить его в синем тексте.
def label():
    glyph = outline(1024, 1024)
    font = struct.pack("<HBBB", 4, 0, 0, 4) + b"Test" + \
        struct.pack("<HHH", 1, 4, 4 + len(glyph)) + glyph + b"A"
    text = struct.pack("<H", 5) + rect(4, 4) + matrix(0) + bytes((1, 1, 0x8c)) + \
        struct.pack("<H4BH", 4, 0x20, 0x40, 0xe0, 255, 80) + bytes((1, 0, 0))
    return tag(48, font) + tag(33, text)


# EN: Encode one bitmap-backed morph with a wider start contour than its end.
# RU: Закодировать морф с растровой заливкой и более широким начальным контуром.
def morph(code, ident, image):
    start = rect(9, 4)
    end = rect(5, 4)
    header = struct.pack("<H", ident) + start + end
    if code == 84:
        header += start + end + bytes((1,))
    fills = bytes((1, 0x41)) + struct.pack("<H", image) + matrix(0, bitmap=True) * 2
    first = fills + bytes(1) + outline(180, 80)
    return tag(code, header + struct.pack("<I", len(first)) + first + outline(100, 80))


# EN: Encode up, over, down and hit records without any AVM1 actions.
# RU: Закодировать четыре состояния кнопки без действий AVM1.
def button():
    shapes = bytearray()
    records = bytearray()
    for ident, flags, color in ((8, 9, (240, 32, 48)), (9, 0x12, (48, 96, 240)), (10, 4, (32, 176, 48))):
        fill = bytes((1, 0, *color, 255, 0))
        shapes.extend(tag(32, struct.pack("<H", ident) + rect(4, 4) + fill + outline(80, 80)))
        records.extend(struct.pack("<BHH", flags, ident, 1) + matrix(0) + bytes(1))
        if flags & 0x10:
            records.extend(bytes((1, 1)) + struct.pack("<IIB", 0, 0, 8))  # Identity blur.
    return shapes + tag(34, struct.pack("<HBH", 11, 0, 0) + records + bytes(1))


# EN: Emit the source asset movie with intentionally overlapping IDs 1 and 2.
# RU: Выпустить фильм ресурсов с намеренно совпадающими ID 1 и 2.
def main(output):
    width, height, image_id = 9, 4, 3
    pixels = bytes((255, 0x80, 0xe1, 0x00)) * (width * height)
    lossless = struct.pack("<HBHH", image_id, 5, width, height) + zlib.compress(pixels)
    picture = (tag(36, lossless) + tag(32, shape(width, height, image_id)) + label() +
               morph(46, 6, image_id) + morph(84, 7, image_id) + button())
    frames = bytearray(struct.pack("<HH", 2, 2))
    for x in (0, 5):
        if x:
            frames.extend(tag(28, struct.pack("<H", 1)))
        frames.extend(tag(26, struct.pack("<BHH", 0x26, 1, 1) + matrix(x) + b"swatch\0"))
        if not x:
            frames.extend(tag(26, struct.pack("<BHH", 0x06, 2, 5) + matrix(10)))
            for depth, ident, left, ratio in ((3, 6, 15, 32768), (4, 7, 25, 65535)):
                frames.extend(tag(26, struct.pack("<BHH", 0x16, depth, ident) +
                                  matrix(left) + struct.pack("<H", ratio)))
            frames.extend(tag(26, struct.pack("<BHH", 0x26, 5, 11) + matrix(34) + b"button\0"))
        frames.extend(tag(1))
    frames.extend(tag(0))
    export = tag(56, struct.pack("<HH", 1, 2) + b"Tile\0")
    body = rect(40, 8) + struct.pack("<HH", 24 * 256, 1) + tag(69, bytes(4)) + \
        picture + tag(39, frames) + export + tag(1) + tag(0)
    Path(output).write_bytes(b"FWS\x08" + struct.pack("<I", len(body) + 8) + body)


if __name__ == "__main__":
    main(sys.argv[1])
