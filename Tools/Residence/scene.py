"""Bake Aster's dimensioned construction and furnishings for BuildResidence.
Run using the Python interpreter included with UE 5.8. Units are centimetres.
"""
import json
import random
from math import pi, sin, cos, degrees, radians
from pathlib import Path
from geometry import write_mesh
from furniture import furnish
from kitchen import furnish_kitchen

output = Path(__file__).resolve().parents[2]/'Saved'/'Residence'
output.mkdir(exist_ok=True, parents=True)
rng = random.Random(3107)
palette = {}


def finish(name, color, rough=.55, texture='', metal=0, emit=0):
    palette[name] = dict(color=color, rough=rough, texture=texture, metal=metal, emit=emit)


finish('Marble','ffffff',.23,'Marble')
finish('Oak','ffffff',.39,'Oak')
finish('Smoked','947c70',.38,'Oak')
finish('Walnut','f7ede5',.42,'Walnut')
finish('DarkWood','8d7771',.36,'Walnut')
finish('Chalk','f9efe1',.79,'Paint')
finish('Sage','abbaaa',.78,'Paint')
finish('Blush','d5a38d',.76,'Paint')
finish('Sofa','f1e4d0',.86,'Linen')
finish('Juniper','45675c',.86,'Linen')
finish('Cognac','c0754d',.79,'Linen')
finish('ArtA','ffffff',.68,'ArtA')
finish('ArtB','ffffff',.68,'ArtB')
finish('Rug','ffffff',.92,'Rug')
finish('Linen','cebca7',.9,'Linen')
finish('CreamFabric','fff4df',.93,'Linen')
finish('RustFabric','ba5b38',.94,'Linen')
finish('OliveFabric','737345',.94,'Linen')
finish('CharcoalFabric','383733',.92,'Linen')
finish('Brass','d6aa70',.27,metal=.83)
finish('Bronze','8c6851',.36,metal=.75)
finish('Mirror','e5ebec',.12,metal=1)
finish('Screen','111922',.095,metal=.38)
finish('Glass','93b4bd',.12)
finish('Glow','ffdfa7',.29,emit=5)
finish('Ivory','ede4d4',.37)
finish('Sand','c9b49a')
finish('Clay','aa5539')
finish('Leather','ac6943',.39)
finish('Moss','465333')
finish('Leaf','78824a')
finish('Forest','243d2d')
finish('Ink','262a2a',.38)
finish('Black','121417',.33)
finish('White','f6f4ec',.42)
finish('Concrete','bcafa1',.78,'Paint')
finish('SkyGlass','708b96',.26,metal=.28)
finish('Haze','9eaeb0',.65)
finish('Foliage','576a4e',.88)
finish('Canopy','ffffff',.97,'Canopy',emit=.2)
finish('Limestone','ede8d9',.79,emit=.17)
finish('Balcony','a3b3b5',.29,metal=.12,emit=.12)
finish('Sunshade','c4a17b',.48,emit=.1)


class Scene:
    def __init__(self):
        self.folder = 'Shell'
        self.parts = {}
        self.doors = {}
        self.lights = []

    def part(self, shape, label, mat, center, size, r, rot, solid, uv, group):
        assert mat in palette, (mat, label)
        if mat == 'Glow':
            group = 'Lamp'
        p = dict(shape=shape, label=label, mat=mat, center=center, size=size, r=r, rot=rot,
                 solid=solid, uv=uv, group=group)
        self.parts.setdefault(self.folder, []).append(p)

    def box(self, label, mat, center, size, r=0, rot=(0,0,0), solid=False, uv=None, group=''):
        self.part('box',label,mat,center,size,r,rot,solid,uv,group)

    def cyl(self, label, mat, center, size, rot=(0,0,0), solid=False, uv=None, group='', r=0):
        self.part('cyl',label,mat,center,size,r,rot,solid,uv,group)

    def ball(self, label, mat, center, size, rot=(0,0,0), solid=False, uv=None, group=''):
        self.part('ball',label,mat,center,size,0,rot,solid,uv,group)

    def light(self,name,pos,power,radius,day=False):
        self.lights.append(dict(name=name,pos=pos,power=power,radius=radius,day=day))

    def save(self):
        meshes = []
        for name, parts in self.parts.items():
            door = self.doors.get(name,{})
            origin = door.get('origin', tuple(round(sum(p['center'][i] for p in parts)/len(parts),1) for i in range(3)))
            collision = [{k:p[k] for k in ('size','rot','center')} for p in parts if p['solid']]
            env = name in ('Gardens','Skyline','Neighbourhood')
            folder = 'Exterior' if env else 'Architecture' if name in ('Walls','Floor','Window','Ceiling','Moulding','Glass','Deck','Railing') else 'Sliding doors' if door else 'Interior'
            shadow = name not in ('Glass','Skyline','Gardens','Neighbourhood','Indirect')
            row = dict(name=name,folder=folder,origin=origin,collision=collision,shadow=shadow,
                       df=0 if env or not shadow or door else .8)
            row.update(door)
            meshes.append(row)
            write_mesh(output/(name+'.bin'),parts,origin)
        data = dict(meshes=meshes, materials=palette, lights=self.lights)
        (output/'scene.json').write_text(json.dumps(data,indent=2), encoding='utf-8')
        print(len(meshes),'assemblies,',sum(map(len,self.parts.values())),'parts,',
              sum(len(m['collision']) for m in meshes),'colliders,',len(self.lights),'lights')


