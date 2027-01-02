#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original giraffe with a multi-joint neck and a pacing gait, Y up, Z forward.
Авторский жираф с многозвенной шеей и иноходью, Y вверх, Z вперёд.
"""
import math
from animal_rigs import export_animal
from arthropods import limb


STEP = .065  # EN/RU: Isosurface lattice / Шаг решётки изоповерхности.


# EN: Sweep a tapered curved neck into the head; keep every extremity connected.
# RU: Соединить сужающуюся шею с головой, сохранять непрерывность конечностей.
def anatomy():
    parts = [((0,1.53,0),(.38,.48,.89)),((0,1.66,.47),(.39,.46,.49)),
             ((0,1.43,-.55),(.35,.38,.48))]
    bones = [("root",-1,(0,1.53,0))]
    curve = [(0,1.82,.46),(0,2.24,.61),(0,2.63,.69),(0,3.03,.82),(0,3.38,.98)]
    radii = [.29,.245,.21,.18,.16]
    for i,(a,b) in enumerate(zip(curve,curve[1:])):
        limb(parts,a,b,radii[i],radii[i+1])
        bones.append(("neck"+str(i),i,a))
    head = (0,3.39,1.02)
    bones.append(("head",4,head))
    parts.extend([(head,(.205,.225,.293)),((0,3.31,1.27),(.177,.151,.239))])
    for side,s in (("L",1),("R",-1)):
        ear = (s*.137,3.47,.96)
        limb(parts,ear,(s*.35,3.56,.90),.103,.073)
        bones.append(("ear_"+side,5,ear))
        limb(parts,(s*.092,3.54,.99),(s*.102,3.79,.96),.073,.056)
        parts.append(((s*.102,3.79,.96),(.084,.08,.082)))
    for side,s in (("L",1),("R",-1)):
        for end,z,y in (("front",.48,1.58),("hind",-.58,1.43)):
            a = (s*.241,y,z)
            b = (s*.251,.87,z+(.04 if end=="front" else -.15))
            c = (s*.27,.26,z+.026)
            d = (s*.27,.128,z+.082)
            limb(parts,a,b,.186 if end=="hind" else .163,.106)
            limb(parts,b,c,.106,.08)
            limb(parts,c,d,.09,.092)
            parts.append((d,(.14,.108,.19)))
            bones.append((end+"_hip_"+side,0,a))
            bones.append((end+"_knee_"+side,len(bones)-1,b))
            bones.append((end+"_hoof_"+side,len(bones)-1,c))
    tail = [(0,1.58,-.82),(0,1.33,-1.11),(0,.93,-1.18),(0,.79,-1.21)]
    for i,(a,b) in enumerate(zip(tail,tail[1:])):
        limb(parts,a,b,.081 if i==0 else .071,.062)
        bones.append(("tail"+str(i),0 if i==0 else len(bones)-1,a))
    parts.append((tail[-1],(.102,.155,.095)))
    return parts,bones


# EN: Procedural irregular polygon-like patches derive from the model position.
# RU: Нерегулярные пятна получаются процедурно из координат поверхности.
def paint(point):
    x,y,z = point
    if y < .20 or (z < -1.13 and y < 1.0):
        return 0x392c2a
    if y > 3.66:
        return 0x654232
    if y > 3.31 and z > 1.22:
        return 0x8e5840 if abs(x) > .10 else 0xc89262
    if 3.40 < y < 3.51 and abs(x) > .165 and 1.02 < z < 1.20:
        return 0x261c19
    # EN/RU: Distorted cells and light reticulated borders / Ячейки и светлые границы.
    u = math.atan2(x,z)*3.1 + .26*math.sin(5.1*y+2*z)
    v = y*4.05 + .23*math.sin(5*x-3*z)
    a = abs((u + .22*math.sin(v*2.7))%1-.5)
    b = abs((v + .14*math.cos(u*3.1))%1-.5)
    if a > .38 or b > .38 or a+b > .66 or y < .33:
        return 0xf1d49a
    return 0xa85e31 if math.sin(math.floor(u)*9+math.floor(v)*4) > 0 else 0x844729


# EN: Same-side legs advance together; successive neck joints counterbalance
# the walking body. The second clip bows with an articulated neck and return.
# RU: Одноимённые лапы шагают вместе; звенья шеи компенсируют движение тела.
# Второй клип — поклон с последовательным сгибанием шеи и возвратом.
def pose(kind,name,phase):
    zero = (0,0,0)
    side = -1 if name.endswith("_R") else 1
    if kind == "walk":
        stride = side*math.sin(phase)
        lift = max(0,side*math.cos(phase))
        if name == "root":
            return (0,.025*(1-math.cos(2*phase)),0),zero
        if "_hip_" in name:
            return zero,(18*stride,0,0)
        if "_knee_" in name:
            return zero,(-24*lift,0,0)
        if "_hoof_" in name:
            return zero,(10*lift-8*stride,0,0)
        if name.startswith("neck"):
            i = int(name[-1])
            return zero,(5*math.sin(phase-i*.36),0,1.8*math.cos(phase-i*.26))
        if name.startswith("tail"):
            return zero,(0,12*math.sin(phase-int(name[-1])*.42),0)
        if name.startswith("ear"):
            return zero,(0,side*5*math.sin(phase),0)
        return zero,zero
    bend = .5*(1-math.cos(phase))
    if name.startswith("neck"):
        i = int(name[-1])
        return zero,((31,22,16,9)[i]*bend,0,0)
    if name == "head":
        return zero,(-20*bend,0,0)
    if name.startswith("front_hip"):
        return zero,(-8*bend,0,side*12*bend)
    if name.startswith("front_knee"):
        return zero,(11*bend,0,-side*5*bend)
    if name.startswith("ear"):
        return zero,(0,side*12*bend,side*6*bend)
    if name.startswith("tail"):
        return zero,(0,8*bend*math.sin(phase-int(name[-1])*.4),0)
    return zero,zero


# EN: Export original geometry and identical skeleton IDs in every motion format.
# RU: Экспортировать авторскую сетку и одинаковые ID костей во всех форматах.
def generate_giraffe(directory):
    parts,bones = anatomy()
    export_animal(directory,"giraffe",parts,bones,STEP,paint,pose,("walk","bow"),("bow",))
