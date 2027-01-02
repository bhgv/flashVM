#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original Bactrian camel, two humps and articulated knees, Y up, Z forward.
Авторский двугорбый верблюд с подвижными коленями, Y вверх, Z вперёд.
"""
import math
from animal_rigs import export_animal
from arthropods import limb


STEP = .074  # Surface lattice / Решётка поверхности.


# EN: Two distinct humps, broad padded feet, curved neck and articulated jaw.
# RU: Два отдельных горба, широкие ступни, изогнутая шея и подвижная челюсть.
def anatomy():
    parts = [((0,1.42,0),(.48,.49,.95)),
             ((0,1.53,.48),(.44,.49,.50)),
             ((0,1.44,-.58),(.43,.43,.48)),
             ((0,1.94,.39),(.34,.50,.35)),
             ((0,1.91,-.39),(.36,.48,.37))]
    bones = [("root",-1,(0,1.45,0))]
    curve = [(0,1.64,.55),(0,1.84,.83),(0,2.14,.91),(0,2.38,1.07)]
    radii = [.33,.27,.20,.17]
    for i,(a,b) in enumerate(zip(curve,curve[1:])):
        limb(parts,a,b,radii[i],radii[i+1])
        bones.append(("neck"+str(i),i,a))
    head = (0,2.38,1.12)
    bones.append(("head",3,head))
    parts.extend([(head,(.215,.23,.28)),((0,2.33,1.38),(.187,.15,.28)),
                  ((0,2.23,1.28),(.16,.095,.24))])
    bones.append(("jaw",4,(0,2.23,1.19)))
    for side,s in (("L",1),("R",-1)):
        ear = (s*.16,2.48,1.03)
        limb(parts,ear,(s*.28,2.65,.99),.106,.084)
        bones.append(("ear_"+side,4,ear))
    for side,s in (("L",1),("R",-1)):
        for end,z,y in (("front",.52,1.42),("hind",-.62,1.42)):
            a = (s*.28,y,z)
            b = (s*.29,.83,z+(.06 if end=="front" else -.18))
            c = (s*.30,.23,z+.02)
            d = (s*.30,.13,z+.09)
            limb(parts,a,b,.21 if end=="hind" else .18,.109)
            limb(parts,b,c,.11,.094)
            limb(parts,c,d,.105,.115)
            parts.append((d,(.17,.102,.22)))
            bones.append((end+"_hip_"+side,0,a))
            bones.append((end+"_knee_"+side,len(bones)-1,b))
            bones.append((end+"_foot_"+side,len(bones)-1,c))
    tail = [(0,1.58,-.88),(0,1.30,-1.11),(0,1.03,-1.17)]
    for i,(a,b) in enumerate(zip(tail,tail[1:])):
        limb(parts,a,b,.105,.076)
        bones.append(("tail"+str(i),0 if i==0 else len(bones)-1,a))
    parts.append((tail[-1],(.10,.15,.093)))
    return parts,bones


# EN: Sandy winter coat, darker shaggy hump crests, knees and muzzle.
# RU: Песчаная зимняя шерсть, тёмные вершины горбов, колени и морда.
def paint(point):
    x,y,z = point
    if y < .20 or (z < -1.08 and y < 1.14):
        return 0x594131
    if 2.35 < y < 2.48 and abs(x) > .17 and 1.13 < z < 1.27:
        return 0x30251e
    if z > 1.46 and y > 2.17:
        return 0x795b43
    if abs(y-.83) < .10 and abs(z) < .90 and abs(x) > .19:
        return 0x92704b
    wave = math.sin(42*x+11*z+5*y)*math.cos(33*y-9*z)
    if y > 1.81 and z < .72 or z > .77 and 1.7 < y < 2.28 and abs(x)<.23:
        return 0x93633b if wave > -.3 else 0xb1814d
    return 0xd0a36a if wave > -.45 else 0xbd905b


# EN: Lateral gait and descending/returning kneel with flexible distal joints.
# RU: Иноходь и опускание/подъём на коленях с подвижными нижними суставами.
def pose(kind,name,phase):
    zero = (0,0,0)
    side = -1 if name.endswith("_R") else 1
    if kind == "walk":
        t = phase-(.33 if name.startswith("hind") else 0)
        stride = side*math.sin(t)
        lift = max(0,side*math.cos(t))
        if name == "root":
            return (0,.025*(1-math.cos(2*phase)),0),(0,0,2*math.sin(phase))
        if "_hip_" in name:
            return zero,(19*stride,0,0)
        if "_knee_" in name:
            return zero,(-29*lift,0,0)
        if "_foot_" in name:
            return zero,(11*lift-9*stride,0,0)
        if name.startswith("neck"):
            return zero,(5*math.sin(phase-int(name[-1])*.35),0,0)
        if name.startswith("tail"):
            return zero,(0,18*math.sin(phase-int(name[-1])*.6),0)
        if name.startswith("ear"):
            return zero,(0,side*8*math.sin(phase),0)
        return zero,zero
    bend = .5*(1-math.cos(phase))
    if name == "root":
        return (0,-.52*bend,0),zero
    if name.startswith("front_hip"):
        return zero,(-42*bend,0,side*5*bend)
    if name.startswith("front_knee"):
        return zero,(99*bend,0,0)
    if name.startswith("front_foot"):
        return zero,(-48*bend,0,0)
    if name.startswith("hind_hip"):
        return zero,(52*bend,0,side*7*bend)
    if name.startswith("hind_knee"):
        return zero,(-99*bend,0,0)
    if name.startswith("hind_foot"):
        return zero,(44*bend,0,0)
    if name.startswith("neck"):
        return zero,((12,8,-7)[int(name[-1])]*bend,0,0)
    if name == "jaw":
        return zero,(11*bend,0,0)
    if name.startswith("ear"):
        return zero,(0,side*12*bend,0)
    return zero,zero


# EN: Export identical hierarchy and two closed-loop motions in all formats.
# RU: Экспортировать единую иерархию и два циклических движения во все форматы.
def generate_camel(directory):
    parts,bones = anatomy()
    export_animal(directory,"bactrian-camel",parts,bones,STEP,paint,pose,
                  ("walk","kneel"),("kneel",))