s = Scene()
b, c, oval = s.box, s.cyl, s.ball

# A 10.50 m x 12.45 m single-level apartment with flush thresholds.
s.folder = 'Floor'
b('Slab','Marble',(525,182.5,-10),(1050,1245,20),solid=True,group='Floor')
s.folder = 'Walls'
def wall(p,d):
    b('Plaster','Chalk',p,d,solid=True,group='Wall')
wall((-9,182.5,152.5),(18,1281,305))
wall((525,-449,152.5),(1050,18,305))
wall((525,814,152.5),(1050,18,305))
wall((538,587,152.5),(14,436,305))
for lo,hi in [(0,244),(364,568),(692,1050)]:
    wall(((lo+hi)/2,362,152.5),(hi-lo,14,305))
for x,w in [(304,120),(630,124)]:
    wall((x,362,270),(w,14,70))
s.folder = 'Moulding'
for y in (-438.8,803.8):
    b('Skirting','Ivory',(525,y,5),(1050,2.4,10),.4)
for y in (353.8,370.2):
    for lo,hi in [(0,239),(369,530),(546,563),(697,1050)]:
        b('Skirting','Ivory',((lo+hi)/2,y,5),(hi-lo,2.4,10),.3)
for x in [1.2,546.2]:
    b('Skirting','Ivory',(x,587,5),(2.4,436,10),.3)
# Walnut pocket doors with recessed pulls and a narrow brass reveal on both faces.
for x,w,k,sign in [(304,120,'Bath',-1),(630,124,'Bedroom',1)]:
    s.folder='Moulding'
    for a in (-1,1):
        b('Jamb','Walnut',(x+a*(w/2+1),362,118),(6,18,236),.38,solid=True)
    b('Lintel','Walnut',(x,362,236),(w+8,18,6),.35)
    b('Running track','Bronze',(x,362,.3),(w,5,.6))
    s.folder=k+'Panel'
    s.doors[s.folder]=dict(origin=(x,362,116.5),travel=(sign*(w+6),0,0),title=k)
    b('Slider','Walnut',(x,362,116.5),(w-3,4.4,232),.55,solid=True)
    for side in (-1,1):
        for i in (-1,1):
            b('Reveal','Brass',(x+i*(w*.5-18),362+side*2.27,116.5),(.58,.2,231))
        px=x-sign*(w/2-10)
        b('Pull','Ink',(px,362+side*2.36,106),(4,.5,26),.2)
        b('Grip','Brass',(px,362+side*2.73,106),(1.3,.6,22),.25)

s.folder='Ceiling'
b('Ceiling','White',(525,182.5,315),(1050,1245,20),solid=True)
for x,y,w,d in [(694,-45,605,722),(797,587,454,378),(266,588,471,375),(193,-43,332,716)]:
    b('Coffer','Ivory',(x,y,301.5),(w,d,7),1.5)
    for sign in (-1,1):
        b('Cove','Glow',(x+sign*(w/2-5),y,297.85),(1.65,d-8,.5))
        b('Cove','Glow',(x,y+sign*(d/2-4.8),297.85),(w-9,1.6,.5))
        for j in (-1,1):
            pos=(x+sign*(w/2-61), y+j*(d/2-65))
            c('Trim','Ink',(*pos,297.6),(12,12,1.2))
            c('Downlight','Glow',(*pos,296.9),(8.5,8.5,.5))

# West facade, sliding terrace panel and a continuous balcony.
s.folder='Window'
b('Header','Chalk',(1056,182.5,293),(12,1245,24),solid=True)
for y in [-440,-270,-100,71,205,355,510,658,805]:
    b('Mullion','Ink',(1053,y,141),(10,5,282),.32,solid=True)
for z in (1,280):
    b('Track','Ink',(1053,182.5,z),(12,1245,2))
s.folder='Glass'
for a,d in [(-440,71),(205,805)]:
    b('Fixed glazing','Glass',(1054,(a+d)/2,140),(1.3,d-a,280),solid=True)
