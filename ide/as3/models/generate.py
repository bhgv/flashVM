#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Original low-poly model sources / Исходные авторские low-poly модели."""
from pathlib import Path
import math

HERE = Path(__file__).resolve().parent
COLORS = {'ink':'426184','ocean':'28bfc4','coral':'ff694e','gold':'ffc857',
          'sand':'ffdcaa','ivory':'f3faff','skin':'e6ac8b','hair':'503044',
          'cloth':'347f89','pants':'293b59','boot':'394252','eye':'24304b'}
def num(x):
    return f'{x:.3f}'.rstrip('0').rstrip('.') or '0'

class Mesh:
    def __init__(self):
        self.v, self.f = [], []
    def point(self, x, y, z, bone=0):
        self.v.append((x,y,z,bone))
        return len(self.v)-1
    def face(self, a,b,c,mat):
        self.f.append((a,b,c,mat))
    def ring(self,y, rx, rz, n, x=0,z=0,bone=0):
        return [self.point(x+rx*math.cos(2*math.pi*i/n),y,
                           z+rz*math.sin(2*math.pi*i/n),bone) for i in range(n)]
    def connect(self,a,b,material):
        for i in range(len(a)):
            j=(i+1)%len(a)
            self.face(a[i],a[j],b[j],material)
            self.face(a[i],b[j],b[i],material)
    def cap(self,r,material,reverse=False):
        for i in range(1,len(r)-1):
            self.face(r[0],r[i+1] if reverse else r[i],r[i] if reverse else r[i+1],material)
    def loft(self, rings, materials, n=8, x=0,z=0,bone=0):
        rs=[self.ring(y,rx,rz,n,x,z,bone) for y,rx,rz in rings]
        self.cap(rs[0],materials[0],True)
        for i in range(len(rs)-1):
            self.connect(rs[i],rs[i+1],materials[i])
        self.cap(rs[-1],materials[-1])
    def limb(self,a,b,r1,r2,material,bone=0,n=6):
        # EN: Cross-sections perpendicular to the actual limb axis.
        # RU: Сечения перпендикулярны оси конечности.
        axis=[b[i]-a[i] for i in range(3)]
        length=math.sqrt(sum(t*t for t in axis))
        axis=[t/length for t in axis]
        u=[axis[1],-axis[0],0]
        if abs(u[0])+abs(u[1])<.001: u=[1,0,0]
        length=math.sqrt(sum(t*t for t in u))
        u=[t/length for t in u]
        v=[axis[1]*u[2]-axis[2]*u[1],axis[2]*u[0]-axis[0]*u[2],axis[0]*u[1]-axis[1]*u[0]]
        rings=[]
        for p,r in ((a,r1),(b,r2)):
            rings.append([self.point(*(p[k]+r*(u[k]*math.cos(2*math.pi*i/n)+v[k]*math.sin(2*math.pi*i/n)) for k in range(3)),bone) for i in range(n)])
        self.connect(*rings,material)
        self.cap(rings[0],material,True); self.cap(rings[1],material)

    def obj(self,name):
        text=['# Copyright (c) 2026 bhgv','# Original model / Авторская модель','mtllib palette.mtl','o '+name]
        text += ['v '+' '.join(map(num,v[:3])) for v in self.v]
        old=None
        for a,b,c,mat in self.f:
            if old!=mat: text.append('usemtl '+mat); old=mat
            text.append(f'f {a+1} {b+1} {c+1}')
        (HERE/name).mkdir(exist_ok=True)
        (HERE/name/(name+'.obj')).write_text('\n'.join(text)+'\n')

