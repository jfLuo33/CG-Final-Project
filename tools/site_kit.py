"""Generate editable courtyard equipment and the indexed mesh used by Campus.
Run with plain Python, or Blender -b -P tools/site_kit.py for a .blend library.
Coordinates are local: right, outward, up, in metres. Runtime is Y-up.
"""
from math import sin, cos, tau, sqrt
from pathlib import Path
import sys

parts = {}
colors = {
    'shell': 'd3d0c2', 'steel': '919798', 'black': '20262a', 'vent': '474e50',
    'paint': '385968', 'glass': 'bfd2bf', 'red': 'af261a', 'saddle': '35312e',
    'badge': '385576', 'lid': '557060', 'lamp': 'f2ead8', 'rubber':'242123'
}
def vertex(v):
    p=tuple(round(i,5) for i in v)
    return verts.setdefault(p,len(verts)+1)

def face(col,*points):
    ids=[vertex(p) for p in points]
    for i in range(1,len(ids)-1):
        if len(set((ids[0],ids[i],ids[i+1])))==3:
            faces.append((col,ids[0],ids[i],ids[i+1]))

def body(col,levels,steps=12,power=.42):
    def rounded(x):
        return abs(x)**power * (-1 if x<0 else 1)
    prev=None
    for x,y,z,w,d in levels:
        ring=[(x+w*.5*rounded(cos(tau*i/steps)),y+d*.5*rounded(sin(tau*i/steps)),z) for i in range(steps)]
        if prev:
            for i in range(steps):face(col,prev[i-1],prev[i],ring[i],ring[i-1])
        else:face(col,*reversed(ring))
        prev=ring
    face(col,*prev)

def box(col,x,y,z,w,d,h):
    body(col,[(x,y,z,w,d),(x,y,z+h,w,d)],8,.24)

def cross(a,b):
    return [a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3)]

def norm(a):
    r=sqrt(sum(x*x for x in a))
    return [x/r for x in a]

def rod(col,p,q,r,steps=7):
    axis=norm([b-a for a,b in zip(p,q)])
    u=norm(cross(axis,[.07,.59,.93]))
    v=cross(axis,u)
    def ring(o):
        return [tuple(o[k]+r*(u[k]*cos(tau*j/steps)+v[k]*sin(tau*j/steps)) for k in range(3)) for j in range(steps)]
    a,b=ring(p),ring(q)
    for i in range(steps):face(col,a[i-1],a[i],b[i],b[i-1])
    face(col,*reversed(a))
    face(col,*b)

verts,faces=parts['unit']=({},[])
body('shell',[(0,0,0,.79,.32),(0,0,.025,.84,.37),(0,0,.551,.84,.37),(0,0,.575,.79,.32)],16,.155)
box('shell',0,0,.575,.85,.38,.017)
rod('vent',(-.102,.181,.291),(-.102,.193,.291),.241,24)
rod('black',(-.102,.191,.291),(-.102,.202,.291),.213,20)
for i in range(-5,6):
    z=.291+i*.038
    w=sqrt(.22**2-(z-.291)**2)
    box('steel',-.102,.203,z,2*w,.016,.011)
for x in [-.223,-.105,.013]:
    box('steel',x,.212,.12,.009,.009,.35)
box('badge',.273,.184,.434,.13,.014,.05)
box('steel',.157,.184,.008,.008,.012,.547)
for i in range(4):
    box('vent',.28,.187,.092+i*.026,.13,.008,.01)

verts,faces=parts['scooter']=({},[])
for x in [-.58,.58]:
    rod('rubber',(x,-.055,.235),(x,.055,.235),.234,24)
    rod('steel',(x,-.058,.235),(x,.058,.235),.151,20)
    rod('vent',(x,-.065,.235),(x,.065,.235),.13,16)
    rod('black',(x,-.081,.235),(x,.081,.235),.063,12)
    for s in [-1,1]:
        for i in range(5):
            a=tau*i/5
            rod('steel',(x,s*.067,.235),(x+.14*cos(a),s*.067,.235+.14*sin(a)),.009,4)
        rod('black',(x,s*.09,.235),(.41 if x>0 else -.35,s*.09,.543),.024)
