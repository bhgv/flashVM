# Copyright (c) 2026 bhgv
# EN: Validate the standalone SWF exported from the native AS3 scene editor.
# RU: Проверить самостоятельный SWF из штатного редактора сцен AS3.

import struct

from check_scene_authoring import decode_cws


# EN: Verify exact movie rate, separate sprites, linkage and a root frame label in the export.
# RU: Проверить точную частоту, отдельные спрайты, имена привязки и метку корня в экспорте.
def verify_nested_movie(path):
    packed = path.read_bytes()
    movie = decode_cws(packed)
    rect_bits = movie[8] >> 3
    at = 8 + (5 + 4 * rect_bits + 7) // 8
    if struct.unpack_from("<HH", movie, at) != (4 * 256, 4):
        raise RuntimeError("SWF has the wrong timeline length or frame rate")
    linkage = b""
    sprite_frames = {}
    labels = []
    at += 4
    while at < len(movie):
        header, = struct.unpack_from("<H", movie, at)
        at += 2
        tag, count = header >> 6, header & 63
        if count == 63:
            count, = struct.unpack_from("<I", movie, at)
            at += 4
        payload = movie[at:at + count]
        at += count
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

