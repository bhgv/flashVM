#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Independent topology, skin and GLB track checks for the model assets.
Независимые проверки топологии, скиннинга и дорожек GLB тестовых моделей.
"""
import base64
import json
import math
import struct
from collections import Counter, defaultdict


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


# EN: Check both embedded clips, including timestamps and joint rotations.
# RU: Проверить оба встроенных клипа, включая метки времени и повороты костей.
def tracks(path,metadata,binary):
    clips = metadata["animations"]
    names = ["walk","wave"] if path.name.startswith("woman") else [
        "hop" if path.name.startswith("hare-") else "walk","sniff"]
    if path.name.startswith(("orca-","hammerhead-","manta-ray-","hawksbill-")):
        names = ["swim","dive"]
    if path.name.startswith(("snowy-owl-","flying-fox-")):
        names = ["flap","bank"]
    if path.name.startswith(("stag-beetle-","scorpion-","shore-crab-","jumping-spider-")):
        names = ["walk","defend"]
    if path.name.startswith("giraffe-"):
        names = ["walk","bow"]
    if path.name.startswith("bactrian-camel-"):
        names = ["walk","kneel"]
    if path.name.startswith("emperor-penguin-"):
        names = ["waddle","dive"]
    if [clip["name"] for clip in clips] != names:
        raise ValueError(f"{path}: wrong animation table")

    # EN: Read the generator's exact packed float32 accessor subset.
    # RU: Прочитать плотные массивы float32 в формате генератора.
    def rows(index,width,count=49):
        item = metadata["accessors"][index]
        view = metadata["bufferViews"][item["bufferView"]]
        if (item["count"]!=count or item["componentType"]!=5126 or
                item["type"]!=("SCALAR" if width==1 else f"VEC{width}") or
                view["byteLength"]!=count*width*4):
            raise ValueError(f"{path}: invalid track accessor")
        return [struct.unpack_from("<"+str(width)+"f",binary,view["byteOffset"]+i*width*4)
                for i in range(count)]

    for clip in clips:
        used = set()
        moving = False
        cubic = clip["name"] in ("dive","bank","defend","bow","kneel")
        for channel in clip["channels"]:
            sampler = clip["samplers"][channel["sampler"]]
            target = channel["target"]
            key = (target["node"],target["path"])
            if (key in used or key[0] not in metadata["skins"][0]["joints"] or
                    key[1] not in ("translation","rotation") or
                    sampler["interpolation"]!=("CUBICSPLINE" if cubic else "LINEAR")):
                raise ValueError(f"{path}: invalid target or interpolation")
            used.add(key)
            clock = rows(sampler["input"],1)
            if any(not abs(t[0]-i/24)<1e-6 for i,t in enumerate(clock)):
                raise ValueError(f"{path}: wrong animation clock")
            values = rows(sampler["output"],4 if key[1]=="rotation" else 3,147 if cubic else 49)
            if cubic:
                if (any(values[0]) or any(values[-1]) or values[2]!=values[-3] or
                        not any(any(slope) for slope in values[2::3])):
                    raise ValueError(f"{path}: invalid loop derivatives")
                values = values[1::3]
            if (values[0]!=values[-1] or (key[1]=="rotation" and
                    any(not abs(sum(v*v for v in q)-1)<1e-5 for q in values))):
                raise ValueError(f"{path}: invalid loop or quaternion")
            moving |= len(set(values))>1
        if not moving:
            raise ValueError(f"{path}: no moving joints")


# EN: Check both static and animated GLB outputs against their source skeleton.
# RU: Сверить статические и анимированные GLB с исходным скелетом.
def glb(path,faces,bones):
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
    if bones:
        embedded = json.loads(path.with_suffix(".gltf").read_text(encoding="ascii"))
        uri = embedded["buffers"][0].pop("uri")
        prefix = "data:application/octet-stream;base64,"
        if (not uri.startswith(prefix) or embedded != metadata or
                base64.b64decode(uri[len(prefix):],validate=True) != binary):
            raise ValueError(f"{path}: glTF and GLB data differ")
        skin = metadata["skins"][0]
        tracks(path,metadata,binary)
        if (skin["joints"] != list(range(1,len(bones)+1)) or
                accessors[skin["inverseBindMatrices"]]["count"] != len(bones)):
            raise ValueError("invalid skin")
        if accessors[attrs["JOINTS_0"]]["count"] != accessors[attrs["WEIGHTS_0"]]["count"]:
            raise ValueError("wrong weight count")
        for i,(name,parent,_) in enumerate(bones):
            node = metadata["nodes"][i+1]
            if (node["name"]!=name or (parent>=0 and
                    i+1 not in metadata["nodes"][parent+1].get("children",[]))):
                raise ValueError(f"{path}: bone {name} has a different name or parent")
        joints,weights = (metadata["bufferViews"][accessors[attrs[key]]["bufferView"]]["byteOffset"]
                          for key in ("JOINTS_0","WEIGHTS_0"))
        for i in range(accessors[attrs["JOINTS_0"]]["count"]):
            ids = struct.unpack_from("<4B",binary,joints+4*i)
            row = struct.unpack_from("<4f",binary,weights+16*i)
            if (max(ids)>=len(bones) or not abs(sum(row)-1)<1e-6 or
                    any(not 0<=value<=1 for value in row)):
                raise ValueError(f"{path}: invalid skin at {i}")
    elif "skins" in metadata or "JOINTS_0" in attrs or "animations" in metadata:
        raise ValueError("static preview includes a skin")
