#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Validate a generated flange mesh / Проверить созданную сетку фланца."""
import argparse
from collections import Counter
import math
from pathlib import Path


# EN: Read the exact OBJ subset emitted by the CAD adapter and check that
# positional seams weld into a closed oriented mesh with smooth unit normals.
# RU: Прочитать подмножество OBJ CAD-адаптера, проверить замкнутую сетку
# после объединения швов по координатам и единичные ориентированные нормали.
def check(path):
    vertices, normals, faces = [], [], []
    for line in path.read_text(encoding="utf-8").splitlines():
        words = line.split()
        if not words or words[0].startswith("#"):
            continue
        if words[0] in ("v", "vn"):
            data = tuple(map(float, words[1:]))
            if len(data) != 3 or not all(math.isfinite(x) for x in data):
                raise ValueError("Invalid vertex or normal")
            (vertices if words[0] == "v" else normals).append(data)
        elif words[0] == "f":
            face = [tuple(int(x)-1 for x in word.split("//")) for word in words[1:]]
            if len(face) != 3 or any(len(corner) != 2 for corner in face):
                raise ValueError("Expected triangle and independent normal indices")
            faces.append(face)
        else:
            raise ValueError("Unexpected OBJ directive: " + words[0])
    if not faces or len(vertices) != len(normals):
        raise ValueError("Missing complete normals")
    unique, welded = {}, []
    for position in vertices:
        key = tuple(round(v, 7) for v in position)
        welded.append(unique.setdefault(key, len(unique)))
    edges, directed = Counter(), Counter()
    volume = 0.0
    for face in faces:
        if any(not (0 <= p < len(vertices) and 0 <= n < len(normals)) for p, n in face):
            raise ValueError("Out-of-range index")
        a,b,c = (vertices[p] for p,n in face)
        u = tuple(b[i]-a[i] for i in range(3))
        v = tuple(c[i]-a[i] for i in range(3))
        cross = (u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        volume += sum(a[i]*cross[i] for i in range(3))/6
        for p,n in face:
            normal = normals[n]
            if abs(sum(x*x for x in normal)-1) > 1e-5 or sum(normal[i]*cross[i] for i in range(3)) <= 0:
                raise ValueError("Triangle winding and normal disagree")
        a,b,c = (welded[p] for p,n in face)
        for start,end in ((a,b),(b,c),(c,a)):
            edges[tuple(sorted((start,end)))] += 1
            directed[(start,end)] += 1
    if any(n != 2 for n in edges.values()) or any(n != 1 or directed[(b,a)] != 1 for (a,b),n in directed.items()):
        raise ValueError("Nonmanifold or inconsistently oriented mesh seam")
    expected = math.pi*(2*(36-1.8**2-6*0.65**2)+4*(9-1.8**2))
    if abs(volume-expected) > expected*0.005:
        raise ValueError("Mesh volume disagrees with exact model")
    print("PASS CAD flange",len(vertices),"vertices,",len(faces),"triangles,",
          len(unique),"welded points, volume",round(volume,6))


# EN: Accept a generated output or the shipped textual asset.
# RU: Принять созданный файл либо штатную текстовую модель.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("obj",type=Path,nargs="?",
                        default=Path(__file__).resolve().parents[1]/"as3/models/cad-flange/cad-flange.obj")
    args = parser.parse_args()
    check(args.obj)


if __name__ == "__main__":
    main()