def yacht():
    m=Mesh()
    # Full sculpted hull, narrow bow, transom and fine waterline.
    rim=[(2.7,0), (1.7,.58),(.4,.83),(-1.25,.78),(-2.2,.46),(-2.2,-.46),(-1.25,-.78),(.4,-.83),(1.7,-.58)]
    rings=[]
    for y,k in ((-.66,.57),(-.17,.92),(.12,1),(.26,.97)):
        rings.append([m.point(x*k,y,z*k) for x,z in rim])
    m.cap(rings[0],'ink',True)
    for i,mat in enumerate(('ink','coral','ivory')): m.connect(rings[i],rings[i+1],mat)
    m.cap(rings[-1],'sand')
    m.loft([(.26,.6,.51),(.50,.45,.43),(.62,.31,.31)],['ink','ivory'],6,x=-.72)
    m.limb((.12,.24,0),(.12,3.98,0),.052,.035,'ink',n=4)
    m.limb((.1,.53,0),(-1.97,.53,0),.047,.031,'ink',n=4)
    # EN/RU: Curved sails with broad panels / Изогнутые паруса.
    for side,top,base,material in ((-1,3.82,2.1,'ivory'),(1,3.16,2.42,'gold')):
        rows=[]
        for h,w in ((.58,base),(1.50,base*.71),(2.39,base*.38),(top,.04)):
            rows.append([m.point(.12+side*w*t,h,.37*math.sin(math.pi*t)*(w/base)) for t in (0,.5,1)])
        for row in range(3):
            for i in range(2):
                a,b=rows[row],rows[row+1]
                m.face(a[i],a[i+1],b[i+1],material); m.face(a[i],b[i+1],b[i],material)
    a=m.point(.12,3.99,0); b=m.point(-.65,3.89,.16); c=m.point(.12,3.73,0)
    m.face(a,b,c,'coral')
    m.obj('boat')

def lighthouse():
    m=Mesh()
    m.loft([(-.35,1.67,1.48),(-.12,1.59,1.35),(.22,1.18,1.04)],['ink','sand'],8)
    m.loft([(.22,.68,.68),(.42,.68,.68),(.92,.56,.56),(1.40,.51,.51),
            (1.91,.46,.46),(2.40,.41,.41),(2.65,.42,.42)],
           ['ink','ivory','coral','ivory','coral','ivory'],8)
    m.loft([(2.65,.77,.77),(2.78,.78,.78),(2.89,.54,.54)],['ink','gold'],8)
    m.loft([(2.89,.46,.46),(3.36,.46,.46),(3.47,.62,.62)],['gold','ink'],8)
    m.loft([(3.47,.62,.62),(3.63,.40,.40),(3.88,.045,.045)],['coral','coral'],8)
    # Closed door and two floor windows, facing the observation side.
    for y,rx,ry,z,mat in ((.49,.14,.24,.68,'ink'),(1.19,.095,.15,.55,'gold'),(2.03,.085,.13,.47,'gold')):
        a,b,c,d=[m.point(x,yy,z) for x,yy in ((-rx,y-ry),(rx,y-ry),(rx,y+ry),(-rx,y+ry))]
        m.face(a,b,c,mat);m.face(a,c,d,mat)
    m.obj('beacon')

# EN/RU: SMD reference pose hierarchy; XYZ here is Y-up, file uses Z-up.
# Иерархия эталонной позы SMD; здесь Y вверх, в файле Z вверх.
BONES=[
 ('root',-1,(0,0,0)),('pelvis',0,(0,1.02,0)),('spine',1,(0,1.32,0)),
 ('neck',2,(0,1.57,0)),('head',3,(0,1.70,0)),
 ('upper_arm_L',2,(.20,1.46,0)),('forearm_L',5,(.43,1.23,0)),('hand_L',6,(.60,1.04,0)),
 ('upper_arm_R',2,(-.20,1.46,0)),('forearm_R',8,(-.43,1.23,0)),('hand_R',9,(-.60,1.04,0)),
 ('thigh_L',1,(.105,.99,0)),('shin_L',11,(.13,.53,0)),('foot_L',12,(.13,.11,0)),
 ('thigh_R',1,(-.105,.99,0)),('shin_R',14,(-.13,.53,0)),('foot_R',15,(-.13,.11,0))]
def xyz(p): return (p[0],-p[2],p[1])


# EN: Emit a complete bind at time zero, then changed local rows for a left-arm
#     wave. Angles around file Y are negative for a positive turn around viewer Z.
# RU: Вывести полный bind при time 0, затем изменения локальных поз взмаха.
#     Повороту вокруг Z просмотрщика соответствует отрицательный угол вокруг Y файла.
def wave():
    samples = [(0, 0, 0), (27, 38, 0), (56, 68, 12), (56, 82, 17),
               (56, 56, -15), (56, 82, 17), (56, 68, 12), (27, 38, 0), (0, 0, 0)]
    previous = {}
    for time, arm in enumerate(samples):
        yield f'time {time}'
        for index, (_, parent, position) in enumerate(BONES):
            offset = position
            if parent >= 0:
                offset = tuple(position[k] - BONES[parent][2][k] for k in range(3))
            angle = -math.radians(arm[index - 5]) if 5 <= index <= 7 else 0
            values = xyz(offset) + (0, angle or 0, 0)
            row = f'{index} ' + ' '.join(map(num, values))
            if previous.get(index) != row:
                yield row
                previous[index] = row


