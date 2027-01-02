#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Detailed adult female benchmark from CC0 MakeHuman mesh, with original clothing colors.
Детальная тестовая взрослая женская модель из CC0 MakeHuman с авторской раскраской одежды.
"""
import json
import math
from model_layout import make_folder
from pathlib import Path

from rig_assets import weights, write_smd, human_clips, human_pose

HERE = Path(__file__).resolve().parent


# EN: Read deterministic JSONL chunks in numeric filename order.
# RU: Читать детерминированные части JSONL по порядку номера.
def read_chunks(stem):
    path = HERE/"human-source"
    return [json.loads(line) for part in sorted(path.glob(stem+"-*.jsonl"))
            for line in part.read_text().splitlines()]


# EN: Color an original blue/olive outfit, hair, eyes and exposed skin in model space.
# The continuous mesh remains the underlying body; clothes are a painted test outfit.
# RU: Раскрасить авторскую сине-оливковую одежду, волосы, глаза и открытую кожу.
# Тело остаётся цельной сеткой; одежда нанесена на поверхность для теста.
def color(p,group,bones):
    x,y,z = p
    if group == 1:
        shine = .5+.5*math.sin(48*x+5*math.sin(y*24))
        return (int(39+17*shine),int(26+10*shine),int(24+8*shine))
    if group == 2:
        # EN/RU: Eyeball base; iris from distance to visible front pole / радужка глаз.
        side = 1 if x >= 0 else -1
        if abs(x-side*.03) < .009 and z > .11:
            return (65,88,78)
        return (239,237,229)
    hip = bones[1][2][1]
    neck = bones[3][2][1]
    wrist = bones[7][2][0]
    if y < .16:
        return (49,45,46)
    if y < hip+.065 and abs(x) < .32:
        weave = int(5*math.sin(80*y+22*x))
        return (58+weave,67+weave,72+weave)
    if y < neck+.015 and (abs(x) < wrist-.025):
        # EN/RU: Full coverage through shoulders and long sleeves / закрытый корпус, рукава.
        shade = 4 if math.sin(y*74+z*13)>0 else 0
        if abs(y-hip-.065) < .016:
            return (43,42,44)
        if abs(x) < .15 and z > .04 and math.sin(x*64)*math.cos(y*46) > .84:
            return (183,168,113)
        return (69+shade,91+shade,80+shade)
    # EN/RU: Face/hand coloring / цвет лица и кистей.
    return (218,169,147)


# EN: Split a triangle into four with shared midpoint vertices and blended weights.
# UVs are interpolated on each face independently so seams stay in the texture map.
# RU: Разделить треугольник на четыре с общими средними точками и весами.
# UV интерполируются отдельно для каждой грани, сохраняя швы текстуры.
def subdivide(points,links,triangles):
    centers = {}
    output = []

    # EN: Shared edge midpoint and normalized four-weight blend.
    # RU: Общая середина ребра и нормированная смесь четырёх весов.
    def midpoint(a,b):
        key = tuple(sorted((a,b)))
        if key not in centers:
            centers[key] = len(points)
            points.append(tuple((x+y)*.5 for x,y in zip(points[a],points[b])))
            values = {}
            for i,w in links[a]+links[b]:
                values[i] = values.get(i,0)+w
            links.append(weights(values))
        return centers[key]

    for (a,b,c),(ua,ub,uc),group in triangles:
        ab,bc,ca = midpoint(a,b),midpoint(b,c),midpoint(c,a)
        uab,ubc,uca = ([(x+y)*.5 for x,y in zip(u,v)] for u,v in
                       ((ua,ub),(ub,uc),(uc,ua)))
        output.extend([((a,ab,ca),(ua,uab,uca),group),((ab,b,bc),(uab,ub,ubc),group),
                       ((ca,bc,c),(uca,ubc,uc),group),((ab,bc,ca),(uab,ubc,uca),group)])
    return output


# EN: Materialize topology, preserving original UV seams. Group-specific atlas bands
# allow the face, hair and eye helpers to have distinct texture pixels.
# RU: Подготовить топологию, сохранив исходные UV-швы. Раздельные полосы атласа
# позволяют лицу, волосам и глазам иметь различные пиксели.
def load(high=False):
    bones = json.loads((HERE/"human-source/skeleton.json").read_text())
    points,links = map(list,zip(*read_chunks("vertex")))
    tex = read_chunks("uv")
    triangles = []
    for group,corners in read_chunks("face"):
        for i in range(1,len(corners)-1):
            ids = (corners[0],corners[i],corners[i+1])
            triangles.append((tuple(v for v,_ in ids),
                              tuple(((tex[t][0]+group)/3,1-tex[t][1]) for _,t in ids),group))
    if high:
        triangles = subdivide(points,links,triangles)
    return bones,points,links,triangles


# EN: Generate animated SMD, standard GLB (static texture or rigged asset) and motion clips.
# RU: Создать анимируемый SMD, стандартный GLB (статический с текстурой или риг)
# и отдельные движения.
def generate(directory,high=False):
    from human_glb import write_glb, bake_texture
    bones,points,links,triangles = load(high)
    stem = "woman-high" if high else "woman-detailed"
    directory = make_folder(directory,stem)
    faces = []
    colors = []
    for ids,uv,group in triangles:
        p = tuple(sum(points[i][j] for i in ids)/3 for j in range(3))
        rgb = color(p,group,bones)
        colors.append(rgb)
        faces.append((ids,[(u,1-v) for u,v in uv],"rgb_"+str((rgb[0]<<16)|(rgb[1]<<8)|rgb[2])))
    write_smd(directory/(stem+".smd"),bones,points,links,faces)
    texture = bake_texture(triangles,colors)
    (directory/(stem+"-atlas.png")).write_bytes(texture)
    write_glb(directory/(stem+"-textured.glb"),bones,points,links,triangles,texture,False)
    write_glb(directory/(stem+"-rigged.glb"),bones,points,links,triangles,texture,True,
              [("walk",human_pose),("wave",human_pose)])
    human_clips(directory,stem,bones)
    print(stem,len(points),"vertices",len(triangles),"triangles",len(bones),"bones",flush=True)
