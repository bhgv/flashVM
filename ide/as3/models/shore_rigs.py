#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original shore crab and jumping spider. Y is up, forward is positive Z.
Авторские береговой краб и паук-скакун. Y вверх, Z вперёд.
"""
import math
from animal_rigs import export_animal
from arthropods import limb


# EN: Give the crab a broad shield, stalked eyes and independent movable
# pincers. The spider has a striped abdomen, raised head and paired palps.
# RU: У краба широкий щит, глаза на стебельках и подвижные клешни.
# У паука полосатое брюшко, высокая головогрудь и парные педипальпы.
def body(crab):
    bones = [("root",-1,(0,.415,0))]
    if crab:
        parts = [((0,.441,0),(.782,.326,.582)),((0,.346,.085),(.666,.248,.544))]
    else:
        parts = [((0,.534,-.446),(.456,.412,.559)),((0,.506,.319),(.436,.398,.438))]
        bones.append(("head",0,(0,.482,.084)))
    for side,s in (("L",1),("R",-1)):
        if crab:
            eye = (s*.265,.615,.351)
            tip = (s*.299,.822,.476)
            limb(parts,eye,tip,.086,.07)
            parts.append((tip,(.098,.114,.106)))
            bones.append(("eye_"+side,0,eye))
            pivot = (s*.431,.39,.322)
            elbow = (s*.977,.446,.72)
            palm = (s*.867,.55,1.016)
            claw = (s*.706,.598,1.083)
            limb(parts,pivot,elbow,.141,.116)
            limb(parts,elbow,palm,.124,.159)
            parts.append((palm,(.24,.206,.238)))
            limb(parts,(s*.968,.552,1.117),(s*.768,.615,1.473),.142,.058)
            limb(parts,claw,(s*.501,.626,1.367),.117,.05)
            bones.append(("arm_"+side,0,pivot))
            bones.append(("palm_"+side,len(bones)-1,elbow))
            bones.append(("finger_"+side,len(bones)-1,claw))
        else:
            parts.extend([((s*.139,.637,.693),(.14,.155,.138)),
                          ((s*.342,.632,.551),(.081,.104,.084))])
            pivot = (s*.182,.338,.599)
            limb(parts,pivot,(s*.208,.292,.836),.093,.104)
            bones.append(("palp_"+side,1,pivot))
    return parts,bones


# EN: Each leg has two rotating segments. Splay the front and back pairs to
# separate the feet. Keep the crab's walking legs clear of the pincers.
# RU: У каждой ноги два вращающихся звена. Развести крайние пары в стороны,
# у краба оставить место для клешней перед передней парой.
def build(crab):
    parts,bones = body(crab)
    for side,s in (("L",1),("R",-1)):
        for i in range(4):
            t = 1-i*2/3
            if crab:
                pivot = (s*(.576-.095*t*t),.373,.271*t-.105)
                knee = (s*(1.106-.143*t*t),.471,.546*t-.194)
                foot = (s*(1.464-.213*t*t),.091,.824*t-.309)
            else:
                pivot = (s*.27,.392,.304*t+.098)
                knee = (s*(.825-.147*t*t),.644+.082*t,.737*t+.071)
                foot = (s*(1.082-.323*t*t),.096,1.205*t+.069)
            limb(parts,pivot,knee,.095,.074)
            limb(parts,knee,foot,.081,.052)
            limb(parts,foot,(foot[0]+s*.099,.057,foot[2]+t*.044),.053,.046)
            bones.append((f"hip{i}_{side}",0,pivot))
            bones.append((f"knee{i}_{side}",len(bones)-1,knee))
    return parts,bones


# EN: Color the shell, eye caps, wing-like stripes and leg bands in model space.
# RU: Разметить панцирь, глаза, рисунок на брюшке и полосы ног в координатах модели.
def paint(crab,point):
    x,y,z = point
    x = abs(x)
    if crab:
        if y > .791 and z > .336 and x < .433:
            return 0x182b48 if y < .908 else 0xc3eeff
        if z > 1.31 or y < .151:
            return 0xffe6b4
        if z > .884:
            return 0xe94e39 if y > .51 else 0xff9557
        if x > .766:
            return 0x8c3541 if y > .459 else 0xd55c3b
        if y > .56:
            return 0xffb858 if abs(z+.26*x)<.064 or abs(z+.32)<.06 else 0xef6c37
        return 0x993636 if y > .34 else 0xfcc178
    if y > .523 and ((z > .717 and x < .27) or (.32 < x < .43 and .57 < z < .654)):
        return 0x9fe5f5 if y > .733 and x < .151 else 0x15162f
    if x > .481:
        return 0xefa151 if (x+y*.3)%.266 < .11 else 0x392b50
    if z > .715 or y < .295:
        return 0xfcb85b
    if z < -.102:
        return 0x3e285c if (z-.45*x)%.25 < .143 else 0x40b5bc
    return 0x473467 if y < .707 else 0x28a1ad


# EN: Alternate support groups. The crab sidesteps and closes its claws,
# the spider raises its front legs and bobs its palps in the display.
# RU: Чередовать группы опорных ног. Краб шагает боком и смыкает клешни,
# паук поднимает передние ноги и шевелит педипальпами при демонстрации.
def motion(crab,kind,name,phase):
    zero = (0,0,0)
    side = -1 if name.endswith("_R") else 1
    if kind == "walk":
        if name == "root":
            return ((.11 if crab else 0)*math.sin(phase),.009*(1-math.cos(4*phase)),0),zero
        if name.startswith(("hip","knee")):
            group = (-1)**int(name.split("_")[0][-1])*side
            reach = group*math.sin(2*phase)
            lift = max(0,group*math.cos(2*phase))
            if name.startswith("hip"):
                return zero,(0,0 if crab else -side*10*reach,side*11*lift)
            return zero,(0,0,10*reach if crab else -side*5*lift)
        return zero,zero
    up = .5*(1-math.cos(phase))
    wave = up*math.cos(4*phase)
    if name.startswith("finger"):
        return zero,(0,side*(15*up+8*wave),0)
    if name.startswith("eye"):
        return zero,(-10*up,0,-side*10*wave)
    if name.startswith("arm"):
        return zero,(-25*up,side*6*up,side*18*up)
    if name.startswith("palm"):
        return zero,(-12*up,-side*7*wave,0)
    if name == "head":
        return zero,(-9*up,10*wave,0)
    if name.startswith("hip0") and not crab:
        return zero,(-36*up,side*4*wave,side*17*up)
    if name.startswith("palp"):
        return zero,(-24*up+9*wave,side*12*wave,0)
    return zero,zero


# EN: Export both models in the common rig and clip formats.
# RU: Вывести обе модели в общих форматах рига и движения.
def generate_shore(directory):
    for crab,stem in ((True,"shore-crab"),(False,"jumping-spider")):
        export_animal(directory,stem,*build(crab),.057,lambda p: paint(crab,p),
                      lambda kind,name,t: motion(crab,kind,name,t),("walk","defend"),("defend",))
