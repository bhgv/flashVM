#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Prepare a redistributable textual, 17-joint adult model from pinned CC0 MakeHuman data.
Подготовить распространяемую текстовую модель взрослого человека с 17 костями из CC0 MakeHuman.
"""
import argparse
import json
from pathlib import Path
from collections import defaultdict

from rig_assets import weights

PIN = "a8bc2d54ff0ac92e78ff71431b1023eda42bf482"  # EN/RU: Asset revision / ревизия ресурсов.
UPSTREAM = {
    "pelvis":"spine05", "spine":"spine03", "neck":"neck01", "head":"head",
    **{f"{dest}_{side}":f"{src}.{side}" for side in ("L","R") for dest,src in
       (("upper_arm","upperarm01"),("forearm","lowerarm01"),("hand","wrist"),
        ("thigh","upperleg01"),("shin","lowerleg01"),("foot","foot"))}
}
GROUPS = {"body":0,"helper-hair":1,"helper-l-eye":2,"helper-r-eye":2}


# EN: Read OBJ positions, UVs and quads of body, hair helper and eyeballs only.
# RU: Читать координаты, UV и четырёхугольники только тела, волос и глаз OBJ.
def read_obj(path):
    vertices, uv, faces = [], [], []
    group = None
    for line in path.read_text().splitlines():
        a = line.split()
        if not a:
            continue
        if a[0] == "v":
            vertices.append(list(map(float,a[1:])))
        elif a[0] == "vt":
            uv.append([round(float(x),5) for x in a[1:3]])
        elif a[0] == "g":
            group = GROUPS.get(a[1])
        elif a[0] == "f" and group is not None:
            corners = [tuple(int(x)-1 for x in v.split("/")[:2]) for v in a[1:]]
            faces.append([group,corners])
    return vertices,uv,faces


# EN: Apply an authored adult female morph to the full mesh, including joint helpers.
# RU: Применить авторский морф взрослой женщины ко всей сетке, включая маркеры суставов.
def morph(vertices,path):
    for line in path.read_text().splitlines():
        a = line.split()
        if len(a) == 4 and a[0].isdigit():
            p = vertices[int(a[0])]
            for i in range(3):
                p[i] += float(a[i+1])


# EN: Compact data into deterministic, separately inspectable text chunks.
# RU: Разделить данные на детерминированные, читаемые по отдельности текстовые части.
def chunks(directory,stem,items):
    for i in range(0,len(items),3000):
        with (directory/f"{stem}-{i//3000:02d}.jsonl").open("w",encoding="ascii",newline="\n") as out:
            for row in items[i:i+3000]:
                out.write(json.dumps(row,separators=(",",":"))+"\n")


# EN: Build a compact canonical body asset. Preserve mesh topology/UVs and aggregate
# upstream facial/finger/twist weights into the closest of the viewer's 17 named bones.
# RU: Создать компактный ресурс тела. Сохранить топологию и UV, объединить веса
# лицевых костей, пальцев и twist-костей к ближайшей из 17 именованных костей.
def convert(source,directory):
    data = source/"makehuman/data"
    points,uv,faces = read_obj(data/"3dobjs/base.obj")
    morph(points,data/"targets/macrodetails/caucasian-female-young.target")
    skeleton = json.loads((data/"rigs/default.mhskel").read_text())
    source_bones = skeleton["bones"]
    positions = skeleton["joints"]
    source_links = json.loads((data/"rigs/default_weights.mhw").read_text())["weights"]
    names = ["root","pelvis","spine","neck","head","upper_arm_L","forearm_L","hand_L",
             "upper_arm_R","forearm_R","hand_R","thigh_L","shin_L","foot_L","thigh_R","shin_R","foot_R"]
    parents = [-1,0,1,2,3,2,5,6,2,8,9,1,11,12,1,14,15]
    selected = sorted({v for _,corners in faces for v,_ in corners})
    ground = min(points[i][1] for i in selected)
    origin = (0,ground,0)

    # EN: Convert dm-like source coordinates to meters above the ground.
    # RU: Перевести примерно дециметровые исходные координаты в метры над землёй.
    def point(p):
        return [round((p[i]-origin[i])*.1,5) for i in range(3)]

    bones = []
    for name,parent in zip(names,parents):
        if name == "root":
            p = origin
        else:
            head = positions[source_bones[UPSTREAM[name]]["head"]]
            p = [sum(points[i][j] for i in head)/len(head) for j in range(3)]
        bones.append([name,parent,point(p)])
    canonical = {v:names.index(k) for k,v in UPSTREAM.items()}
    canonical.update({"root":1,"pelvis.L":1,"pelvis.R":1,"spine04":2,
                      "clavicle.L":2,"clavicle.R":2,"shoulder01.L":5,"shoulder01.R":8})
    influences = defaultdict(lambda:defaultdict(float))
    for name,rows in source_links.items():
        bone = name
        while bone not in canonical:
            bone = source_bones[bone]["parent"]
            if bone is None:
                bone = "root"
        dest = canonical[bone]
        for vertex,w in rows:
            influences[vertex][dest] += w
    # EN/RU: Hair and eyes move with the head / волосы и глаза следуют за головой.
    head_vertices = {v for group,corners in faces if group for v,_ in corners}
    used_uv = sorted({t for _,corners in faces for _,t in corners})
    reindex = {v:i for i,v in enumerate(selected)}
    texindex = {t:i for i,t in enumerate(used_uv)}
    directory.mkdir(parents=True,exist_ok=True)
    (directory/"skeleton.json").write_text(json.dumps(bones,indent=2)+"\n")
    chunks(directory,"vertex",[[point(points[i]),weights({4:1} if i in head_vertices else influences[i])]
                               for i in selected])
    chunks(directory,"uv",[uv[i] for i in used_uv])
    chunks(directory,"face",[[group,[[reindex[v],texindex[t]] for v,t in corners]]
                             for group,corners in faces])
    (directory/"LICENSE.txt").write_text((source/"LICENSE.ASSETS.md").read_text(),encoding="utf-8")
    print("MakeHuman source",len(selected),"vertices",len(faces),"faces")


# EN: Command line extraction for an audited local upstream checkout.
# RU: Извлечение из проверенной локальной копии upstream.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("makehuman",type=Path)
    parser.add_argument("output",type=Path)
    args = parser.parse_args()
    import subprocess
    sha = subprocess.check_output(["git","-C",args.makehuman,"rev-parse","HEAD"],text=True).strip()
    if sha != PIN:
        parser.error(f"expected audited MakeHuman revision {PIN}")
    convert(args.makehuman,args.output)


if __name__ == "__main__":
    main()
