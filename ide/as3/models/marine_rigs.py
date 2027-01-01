#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original orca and hammerhead rigs with vertical and lateral tail beats.
Авторские риги косатки и акулы-молота с вертикальным и боковым ходом хвоста.
"""
import math
from animal_rigs import export_animal


# EN: Build a continuous body along +Z. Chain the peduncle and both lobes
# to the rear spine. Keep each pectoral fin on its own joint.
# RU: Вытянуть туловище вдоль +Z. Соединить хвостовой стебель и обе
# лопасти с позвоночником. У каждого грудного плавника свой сустав.
def anatomy(shark):
    h = .95
    radius = .32 if shark else .46
    parts = [((0,h,.28),(radius,radius*1.04,1.31)),
             ((0,h,-.51),(radius*.82,radius*.84,.94)),
             ((0,h,-1.04),(radius*.51,radius*.54,.64)),
             ((0,h,-1.48),(.103,.116,.423))]
    bones = [("root",-1,(0,h,.08)),("chest",0,(0,h,.58)),
             ("head",1,(0,h,1.06)),("back",0,(0,h,-.441)),
             ("tail",3,(0,h,-.957)),("peduncle",4,(0,h,-1.405)),
             ("caudal",5,(0,h,-1.761))]
    if shark:
        parts.extend([((0,.948,1.13),(.244,.179,.482)),
                      ((0,.99,1.411),(.631,.099,.206)),
                      ((0,1.277,-.106),(.095,.247,.251)),
                      ((0,1.482,-.162),(.059,.194,.146)),
                      ((0,1.624,-.229),(.045,.126,.069)),
                      ((0,1.138,-1.239),(.055,.107,.099)),
                      ((0,1.13,-1.806),(.079,.28,.143)),
                      ((0,1.373,-1.938),(.06,.206,.111)),
                      ((0,1.551,-2.059),(.044,.144,.069)),
                      ((0,.805,-1.797),(.072,.177,.127)),
                      ((0,.65,-1.905),(.047,.151,.078))])
        bones.extend([("upper_lobe",6,(0,1.356,-1.941)),("lower_lobe",6,(0,.673,-1.907))])
    else:
        parts.extend([((0,1.006,.991),(.39,.395,.654)),
                      ((0,.941,1.378),(.315,.262,.376)),
                      ((0,.779,1.317),(.273,.158,.385)),
                      ((0,1.358,-.094),(.132,.285,.331)),
                      ((0,1.605,-.123),(.092,.259,.195)),
                      ((0,1.811,-.203),(.057,.183,.098)),
                      ((0,1.925,-.274),(.043,.079,.075))])
    for sign,side in ((1,"L"),(-1,"R")):
        x = sign*radius*.78
        bones.append(("fin_"+side,1,(x,.786,.494)))
        bones.append(("tip_"+side,len(bones)-1,(sign*.734,.614,.25)))
        parts.extend([((x,.751,.432),(.252,.106,.227)),
                      ((sign*.582,.668,.323),(.235,.089,.195)),
                      ((sign*.776,.602,.175),(.189,.068,.163))])
        if shark:
            parts.extend([((sign*.581,1.005,1.398),(.123,.101,.261)),
                          ((sign*.668,1.009,1.502),(.059,.061,.071)),
                          ((sign*.902,.55,.051),(.112,.051,.098)),
                          ((sign*.235,.783,-.703),(.152,.054,.13))])
        else:
            bones.append(("fluke_"+side,6,(sign*.384,.948,-1.812)))
            parts.extend([((sign*.249,.955,-1.776),(.325,.083,.194)),
                          ((sign*.502,.94,-1.863),(.236,.062,.157)),
                          ((sign*.683,.927,-1.964),(.123,.047,.093))])
    return parts,bones


# EN: Paint the eye patches, saddle and curved ventral blaze on the orca.
# RU: Нанести на косатку глазные пятна, седло и изогнутую полосу на брюхе.
def orca_coat(p):
    x,y,z = p
    if abs(x)>.2 and ((z-1.071)/.228)**2+((y-1.056-.177*(1.071-z))/.089)**2<1:
        return 0xfffdf1
    if y>1.16 and -.818<z<-.422+.6*abs(x) and abs(x)>.066:
        return 0x798795
    if y<.655+.119*z*z and abs(x)<.31 and z>-.82 or (
            abs(x)>.184 and -.919<z<-.278 and .664<y<.943-1.52*(z+.665)**2):
        return 0xeff4ee
    if z>1.211 and .835<y<.87:
        return 0x090d14
    return 0x172233 if y>1 else 0x253447


# EN: Countershade the shark. Locate the eyes on the outer ends of its head.
# RU: Осветлить брюхо акулы. Расположить глаза на внешних концах головы.
def shark_coat(p):
    x,y,z = p
    if abs(x)>.661 and z>1.435 and .962<y<1.064:
        return 0x111d26
    if abs(x)>.215 and .798<y<1.044 and .713<z<1.021 and (z+.2*y)%.075<.026:
        return 0x33444c
    if y<.839+.067*max(z,0) and z>-.994 and abs(x)<.694:
        return 0xe7ede6
    return 0x486778 if y>1.05 else 0x7495a1


# EN: Delay the wave along the spine. Pitch the orca's flukes and yaw the
# shark's caudal fin. A dive adds a slow heave, pitch and bank to one loop.
# RU: Передать волну с запаздыванием по позвоночнику. Косатка движет хвостом
# вверх и вниз, акула в стороны. При нырке добавить глубину, тангаж и крен.
def swimming(shark,kind,name,phase):
    dive = kind=="dive"
    t = phase*(2 if dive else 1)
    if name=="root":
        depth = -.285*(1-math.cos(phase)) if dive else .026*math.sin(t)
        return (0,depth,0),(17*math.sin(phase) if dive else 0,0,(19 if dive else 4)*math.sin(phase))
    wave = {"chest":(-3,-.6),"head":(-4,-.92),"back":(7,0),"tail":(10,.62),
            "peduncle":(14,1.18),"caudal":(17,2.01),"upper_lobe":(8,2.44),"lower_lobe":(9,2.39)}
    if name in wave:
        scale,delay = wave[name]
        bend = scale*math.sin(t-delay)
        return (0,0,0),(0,bend,0) if shark else (bend,0,0)
    side = 1 if name.endswith("_L") else -1
    if name.startswith("fluke"):
        return (0,0,0),(6*math.sin(t-2.41),0,side*7*math.sin(t-2.02))
    lag = .65 if name.startswith("tip") else 0
    return (0,0,0),(0,0,side*(9*math.sin(t-lag)+(-13*math.cos(phase) if dive else 0)))


# EN: Export both models and matching two-second clips in all supported encodings.
# RU: Сохранить обе модели и двухсекундные клипы во всех поддерживаемых кодировках.
def generate_marine(directory):
    for shark,stem,paint in ((False,"orca",orca_coat),(True,"hammerhead",shark_coat)):
        export_animal(directory,stem,*anatomy(shark),.058,paint,
                      lambda kind,name,phase: swimming(shark,kind,name,phase),("swim","dive"),("dive",))
