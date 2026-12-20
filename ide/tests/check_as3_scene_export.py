# Copyright (c) 2026 bhgv
# EN: Validate the standalone SWF exported from the native AS3 scene editor.
# RU: Проверить самостоятельный SWF из штатного редактора сцен AS3.

import struct

from check_scene_authoring import decode_cws


# EN: Verify exact movie rate, separate sprites, linkage and a root frame label in the export.
# RU: Проверить точную частоту, отдельные спрайты, имена привязки и метку корня в экспорте.
def verify_nested_movie(path):
    packed, movie, at = read_movie(path, 4)
    linkage = b""
    sprite_frames = {}
    labels = []
    for tag, payload in records(movie, at):
        if tag == 39:
            sprite, frames = struct.unpack_from("<HH", payload)
            sprite_frames[sprite] = frames
        elif tag == 43:
            labels.append(payload)
        elif tag == 56:
            linkage = payload
    if sprite_frames != {2: 3, 3: 1} or labels != [b"Green\0"]:
        raise RuntimeError("nested MovieClips or root label were flattened or lost during export")
    if b"pulse_link\0" not in linkage or b"holder_link\0" not in linkage:
        raise RuntimeError("SWF lost a standard sprite export name")
    return packed


# EN: Read the exact root frame rate and duration from a bounded CWS fixture.
# RU: Прочитать точную частоту и длительность корневой сцены из кадра CWS.
def read_movie(path, frames, version=8, fps=4):
    packed = path.read_bytes()
    movie = decode_cws(packed, version)
    rect_bits = movie[8] >> 3
    at = 8 + (5 + 4 * rect_bits + 7) // 8
    if struct.unpack_from("<HH", movie, at) != (fps * 256, frames):
        raise RuntimeError("SWF has the wrong timeline length or frame rate")
    return packed, movie, at + 4


# EN: Walk the root tags, leaving any embedded sprite bytes together.
# RU: Перебрать теги корня, сохраняя байты вложенных спрайтов вместе.
def records(movie, at):
    while at < len(movie):
        header, = struct.unpack_from("<H", movie, at)
        at += 2
        tag, count = header >> 6, header & 63
        if count == 63:
            count, = struct.unpack_from("<I", movie, at)
            at += 4
        payload = movie[at:at + count]
        at += count
        yield tag, payload


# EN: Require an ordinary transform update as well as a baked shape on the tween midpoint.
# RU: Проверить штатное обновление матрицы и вычисленный контур в середине интервала.
def verify_tween_movie(path):
    packed, movie, at = read_movie(path, 3)
    timeline = list(records(movie, at))
    if not any(tag == 26 and data[0] == 5 for tag, data in timeline):
        raise RuntimeError("SWF lost the placement matrix update")
    if sum(tag in (2, 22, 32, 83) for tag, _ in timeline) < 4:
        raise RuntimeError("SWF lost the sampled contour")
    return packed



# EN: Check bitmap bytes, sprite and its profile's linkage in the mixed export.
# RU: Проверить растровые байты, спрайт и привязку выбранного профиля в экспорте.
def verify_mixed_movie(path, version=8):
    packed, movie, at = read_movie(path, 1, version)
    timeline = list(records(movie, at))
    if not any(tag == 21 and data[2:10] == b"\x89PNG\r\n\x1a\n" for tag, data in timeline):
        raise RuntimeError("SWF lost the exact embedded bitmap format")
    if not any(tag == 39 and struct.unpack_from("<HH", data) == (2, 1) for tag, data in timeline):
        raise RuntimeError("SWF lost the named mixed group timeline")
    if version == 9:
        if not any(tag == 82 for tag, _ in timeline):
            raise RuntimeError("SWF 9 lost the compiled ABC code")
        if not any(tag == 76 and data == b"\x01\x00\x02\x00VectorClip2\0" for tag, data in timeline):
            raise RuntimeError("SWF 9 lost the script class binding for the mixed group")
    elif not any(tag == 56 and b"card_link\0" in data for tag, data in timeline):
        raise RuntimeError("SWF lost the mixed group linkage")
    return packed
