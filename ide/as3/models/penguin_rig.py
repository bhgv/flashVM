#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Original emperor penguin with separate walking and swimming poses.
Авторская модель императорского пингвина с отдельными ходьбой и плаванием.
"""
import math
from animal_rigs import export_animal

STEP = .037  # EN/RU: Isosurface lattice spacing / Шаг сетки изоповерхности.


# EN: Upright fusiform torso in Y-up, +Z forward. Flippers have three
# independent segments; feet, beak and tail retain their own pivots.
# RU: Веретенообразное вертикальное туловище, Y вверх, +Z вперёд.
# По три звена ласт, отдельные оси лап, клюва и хвоста.
def anatomy():
    parts = [
        ((0,.69,0),(.30,.49,.30)),
        ((0,.99,.015),(.235,.325,.235)),
        ((0,1.255,.064),(.184,.213,.174)),
        ((0,1.375,.09),(.167,.157,.157)),
        ((0,1.315,.249),(.079,.058,.17)),
        ((0,1.309,.364),(.041,.032,.093)),
        ((0,.30,-.24),(.124,.139,.235)),
        ((0,.208,-.37),(.079,.083,.15)),
    ]
    bones = [
        ("root",-1,(0,.68,0)),
        ("body",0,(0,.91,.008)),
        ("neck",1,(0,1.128,.045)),
        ("head",2,(0,1.323,.079)),
        ("bill",3,(0,1.315,.23)),
        ("tail",0,(0,.34,-.212)),
    ]
    for side,sign in (("L",1),("R",-1)):
        first = len(bones)
        bones.extend([
            ("flipper_"+side,1,(sign*.219,1.043,.005)),
            ("mid_"+side,first,(sign*.37,.773,.003)),
            ("tip_"+side,first+1,(sign*.444,.488,-.063)),
            ("hip_"+side,0,(sign*.149,.377,.035)),
            ("foot_"+side,first+3,(sign*.148,.145,.081)),
        ])
        parts.extend([
            ((sign*.275,.934,.008),(.111,.235,.109)),
            ((sign*.375,.741,-.023),(.087,.225,.083)),
            ((sign*.444,.531,-.056),(.061,.144,.069)),
            ((sign*.465,.43,-.088),(.042,.083,.048)),
            ((sign*.13,.265,.022),(.116,.175,.125)),
            ((sign*.147,.134,.11),(.116,.075,.181)),
            ((sign*.147,.108,.229),(.112,.051,.096)),
        ])
    return parts,bones


# EN: Chest bib, gold ear patches, dusky back and lighter breast; the bill
# has an orange lower stripe and the edges of flippers remain dark.
# RU: Светлая грудь, золотые пятна ушей, тёмная спина; оранжевая полоса
# клюва и тёмные кромки ласт.
def coat(point):
    x,y,z = point
    if y < .194:
        return 0x4c4946
    if y > 1.24 and z > .246:
        if y < 1.319 and z < .398:
            return 0xd37f28
        return 0x22292c
    if 1.08 < y < 1.36 and abs(x) > .12 and z > .035:
        return 0xeec75c if y > 1.17 else 0xf0dcb0
    if y < 1.17 and z > .085 and abs(x) < .274-.055*max(0,y-.70):
        return 0xf0f0e5
    if abs(x) > .3 and z > .02:
        return 0x59666e
    return 0x2d3539 if z < .05 else 0x172327


# EN: Waddle has alternating feet and opposing roll. Dive rotates about
# the body's central root and strokes flippers in phase with delayed tips.
# RU: При ходьбе лапы чередуются, туловище отклоняется в противофазе.
# Нырок вращается вокруг центра тела; кончики ласт запаздывают.
def pose(kind,name,phase):
    wave = math.sin(phase)
    side = 1 if name.endswith("_L") else -1
    zero = (0,0,0)
    if kind == "waddle":
        if name == "root":
            return (.051*wave,.023*(1-math.cos(2*phase)),0),(0,3*wave,-8*wave)
        if name == "head":
            return zero,(2*math.cos(2*phase),-3*wave,5*wave)
        if name.startswith("hip_"):
            return zero,(20*side*wave,0,0)
        if name.startswith("foot_"):
            return (0,.040*max(0,side*wave),0),(-15*side*wave,0,0)
        if name.startswith("flipper_"):
            return zero,(-6*side*wave,0,side*(7+3*math.cos(phase)))
        if name == "tail":
            return zero,(0,-8*wave,0)
        return zero,zero
    stroke = 2*phase
    plunge = (1-math.cos(phase))*.5
    if name == "root":
        return (0,-.26*plunge,0),(72*plunge,0,5*wave)
    if name == "head":
        return zero,(-11*plunge,0,0)
    if name.startswith("flipper_"):
        return zero,(18*math.cos(stroke),0,side*(10+25*math.sin(stroke)))
    if name.startswith("mid_"):
        return zero,(8*math.cos(stroke-.45),0,side*15*math.sin(stroke-.45))
    if name.startswith("tip_"):
        return zero,(7*math.cos(stroke-.9),0,side*12*math.sin(stroke-.9))
    if name.startswith("hip_"):
        return zero,(25*plunge+9*side*wave,0,0)
    if name.startswith("foot_"):
        return zero,(-16*plunge-7*side*wave,0,0)
    if name == "tail":
        return zero,(11*math.sin(stroke-.9),0,0)
    return zero,zero


# EN: Emit the complete matched file family in penguin's own directory.
# RU: Записать комплект совместимых форматов в собственную папку пингвина.
def generate_penguin(directory):
    export_animal(directory,"emperor-penguin",*anatomy(),STEP,coat,pose,
                  ("waddle","dive"),("dive",))
