#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original manta ray and hawksbill with articulated swimming surfaces.
Авторские манта и черепаха бисса с подвижными плавательными поверхностями.
"""
import math
from animal_rigs import export_animal


# EN: Return a continuous disc, cephalic lobes and whip tail in +Z forward
# coordinates. Order the joints from spine to tips for all exporters.
# RU: Построить единый диск, головные лопасти и длинный хвост, нос по +Z.
# Упорядочить кости от позвоночника к законцовкам для всех форматов.
def manta():
    parts = [((0,.94,.13),(.67,.218,.89)),((0,.97,.66),(.53,.19,.425)),
             ((0,.91,-.50),(.33,.128,.39)),((0,1.08,-.43),(.057,.164,.135)),
             ((0,.912,-.98),(.059,.055,.475)),((0,.939,-1.47),(.043,.047,.439)),
             ((0,.974,-1.858),(.039,.04,.325))]
    bones = [("root",-1,(0,.94,0)),("head",0,(0,.952,.556)),
             ("tail",0,(0,.91,-.63)),("whip",2,(0,.928,-1.257)),
             ("tail_tip",3,(0,.964,-1.837))]
    for sign,side in ((1,"L"),(-1,"R")):
        for x,y,z,a,b,c in ((.554,.94,.18,.512,.151,.647),(.93,.921,.203,.501,.116,.494),
                            (1.317,.919,.247,.411,.086,.328),(1.618,.971,.327,.276,.071,.192),
                            (1.812,1.045,.406,.139,.058,.099),(.399,.981,.875,.146,.122,.221),
                            (.358,.974,1.08,.09,.09,.195),(.295,1.007,1.238,.073,.066,.132)):
            parts.append(((sign*x,y,z),(a,b,c)))
        bones.append(("wing_"+side,0,(sign*.368,.941,.16)))
        bones.append(("foil_"+side,len(bones)-1,(sign*1.019,.931,.205)))
        bones.append(("tip_"+side,len(bones)-1,(sign*1.604,.978,.332)))
        bones.append(("lobe_"+side,1,(sign*.374,.978,.981)))
    return parts,bones


# EN: Map a surface point to an RGB material. White shoulders above the
# slate disc and five dark gill openings beneath it distinguish the sides.
# RU: Назначить цвет RGB по точке. Сверху светлые плечи на грифельном
# диске, снизу пять тёмных жаберных щелей с каждой стороны.
def manta_color(point):
    x,y,z = point
    x = abs(x)
    if x > .46 and y > .981 and .811 < z < .973:
        return 0x07121a
    if y < .908 and z > -.68:
        if .168 < x < .411 and .15 < z < .633 and (z+x*.19)%.095 < .029:
            return 0x343b48
        if .09 < x < .326 and -.18 < z < .05 and math.cos(x*52+z*13) > .71:
            return 0x3c4656
        return 0xe9efe9
    if .349 < x < 1.123 and .453 < z+.214*x < .92-.16*x:
        return 0xc3dbdf
    if z < -.69:
        return 0x56869b
    return 0x23475c if x < .67 else 0x36708b


# EN: Model a vaulted shell with a hooked beak, two long foreflippers
# and two rear steering paddles, each attached at a separate joint.
# RU: Построить выпуклый панцирь, клюв, длинные передние ласты и задние
# рули. Каждая конечность присоединена отдельным суставом.
def turtle():
    parts = [((0,.998,-.083),(.649,.35,.926)),((0,.91,-.136),(.677,.163,.949)),
             ((0,.876,.734),(.203,.141,.327)),((0,.956,1.048),(.213,.196,.275)),
             ((0,.928,1.266),(.136,.102,.164)),((0,.87,1.355),(.071,.098,.064)),
             ((0,.84,-1.031),(.068,.056,.19))]
    bones = [("root",-1,(0,.949,0)),("neck",0,(0,.889,.633)),
             ("head",1,(0,.944,1.021)),("tail",0,(0,.834,-.964))]
    for sign,side in ((1,"L"),(-1,"R")):
        for x,y,z,a,b,c in ((.394,.867,.456,.231,.131,.211),(.636,.797,.452,.249,.109,.19),
                            (.868,.719,.344,.244,.082,.211),(1.061,.648,.162,.188,.067,.219),
                            (1.181,.588,-.056,.123,.062,.197),(1.226,.549,-.221,.086,.048,.118),
                            (.336,.835,-.688,.204,.09,.238),(.533,.784,-.852,.177,.076,.226),
                            (.643,.768,-.997,.113,.052,.132)):
            parts.append(((sign*x,y,z),(a,b,c)))
        bones.append(("flipper_"+side,0,(sign*.405,.871,.45)))
        bones.append(("wrist_"+side,len(bones)-1,(sign*.868,.715,.315)))
        bones.append(("tip_"+side,len(bones)-1,(sign*1.169,.59,-.094)))
        bones.append(("rudder_"+side,0,(sign*.358,.83,-.711)))
    return parts,bones


# EN: Return shell scutes, cream belly or dappled scales at point.
# RU: Получить цвет щитков панциря, светлого брюха либо пёстрой чешуи в point.
def turtle_color(point):
    x,y,z = point
    x = abs(x)
    if x > .157 and 1.12 < z < 1.225 and .984 < y < 1.082:
        return 0x0b191b
    if (x/.682)**2+((z+.108)/.959)**2 < 1.04 and z < .791 and y > .781:
        if y < .914:
            return 0xe8c976
        column = int((x+.115)/.23)
        band = (z+.07+.14*(column%2)+.113*x)%.292
        if band < .031 or (x+.115)%.23 < .025:
            return 0x57321c
        return 0xc88239 if (int((z+2+.14*(column%2))/.292)+column)%2 else 0x94502b
    return 0x646132 if math.sin(35*z+7*x)*math.cos(33*x+39*y) > -.28 else 0xe9d395


# EN: Return root displacement and local degrees at phase in radians.
# The wave reaches outer fins later. Rear paddles steer during the dive.
# RU: Вернуть перенос корня и локальные углы в градусах для фазы в радианах.
# Волна доходит до концов плавников позже. Задние ласты управляют нырком.
def stroke(ray,kind,name,phase):
    dive = kind == "dive"
    t = phase*(2 if dive else 1)
    side = 1 if name.endswith("_L") else -1
    zero = (0,0,0)
    if name == "root":
        drop = .039*math.cos(t)-(.25*(1-math.cos(phase)) if dive else 0)
        return (0,drop,0),(19*math.sin(phase) if dive else 0,0,(14 if dive else 3)*math.sin(phase))
    if name in ("head","neck"):
        return zero,(3*math.sin(t-.8),4*math.cos(phase),0)
    if name in ("tail","whip","tail_tip"):
        lag = {"tail":.1,"whip":.79,"tail_tip":1.58}[name]
        return zero,(5*math.sin(t-lag),9*math.sin(t-lag),0)
    if name.startswith("lobe"):
        return zero,(7*math.sin(t),side*8*math.cos(t),side*4*math.sin(t))
    if name.startswith("rudder"):
        return zero,(11*math.sin(t-.45),side*8*math.cos(t),side*12*math.sin(phase))
    segment = 2 if name.startswith("tip") else 1 if name.startswith(("foil","wrist")) else 0
    angle = t-(.79 if ray else .53)*segment
    lift = ((19,17,14) if ray else (31,13,9))[segment]*math.sin(angle)
    return zero,((4 if ray else 14)*math.cos(angle),side*(2 if ray else 12)*math.cos(angle),side*lift)


# EN: Write two original rigs with two full swimming cycles to directory.
# RU: Сохранить в directory две авторские модели, у каждой два цикла плавания.
def generate_reef(directory):
    for ray,stem,build,color in ((True,"manta-ray",manta,manta_color),(False,"hawksbill",turtle,turtle_color)):
        export_animal(directory,stem,*build(),.051,color,
                      lambda kind,name,phase: stroke(ray,kind,name,phase),("swim","dive"),("dive",))
