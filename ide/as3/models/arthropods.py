#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original stag beetle and scorpion, with alternating stance and defence motions.
Авторские жук-олень и скорпион с чередованием опорных лап и защитной позой.
"""
import math
from animal_rigs import export_animal


# EN: Sweep overlapping spheres along a segment a..b with tapered end radii.
# RU: Соединить точки a и b перекрывающимися сферами с плавной сменой радиуса.
def limb(parts,a,b,start,end):
    steps = max(1,math.ceil(math.sqrt(sum((p-q)**2 for p,q in zip(a,b)))/(1.25*min(start,end))))
    for i in range(steps+1):
        t = i/steps
        radius = start*(1-t)+end*t
        center = tuple(p+(q-p)*t for p,q in zip(a,b))
        parts.append((center,(radius,)*3))


# EN: Add a symmetric pair of branching mandibles or two-fingered pincers.
# The terminal hook moves around the palm on the scorpion.
# RU: Добавить симметричные разветвлённые челюсти либо клешни с двумя пальцами.
# У скорпиона концевой крючок вращается относительно ладони.
def weapons(parts,bones,scorpion):
    for side,s in (("L",1),("R",-1)):
        if scorpion:
            pivot = (s*.225,.309,.555)
            elbow = (s*.735,.426,.894)
            palm = (s*.601,.411,1.255)
            finger = (s*.467,.409,1.457)
            limb(parts,pivot,elbow,.103,.086)
            limb(parts,elbow,palm,.083,.118)
            parts.append((palm,(.182,.147,.252)))
            limb(parts,(s*.706,.41,1.39),(s*.664,.388,1.746),.087,.052)
            limb(parts,finger,(s*.524,.41,1.714),.082,.05)
            bones.append(("arm_"+side,0,pivot))
            bones.append(("palm_"+side,len(bones)-1,elbow))
            bones.append(("finger_"+side,len(bones)-1,finger))
        else:
            pivot = (s*.274,.498,.819)
            shoulder = (s*.459,.539,1.163)
            tip = (s*.277,.653,1.62)
            limb(parts,pivot,shoulder,.123,.092)
            limb(parts,shoulder,tip,.097,.063)
            limb(parts,tip,(s*.124,.687,1.727),.062,.044)
            limb(parts,(s*.433,.537,1.135),(s*.209,.57,1.231),.073,.05)
            bones.append(("jaw_"+side,1,pivot))


# EN: Return ordered body, weapon and leg pivots with the head toward +Z.
# Scorpion tail segments curve up and forward to a separate sting.
# RU: Вернуть кости корпуса, захватов и ног по порядку, голова по +Z.
# Сегменты хвоста скорпиона изгибаются вверх и вперёд до отдельного жала.
def build(scorpion):
    if scorpion:
        parts = [((0,.332,.405),(.389,.228,.443))]
        bones = [("root",-1,(0,.316,.025))]
        for i in range(5):
            parts.append(((0,.318,-.166*i),(.418-.022*i,.205-.009*i,.219)))
        curve = [(.0,.32,-.742),(.0,.398,-1.035),(.0,.624,-1.206),
                 (.0,.941,-1.193),(.0,1.204,-1.044),(.0,1.325,-.772),(.0,1.228,-.508)]
        for i,(a,b) in enumerate(zip(curve,curve[1:])):
            limb(parts,a,b,.111,.088)
            parts.append((a,(.132,.128,.126)))
            bones.append((f"tail{i}",i,a))
        parts.append((curve[-1],(.124,.146,.175)))
        limb(parts,curve[-1],(0,1.018,-.376),.107,.046)
        bones.append(("sting",len(bones)-1,curve[-1]))
        levels = (.443,.161,-.132,-.419)
    else:
        parts = [((0,.452,-.462),(.544,.37,.693)),((0,.428,.179),(.505,.308,.389)),
                 ((0,.45,.598),(.45,.267,.335))]
        bones = [("root",-1,(0,.417,-.091)),("head",0,(0,.448,.437))]
        levels = (.302,-.057,-.483)
    weapons(parts,bones,scorpion)
    for side,s in (("L",1),("R",-1)):
        parts.append(((s*(.146 if scorpion else .368),.531,.672),(.073,.071,.089)))
        for i,z in enumerate(levels):
            spread = 1-2*i/(len(levels)-1)
            pivot = (s*.303,.326,z)
            knee = (s*(.716-.063*spread**2),.477,z+.194*spread)
            foot = (s*(1.042-.109*spread**2),.061,z+.445*spread)
            limb(parts,pivot,knee,.081,.061)
            limb(parts,knee,foot,.066,.048)
            limb(parts,foot,(foot[0]+s*.101,.049,foot[2]+spread*.093),.048,.042)
            bones.append((f"hip{i}_{side}",0,pivot))
            bones.append((f"knee{i}_{side}",len(bones)-1,knee))
    return parts,bones


# EN: Distinguish copper jaws and paired green elytra from the golden
# scorpion's dark joints and sting. Return a packed RGB at point.
# RU: Раскрасить медные челюсти, зелёные надкрылья либо золотистый панцирь
# с тёмными суставами и жалом. Вернуть RGB в точке point.
def pigment(scorpion,point):
    x,y,z = point
    x = abs(x)
    if scorpion:
        if (y > .93 and z > -.538) or (y > .54 and .58 < z < .78 and .09 < x < .215):
            return 0x321f2a
        if z > 1.53 or x > .848 or (y < .568 and -.72 < z < .06 and z%.166 < .033):
            return 0x934626
        if z > .952 or y > .6:
            return 0xf2a343
        return 0xd78130 if y > .342 else 0xb35b2d
    if z > .882 and x < .594:
        return 0xc16233 if z < 1.52 else 0x6a362d
    if x > .533 or y < .27:
        return 0x8295a1 if x > .88 or y > .441 else 0x516a7e
    if y > .45 and x > .335 and .594 < z < .739:
        return 0xbfe5d4
    if y < .416 or z > .44 or -.054 < z < .014:
        return 0x30475b
    if z < 0:
        if x < .021:
            return 0x30475b
        return 0x259981 if x%.118 < .089 else 0x166960
    return 0x236078


# EN: Alternate diagonal groups during walking. For defence raise the jaws
# or both pincers and flex successive tail links with a phase lag. Return
# root translation and local XYZ angles in degrees at the given phase.
# RU: На шаге чередовать диагональные группы. Для защиты поднять челюсти
# или клешни, согнуть хвост с задержкой между звеньями. Вернуть перенос
# корня и локальные углы XYZ в градусах для указанной фазы.
def gait(kind,name,phase):
    side = -1 if name.endswith("_R") else 1
    zero = (0,0,0)
    if kind == "walk":
        if name == "root":
            return (0,.013*(1-math.cos(4*phase)),0),(0,1.5*math.sin(2*phase),0)
        if name.startswith(("hip","knee")):
            group = (-1)**int(name.split("_")[0][-1])*side
            forward = group*math.sin(2*phase)
            lift = max(0,group*math.cos(2*phase))
            if name.startswith("hip"):
                return zero,(0,-side*13*forward,side*11*lift)
            return zero,(0,0,-side*5*lift)
        if name.startswith("tail"):
            return zero,(2*math.sin(2*phase-.45*int(name[-1])),0,0)
        return zero,zero
    raise_by = .5*(1-math.cos(phase))
    close = raise_by*math.cos(4*phase)
    if name == "head":
        return zero,(-18*raise_by,0,0)
    if name.startswith("jaw"):
        return zero,(0,side*(3*raise_by+7*close),0)
    if name.startswith("arm"):
        return zero,(-27*raise_by,side*6*raise_by,side*19*raise_by)
    if name.startswith("palm"):
        return zero,(-16*raise_by,-side*8*raise_by,0)
    if name.startswith("finger"):
        return zero,(0,side*(10*close-4*raise_by),0)
    if name.startswith("tail"):
        return zero,((4+1.5*int(name[-1]))*raise_by,2*math.sin(phase-.35*int(name[-1])),0)
    if name == "sting":
        return zero,(-18*raise_by,0,0)
    return zero,zero


# EN: Export all rig and motion variants into directory.
# RU: Записать в directory все варианты сеток и движений.
def generate_arthropods(directory):
    for scorpion,stem in ((False,"stag-beetle"),(True,"scorpion")):
        export_animal(directory,stem,*build(scorpion),.051,
                      lambda point: pigment(scorpion,point),gait,("walk","defend"),("defend",))
