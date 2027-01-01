#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original fox and hare rigs with independent ear, foot and tail tracks.
Авторские риги лисы и зайца с отдельными дорожками ушей, лап и хвоста.
"""
import math
from animal_rigs import animal_pose, export_animal


# EN: Build a tapering brush, tall ears and four jointed legs on the fox.
# RU: Собрать сужающийся хвост, стоячие уши и четыре лапы с суставами.
def fox():
    parts = [((0,.69,0),(.225,.247,.69)),((0,.71,-.47),(.244,.267,.30)),
             ((0,.77,.42),(.234,.313,.32)),((0,.96,.58),(.194,.32,.201)),
             ((0,1.135,.743),(.23,.222,.237)),((0,1.084,.928),(.154,.127,.20)),
             ((0,1.075,1.070),(.097,.087,.13)),((0,1.107,1.18),(.062,.052,.059)),
             ((0,.753,-.765),(.094,.112,.237)),((0,.671,-.954),(.128,.155,.224)),
             ((0,.565,-1.153),(.171,.192,.305)),((0,.489,-1.389),(.169,.192,.289)),
             ((0,.46,-1.60),(.124,.149,.229)),((0,.475,-1.759),(.07,.095,.173))]
    bones = [("root",-1,(0,.7,-.36)),("spine",0,(0,.71,.19)),
             ("neck",1,(0,.856,.481)),("head",2,(0,1.08,.67)),
             ("jaw",3,(0,1.05,.904)),("tail",0,(0,.756,-.63)),
             ("brush",5,(0,.628,-1.05)),("tip",6,(0,.475,-1.463))]
    for sign,side in ((1,"L"),(-1,"R")):
        x = sign*.161
        for name,z,bend in (("hind",-.476,.105),("front",.427,-.05)):
            base = len(bones)
            bones.extend([(name+"_upper_"+side,0 if name=="hind" else 1,(x,.63,z)),
                          (name+"_lower_"+side,base,(x,.353,z+bend)),
                          (name+"_foot_"+side,base+1,(x,.097,z-.018))])
            parts.extend([((x,.507,z+bend*.55),(.103,.216,.125)),
                          ((x,.307,z+bend*.62),(.071,.151,.078)),
                          ((x,.17,z-.018),(.059,.134,.061)),
                          ((x,.065,z+.042),(.077,.067,.125))])
        bones.append(("ear_"+side,3,(x,1.258,.706)))
        parts.extend([((x,1.305,.703),(.105,.156,.085)),
                      ((sign*.199,1.452,.686),(.063,.132,.054))])
    return parts,bones


# EN: White bib, cheek stripe, tail tip, black socks and ear backs.
# RU: Белые грудка, щёки и кончик хвоста, тёмные лапы и наружная часть ушей.
def fox_coat(p):
    x,y,z = p
    if (z>1.151 or (.836<z<.958 and 1.132<y<1.199 and .106<abs(x)<.189)
            or (y<.273 and z>-.68) or (y>1.329 and z<.703)):
        return 0x271f24
    if (z<-1.586 or (z>.766 and y<1.067-abs(x)*.25) or
            (.534<z<.885 and .40<y<1.046 and z>.55+.344*(y-.52))):
        return 0xffe6bf
    if y>1.348 and z>.712:
        return 0xe9a17c
    return 0xb34621 if z<-.75 or y>.874 and z<.5 else 0xdd6221


# EN: Delay the tail's sweep along the chain, add a vertical bob while walking.
# RU: Передать взмах с запаздыванием по звеньям хвоста, добавить шаг по высоте.
def fox_pose(kind,name,phase):
    if name in ("tail","brush","tip"):
        segment = ("tail","brush","tip").index(name)
        t = phase*(2 if kind=="sniff" else 1)-.69*segment
        return (0,0,0),(6*math.cos(t),14*math.sin(t),0)
    if name=="root" and kind=="walk":
        return (0,.021*(1-math.cos(2*phase)),0),(0,0,0)
    return animal_pose(kind,name,phase)


# EN: Compact body with folded hind legs, long feet and upright ears.
# RU: Компактное туловище, согнутые задние лапы, длинные ступни и уши.
def hare():
    parts = [((0,.445,-.165),(.289,.337,.48)),((0,.478,.189),(.245,.27,.325)),
             ((0,.682,.383),(.184,.265,.182)),((0,.82,.525),(.217,.219,.246)),
             ((0,.762,.704),(.154,.127,.151)),((0,.784,.833),(.048,.043,.044)),
             ((0,.499,-.642),(.126,.123,.119))]
    bones = [("root",-1,(0,.41,-.264)),("spine",0,(0,.466,.142)),
             ("neck",1,(0,.588,.33)),("head",2,(0,.768,.456)),
             ("tail",0,(0,.48,-.525))]
    for sign,side in ((1,"L"),(-1,"R")):
        x = sign*.206
        base = len(bones)
        bones.extend([("hind_upper_"+side,0,(x,.455,-.323)),
                      ("hind_lower_"+side,base,(x,.233,-.155)),
                      ("hind_foot_"+side,base+1,(x,.09,-.402)),
                      ("front_upper_"+side,1,(sign*.141,.486,.306)),
                      ("front_lower_"+side,base+3,(sign*.141,.242,.26)),
                      ("front_foot_"+side,base+4,(sign*.141,.082,.313)),
                      ("ear_"+side,3,(sign*.099,.93,.436))])
        parts.extend([((x,.332,-.283),(.156,.249,.202)),
                      ((x,.16,-.325),(.102,.132,.196)),
                      ((x,.073,-.189),(.101,.078,.289)),
                      ((sign*.143,.291,.292),(.09,.207,.09)),
                      ((sign*.143,.16,.32),(.074,.131,.079)),
                      ((sign*.143,.066,.401),(.084,.067,.163)),
                      ((sign*.116,1.094,.409),(.072,.245,.069)),
                      ((sign*.148,1.328,.369),(.088,.207,.068))])
    return parts,bones


# EN: Dark ear tips and eyes, ochre coat and a white belly and tail.
# RU: Тёмные кончики ушей и глаза, охристая шерсть, белые брюшко и хвост.
def hare_coat(p):
    x,y,z = p
    if y>1.439 or (.58<z<.694 and .824<y<.909 and abs(x)>.142):
        return 0x302725
    if y>1.056 and z>.44-.132*(y-1):
        return 0xca8173
    if z>.832:
        return 0x754f4a
    if z<-.596 or (z>.502 and y<.777) or y<.106 or (abs(x)<.119 and y<.365):
        return 0xf3dcbd
    return 0x9d6943 if y<.622 else 0xb57e52


# EN: Two jumps per loop. Crouch before takeoff, unfold rear feet during
# flight, extend forepaws for landing, then let the ears settle.
# RU: Два прыжка за цикл. Присесть, разогнуть задние лапы в полёте,
# вытянуть передние к приземлению и дать ушам опуститься по инерции.
def hare_pose(kind,name,phase):
    if kind=="sniff":
        return animal_pose(kind,name,phase)
    t = 2*phase
    lift = max(0,-math.cos(t))
    rear = max(0,math.sin(t))*lift
    fore = max(0,-math.sin(t))*lift
    if name=="root":
        return (0,.255*lift,0),(-11*math.sin(t)*lift,0,0)
    angle = {"hind_upper":34*rear,"hind_lower":-75*rear,
             "hind_foot":53*rear,"front_upper":-34*fore,
             "front_lower":28*rear,"front_foot":-23*rear,"ear":-25*lift+7*math.sin(t)}
    return (0,0,0),(angle.get(name.rsplit("_",1)[0],0),0,0)


# EN: Use the same sampled skeleton and motion across the five file types.
# RU: Сохранять одни и те же скелет и движение в пяти форматах.
def generate_forest(directory):
    export_animal(directory,"red-fox",*fox(),.048,fox_coat,fox_pose)
    export_animal(directory,"hare",*hare(),.042,hare_coat,hare_pose,("hop","sniff"))
