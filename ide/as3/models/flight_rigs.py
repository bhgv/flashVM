#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original snowy owl and flying fox mockups with articulated wings.
Авторские модели полярной совы и летучей лисицы с подвижными крыльями.
"""
import math
from animal_rigs import export_animal


# EN: Shape a forward-facing bird or fruit bat in Y-up coordinates.
# Ellipsoids overlap across the elbow, wrist, trailing edge and tail.
# RU: Сформировать птицу или крылана в координатах с осью Y вверх.
# Эллипсоиды перекрываются на локте, запястье, задней кромке и хвосте.
def anatomy(bat):
    parts = [((0,1.01,0),(.218 if bat else .306,.224 if bat else .306,.598)),
             ((0,1.075,.316),(.245 if bat else .313,.259,.367))]
    bones = [("root",-1,(0,1,0)),("breast",0,(0,1.043,.18)),
             ("neck",1,(0,1.073,.393)),("head",2,(0,1.15,.531)),
             ("tail",0,(0,1,-.377))]
    if bat:
        parts.extend([((0,1.173,.541),(.189,.192,.216)),
                      ((0,1.101,.718),(.116,.095,.173)),
                      ((0,1.131,.846),(.081,.059,.069)),
                      ((0,.958,-.424),(.158,.129,.236))])
    else:
        parts.extend([((0,1.17,.54),(.342,.34,.334)),
                      ((0,1.118,.84),(.069,.103,.099)),
                      ((0,1.049,.896),(.052,.073,.052)),
                      ((0,1.016,-.513),(.21,.125,.414)),
                      ((0,1.021,-.782),(.255,.071,.287))])
    for sign,side in ((1,"L"),(-1,"R")):
        shoulder = len(bones)
        bones.extend([("wing_"+side,1,(sign*.184,1.086,.164)),
                      ("elbow_"+side,shoulder,(sign*.637,1.186,.071)),
                      ("wrist_"+side,shoulder+1,(sign*1.103,1.259,.265)),
                      ("tip_"+side,shoulder+2,(sign*1.611,1.198,.054)),
                      ("leg_"+side,0,(sign*.103,.884,-.258)),
                      ("foot_"+side,shoulder+4,(sign*.148,.781,-.502))])
        parts.extend([((sign*.144,.819,-.362),(.084,.102,.247)),
                      ((sign*.158,.762,-.571),(.069,.058,.132))])
        if bat:
            bones.append(("ear_"+side,3,(sign*.117,1.277,.503)))
            parts.extend([((sign*.133,1.344,.491),(.075,.139,.085)),
                          ((sign*.157,1.446,.472),(.047,.088,.054)),
                          ((sign*.403,1.085,.102),(.387,.102,.188)),
                          ((sign*.67,1.173,.171),(.299,.083,.167)),
                          ((sign*.945,1.233,.256),(.337,.071,.131)),
                          ((sign*1.291,1.241,.178),(.367,.059,.127)),
                          ((sign*1.587,1.195,.021),(.342,.052,.117)),
                          ((sign*1.832,1.155,-.07),(.19,.049,.072))])
            # EN: Scalloped membrane panels fan out from the wrist.
            # RU: Волнистая кромка перепонки расходится от запястья.
            for x,y,z,rx,rz in ((.41,1.043,-.102,.317,.407),(.73,1.122,-.07,.343,.412),
                                (1.053,1.178,.004,.364,.416),(1.374,1.181,.032,.347,.303),
                                (1.596,1.167,-.017,.291,.181)):
                parts.append(((sign*x,y,z),(rx,.064,rz)))
        else:
            parts.extend([((sign*.132,1.181,.739),(.177,.215,.105)),
                          ((sign*.457,1.088,.053),(.449,.136,.373)),
                          ((sign*.804,1.172,.092),(.457,.107,.36)),
                          ((sign*1.143,1.237,.113),(.418,.091,.309)),
                          ((sign*1.465,1.218,.069),(.417,.074,.245))])
            for i in range(6):
                parts.append(((sign*(1.364+.111*i),1.177-.012*i,-.168+.053*i),
                              (.233,.056,.241-.023*i)))
    return parts,bones


# EN: Place owl eye rings and dark feather bars, or a russet collar and
# finger rays on the bat. Return a material colour at the face centroid.
# RU: Нанести кольца глаз и полосы оперения совы либо рыжий воротник
# и лучи пальцев крылана. Вернуть цвет материала в центре грани.
def coat(point,bat):
    x,y,z = point
    x = abs(x)
    if bat:
        if z>.645 and (x-.119)**2+(y-1.208)**2<.041**2 or z>.833:
            return 0x11161c
        if x<.251 and .215<z<.493:
            return 0xb56735 if y>1 else 0xd8904b
        if x<.241 or z>.401:
            return 0x43332e if y<1.32 else 0x774538
        ray = abs((math.atan2(z-.289,x-1.055)+.09)%.576-.288)
        if ray<.034 or z>.236:
            return 0xb17459
        return 0x473244 if y>1.174 else 0x654054
    if z>.775:
        d = (x-.137)**2+(y-1.206)**2
        if d<.04**2 or .083**2<d<.103**2 or z>.868:
            return 0x192331
        if d<.083**2:
            return 0xf3b732
    if y<.819 and z<-.483:
        return 0x49372b
    if x>.35 or z<-.542:
        if (z-.31*x)%.177<.042 or x>1.96:
            return 0x5c697d
        return 0xf1f0eb if y>1.146 else 0xb8c9db
    return 0xfaf8ef if y>1.001 or z>.28 else 0xc3cdd5


# EN: Mirror the roll but delay the outer wing. The upstroke folds the
# elbow. Banking adds a slow asymmetric stroke and compensating head roll.
# RU: Зеркальный взмах с запаздыванием внешней части крыла. На подъёме
# локоть складывается. При вираже меняются амплитуды, голова гасит крен.
def flight(bat,kind,name,phase):
    turn = kind=="bank"
    beat = (3 if bat else 2)*phase
    lean = math.sin(phase) if turn else 0
    side = 1 if name.endswith("_L") else -1
    zero = (0,0,0)
    if name=="root":
        return (.096*lean,-.065*math.sin(beat-.4),0),(3*math.sin(beat),11*lean,27*lean)
    if name=="head":
        return zero,(2*math.cos(beat),14*lean,-19*lean)
    if name=="tail":
        return zero,(9*math.sin(beat-.67),-8*lean,0)
    if name.startswith("ear_"):
        return zero,(7*math.sin(beat-.9),0,side*3*math.sin(phase))
    if name.startswith("leg_"):
        return zero,(5*math.sin(beat-.51),side*5*lean,0)
    section = name.split("_")[0]
    delay = {"wing":0,"elbow":.41,"wrist":.82,"tip":1.19}
    if section not in delay:
        return zero,zero
    angle = beat-delay[section]
    roll = {"wing":34 if bat else 27,"elbow":11,"wrist":16,"tip":9}[section]
    sweep = (1+math.cos(angle))*(13 if bat else 7)
    yaw = sweep if section=="elbow" else -sweep if section=="wrist" else 0
    return zero,(5*math.cos(angle),side*yaw,side*roll*math.sin(angle)*(1-side*.24*lean))


# EN: Export two distinct skeletons and their matching wingbeat and turn.
# RU: Экспортировать два разных скелета и соответствующие взмах и вираж.
def generate_flight(directory):
    for bat,stem in ((False,"snowy-owl"),(True,"flying-fox")):
        export_animal(directory,stem,*anatomy(bat),.055,lambda p: coat(p,bat),
                      lambda kind,name,phase: flight(bat,kind,name,phase),("flap","bank"),("bank",))
