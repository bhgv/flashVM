#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Source-generated SMD meshes and independent BVH clips (Y-up working coordinates).
Генерация SMD-сеток и отдельных BVH-клипов из исходников (рабочая ось Y вверх).
"""
import math
from pathlib import Path


# EN: Format decimal coordinates and weights consistently; avoid negative zero.
# RU: Одинаковая запись координат и весов без отрицательного нуля.
def number(value):
    return f"{value:.5f}".rstrip("0").rstrip(".") if abs(value) >= 0.000005 else "0"


# EN: SMD Z-up coordinates from the generator's Y-up triples.
# RU: Получить координаты SMD Z вверх из рабочих троек с Y вверх.
def xyz(point):
    return point[0], -point[2], point[1]


# EN: Component-wise difference of triples.
# RU: Покомпонентная разность троек.
def subtract(a, b):
    return tuple(x-y for x, y in zip(a, b))


# EN: Unit normal of an oriented triangle; degenerate faces use a safe normal.
# RU: Единичная нормаль ориентированного треугольника; запасная для вырожденных граней.
def normal(a, b, c):
    u, v = subtract(b, a), subtract(c, a)
    n = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
    length = math.sqrt(sum(x*x for x in n))
    return tuple(x/length for x in n) if length else (0, 1, 0)


# EN: Keep up to four largest positive influences. Integer quantization yields exactly
# 100000 units so the SMD reader never rejects harmless independent rounding.
# RU: Сохранить четыре наибольших положительных веса. Целое квантование даёт ровно
# 100000 единиц, устраняя отказ чтения SMD из-за независимого округления.
def weights(values):
    rows = sorted(((i, w) for i, w in values.items() if w > 0),
                  key=lambda row: (-row[1], row[0]))[:4]
    if not rows:
        return [(0, 100000)]
    total = sum(w for _, w in rows)
    result = [(i, int(w*100000/total)) for i, w in rows]
    result[0] = (result[0][0], result[0][1]+100000-sum(w for _, w in result))
    return [(i, w) for i, w in result if w]


# EN: Convert parent-relative bind offset of a Y-up skeleton node.
# RU: Получить локальное исходное смещение узла скелета Y вверх.
def offset(bones, index):
    _, parent, point = bones[index]
    return point if parent < 0 else subtract(point, bones[parent][2])


# EN: Write a standard Valve SMD reference mesh. Face entries contain corner indices,
# UV pairs, and a material name. Each vertex contains one or more weighted bones.
# RU: Записать эталонную сетку Valve SMD. Грани хранят индексы, UV и имя материала.
# Каждая вершина содержит одну или несколько взвешенных костей.
def write_smd(path, bones, points, links, faces):
    with path.open("w", encoding="ascii", newline="\n") as out:
        out.write("version 1\nnodes\n")
        for i, (name, parent, _) in enumerate(bones):
            out.write(f'{i} "{name}" {parent}\n')
        out.write("end\nskeleton\ntime 0\n")
        for i in range(len(bones)):
            out.write(f"{i} " + " ".join(map(number, xyz(offset(bones, i))))+" 0 0 0\n")
        out.write("end\ntriangles\n")
        # EN/RU: Reuse the text of spatial/weight data / повторное использование строк координат и весов.
        locations = [" ".join(map(number, xyz(point))) for point in points]
        tails = [str(len(row))+" "+" ".join(f"{i} {number(w/100000)}" for i, w in row)
                 for row in links]
        for indices, uv, material in faces:
            direction = " ".join(map(number, xyz(normal(*(points[i] for i in indices)))))
            out.write(material+"\n")
            for i, pair in zip(indices, uv):
                out.write(f"{links[i][0][0]} {locations[i]} {direction} " +
                          " ".join(map(number, pair))+" "+tails[i]+"\n")
        out.write("end\n")


# EN: Write a BVH hierarchy and samples. Callback returns XYZ translations and
# XYZ degree rotations for a node at phase; channel order is Z X Y.
# RU: Записать дерево и кадры BVH. Callback возвращает перенос XYZ и углы XYZ
# в градусах для узла при phase; порядок каналов Z X Y.
def write_bvh(path, bones, seconds, rate, callback):
    order = []
    lines = ["HIERARCHY"]

    # EN: Depth-first entry i at indentation d; remember BVH channel order.
    # RU: Вход i на глубине d; запомнить порядок каналов BVH.
    def node(i, d):
        order.append(i)
        name, parent, _ = bones[i]
        tab = "  "*d
        lines.append(tab+("ROOT " if parent < 0 else "JOINT ")+name)
        lines.append(tab+"{")
        lines.append(tab+"  OFFSET "+" ".join(map(number,offset(bones,i))))
        lines.append(tab+"  CHANNELS "+("6 Xposition Yposition Zposition " if parent < 0 else "3 ")+
                     "Zrotation Xrotation Yrotation")
        children = [j for j, b in enumerate(bones) if b[1] == i]
        if children:
            for j in children:
                node(j,d+1)
        else:
            lines.extend([tab+"  End Site",tab+"  {",tab+"    OFFSET 0 0.04 0",tab+"  }"])
        lines.append(tab+"}")

    node(0,0)
    count = int(round(seconds*rate))+1
    lines.extend(["MOTION", f"Frames: {count}", f"Frame Time: {1/rate:.9f}"])
    for f in range(count):
        phase = 2*math.pi*f/(count-1)
        row = []
        for i in order:
            p, angles = callback(bones[i][0],phase)
            if i == 0:
                row.extend(p)
            row.extend((angles[2], angles[0], angles[1]))
        lines.append(" ".join(map(number,row)))
    path.write_text("\n".join(lines)+"\n", encoding="ascii")


# EN: Write animation-only SMD 1, using the same bind offsets as the model.
# Samples are at the viewer's nominal 30Hz. Callback angles use Y-up degrees.
# RU: Записать SMD 1 только с движением и исходными смещениями модели.
# Частота 30 Гц; callback возвращает углы Y вверх в градусах.
def write_smd_motion(path, bones, seconds, callback):
    count = int(round(30*seconds))+1
    with path.open("w",encoding="ascii",newline="\n") as out:
        out.write("version 1\nnodes\n")
        for i,(name,parent,_) in enumerate(bones):
            out.write(f'{i} "{name}" {parent}\n')
        out.write("end\nskeleton\n")
        for f in range(count):
            out.write(f"time {f}\n")
            phase = 2*math.pi*f/(count-1)
            for i,(name,parent,_) in enumerate(bones):
                translation,angles = callback(name,phase)
                t = offset(bones,i)
                if parent < 0:
                    t = tuple(a+b for a,b in zip(t,translation))
                rot = tuple(math.radians(a) for a in xyz(angles))
                out.write(f"{i} "+" ".join(map(number,xyz(t)+rot))+"\n")
        out.write("end\n")


# EN: Human clips share the original 17 joint names. Return local rotations
# for a walk or arm wave and a small periodic root translation.
# RU: Человеческие клипы используют исходные 17 имён. Локальные углы ходьбы
# или взмаха, небольшой периодический перенос корня.
def human_pose(kind, name, phase):
    sine = math.sin(phase)
    side = -1 if name.endswith("_R") else 1
    angle = 0
    z = 0
    vertical = 0
    if kind == "walk":
        if name.startswith("thigh"):
            angle = 28*sine*side
        elif name.startswith("shin"):
            angle = -35*max(0,sine*side)
        elif name.startswith("upper_arm"):
            angle = -20*sine*side
        elif name.startswith("forearm"):
            angle = -9-7*sine*side
        vertical = .014*(1-math.cos(phase*2))
    elif kind == "wave":
        if name == "upper_arm_L":
            z = 25*(1-math.cos(phase))
        elif name == "forearm_L":
            z = 30*(1-math.cos(phase))+16*math.sin(phase*3)
        elif name == "hand_L":
            z = 16*math.sin(phase*3)
    return (0,vertical,0), (angle,0,z)


# EN: Generate two independent humanoid BVHs (25Hz, two seconds) for bones.
# RU: Создать два отдельных BVH человека (25 Гц, две секунды) для bones.
def human_clips(directory, prefix, bones):
    from acclaim import write_amc
    write_iqe(directory,prefix,bones,("walk","wave"),human_pose)
    write_x(directory,prefix,bones,("walk","wave"),human_pose)
    for kind in ("walk","wave"):
        write_bvh(directory/f"{prefix}-{kind}.bvh", bones, 2, 25,
                  lambda name, phase: human_pose(kind,name,phase))
        write_smd_motion(directory/f"{prefix}-{kind}.smd",bones,2,
                         lambda name,phase: human_pose(kind,name,phase))
        write_amc(directory/f"{prefix}-{kind}.amc",bones,2,
                  lambda name,phase: human_pose(kind,name,phase))
        write_md5anim(directory/f"{prefix}-{kind}.md5anim",bones,2,
                         lambda name,phase: human_pose(kind,name,phase))


# EN: Convert local SMD-compatible Euler rotations to the three stored
# quaternion components of MD5Anim, using the negative-W column convention.
# RU: Преобразовать локальные углы SMD в три компоненты кватерниона
# MD5Anim в соглашении векторов-столбцов с отрицательным W.
def md5_rotation(angles):
    half = [math.radians(v)*.5 for v in xyz(angles)]
    cx,cy,cz = map(math.cos,half)
    sx,sy,sz = map(math.sin,half)
    sign = -1 if cx*cy*cz+sx*sy*sz >= 0 else 1
    return tuple(sign*v for v in (sx*cy*cz-cx*sy*sz, cx*sy*cz+sx*cy*sz, cx*cy*sz-sx*sy*cz))


# EN: Write sparse 24 Hz MD5Anim 10. Bake only varying fields, preserving
# parent-local offsets and the original joint order of the reference SMD.
# RU: Записать MD5Anim 10 с частотой 24 Гц. Хранить только меняющиеся поля,
# сохраняя локальные смещения и порядок суставов исходной сетки SMD.
def write_md5anim(path,bones,seconds,callback):
    rate = 24
    count = int(round(seconds*rate))+1
    frames = []
    for frame in range(count):
        fields = []
        for i,(name,parent,_) in enumerate(bones):
            translation,angles = callback(name,2*math.pi*frame/(count-1))
            p = offset(bones,i)
            if parent < 0:
                p = tuple(a+b for a,b in zip(p,translation))
            fields.extend(map(number,xyz(p)+md5_rotation(angles)))
        frames.append(fields)
    animated = []
    hierarchy = []
    base = []
    for i,(name,parent,_) in enumerate(bones):
        start = len(animated)
        flags = 0
        for field in range(6):
            index = 6*i+field
            if any(row[index] != frames[0][index] for row in frames[1:]):
                flags |= 1 << field
                animated.append(index)
        hierarchy.append(f'  "{name}" {parent} {flags} {start if flags else 0}')
        components = frames[0][6*i:6*i+6]
        base.append("  ( "+" ".join(components[:3])+" ) ( "+" ".join(components[3:])+" )")
    lines = ["MD5Version 10",'commandline ""',f"numFrames {count}",f"numJoints {len(bones)}",
             f"frameRate {rate}",f"numAnimatedComponents {len(animated)}","hierarchy {",*hierarchy,
             "}","bounds {"]
    # EN/RU: All generated examples fit inside this box / Общие границы тестовых моделей.
    lines.extend(["  ( -8 -8 -8 ) ( 8 8 8 )"]*count)
    lines.extend(["}","baseframe {",*base,"}"])
    for f,row in enumerate(frames):
        lines.extend(["frame "+str(f)+" {","  "+" ".join(row[index] for index in animated),"}"])
    path.write_text("\n".join(lines)+"\n", encoding="ascii")


# EN: Write standalone clips and their two-animation IQE companion. Bones
# carry model-space positions. The callback provides local angles and root
# displacement for each kind at phase 0..2pi. Repeat the first key exactly.
# RU: Вывести отдельные движения и общий IQE с двумя клипами. Кости заданы
# в пространстве модели. Функция pose даёт углы и смещение корня для каждой
# фазы клипа от 0 до 2pi. Последний ключ совпадает с первым.
def write_iqe(directory,stem,bones,kinds,pose):
    header = ["# Inter-Quake Export"]
    for name,parent,_ in bones:
        header.append(f'joint "{name}" {parent}')
    all_tracks = list(header)
    rate = 24
    intervals = 2*rate
    for kind in kinds:
        track = [f'animation "{kind}"',f'framerate {rate}',"loop"]
        for frame in range(intervals+1):
            track.append("frame")
            phase = 2*math.pi*(frame%intervals)/intervals
            for i,(name,parent,_) in enumerate(bones):
                translation,angles = pose(kind,name,phase)
                position = offset(bones,i)
                if parent < 0:
                    position = tuple(a+b for a,b in zip(position,translation))
                q = md5_rotation(angles)
                w = -math.sqrt(max(0,1-sum(v*v for v in q)))
                track.append("pq "+" ".join(map(number,xyz(position)+q+(w,))))
        path = directory/f"{stem}-{kind}.iqe"
        path.write_text("\n".join(header+track)+"\n",encoding="ascii")
        all_tracks.extend(track)
    path = directory/f"{stem}-motions.iqe"
    path.write_text("\n".join(all_tracks)+"\n",encoding="ascii")


# EN: Bake the same local poses as IQE into DirectX row-vector transforms in
# model units, Y up. Export one track per joint and a two-set companion.
# RU: Запечь те же локальные позы, что в IQE, в матрицы DirectX для векторов-
# строк, Y вверх. Записать дорожку каждой кости и общий файл с двумя клипами.
def write_x(directory,stem,bones,kinds,pose):
    header = ["xof 0303txt 0032","AnimTicksPerSecond { 24; }"]
    all_sets = list(header)
    for kind in kinds:
        rows = [f"AnimationSet {kind} {{"]
        for i,(name,parent,_) in enumerate(bones):
            rows.extend([f"Animation {{ {{ {name} }}","AnimationKey { 3; 49;"])
            for frame in range(49):
                translation,angles = pose(kind,name,2*math.pi*(frame%48)/48)
                position = offset(bones,i)
                if parent < 0:
                    position = tuple(a+b for a,b in zip(position,translation))
                x,z,y = md5_rotation(angles)
                z = -z
                w = -math.sqrt(max(0,1-x*x-y*y-z*z))
                matrix = (1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),0,
                          2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x),0,
                          2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),0)+position+(1,)
                rows.append(f"{frame};16;"+",".join(map(number,matrix))+";;"+(";" if frame==48 else ","))
            rows.append("} }")
        rows.append("}")
        (directory/f"{stem}-{kind}.x").write_text("\n".join(header+rows)+"\n",encoding="ascii")
        all_sets.extend(rows)
    (directory/f"{stem}-motions.x").write_text("\n".join(all_sets)+"\n",encoding="ascii")