body('paint',[(-.437,0,.36,.56,.34),(-.443,0,.53,.75,.42),(-.423,0,.64,.77,.394),(-.44,0,.683,.711,.343)])
body('saddle',[(-.421,0,.686,.744,.369),(-.425,0,.766,.75,.371),(-.422,0,.795,.686,.31)])
body('paint',[(.074,0,.147,.754,.351),(.074,0,.214,.754,.35),(.26,0,.401,.318,.32),(.43,0,.713,.26,.397),(.396,0,.89,.221,.36)])
box('black',.077,0,.211,.421,.297,.022)
box('red',-.822,0,.553,.033,.244,.069)
rod('steel',(.427,0,.755),(.361,0,1.01),.036)
rod('black',(.36,-.311,1.01),(.36,.311,1.01),.023)
for s in [-1,1]:
    rod('rubber',(.36,s*.21,1.01),(.36,s*.338,1.01),.029)
    rod('steel',(.36,s*.174,1.017),(.389,s*.269,1.21),.011)
    rod('black',(.39,s*.269,1.21),(.411,s*.269,1.21),.064,12)
    rod('glass',(.385,s*.269,1.21),(.39,s*.269,1.21),.055,12)
    rod('black',(-.293,s*.117,.18),(-.402,s*.16,.019),.019)
body('paint',[(.37,0,.922,.135,.23),(.375,0,1.02,.21,.313),(.372,0,1.076,.165,.277)])
rod('lamp',(.46,0,1.),(.491,0,1.),.069,14)
box('black',.693,0,.609,.277,.341,.029)
for z in [.666,.742,.812]:
    for s in [-1,1]:
        rod('black',(.552,.17*s,z),(.836,.17*s,z),.009,4)
        rod('black',(.694+.142*s,-.17,z),(.694+.142*s,.17,z),.009,4)
for s in [-1,1]:
    for k in range(5):
        x=.552+.071*k
        rod('black',(x,.17*s,.615),(x,.17*s,.813),.008,4)
        y=.085*k-.17
        rod('black',(.694+.142*s,y,.615),(.694+.142*s,y,.813),.008,4)

verts,faces=parts['bin']=({},[])
body('paint',[(0,0,.063,.49,.48),(0,0,.86,.59,.568)],12,.21)
box('black',0,0,.862,.599,.584,.042)
box('lid',0,0,.904,.61,.594,.065)
box('shell',0,.283,.45,.3,.025,.21)
for s in [-1,1]:rod('black',(.202*s,-.217,.089),(.276*s,-.217,.089),.089,10)

target=Path(__file__).resolve().parents[1]/'assets'/'street.mesh'
with target.open('w',encoding='ascii',newline='\n') as out:
    for name,(points,polys) in parts.items():
        print(name,len(points),len(polys),file=out)
        for p in points:print(*p,file=out)
        for col,i,j,k in polys:print(col,i,j,k,file=out)
    for col,rgb in colors.items():print('color',col,rgb,file=out)

if 'bpy' in sys.modules:
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mats={}
    for key,rgb in colors.items():
        m=bpy.data.materials.new(key)
        m.diffuse_color=[(v/255.)**2.2 for v in bytes.fromhex(rgb)]+[1.]
        mats[key]=m
    for i,(name,(points,polys)) in enumerate(parts.items()):
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(x,-y,z) for x,y,z in points],[],[(a-1,c-1,b-1) for _,a,b,c in polys])
        for m in mats.values():mesh.materials.append(m)
        for f,row in zip(mesh.polygons,polys):f.material_index=list(mats).index(row[0])
        mesh.update()
        obj=bpy.data.objects.new(name,mesh)
        bpy.context.scene.collection.objects.link(obj)
        obj.location.x=(i-1)*1.55
    bpy.ops.wm.save_as_mainfile(filepath=str(Path.cwd()/'Campus-Street.blend'))
