# Copyright (c) 2027 bhgv
"""Full Acclaim frames for the viewer's Y-up, XYZ degree profile.
Полные кадры Acclaim для профиля просмотрщика с Y вверх и углами XYZ в градусах.
"""
import math
from human_glb import rotation
from rig_assets import number


# EN: Convert the pose generator's ZXY quaternion to fixed-axis XYZ
# channels. At a pole absorb the lost Z channel into X.
# RU: Перевести кватернион ZXY генератора поз в каналы неподвижных
# осей XYZ. На полюсе включить потерянный угол Z в угол X.
def channels(angles):
    x,y,z,w = rotation(angles)
    sine = 2*(w*y-z*x)
    if abs(sine) >= 1-1e-12:
        return (2*math.degrees(math.atan2(x,w)),math.copysign(90,sine),0)
    return tuple(map(math.degrees,(
        math.atan2(2*(w*x+y*z),1-2*(x*x+y*y)),
        math.asin(sine),
        math.atan2(2*(w*z+x*y),1-2*(y*y+z*z)))))


# EN: Sample the same callback as GLB. The active rig supplies the bind
# positions, so root translations are displacements and all other rows
# contain just three angles. Duplicate the first pose at the seam.
# RU: Взять те же движения, что и в GLB. Исходные позиции задаёт модель.
# Перенос корня задаётся смещением, в остальных строках по три угла.
# Повторить первую позу на стыке.
def write_amc(path,bones,seconds,callback):
    steps = int(round(120*seconds))
    with path.open("w",encoding="ascii",newline="\n") as out:
        out.write("# Y-up, 120 Hz, TX TY TZ RX RY RZ, zero axes\n:FULLY-SPECIFIED\n:DEGREES\n")
        for frame in range(steps+1):
            phase = 2*math.pi*(frame%steps)/steps
            out.write(str(frame+1)+"\n")
            for name,parent,_ in bones:
                translation,angles = callback(name,phase)
                row = channels(angles)
                if parent < 0:
                    name = "root"
                    row = tuple(translation)+row
                out.write(name+" "+" ".join(map(number,row))+"\n")
