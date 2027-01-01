#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Verify the sampled rig sources, continuous topology and generated GLB metadata.
Проверить исходники ригов, связность сеток и метаданные сгенерированных GLB.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"as3/models"))
from animal_rigs import anatomy, surface
from human_rig import load


# EN: Check one closed connected orientable indexed component, with no dangling edges.
# RU: Проверить одну замкнутую связную индексированную компоненту без свободных рёбер.
def topology(points,faces,expected):
    edges = Counter()
    directed = Counter()
    adjacent = defaultdict(set)
    used = set()
    for triangle in faces:
        if len(set(triangle)) != 3 or any(i < 0 or i >= len(points) for i in triangle):
            raise ValueError("invalid face")
        used.update(triangle)
        for a,b in zip(triangle,triangle[1:]+triangle[:1]):
            edges[tuple(sorted((a,b)))]+=1
            directed[(a,b)]+=1
            adjacent[a].add(b)
            adjacent[b].add(a)
    for (a,b),count in edges.items():
        if count != 2 or directed[(a,b)] != 1 or directed[(b,a)] != 1:
            raise ValueError(f"unclosed/nonorientable edge {(a,b)}")
    if len(used) != expected:
        raise ValueError("unexpected vertex count")
    q = [used.pop()]
    while q:
        for i in adjacent[q.pop()]:
            if i in used:
                used.remove(i)
                q.append(i)
    if used:
        raise ValueError("disconnected surface")


# EN: Validate binary container header and embedded PNG and skin accessor counts.
# RU: Проверить заголовок контейнера, встроенный PNG и числа в аксессорах скелета.
def glb(path,faces,rigged):
    data = path.read_bytes()
    magic,version,total,length,tag = struct.unpack_from("<4sIII4s",data)
    if (magic,version,total,tag) != (b"glTF",2,len(data),b"JSON"):
        raise ValueError(f"invalid GLB {path}")
    metadata = json.loads(data[20:20+length])
    size,tag = struct.unpack_from("<I4s",data,20+length)
    binary = data[28+length:]
    if tag != b"BIN\0" or len(binary) != size:
        raise ValueError("invalid BIN")
    primitive = metadata["meshes"][0]["primitives"][0]
    attrs = primitive["attributes"]
    accessors = metadata["accessors"]
    if accessors[primitive["indices"]]["count"] != faces*3:
        raise ValueError("wrong triangle count")
    image = metadata["bufferViews"][metadata["images"][0]["bufferView"]]
    if binary[image["byteOffset"]:image["byteOffset"]+8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("invalid texture PNG")
    if rigged:
        skin = metadata["skins"][0]
        if len(skin["joints"]) != 17 or accessors[skin["inverseBindMatrices"]]["count"] != 17:
            raise ValueError("invalid skin")
        if accessors[attrs["JOINTS_0"]]["count"] != accessors[attrs["WEIGHTS_0"]]["count"]:
            raise ValueError("wrong weight count")
    elif "skins" in metadata or "JOINTS_0" in attrs:
        raise ValueError("static preview includes a skin")


# EN: Recompute synthetic surfaces and inspect authored body topology and generated exports.
# RU: Пересчитать авторские поверхности и проверить топологию тела и экспорт.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("generated",type=Path)
    parser.add_argument("--high",action="store_true")
    args = parser.parse_args()
    for pig,step,count,faces in ((True,.078,4472,8940),(False,.09,4608,9212)):
        parts,bones = anatomy(pig)
        points,indices = surface(parts,step)
        topology(points,indices,count)
        if len(indices) != faces or len(bones) != 18:
            raise ValueError("unexpected animal sample")
        print("PASS", "pot-bellied pig" if pig else "cow", faces, "triangles", flush=True)
    for high in (False,True) if args.high else (False,):
        bones,points,links,triangles = load(high)
        count = 53514 if high else 13380
        faces = 109728 if high else 27432
        body = [ids for ids,_,g in triangles if g == 0]
        topology(points,body,count)
        if len(triangles)!=faces or len(bones)!=17:
            raise ValueError("unexpected human sample")
        for row in links:
            if not 1<=len(row)<=4 or sum(w for _,w in row)!=100000 or any(
                    not 0<=i<len(bones) or w<1 for i,w in row):
                raise ValueError("invalid skin weights")
        stem = "woman-high" if high else "woman-detailed"
        for variant in ("textured","rigged"):
            glb(args.generated/f"{stem}-{variant}.glb",faces,variant=="rigged")
        print("PASS",stem,faces,"triangles",flush=True)


if __name__ == "__main__":
    main()
