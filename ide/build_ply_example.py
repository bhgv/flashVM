# Copyright (c) 2027 bhgv
"""Build a striped hot air balloon from indexed, colored PLY polygons.
Построить полосатый воздушный шар из индексированных цветных полигонов PLY.
"""
import math
from pathlib import Path
import struct
import sys


# EN: Revolve a bottom-to-top silhouette. Keep planar side quads and both caps.
# RU: Вращать силуэт снизу вверх, сохраняя плоские четырёхугольники и крышки.
def revolve(points, faces, profile, segments, palette):
    first = len(points)
    for row, (radius, height) in enumerate(profile):
        current = len(points)
        for i in range(segments):
            angle = i * 2 * math.pi / segments
            points.append((radius * math.cos(angle), height, radius * math.sin(angle)))
            if row:
                a = current + i
                b = current + (i + 1) % segments
                faces.append(((a - segments, a, b, b - segments), palette[i % len(palette)]))
    faces.append((tuple(range(first, first + segments)), palette[0]))
    faces.append((tuple(reversed(range(current, current + segments))), palette[-1]))


# EN: Generate a binary little-endian fixture at install time only.
# RU: Генерировать двоичный пример little-endian только при установке.
def balloon():
    points, faces = [], []
    profile = [(0.23, -0.85), (0.32, -0.60), (0.75, -0.1), (0.98, 0.29),
                            (1, 0.60), (0.88, 0.99), (0.52, 1.30), (0.17, 1.40)]
    revolve(points, faces, profile, 24, [(216, 39, 68), (255, 188, 50), (255, 246, 198), (25, 167, 193)])
    # EN: Cross the profile tangent with the azimuth tangent. Zero normals
    # on the rigid basket and ropes request the geometric face normal.
    # RU: Взять векторное произведение касательных профиля и параллели.
    # Нули у корзины и тросов оставляют геометрическую нормаль грани.
    normals = []
    for i, (x, y, z) in enumerate(points):
        row = i // 24
        r0, y0 = profile[max(0, row-1)]
        r1, y1 = profile[min(len(profile)-1, row+1)]
        normals.append((x*(y1-y0), profile[row][0]*(r0-r1), z*(y1-y0)))
    revolve(points, faces, [(0.16, -1.42), (0.21, -1.12), (0.23, -1.09)],
            8, [(175, 91, 28), (214, 143, 49)])
    for x, z in ((0.14, 0.14), (-0.14, 0.14), (-0.14, -0.14), (0.14, -0.14)):
        start = len(points)
        revolve(points, faces, [(0.012, -1.10), (0.012, -0.80)], 4, [(110, 67, 29)])
        for k in range(start, len(points)):
            u, height, v = points[k]
            points[k] = (u+x, height, v+z)
    header = ("ply\nformat binary_little_endian 1.0\nelement vertex %d\n"
              "property float x\nproperty float y\nproperty float z\n"
              "property float nx\nproperty float ny\nproperty float nz\nelement face %d\n"
              "property list uchar uint vertex_indices\nproperty uchar red\n"
              "property uchar green\nproperty uchar blue\nend_header\n") % (len(points), len(faces))
    data = bytearray(header, "ascii")
    for i, point in enumerate(points):
        normal = normals[i] if i < len(normals) else (0, 0, 0)
        data.extend(struct.pack("<6f", *(point + normal)))
    for ids, color in faces:
        data.extend(struct.pack("<B%dI3B" % len(ids), len(ids), *ids, *color))
    return data


if __name__ == "__main__":
    Path(sys.argv[1]).write_bytes(balloon())
