#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Portable PNG atlas and glTF 2.0 binary export; no external Python image package.
Переносимый PNG-атлас и экспорт glTF 2.0 без внешнего пакета изображений Python.
"""
import base64
import json
import math
import struct
import zlib

from rig_assets import normal, offset


# EN: PNG chunk with length, tag and CRC as required by the PNG stream.
# RU: Блок PNG с длиной, тегом и CRC по формату PNG.
def chunk(tag,data):
    return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)


# EN: Bake the authored per-face colors into a 1536x512 RGB texture atlas.
# UV triangle rasterization uses clamped sample centers; no platform codec needed.
# RU: Запечь авторские цвета граней в RGB-атлас 1536x512. Растеризация UV
# использует центры пикселей с ограничением; платформенный кодек не нужен.
def bake_texture(triangles,colors):
    w,h = 1536,512
    pixels = bytearray(bytes((113,87,76))*w*h)
    for (_,uv,_),color in zip(triangles,colors):
        a,b,c = [(x*w,y*h) for x,y in uv]
        area = (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
        if abs(area)<1e-8:
            continue
        rgb = bytes(color)
        for y in range(max(0,math.floor(min(a[1],b[1],c[1]))),
                       min(h,math.ceil(max(a[1],b[1],c[1])))):
            for x in range(max(0,math.floor(min(a[0],b[0],c[0]))),
                           min(w,math.ceil(max(a[0],b[0],c[0])))):
                u = ((x+.5-a[0])*(c[1]-a[1])-(y+.5-a[1])*(c[0]-a[0]))/area
                v = ((b[0]-a[0])*(y+.5-a[1])-(b[1]-a[1])*(x+.5-a[0]))/area
                if u>=-.015 and v>=-.015 and u+v<=1.015:
                    index = (y*w+x)*3
                    pixels[index:index+3] = rgb
    scan = b"".join(b"\0"+pixels[i:i+w*3] for i in range(0,len(pixels),w*3))
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+
            chunk(b"IDAT",zlib.compress(scan,9))+chunk(b"IEND",b""))


# EN: Convert local Y-up rotations in BVH channel order Z, X, Y to XYZW.
# RU: Преобразовать локальные повороты Y вверх в порядке BVH Z, X, Y в XYZW.
def rotation(angles):
    half = [math.radians(v)*.5 for v in angles]
    cx,cy,cz = map(math.cos,half)
    sx,sy,sz = map(math.sin,half)
    return (cz*sx*cy-sz*cx*sy,cz*cx*sy+sz*sx*cy,
            sz*cx*cy+cz*sx*sy,cz*cx*cy-sz*sx*sy)


# EN: Compute central differences per second at 24 Hz, wrapping past the
# repeated endpoint. Discard the unused outer tangents. Match loop slopes.
# RU: Взять центральную разность в секунду при 24 Гц с переходом через
# повторный ключ. Обнулить внешние касательные, уравнять наклоны на стыке.
def hermite(rows):
    end = len(rows)-1
    zero = (0,)*len(rows[0])
    result = []
    for i,value in enumerate(rows):
        before,after = rows[(i-1)%end],rows[(i+1)%end]
        slope = tuple(12*(b-a) for a,b in zip(before,after))
        result.extend((slope if i else zero,value,slope if i<end else zero))
    return result


# EN: Emit only animated paths, preserving a nonidentity constant track.
# Time is in seconds with the first sample repeated at the loop seam.
# RU: Записать изменяемые дорожки и постоянные отличия от исходной позы.
# Время в секундах с повтором начальной позы в конце цикла.
def animation(bones,accessor,kind,pose,cubic=False):
    times = accessor([(i/24,) for i in range(49)],"f",5126,"SCALAR",bounds=True)
    samplers,channels = [],[]
    for i,(name,_,_) in enumerate(bones):
        samples = [pose(kind,name,2*math.pi*(j%48)/48) for j in range(49)]
        origin = offset(bones,i)
        paths = [("rotation",[rotation(angles) for _,angles in samples],(0,0,0,1))]
        if i==0:
            positions = [tuple(a+b for a,b in zip(origin,p)) for p,_ in samples]
            paths.append(("translation",positions,tuple(origin)))
        for path,rows,default in paths:
            if all(row==default for row in rows):
                continue
            n = len(default)
            if cubic:
                rows = hermite(rows)
            values = accessor(rows,str(n)+"f",5126,"VEC"+str(n))
            channels.append({"sampler":len(samplers),"target":{"node":i+1,"path":path}})
            samplers.append({"input":times,"output":values,"interpolation":"CUBICSPLINE" if cubic else "LINEAR"})
    return {"name":kind,"channels":channels,"samplers":samplers}


# EN: Serialize a GLB with indexed positions, normals, texture coordinates and embedded
# PNG. When rigged, include normalized weights, joint nodes and inverse bind matrices.
# RU: Записать GLB с индексами, координатами, нормалями, UV и встроенным PNG.
# В варианте rigged включить нормированные веса, узлы костей и обратные bind-матрицы.
def write_glb(path,bones,points,links,triangles,texture,rigged,clips=()):
    # EN/RU: Smooth normals share underlying vertex indices / гладкие нормали общие для вершин.
    normals = [[0.,0.,0.] for _ in points]
    for ids,_,_ in triangles:
        n = normal(*(points[i] for i in ids))
        for i in ids:
            for j in range(3):
                normals[i][j] += n[j]
    for i,n in enumerate(normals):
        length = math.sqrt(sum(x*x for x in n)) or 1
        normals[i] = tuple(x/length for x in n)
    lookup, positions, ns, uvs, joints, values, elements = {},[],[],[],[],[],[]
    for ids,uv,_ in triangles:
        for i,(u,v) in zip(ids,uv):
            key = (i,u,v)
            if key not in lookup:
                lookup[key] = len(positions)
                positions.append(points[i])
                ns.append(normals[i])
                uvs.append((u,v))
                row = [*links[i],*((0,0) for _ in range(4-len(links[i])))]
                joints.append(tuple(k for k,_ in row))
                values.append(tuple(w/100000 for _,w in row))
            elements.append(lookup[key])
    data = bytearray()
    views,accessors = [],[]

    # EN: Append 4-byte aligned view of payload; return its index.
    # RU: Добавить выровненный на 4 байта вид payload; вернуть индекс.
    def view(payload,target=None):
        data.extend(b"\0"*(-len(data)%4))
        item = {"buffer":0,"byteOffset":len(data),"byteLength":len(payload)}
        if target:
            item["target"] = target
        index = len(views)
        views.append(item)
        data.extend(payload)
        return index

    # EN: Serialize rows of homogeneous numeric data with a glTF accessor.
    # RU: Записать однородные числовые записи и аксессор glTF.
    def accessor(rows,fmt,component,kind,target=None,bounds=False):
        payload = b"".join(struct.pack("<"+fmt,*row) for row in rows)
        index = len(accessors)
        item = {"bufferView":view(payload,target),"componentType":component,"count":len(rows),"type":kind}
        if bounds:
            item["min"] = [min(row[i] for row in rows) for i in range(len(rows[0]))]
            item["max"] = [max(row[i] for row in rows) for i in range(len(rows[0]))]
        accessors.append(item)
        return index

    attributes = {"POSITION":accessor(positions,"3f",5126,"VEC3",34962,True),
                  "NORMAL":accessor(ns,"3f",5126,"VEC3",34962),
                  "TEXCOORD_0":accessor(uvs,"2f",5126,"VEC2",34962)}
    indices = accessor([(i,) for i in elements],"I",5125,"SCALAR",34963)
    image = view(texture)
    nodes = [{"mesh":0}]
    scene = {"asset":{"version":"2.0","generator":"FlashVM source model generator"},
             "bufferViews":views,"accessors":accessors,
             "images":[{"bufferView":image,"mimeType":"image/png"}],
             "textures":[{"source":0}],"materials":[{"pbrMetallicRoughness":{
                 "baseColorTexture":{"index":0},"metallicFactor":0,"roughnessFactor":.85}}],
             "meshes":[{"primitives":[{"attributes":attributes,"indices":indices,"material":0}]}],
             "nodes":nodes, "scenes":[{"nodes":[0]}],"scene":0}
    if rigged:
        attributes["JOINTS_0"] = accessor(joints,"4B",5121,"VEC4",34962)
        attributes["WEIGHTS_0"] = accessor(values,"4f",5126,"VEC4",34962)
        for i,(name,_,p) in enumerate(bones):
            node = {"name":name,"translation":offset(bones,i)}
            children = [j+1 for j,b in enumerate(bones) if b[1]==i]
            if children:
                node["children"] = children
            nodes.append(node)
        inv = [(1,0,0,0,0,1,0,0,0,0,1,0,-p[0],-p[1],-p[2],1) for _,_,p in bones]
        scene["skins"] = [{"joints":list(range(1,len(nodes))),"skeleton":1,
                           "inverseBindMatrices":accessor(inv,"16f",5126,"MAT4")}]
        nodes[0]["skin"] = 0
        scene["scenes"][0]["nodes"].append(1)
        if clips:
            scene["animations"] = [animation(bones,accessor,*clip) for clip in clips]
    data.extend(b"\0"*(-len(data)%4))
    scene["buffers"] = [{"byteLength":len(data)}]
    text = json.dumps(scene,separators=(",",":")).encode("ascii")
    text += b" "*(-len(text)%4)
    path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(text)+len(data),len(text),b"JSON")+
                     text+struct.pack("<I4s",len(data),b"BIN\0")+data)
    if rigged:
        # EN: Keep the same skin, atlas and motion accessors in one portable JSON document.
        # RU: Сохранить ту же сетку, атлас и каналы движения в едином документе JSON.
        scene["buffers"][0]["uri"] = "data:application/octet-stream;base64,"+base64.b64encode(data).decode("ascii")
        path.with_suffix(".gltf").write_text(json.dumps(scene,separators=(",",":")),encoding="ascii")


# EN: Store each coat color at the center of a PNG texel. Keep a single UV
# per color so only material seams duplicate weighted vertices.
# RU: Цвет шерсти хранится в центре текселя PNG. Одна UV на цвет позволяет
# разделять взвешенные вершины только на границах материалов.
def write_coat_glb(path,bones,points,links,faces,clips):
    palette = sorted({material for _,_,material in faces})
    width = len(palette)
    colors = b"".join(int(material[4:]).to_bytes(3,"big") for material in palette)
    texture = (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",width,1,8,2,0,0,0))+
               chunk(b"IDAT",zlib.compress(b"\0"+colors,9))+chunk(b"IEND",b""))
    uv = {name:[((i+.5)/width,.5)]*3 for i,name in enumerate(palette)}
    triangles = [(ids,uv[material],material) for ids,_,material in faces]
    write_glb(path,bones,points,links,triangles,texture,True,clips)
