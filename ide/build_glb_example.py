# Copyright (c) 2027 bhgv
"""Build a static ringed planet for the installed AS3 viewer.
Собрать статическую планету с кольцами для просмотрщика AS3 при установке.
"""
import json
import math
from pathlib import Path
import struct
import sys


# EN: Revolve a profile of radius and height about Y. Each adjacent pair
# forms a strip of indexed triangles. A pole has exactly one vertex.
# RU: Вращать профиль из радиуса и высоты вокруг Y. Каждая пара сечений
# образует полосу индексированных граней. Полюс имеет одну вершину.
def revolve(points, indices, profile, segments):
    previous = []
    for radius, height in profile:
        current = []
        for j in range(segments if radius else 1):
            angle = 2 * math.pi * j / segments
            current.append(len(points))
            points.append((radius * math.cos(angle), height, radius * math.sin(angle)))
        if previous:
            for j in range(segments):
                a, b = previous[j % len(previous)], previous[(j + 1) % len(previous)]
                c, d = current[j % len(current)], current[(j + 1) % len(current)]
                if a != b:
                    indices.extend((a, b, c))
                if c != d:
                    indices.extend((c, b, d))
        previous = current


# EN: Serialize a closed globe and two separate rings into a single
# embedded, aligned GLB scene. Return bytes without opening project files.
# RU: Упаковать шар и два кольца в одну выровненную сцену GLB со встроенными
# данными. Вернуть байты без открытия файлов проекта.
def planet():
    points, indices = [], []
    angles = [math.pi * i / 16 for i in range(1, 16)]
    globe = [(0, 1)] + [(math.sin(a), math.cos(a)) for a in angles] + [(0, -1)]
    revolve(points, indices, globe, 32)
    cuts = [0, len(indices)]
    for inner, outer in ((1.24, 1.64), (1.72, 1.88)):
        revolve(points, indices, [(inner, 0), (outer, 0)], 64)
        cuts.append(len(indices))
    colors = [[0.091, 0.565, 0.598, 1], [1, 0.52, 0.11, 1], [1, 0.23, 0.06, 1]]
    positions = b"".join(struct.pack("<3f", *p) for p in points)
    elements = struct.pack("<%dH" % len(indices), *indices)
    data = positions + elements
    tilt = math.radians(-13)
    scene = {
        "asset": {"version": "2.0"}, "buffers": [{"byteLength": len(data)}],
        "bufferViews": [{"buffer": 0, "byteLength": len(positions)},
                        {"buffer": 0, "byteOffset": len(positions), "byteLength": len(elements)}],
        "accessors": [{"bufferView": 0, "componentType": 5126, "count": len(points),
                       "type": "VEC3", "min": [-1.88, -1, -1.88], "max": [1.88, 1, 1.88]}] +
                     [{"bufferView": 1, "componentType": 5123, "byteOffset": 2 * a,
                       "count": b - a, "type": "SCALAR"} for a, b in zip(cuts, cuts[1:])],
        "materials": [{"pbrMetallicRoughness": {"baseColorFactor": c}} for c in colors],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": i + 1,
                                    "material": i} for i in range(len(colors))]}],
        "nodes": [{"mesh": 0, "rotation": [0, 0, math.sin(tilt), math.cos(tilt)]}],
        "scenes": [{"nodes": [0]}], "scene": 0,
    }
    text = json.dumps(scene, separators=(",", ":")).encode("ascii")
    text += b" " * (-len(text) % 4)
    return (struct.pack("<4sIII4s", b"glTF", 2, 28 + len(text) + len(data), len(text), b"JSON")
            + text + struct.pack("<I4s", len(data), b"BIN\0") + data)


if __name__ == "__main__":
    Path(sys.argv[1]).write_bytes(planet())
