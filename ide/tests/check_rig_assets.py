#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Verify the sampled rig sources, continuous topology and generated GLB metadata.
Проверить исходники ригов, связность сеток и метаданные сгенерированных GLB.
"""
import argparse
import math
from collections import Counter, defaultdict
import base64
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"as3/models"))
from animal_rigs import anatomy, surface, hound
from forest_rigs import fox, hare
from flight_rigs import anatomy as flying, flight
from marine_rigs import anatomy as marine, swimming
from reef_rigs import manta, turtle, stroke
from arthropods import build as arthropod, gait
from shore_rigs import build as shore, motion
from giraffe_rig import anatomy as giraffe, pose as giraffe_pose, STEP as GIRAFFE_STEP
from camel_rig import anatomy as camel, pose as camel_pose, STEP as CAMEL_STEP
from human_rig import load
from generate import BONES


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


# EN: Compare the two dense exports with the skeleton and their loop endpoints.
# RU: Сверить два полных экспорта со скелетом и позы в начале и конце цикла.
def dense_clips(directory,stem,bones,kind):
    path = directory/f"{stem}-{kind}.smd"
    lines = path.read_text(encoding="ascii").splitlines()
    nodes = [f'{i} "{name}" {parent}' for i,(name,parent,_) in enumerate(bones)]
    header = ["version 1","nodes",*nodes,"end","skeleton"]
    step = len(bones)+1
    if lines[:len(header)]!=header or lines[-1]!="end" or len(lines)!=len(header)+61*step+1:
        raise ValueError(f"{path}: invalid hierarchy or duration")
    frames = []
    for frame in range(61):
        start = len(header)+frame*step
        rows = lines[start+1:start+step]
        if (lines[start]!=f"time {frame}" or any(
                len(row.split())!=7 or not row.startswith(f"{i} ") for i,row in enumerate(rows))):
            raise ValueError(f"{path}: invalid frame {frame}")
        frames.append(tuple(rows))
    if frames[0]!=frames[-1] or len(set(frames))<2:
        raise ValueError(f"{path}: invalid loop")
    path = directory/f"{stem}-{kind}.bvh"
    lines = path.read_text(encoding="ascii").splitlines()
    names = [row.split()[1] for row in lines if row.strip().startswith(("ROOT ","JOINT "))]
    start = lines.index("MOTION")+1
    rows = lines[start+2:]
    if (sorted(names)!=sorted(b[0] for b in bones) or
            lines[start:start+2]!=["Frames: 51","Frame Time: 0.040000000"] or
            len(rows)!=51 or rows[0]!=rows[-1] or len(set(rows))<2 or
            any(len(row.split())!=3+3*len(bones) for row in rows)):
        raise ValueError(f"{path}: invalid skeleton or loop")


# EN: Reconstruct XYZ samples independently of the exporter and compare
# orientations with the GLB source, including both singular orientations.
# RU: Восстановить XYZ независимо от экспортёра и сравнить с исходными
# ориентациями GLB, включая обе особые ориентации.
def acclaim_axes():
    import math
    from itertools import product
    from acclaim import channels
    from human_glb import rotation
    for angles in product(range(-90,91,15),repeat=3):
        half = tuple(math.radians(v)/2 for v in channels(angles))
        sx,sy,sz = map(math.sin,half)
        cx,cy,cz = map(math.cos,half)
        q = (sx*cy*cz-cx*sy*sz,cx*sy*cz+sx*cy*sz,
             cx*cy*sz-sx*sy*cz,cx*cy*cz+sx*sy*sz)
        if not abs(sum(a*b for a,b in zip(q,rotation(angles)))) > 1-1e-10:
            raise ValueError(f"AMC orientation mismatch at {angles}")
    print("PASS AMC and GLB rotation conversion, 2197 orientations",flush=True)


# EN: Validate every fully specified AMC row against the mesh, including
# duplicate or missing names, the two-second clock and identical loop endpoints.
# RU: Проверить все полные строки AMC по сетке, включая повторы и пропуски
# имён, двухсекундный интервал и совпадение крайних поз.
def acclaim(path,bones):
    import math
    lines = [line.split() for line in path.read_text(encoding="ascii").splitlines()
             if not line.startswith("#")]
    stride = len(bones)+1
    if (lines[:2] != [[":FULLY-SPECIFIED"],[":DEGREES"]] or len(lines)!=2+241*stride or
            lines[3:2+stride]!=lines[-len(bones):]):
        raise ValueError(f"{path}: invalid AMC header or loop")
    changed = False
    for frame in range(241):
        start = 2+frame*stride
        if lines[start] != [str(frame+1)]:
            raise ValueError(f"{path}: invalid AMC timestamp")
        for i,(name,_,_) in enumerate(bones):
            row = lines[start+i+1]
            if (len(row)!=(4 if i else 7) or row[0]!=(name if i else "root") or
                    not all(math.isfinite(float(v)) for v in row[1:])):
                raise ValueError(f"{path}: invalid AMC frame {frame+1}, joint {name}")
            changed = changed or row != lines[3+i]
    if not changed:
        raise ValueError(f"{path}: no motion")


# EN: Rebuild the IQE companion from standalone clips. Check the joint order,
# quaternion norm, loop seam and six pose channels against sparse MD5Anim.
# RU: Восстановить общий IQE из отдельных клипов. Проверить порядок костей,
# норму кватерниона, стык цикла и шесть компонент поз по разреженному MD5Anim.
def iqe(directory,stem,bones,kinds):
    header = ["# Inter-Quake Export"]+[f'joint "{name}" {parent}' for name,parent,_ in bones]
    companion = list(header)
    for kind in kinds:
        path = directory/f"{stem}-{kind}.iqe"
        lines = path.read_text(encoding="ascii").splitlines()
        prefix = header+[f'animation "{kind}"',"framerate 24","loop"]
        if lines[:len(prefix)] != prefix or len(lines) != len(prefix)+49*(1+len(bones)):
            raise ValueError(f"{path}: invalid header or length")
        companion.extend(lines[len(header):])
        sparse = path.with_suffix(".md5anim").read_text(encoding="ascii").splitlines()
        base = sparse.index("baseframe {")+1
        for frame in range(49):
            pos = len(prefix)+frame*(1+len(bones))
            if lines[pos] != "frame":
                raise ValueError(f"{path}: frame {frame}")
            dynamic = sparse[sparse.index(f"frame {frame} {{")+1].split()
            for i in range(len(bones)):
                _,_,mask,offset = sparse[7+i].split()
                key = lines[pos+i+1].split()
                if len(key)!=8 or key[0]!="pq" or not abs(sum(float(x)**2 for x in key[4:])-1)<.00003:
                    raise ValueError(f"{path}: invalid quaternion")
                default = sparse[base+i].replace("(","").replace(")","").split()
                fields = iter(dynamic[int(offset):])
                expected = [next(fields) if int(mask)&(1<<j) else default[j] for j in range(6)]
                if key[1:7]!=expected or (frame==48 and lines[pos+i+1]!=lines[len(prefix)+i+1]):
                    raise ValueError(f"{path}: pose mismatch at {frame}/{i}")
    if (directory/f"{stem}-motions.iqe").read_text(encoding="ascii").splitlines()!=companion:
        raise ValueError(f"{stem}: invalid IQE companion")


# EN: Cross-check each row-vector transform with the independent IQE file
# by rotating three unit basis vectors. Include the two-clip container.
# RU: Сверить каждую матрицу с отдельным IQE поворотом трёх базисных
# векторов. Проверить и общий файл с двумя клипами.
def direct_x(directory,stem,bones,kinds):
    header = ["xof 0303txt 0032","AnimTicksPerSecond { 24; }"]
    combined = list(header)
    for kind in kinds:
        path = directory/f"{stem}-{kind}.x"
        rows = path.read_text(encoding="ascii").splitlines()
        keys = [list(map(float,row.split()[1:])) for row in
                path.with_suffix(".iqe").read_text(encoding="ascii").splitlines() if row.startswith("pq ")]
        if rows[:3] != header+[f"AnimationSet {kind} {{"] or rows[-1]!="}" or len(rows)!=4+52*len(bones):
            raise ValueError(f"{path}: invalid X set")
        combined.extend(rows[2:])
        for i,(name,_,_) in enumerate(bones):
            base = 3+52*i
            if (rows[base:base+2]!=[f"Animation {{ {{ {name} }}","AnimationKey { 3; 49;"] or
                    rows[base+51]!="} }"):
                raise ValueError(f"{path}: invalid X track {i}")
            for j in range(49):
                time,count,key,_,end = rows[base+2+j].split(";",4)
                if time!=str(j) or count!="16" or end!=(";" if j==48 else ","):
                    raise ValueError(f"{path}: invalid X key {j}")
                m = list(map(float,key.split(",")))
                tx,tz,ty,x,z,y,w = keys[j*len(bones)+i]
                q = (x,y,-z)
                expected = []
                for axis in range(3):
                    a,b = (axis+1)%3,(axis+2)%3
                    vector = [2*q[axis]*v for v in q]
                    vector[axis] += w*w-sum(v*v for v in q)
                    vector[a] += 2*w*q[b]
                    vector[b] -= 2*w*q[a]
                    expected.extend(vector+[0])
                expected.extend([tx,ty,-tz,1])
                if len(m)!=16 or not all(abs(v-e)<.00006 for v,e in zip(m,expected)):
                    raise ValueError(f"{path}: X pose mismatch at {i}/{j}")
    if (directory/f"{stem}-motions.x").read_text(encoding="ascii").splitlines()!=combined:
        raise ValueError(f"{stem}: invalid X companion")


# EN: Verify sparse motion tracks against their model, including the loop seam.
# RU: Проверить разреженные дорожки по модели, включая стык цикла.
def motions(directory,stem,bones,second):
    first = "flap" if second=="bank" else "swim" if second=="dive" else "hop" if stem=="hare" else "walk"
    iqe(directory,stem,bones,(first,second))
    direct_x(directory,stem,bones,(first,second))
    for kind in (first,second):
        acclaim(directory/f"{stem}-{kind}.amc",bones)
        dense_clips(directory,stem,bones,kind)
        path = directory/f"{stem}-{kind}.md5anim"
        lines = path.read_text(encoding="ascii").splitlines()
        if (lines[0] != "MD5Version 10" or lines[2:5] != [
                "numFrames 49", f"numJoints {len(bones)}", "frameRate 24"]):
            raise ValueError(f"{path}: invalid header")
        count = int(lines[5].split()[1])
        used = []
        for i,(name,parent,_) in enumerate(bones):
            joint,p,flags,start = lines[7+i].split()
            if joint != f'"{name}"' or int(p) != parent or not 0 <= int(flags) < 64:
                raise ValueError(f"{path}: joint {i}")
            used.extend(range(int(start),int(start)+bin(int(flags)).count("1")))
        if sorted(used) != list(range(count)):
            raise ValueError(f"{path}: invalid channel layout")
        rows = []
        for i,line in enumerate(lines):
            if line.startswith("frame "):
                if line != "frame %d {" % len(rows) or lines[i+2] != "}":
                    raise ValueError(f"{path}: discontinuous frames")
                rows.append(tuple(map(float,lines[i+1].split())))
        if (len(rows)!=49 or any(len(row)!=count for row in rows) or
                len(set(rows))<2 or rows[0]!=rows[-1]):
            raise ValueError(f"{path}: invalid loop")
        print("PASS",stem,kind,"DirectX X, IQE, AMC, BVH, SMD and MD5Anim,",count,"sparse components",flush=True)


# EN: Recompute synthetic surfaces and inspect authored body topology and generated exports.
# RU: Пересчитать авторские поверхности и проверить топологию тела и экспорт.
def check_giraffe(directory):
    parts,bones = giraffe()
    points,indices = surface(parts,GIRAFFE_STEP)
    topology(points,indices,12262)
    if len(indices)!=24520 or len(bones)!=23:
        raise ValueError("unexpected giraffe sample")
    # EN: Check complete neck chain, alternating left/right body gait and bow.
    # RU: Проверить непрерывную цепь шеи, чередование сторон и наклон.
    for i in range(4):
        if bones[i+1][:2] != ("neck"+str(i),i):
            raise ValueError("invalid giraffe neck hierarchy")
    for end in ("front","hind"):
        l = giraffe_pose("walk",end+"_hip_L",math.pi/2)[1][0]
        r = giraffe_pose("walk",end+"_hip_R",math.pi/2)[1][0]
        if l < 15 or l != -r:
            raise ValueError("invalid giraffe pacing gait")
    bend = [giraffe_pose("bow","neck"+str(i),math.pi)[1][0] for i in range(4)]
    if not (bend[0]>bend[1]>bend[2]>bend[3]>0 and sum(bend)>70):
        raise ValueError("invalid giraffe articulated bow")
    motions(directory,"giraffe",bones,"bow")
    glb(directory/"giraffe-rigged.glb",24520,bones)
    print("PASS giraffe 24520 triangles",flush=True)


# EN: Check both humps, jaw parent and articulated load-bearing limbs and motions.
# RU: Проверить оба горба, родителя челюсти, опорные конечности и движения.
def check_camel(directory):
    parts,bones = camel()
    points,indices = surface(parts,CAMEL_STEP)
    topology(points,indices,10292)
    if len(indices)!=20580 or len(bones)!=22:
        raise ValueError("unexpected camel sample")
    # EN/RU: Two separate high ridges / Две отдельные высокие вершины.
    humps = [max(p[1] for p in points if abs(p[2]-z)<.1) for z in (-.39,.39)]
    saddle = max(p[1] for p in points if abs(p[2])<.08)
    if min(humps)<2.25 or min(humps)-saddle<.12:
        raise ValueError("missing twin humps")
    names = {name:i for i,(name,_,_) in enumerate(bones)}
    if bones[names["jaw"]][1]!=names["head"]:
        raise ValueError("missing jaw hierarchy")
    for end in ("front","hind"):
        l = camel_pose("walk",end+"_hip_L",math.pi/2)[1][0]
        r = camel_pose("walk",end+"_hip_R",math.pi/2)[1][0]
        if l<16 or l!=-r:
            raise ValueError("invalid lateral gait")
        for side in ("L","R"):
            knee = names[end+"_knee_"+side]
            if bones[knee][1]!=names[end+"_hip_"+side]:
                raise ValueError("missing knee parent")
            if bones[names[end+"_foot_"+side]][1]!=knee:
                raise ValueError("missing foot parent")
            if abs(camel_pose("kneel",end+"_knee_"+side,math.pi)[1][0])<90:
                raise ValueError("invalid kneel")
    if camel_pose("kneel","root",math.pi)[0][1]>-.5:
        raise ValueError("missing descent")
    motions(directory,"bactrian-camel",bones,"kneel")
    glb(directory/"bactrian-camel-rigged.glb",20580,bones)
    print("PASS bactrian camel 20580 triangles",flush=True)


# EN/RU: All generated examples / Все сгенерированные примеры.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("generated",type=Path)
    parser.add_argument("--high",action="store_true")
    args = parser.parse_args()
    acclaim_axes()
    check_giraffe(args.generated)
    check_camel(args.generated)
    motions(args.generated,"woman",BONES,"wave")
    animals = (("vietnamese-pot-bellied-pig",anatomy(True),.078,4472,8940,18),
               ("cow",anatomy(False),.09,4608,9212,18),
               ("basset-hound",hound(),.055,8446,16888,20),
               ("red-fox",fox(),.048,10548,21092,22),
               ("hare",hare(),.042,10278,20552,19),
               ("stag-beetle",arthropod(False),.051,15142,30280,16),
               ("scorpion",arthropod(True),.051,17886,35768,30),
               ("shore-crab",shore(True),.057,15462,30924,25),
               ("jumping-spider",shore(False),.057,13288,26572,20),
               ("manta-ray",manta(),.051,17066,34128,13),
               ("hawksbill",turtle(),.051,14618,29232,12),
               ("orca",marine(False),.058,14198,28392,13),
               ("hammerhead",marine(True),.058,11516,23028,13),
               ("snowy-owl",flying(False),.055,12958,25912,17),
               ("flying-fox",flying(True),.055,11464,22924,19))
    for stem,(parts,bones),step,count,faces,joints in animals:
        sea = stem in ("orca","hammerhead")
        reef = stem in ("manta-ray","hawksbill")
        air = stem in ("snowy-owl","flying-fox")
        legs = stem in ("stag-beetle","scorpion")
        coastal = stem in ("shore-crab","jumping-spider")
        motions(args.generated,stem,bones,"defend" if legs or coastal else "bank" if air else "dive" if sea or reef else "sniff")
        if coastal:
            crab = stem == "shore-crab"
            for t in (0,1.57079632679):
                lifted = [name for name,_,_ in bones if name.startswith("hip") and
                          abs(motion(crab,"walk",name,t)[1][2])>1]
                if len(lifted)!=4 or any((f"hip{i}_L" in lifted)==(f"hip{i}_R" in lifted) for i in range(4)):
                    raise ValueError(f"{stem}: invalid support pattern")
            part = "finger" if crab else "palp"
            left = motion(crab,"defend",part+"_L",3.14159)[1][1]
            right = motion(crab,"defend",part+"_R",3.14159)[1][1]
            if left < 10 or left != -right:
                raise ValueError(f"{stem}: invalid defence pose")
        if legs:
            pairs = 4 if stem=="scorpion" else 3
            for phase in (0,1.57079632679):
                lifted = [name for name,_,_ in bones if name.startswith("hip") and
                          abs(gait("walk",name,phase)[1][2])>1]
                if len(lifted)!=pairs or any((f"hip{i}_L" in lifted)==(f"hip{i}_R" in lifted)
                                             for i in range(pairs)):
                    raise ValueError(f"{stem}: invalid stance")
            part = "finger" if stem=="scorpion" else "jaw"
            turn = gait("defend",part+"_L",3.14159)[1][1]
            if turn<4 or turn!=-gait("defend",part+"_R",3.14159)[1][1]:
                raise ValueError(f"{stem}: invalid closing angle")
        if air:
            bat = stem=="flying-fox"
            left = flight(bat,"flap","wing_L",.25)[1][2]
            right = flight(bat,"flap","wing_R",.25)[1][2]
            tip = flight(bat,"flap","tip_L",.25)[1][2]
            if left < 10 or left != -right or tip >= 0:
                raise ValueError(f"{stem}: invalid wing symmetry or tip lag")
        if reef:
            ray = stem == "manta-ray"
            base = "wing" if ray else "flipper"
            left = stroke(ray,"swim",base+"_L",.5)[1][2]
            right = stroke(ray,"swim",base+"_R",.5)[1][2]
            tip = stroke(ray,"swim","tip_L",.5)[1][2]
            if left <= 0 or left != -right or tip >= 0 or stroke(ray,"dive","root",3.14)[0][1] > -.4:
                raise ValueError(f"{stem}: invalid fin stroke or dive")
        if sea:
            lateral = stem=="hammerhead"
            bend = swimming(lateral,"swim","caudal",0)[1]
            if abs(bend[int(lateral)])<10 or bend[int(not lateral)]!=0:
                raise ValueError(f"{stem}: wrong tail axis")
        points,indices = surface(parts,step)
        topology(points,indices,count)
        if len(indices)!=faces or len(bones)!=joints:
            raise ValueError(f"unexpected {stem} sample")
        glb(args.generated/f"{stem}-rigged.glb",faces,bones)
        print("PASS",stem,faces,"triangles",flush=True)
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
        motions(args.generated,stem,bones,"wave")
        for variant in ("textured","rigged"):
            glb(args.generated/f"{stem}-{variant}.glb",faces,bones if variant=="rigged" else None)
        print("PASS",stem,faces,"triangles",flush=True)


if __name__ == "__main__":
    main()
