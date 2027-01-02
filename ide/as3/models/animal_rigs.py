#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original continuous implicit cow, hound and Vietnamese pot-bellied pig meshes.
Авторские цельные неявные сетки коровы, бассета и вьетнамской вислобрюхой свиньи.
"""
from model_layout import make_folder
import math
from itertools import product
from acclaim import write_amc
from human_glb import write_coat_glb
from rig_assets import weights, write_x, write_iqe, write_smd, write_bvh, write_smd_motion, write_md5anim, subtract, normal


# EN/RU: Cube corners and a consistent six-tetrahedron partition / Углы куба и разбиение.
BLEND = .065  # EN/RU: Limb blend radius / Радиус сглаживания соединений.
CORNERS = tuple(product((0,1), repeat=3))
TETS = ((0,1,3,7),(0,3,2,7),(0,2,6,7),(0,6,4,7),(0,4,5,7),(0,5,1,7))


# EN: Smooth minimum of signed distances a and b. Blend radius k joins limbs to body.
# RU: Сглаженный минимум расстояний a и b; радиус k соединяет конечности с туловищем.
def union(a, b, k=BLEND):
    h = max(0, k-abs(a-b))/k
    return min(a,b)-h*h*k*.25


# EN: Cache normalized squared coordinates separately on each axis. A column
# combines x and y once. The original component order matters for smooth union.
# RU: Кэшировать квадраты нормированных координат отдельно по каждой оси.
# В столбце сложить X и Y один раз. Сохранить порядок сглаживания деталей.
def grid_axes(parts,lo,size,step):
    return [([[((lo[i]+j*step-center[i])/radii[i])**2 for j in range(size[i]+1)]
              for i in range(3)],min(radii)) for center,radii in parts]


# EN: Evaluate a column at height z. Outside the blend radius the smooth
# minimum is exactly the smaller value, with no interpolation needed.
# RU: Вычислить поле столбца на высоте z. Вне радиуса сглаживания результат
# точно совпадает с меньшим значением, интерполяция не требуется.
def field(column,z):
    result = 5.0
    for xy,heights,radius in column:
        d = (math.sqrt(xy+heights[z])-1)*radius
        if d-result >= BLEND:
            continue
        result = d if result-d >= BLEND else union(result,d)
    return result


# EN: Build one indexed watertight isosurface. Adjacent tetrahedra reuse intersections
# on the same lattice edge. Orient faces from inside to outside.
# RU: Построить индексированную замкнутую изоповерхность. Соседние тетраэдры
# используют общее пересечение ребра. Ориентировать грани изнутри наружу.
def surface(parts, step):
    lo = [min(c[i]-r[i] for c,r in parts)-step*3 for i in range(3)]
    hi = [max(c[i]+r[i] for c,r in parts)+step*3 for i in range(3)]
    size = [math.ceil((hi[i]-lo[i])/step) for i in range(3)]
    axes = grid_axes(parts,lo,size,step)
    columns = {}
    nodes = {}
    points, faces, edges = [], [], {}

    # EN: Grid point and lazy distance cache for integer node key.
    # RU: Координаты узла и ленивый кэш расстояния для целого ключа.
    def sample(key):
        if key not in nodes:
            p = tuple(lo[i]+key[i]*step for i in range(3))
            x,y,z = key
            if (x,y) not in columns:
                columns[x,y] = [(a[0][x]+a[1][y],a[2],r) for a,r in axes]
            nodes[key] = (p,field(columns[x,y],z))
        return nodes[key]

    # EN: Return shared edge vertex index between opposite signs at a,b.
    # RU: Вернуть общий индекс вершины ребра с разными знаками в a,b.
    def vertex(a,b):
        key = tuple(sorted((a,b)))
        if key not in edges:
            pa,da = sample(a)
            pb,db = sample(b)
            t = da/(da-db)
            edges[key] = len(points)
            points.append(tuple(x+t*(y-x) for x,y in zip(pa,pb)))
        return edges[key]

    # EN: Add outward oriented triangle and reject zero-area intersections.
    # RU: Добавить ориентированный наружу треугольник, исключив нулевую площадь.
    def triangle(ids, direction):
        a,b,c = (points[i] for i in ids)
        n = normal(a,b,c)
        if sum(x*y for x,y in zip(n,direction)) < 0:
            ids = (ids[0],ids[2],ids[1])
        if len(set(ids)) == 3:
            faces.append(ids)

    for x,y,z in product(*(range(n) for n in size)):
        if y == 0 and z == 0:
            columns.clear()
        keys = [(x+dx,y+dy,z+dz) for dx,dy,dz in CORNERS]
        inside = [sample(k)[1] < 0 for k in keys]
        if all(inside) or not any(inside):
            continue
        for tet in TETS:
            neg = [keys[i] for i in tet if inside[i]]
            pos = [keys[i] for i in tet if not inside[i]]
            if not neg or not pos:
                continue
            direction = subtract(sample(pos[0])[0], sample(neg[0])[0])
            if len(neg) == 1 or len(pos) == 1:
                lone, other = (neg,pos) if len(neg)==1 else (pos,neg)
                triangle(tuple(vertex(lone[0],b) for b in other),direction)
            else:
                a,b,c,d = (vertex(neg[0],pos[0]),vertex(neg[0],pos[1]),
                           vertex(neg[1],pos[1]),vertex(neg[1],pos[0]))
                triangle((a,b,c),direction)
                triangle((a,c,d),direction)
    return points,faces


# EN: Shape and joint locations in animal coordinates (head points toward +Z).
# The pot-bellied pig has pronounced low abdomen, short legs, jowls and upturned snout.
# RU: Форма и суставы животного (голова смотрит вдоль +Z). У вислобрюхой свиньи
# низкий объёмный живот, короткие ноги, щёки и приподнятый пятачок.
def anatomy(pig):
    if pig:
        parts = [((0,.63,0),(.40,.43,.70)),((0,.38,-.04),(.38,.34,.57)),
                 ((0,.68,.57),(.31,.30,.31)),((0,.62,.86),(.28,.29,.35)),
                 ((0,.57,1.12),(.23,.18,.28)),((0,.60,1.31),(.20,.15,.13)),
                 ((0,.70,-.72),(.09,.10,.18)),((.05,.78,-.84),(.09,.09,.13))]
        height, fore, hind, width = .55,.45,-.49,.24
        head, jaw, tail = (0,.67,.64),(0,.57,1.09),(0,.68,-.68)
        leg_top, leg_mid = .54,.25
        for side in (-1,1):
            parts.extend([((side*.22,.91,.89),(.12,.22,.11)),((side*.29,.94,.87),(.105,.17,.10))])
    else:
        parts = [((0,1.12,0),(.40,.45,.82)),((0,1.10,-.58),(.38,.40,.32)),
                 ((0,1.31,.61),(.25,.43,.32)),((0,1.52,.88),(.28,.31,.32)),
                 ((0,1.44,1.12),(.22,.20,.28)),((0,1.37,1.32),(.28,.17,.16)),
                 ((0,.83,-.47),(.23,.17,.21)),((0,1.27,-.88),(.09,.10,.20)),
                 ((0,1.10,-1.03),(.065,.24,.065)),((0,.82,-1.03),(.08,.15,.08))]
        height, fore, hind, width = 1.1,.55,-.58,.27
        head,jaw,tail = (0,1.42,.74),(0,1.37,1.13),(0,1.27,-.76)
        leg_top, leg_mid = .95,.48
        for side in (-1,1):
            parts.extend([((side*.30,1.65,.91),(.20,.075,.13)),
                          ((side*.18,1.78,.78),(.074,.21,.07))])
    bones = [("root",-1,(0,height,0)),("spine",0,(0,height,.18)),
             ("neck",1,(0,head[1],head[2]-.19)),("head",2,head),
             ("jaw",3,jaw),("tail",0,tail)]
    for sign, side in ((1,"L"),(-1,"R")):
        for name,z in (("front",fore),("hind",hind)):
            x = sign*width
            parent = 1 if name == "front" else 0
            index = len(bones)
            bones.extend([(name+"_upper_"+side,parent,(x,leg_top,z)),
                          (name+"_lower_"+side,index,(x,leg_mid,z)),
                          (name+"_foot_"+side,index+1,(x,.095,z+.025))])
            parts.extend([((x,(leg_top+leg_mid)*.5,z),(.14,.28 if pig else .35,.15)),
                          ((x,(leg_mid+.10)*.5,z),(.10,.19 if pig else .29,.10)),
                          ((x,.10,z+.035),(.13,.105,.15))])
    return parts,bones


# EN: Long-backed basset with low chest, independently swinging pendulous ears,
# a long muzzle and upturned tail. The two ear joints follow the head.
# RU: Вытянутый бассет с низкой грудью, подвижными висячими ушами, длинной
# мордой и поднятым хвостом. Два сустава ушей подчинены голове.
def hound():
    parts = [((0,.55,-.06),(.29,.30,.78)),((0,.52,.45),(.29,.35,.37)),
             ((0,.53,-.57),(.28,.29,.31)),((0,.76,.58),(.23,.36,.25)),
             ((0,.96,.78),(.255,.27,.29)),((0,.88,1.02),(.20,.17,.27)),
             ((0,.85,1.20),(.16,.135,.17)),((0,.91,1.335),(.115,.082,.08)),
             ((0,.68,-.83),(.07,.08,.17)),((0,.78,-.97),(.065,.15,.075)),
             ((0,.94,-1.015),(.055,.105,.055))]
    bones = [("root",-1,(0,.57,-.2)),("spine",0,(0,.58,.25)),
             ("neck",1,(0,.69,.52)),("head",2,(0,.90,.70)),
             ("jaw",3,(0,.81,.94)),("tail",0,(0,.65,-.72))]
    for sign,side in ((1,"L"),(-1,"R")):
        for name,z in (("front",.51),("hind",-.57)):
            x = sign*.19
            index = len(bones)
            bones.extend([(name+"_upper_"+side,1 if name=="front" else 0,(x,.48,z)),
                          (name+"_lower_"+side,index,(x,.25,z-.035)),
                          (name+"_foot_"+side,index+1,(x,.08,z+.02))])
            parts.extend([((x,.37,z),(.125,.218,.14)),((x,.185,z),(.09,.15,.10)),
                          ((x,.077,z+.062),(.113,.079,.164))])
    for sign,side in ((1,"L"),(-1,"R")):
        bones.append(("ear_"+side,3,(sign*.212,1.026,.755)))
        parts.extend([((sign*.245,.973,.745),(.102,.183,.16)),
                      ((sign*.312,.741,.753),(.089,.236,.153)),
                      ((sign*.33,.564,.756),(.085,.132,.124))])
    return parts,bones


# EN: Tricolor blanket, white stockings and blaze, brown ears and dark nose.
# RU: Трёхцветная спина, белые лапы и проточина, рыжие уши и тёмный нос.
def hound_coat(p):
    x,y,z = p
    if (z>1.297 and y>.86) or (.94<z<1.035 and 1.005<y<1.073 and .109<abs(x)<.203):
        return 0x251d1e
    if abs(x)>.235 and .59<z<.93 and y>.41:
        return 0x69311f
    if y<.19 or (z>.92 and (abs(x)<.061 or y<.96)) or (z<-.91 and y>.95):
        return 0xfff1d8
    if -.69<z<.28 and y>.49+.052*math.cos(10*z):
        return 0x2d2726
    if .28<z<.54 or (z>.6 and y<.64):
        return 0xf6e4c4
    return 0xb9642e


# EN: Distance from vertex to a rig segment. Used for blended joint influence,
# with a small floor to avoid singularities.
# RU: Расстояние от вершины до звена рига; с нижним пределом для гладких весов.
def distance(p,a,b):
    v, w = subtract(b,a), subtract(p,a)
    length = sum(x*x for x in v)
    t = min(1,max(0,sum(x*y for x,y in zip(v,w))/length)) if length else 0
    return math.sqrt(sum((w[i]-v[i]*t)**2 for i in range(3)))+.025


# EN: Assign anatomical color, including pig black coat or cow patches and hooves.
# RU: Назначить анатомический цвет, включая чёрную шкуру свиньи или пятна коровы и копыта.
def coat(p,pig):
    x,y,z = p
    if y < .13:
        return 0x343238
    if pig:
        if z > 1.27:
            return 0x98908c
        if z > .89 and .72 < y < .82 and abs(x) > .21:
            return 0x171217
        return 0x49434a if math.sin(z*12+x*9)*math.cos(y*13) > .15 else 0x59525b
    if z > 1.22:
        return 0xca9994
    if y > 1.79:
        return 0xd8c49f
    if z > .96 and 1.55 < y < 1.61 and abs(x) > .18:
        return 0x252229
    if math.sin(5*x+3*z+2*y)+math.cos(9*z-2*y) > .45:
        return 0x2d292b
    return 0xf2e5d8


# EN: A walk/trot diagonal cycle or a head-down idle loop, returned as BVH channels.
# RU: Диагональный цикл ходьбы/рыси либо опускание головы; каналы BVH.
def animal_pose(kind,name,phase):
    s = math.sin(phase)
    side = -1 if name.endswith("_R") else 1
    if name.startswith("hind"):
        side = -side
    angle, yaw = 0,0
    if kind == "walk":
        if "_upper_" in name:
            angle = 23*s*side
        elif "_lower_" in name:
            angle = -26*max(0,side*s)
    elif kind == "sniff":
        if name == "neck":
            angle = 12*(1-math.cos(phase))
        elif name == "head":
            angle = 10*(1-math.cos(phase))
        elif name == "tail":
            yaw = 22*math.sin(phase*3)
    if name.startswith("ear_"):
        angle = 13*math.sin(phase*2-.45) if kind=="walk" else -14*(1-math.cos(phase))
        yaw = 5*side*math.sin(phase*2)
    return (0,0,0),(angle,yaw,0)


# EN: Generate a weighted implicit mesh and two separate motion clips.
# RU: Создать взвешенную неявную сетку и два отдельных клипа движения.
def generate(directory,pig,step):
    stem = "vietnamese-pot-bellied-pig" if pig else "cow"
    parts,bones = anatomy(pig)
    export_animal(directory,stem,parts,bones,step,lambda point: coat(point,pig))


# EN: A denser surface keeps the dog's long ears distinct.
# RU: Более плотная сетка сохраняет форму длинных ушей собаки.
def generate_hound(directory,step):
    parts,bones = hound()
    export_animal(directory,"basset-hound",parts,bones,step,hound_coat)


# EN: Share skin weights, material assignment and motion export across quadrupeds.
# RU: Общий расчёт весов, раскраска и экспорт движений четвероногих.
def export_animal(directory,stem,parts,bones,step,paint,pose=animal_pose,kinds=("walk","sniff"),cubic=()):
    directory = make_folder(directory,stem)
    points,indices = surface(parts,step)
    children = [[j for j,b in enumerate(bones) if b[1] == i] for i in range(len(bones))]
    links = []
    for p in points:
        influence = {}
        for i, (_, parent, a) in enumerate(bones):
            targets = [bones[j][2] for j in children[i]] or [a]
            d = min(distance(p,a,b) for b in targets)
            influence[i] = 1/d**5
        links.append(weights(influence))
    faces = []
    for ids in indices:
        center = tuple(sum(points[i][j] for i in ids)/3 for j in range(3))
        uv = [(math.atan2(points[i][0],points[i][2])/(2*math.pi)+.5,points[i][1]/2) for i in ids]
        color = paint(center)
        faces.append((ids,uv,"rgb_"+str(color)))
    write_smd(directory/(stem+".smd"),bones,points,links,faces)
    write_coat_glb(directory/(stem+"-rigged.glb"),bones,points,links,faces,
                   [(kind,pose,kind in cubic) for kind in kinds])
    write_iqe(directory,stem,bones,kinds,pose)
    write_x(directory,stem,bones,kinds,pose)
    for kind in kinds:
        write_bvh(directory/f"{stem}-{kind}.bvh",bones,2,25,
                  lambda name,phase: pose(kind,name,phase))
        write_smd_motion(directory/f"{stem}-{kind}.smd",bones,2,
                         lambda name,phase: pose(kind,name,phase))
        write_amc(directory/f"{stem}-{kind}.amc",bones,2,
                  lambda name,phase: pose(kind,name,phase))
        write_md5anim(directory/f"{stem}-{kind}.md5anim",bones,2,
                         lambda name,phase: pose(kind,name,phase))
    print(stem,len(points),"vertices",len(faces),"triangles",len(bones),"bones",flush=True)