s.folder='TerracePanel'
s.doors[s.folder]=dict(origin=(1047,138,140),travel=(0,140,0),title='Terrace')
b('Sliding glass','Glass',(1047,138,140),(1.2,134,278),solid=True)
for y in (73,203):
    b('Stile','Ink',(1047,y,140),(5,5,279),.4)
for z in (3,277):
    b('Rail','Ink',(1047,138,z),(5,134,5),.5)
for t in (-1,1):
    for z in (94,133):
        b('Pull bracket','Brass',(1047+t*4,83,z),(8,2,2))
    c('Handle','Brass',(1047+t*8,83,113.5),(2.5,2.5,42))
s.folder='Curtains'
for edge,sign in [(-436,1),(351,-1),(374,1),(800,-1)]:
    for i in range(13):
        y=edge+i*sign*5.4
        c('Pleated voile','CreamFabric',(1026+2.9*sin(i*1.92),y,148),(9,8,291-i%3),r=1.2)
s.folder='Deck'
b('Terrace slab','Concrete',(1185,182.5,-13),(270,1245,20),solid=True)
for i in range(16):
    b('Deck','Walnut',(1058.4+i*16.875,182.5,-1.6),(16.56,1245,2.8),.3,uv=(.13,5.5))
s.folder='Railing'
for y in (-438,803):
    b('Return','Concrete',(1185,y,56),(270,5,112),1,solid=True)
b('Parapet','Concrete',(1315,182.5,14),(10,1245,28),.65,solid=True)
b('Top rail','Ink',(1315,182.5,112),(6,1245,6),.8)
for i in range(110):
    b('Baluster','Bronze',(1315,-435+i*11.33,67),(3,2.2,84))
# One continuous blocking shape for the rail.
s.folder='Glass'
b('Balustrade','Glass',(1312,182.5,67),(1,1240,85),solid=True)
s.folder='Deck'
for y in [-416,783]:
    b('Edge pier','Ivory',(1294,y,153),(38,38,306),1,solid=True)
b('Eave','Concrete',(1185,182,318),(270,1245,26))
b('Fascia','Bronze',(1321,182,317),(4,1245,21))
for x in [1070,1290]:
    b('Soffit','Walnut',(x,182,303),(37,1245,4))
for y,side in [(-295,-1),(-86,1)]:
    b('Bench','Walnut',(1147,y,30),(78,69,9),2,solid=True)
    b('Seat','CreamFabric',(1147,y,41),(76,65,15),6)
    b('Back','Linen',(1147,y+side*29,64),(76,13,46),5,rot=(-side*9,0,0))
    b('Cushion','OliveFabric',(1160,y+side*16,62),(39,14,36),6,rot=(-side*13,0,8))
    for dx in (-32,32):
        for dy in (-28,28):
            c('Foot','Bronze',(1147+dx,y+dy,14),(3,3,28))
c('Table base','Ivory',(1147,-191,22),(30,30,44),r=2,solid=True)
c('Side table','Marble',(1147,-191,46),(61,61,5),r=1)
c('Bowl','Clay',(1147,-191,52),(21,21,8),r=3)
for y in [-318,646]:
    b('Planter','Sand',(1260,y,24),(63,166,48),4,solid=True)
    b('Compost','DarkWood',(1260,y,48),(53,156,2))
    for i in range(10):
        for j in range(4):
            oval('Blade',rng.choice(['Leaf','Moss','Forest']),(1260+rng.uniform(-14,14),y-70+i*15,67+rng.uniform(0,11)),(7,13,rng.uniform(41,74)),rot=(rng.uniform(-20,20),rng.uniform(-29,29),i*32))

# A sculptural indoor tree near each curtain return.
s.folder='Botanicals'
def tree(x,y,scale):
    def p(a,b,z): return (x+a*scale,y+b*scale,z*scale)
    def d(a,b,z): return (a*scale,b*scale,z*scale)
    c('Cachepot','Ivory',p(0,0,24),d(48,48,48),solid=True,r=4)
    c('Rim','Sand',p(0,0,47),d(48,48,3),r=.8)
    c('Earth','DarkWood',p(0,0,49),d(43,43,1))
    for i in range(5):
        a=i*2*pi/5
        h=rng.uniform(94,156)
        c('Stem','DarkWood',p(8*cos(a),8*sin(a),49+h/2),d(2,2,h),rot=(0,-6,degrees(a)))
        for j in range(9):
            angle=a+j*2.4
            length=rng.uniform(27,47)
            z=h+42-j*6.5
            oval('Leaf',rng.choice(['Moss','Leaf','Forest']),p(14*cos(a)+length*.4*cos(angle),14*sin(a)+length*.4*sin(angle),z),d(length,15,2.4),rot=(rng.uniform(-27,27),rng.uniform(8,39),degrees(angle)))