# EN: Build the weighted reference mesh and its in-file gesture samples.
# RU: Создать эталонную сетку с весами и встроенной последовательностью поз.
def woman():
    m=Mesh()
    m.loft([(.94,.19,.12),(1.08,.22,.13),(1.20,.15,.10)],['pants','cloth'],8,bone=1)
    m.loft([(1.17,.15,.105),(1.34,.19,.12),(1.49,.215,.105),(1.54,.12,.08)],['cloth','cloth','cloth'],8,bone=2)
    m.limb((0,1.51,0),(0,1.68,0),.070,.064,'skin',3)
    m.loft([(1.64,.073,.075),(1.70,.107,.099),(1.81,.118,.10),(1.89,.08,.075)],['skin','skin','skin'],8,bone=4)
    # EN/RU: Hair crown and tapered side locks / Волосы и боковые пряди.
    m.loft([(1.79,.124,.111),(1.88,.119,.10),(1.94,.04,.045)],['hair','hair'],8,z=-.018,bone=4)
    for side in (-1,1):
        m.limb((side*.101,1.84,-.015),(side*.106,1.62,-.058),.047,.028,'hair',4,5)
        # Eye accents on the front plane of the head.
        x=side*.044
        a,b,c,d=[m.point(xx,yy,.097,4) for xx,yy in ((x-.021,1.785),(x+.021,1.785),(x+.021,1.771),(x-.021,1.771))]
        m.face(a,b,c,'eye');m.face(a,c,d,'eye')
    a,b,c=[m.point(x,y,z,4) for x,y,z in ((-.026,1.719,.094),(.026,1.719,.094),(0,1.712,.101))]
    m.face(a,b,c,'coral')
    for upper,lower,hand,thigh,shin,foot in ((5,6,7,11,12,13),(8,9,10,14,15,16)):
        a,b,c=[BONES[i][2] for i in (upper,lower,hand)]
        sign=1 if a[0]>0 else -1
        m.limb(a,b,.088,.062,'cloth',upper)
        m.limb(b,c,.060,.038,'skin',lower)
        m.limb(c,(c[0]+sign*.058,c[1]-.065,.006),.042,.029,'skin',hand,5)
        a,b,c=[BONES[i][2] for i in (thigh,shin,foot)]
        m.limb(a,b,.109,.072,'pants',thigh)
        m.limb(b,c,.077,.048,'pants',shin)
        m.limb((c[0],.115,-.024),(c[0],.07,.145),.064,.057,'boot',foot)
    lines=['version 1','nodes']+[f'{i} "{name}" {parent}' for i,(name,parent,p) in enumerate(BONES)]
    lines += ['end', 'skeleton']
    lines.extend(wave())
    lines+=['end','triangles']
    for a,b,c,mat in m.f:
        # EN: Actual standard SMD material and skin weights (one joint here).
        # RU: Материал и веса SMD (здесь одна кость на вершину).
        lines.append(mat)
        pa,pb,pc=[m.v[i] for i in (a,b,c)]
        u=[pb[i]-pa[i] for i in range(3)];v=[pc[i]-pa[i] for i in range(3)]
        normal=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        length=math.sqrt(sum(n*n for n in normal)) or 1
        norm=xyz(tuple(n/length for n in normal))
        for p in (pa,pb,pc):
            lines.append(f'{p[3]} '+' '.join(map(num,xyz(p[:3])+norm)) + f' 0 0 1 {p[3]} 1')
    lines.append('end')
    (HERE/'woman').mkdir(exist_ok=True)
    (HERE/'woman/woman.smd').write_text('\n'.join(lines)+'\n')
    print('woman:',len(m.v),len(m.f),'triangles',len(BONES),'bones')
if __name__=='__main__':
    yacht(); lighthouse(); woman()
    palette = '# Copyright (c) 2026 bhgv\n'+'\n'.join(
        'newmtl '+k+'\nKd '+' '.join(num(int(v[i:i+2],16)/255) for i in (0,2,4)) for k,v in COLORS.items())+'\n'
    for name in ('boat','beacon'):
        (HERE/name/'palette.mtl').write_text(palette)