tree(967,-366,1.06)
tree(961,434,.88)
tree(91,285,.8)

s.folder='Gallery'
for x,art in [(674,'ArtA'),(790,'ArtB')]:
    b('Frame','DarkWood',(x,-436,185),(102,5,149),.65)
    b('Liner','Brass',(x,-433.2,185),(99,1,146))
    b('Mat','Ivory',(x,-432.59,185),(97,.5,144))
    b('Print',art,(x,-432.16,185),(88,.5,132),uv=(1,1))
b('Picture light','Brass',(732,-420,269),(147,4,3),.9)
for x in (664,800):
    b('Arm','Brass',(x,-430,269),(1,20,1))
b('Linear light','Glow',(732,-420,267),(145,3,1))
for i in range(3):
    b('Closet','Walnut',(569,510+i*87,129),(46,86,258),.65,solid=True)
    b('Bar','Brass',(594,545+i*87,114),(3,2,80),.45)

furnish(s)
furnish_kitchen(s)

# Distant context is batched separately and has no collision.
s.folder='Gardens'
b('Court','Foliage',(0,0,-670),(42000,42000,30))
for i in range(26):
    x,y=rng.uniform(1700,2920),rng.uniform(-2210,2360)
    h=rng.uniform(320,630)
    c('Trunk','DarkWood',(x,y,-660+h/2),(17,17,h))
    for j in range(5):
        a = 2*pi*j/5 + i
        oval('Canopy','Canopy',(x+85*cos(a),y+85*sin(a),h-668+rng.uniform(-53,35)),
             (rng.uniform(140,249),rng.uniform(153,232),rng.uniform(160,279)),rot=(0,0,72*j+i))
s.folder='Neighbourhood'
for x,y,levels in [(5690,-3750,6),(6080,3210,8),(4900,-430,4),(3780,5560,9),(3890,-6800,7),(7720,998,5)]:
    b('Core','SkyGlass',(x,y,-650+levels*148),(1140,1530,levels*296))
    b('Head house','Limestone',(x+78,y+163,-565+levels*296),(678,743,170))
    for dy in [-757,-208,506,757]:
        b('Blade wall','Limestone',(x-630,y+dy,-650+levels*148),(139,50,levels*296))
    for j in range(levels+1):
        z=j*296-650
        b('Floor plate','Limestone',(x,y,z),(1420,1620,27))
        if j<levels:
            for dy in range(-690,750,125):
                b('Window frame','Haze',(x-574,y+dy,z+149),(15,9,296))
                if rng.random()<.28:
                    b('Blind','Concrete',(x-578,y+dy+60,z+207),(6,116,165))
            for a in (-1,1):
                for dx in range(-544,550,172):
                    b('Jamb','Haze',(x+dx,y+768*a,z+148),(10,10,296))
                b('Return','Balcony',(x,y+785*a,z+60),(1310,10,105))
            b('Rail','Limestone',(x-680,y,z+101),(16,1540,11))
            b('Balcony','Balcony',(x-679,y,z+53),(12,1540,92))
            offset=368 if j%2 else -376
            for dy in range(8):
                b('Screen','Sunshade',(x-688,y+offset+dy*23,z+148),(23,11,270))
s.folder='Skyline'
for i in range(48):
    a=2*pi*i/48
    radius=rng.uniform(12800,23700)
    h=rng.randint(4,12)*300
    x,y=radius*cos(a),radius*sin(a)
    w,d=rng.uniform(955,1730),rng.uniform(818,2200)
    b('Tower','Haze',(x,y,h/2-670),(w,d,h))
    for z in range(0,h+1,300):
        b('Parapet','Limestone',(x,y,z-670),(w+32,d+32,56))
    b('Roof','Concrete',(x,y,h-584),(w*.7,d*.55,170))

for name,x,y,z,power,radius in [
    ('Living',696,-52,260,2.25,475), ('Reading',481,-365,157,1.8,257),
    ('Gallery',732,-382,241,1.15,227), ('Table',242,-137,155,2.15,315),
    ('Counter',104,-247,177,2.45,368), ('Hall',228,183,251,1.65,370),
    ('Bed',813,580,255,2.1,373), ('Nightstand L',652,765,98,.95,154),
    ('Nightstand R',948,765,98,.95,154), ('Vanity',104,592,184,2,300),
    ('Bath',386,591,250,2.8,387)]:
    s.light(name,(x,y,z),power,radius)
for x,y,r,p in [(960,-160,584,2.2),(934,571,462,1.85),(396,45,588,.68),(247,618,398,.4),(1195,-152,350,1.75)]:
    s.light('Daylight',(x,y,199),p,r,True)
s.save()
