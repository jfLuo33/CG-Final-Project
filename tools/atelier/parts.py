"""Metre-scale components shared by the two dining halls. Run inside Blender."""
from collections import defaultdict
from math import cos, sin, pi, tau, ceil
from pathlib import Path
import csv
import bpy
from mathutils import Vector as V, Matrix

ROOT = Path(__file__).resolve().parents[2]
UP = V((0, 0, 1))
# Names are also the material keys in the OBJ/Assimp exchange.
RED, ROSE, JOINT = 'StripTile_b26c5b', 'StripTile_994f40', 'Plain_673d34'
CLAY, CLAY2 = 'StripTile_b98450', 'StripTile_ca9861'
MILK, CAP, SOFFIT = 'Mosaic_e0dcd1', 'Mosaic_b9b6a8', 'Plaster_c7c2b4'
TEAL, JADE, PATINA = 'Mosaic_2e564d', 'Mosaic_376558', 'Steel_47796f'
BRONZE, DARK, SILVER = 'Steel_85735d', 'Steel_253733', 'Steel_9ca3a1'
ROOF, STEP, GRANITE = 'Roof_90918a', 'Plaster_b19882', 'Plaster_898680'
WHITE, PAINT, ONYX = 'Plain_d7d8cf', 'Plain_e6e1d7', 'Plain_242729'
PANE, BLINDS, SHOP = 'Atrium_435e59', 'Curtain_788782', 'Retail_426562'
OPAL, LIGHT = 'Frost_b9d0c7', 'Fixture_f8eed5'
GOLD, SIGN, GEM = 'Steel_f4cc77', 'Plain_0f5348', 'Plain_006358'
RUBY, BARK = 'Plain_b9261c', 'Plain_64391e'

def material(name):
    m = bpy.data.materials.get(name)
    if m:
        return m
    kind, color = name.split('_')
    rgba = tuple((v / 255.) ** 2.2 for v in bytes.fromhex(color)) + (1.,)
    m = bpy.data.materials.new(name)
    m.diffuse_color = rgba
    m.use_nodes = True
    bs = m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = rgba
    bs.inputs['Roughness'].default_value = {
        'Steel': .31, 'Mosaic': .44, 'StripTile': .64,
        'Atrium': .18, 'Curtain': .22, 'Retail': .17, 'Frost': .36,
    }.get(kind, .72)
    if kind == 'Steel':
        bs.inputs['Metallic'].default_value = .56
    if kind == 'Fixture':
        bs.inputs['Emission Color'].default_value = rgba
        bs.inputs['Emission Strength'].default_value = 2.2
    return m

def plan(code):
    def read(name):
        with open(ROOT / 'data' / name, encoding='utf-8-sig') as stream:
            return [row for row in csv.DictReader(stream) if row['id'] == code]
    def xy(row):
        return V((float(row['map_x']), -float(row['map_y']), 0.))
    origin = xy(read('buildings.csv')[0])
    return [(xy(row)-origin)*1.55 for row in read('halls.csv')]

class Model:
    """Keep structural pieces separate so a bay or stair can be edited in Blender."""
    def __init__(self, name, high):
        self.name, self.high = name, high
        self.collection = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(self.collection)
        self.data = defaultdict(lambda: [[], [], [], [], []])
        self.text_objects = []
        self.frames = []

    def facade(self, label, origin=V((0, 0, 0)), u=V((1, 0, 0))):
        return Facade(self, label, origin, u)

    def footprint(self, code, height):
        points = plan(code)
        self.face('01 Roof deck', ROOF, [p+height*UP for p in reversed(points)])
        self.face('00 Foundation', SOFFIT, [p+.015*UP for p in points])
        for i, a in enumerate(points):
            b = points[(i+1)%len(points)]
            f = self.facade('Wall %02d' % i, (a+b)*.5, (a-b).normalized())
            f.w = (a-b).length
            self.frames.append(f)
        return self.frames

    def face(self, group, paint, pts, uv=None, smooth=False):
        vs, fs, colors, coords, normals = self.data[group]
        first = len(vs)
        vs.extend(pts)
        fs.append(tuple(range(first, first+len(pts))))
        colors.append(paint)
        if uv is not None:
            coords.extend(uv)
        else:
            coords.extend([(p.x, p.y) for p in pts])
        normals.append(smooth)

    def finish(self):
        for label, (vs, fs, colors, coords, smooth) in self.data.items():
            mesh = bpy.data.meshes.new(self.name + ' ' + label)
            mesh.from_pydata(vs, [], fs)
            keys = {c: i for i,c in enumerate(dict.fromkeys(colors))}
            for c in keys:
                mesh.materials.append(material(c))
            mesh.polygons.foreach_set('material_index', [keys[c] for c in colors])
            mesh.polygons.foreach_set('use_smooth', smooth)
            mesh.uv_layers.new(name='Metres').data.foreach_set(
                'uv', [v for face in fs for i in face for v in coords[i]])
            mesh.update()
            obj = bpy.data.objects.new(mesh.name, mesh)
            self.collection.objects.link(obj)
        self.data.clear()
        return self.collection

class Facade:
    """x is right as viewed from outdoors. d goes out of the wall. z is up."""
    def __init__(self, model, label, origin, u):
        self.m, self.label = model, label
        self.p, self.u, self.v = origin.copy(), u.copy(), V((u.y,-u.x,0.))
        self.high = model.high
        self.w = 0.

    def at(self, x, d=0., z=0.):
        return self.p + self.u*x + self.v*d + UP*z

    def sub(self, label, x=0., d=0., z=0., angle=0.):
        f = self.m.facade(label, self.at(x,d,z), self.u*cos(angle)+self.v*sin(angle))
        f.w = self.w
        return f

    def face(self, paint, *points, uv=None):
        self.m.face(self.label, paint, [self.at(*p) for p in points], uv)

    def panel(self, paint, a, b, d, z, h, width=None, tex_z=None):
        width = b-a if width is None else width
        v = z if tex_z is None else tex_z
        self.face(paint,(a,d,z),(b,d,z),(b,d,h),(a,d,h),
                  uv=[(0,v),(width,v),(width,v+h-z),(0,v+h-z)])

    def box(self, paint, x, d, z, w, depth, height):
        if min(w,depth,height) <= 0:
            raise ValueError((self.label, 'bad dimensions', x,d,z,w,depth,height))
        a, b, c, e = x-w*.5,x+w*.5,d-depth*.5,d+depth*.5
        self.prism(paint, [(a,e),(b,e),(b,c),(a,c)], z,z+height)

    def prism(self, paint, outline, z, h):
        # Clockwise in local (right, out) coordinates.
        lo = [self.at(x,d,z) for x,d in outline]
        hi = [self.at(x,d,h) for x,d in outline]
        self.m.face(self.label,paint,lo[::-1])
        self.m.face(self.label,paint,hi)
        for i in range(len(lo)):
            self.m.face(self.label,paint,[lo[i-1],lo[i],hi[i],hi[i-1]])

    def beam(self, paint, a, b, w, height, footing=False):
        # Rectangular beam with a local vertical offset. Supports sloping stairs.
        a,b = self.at(*a),self.at(*b)
        side = UP.cross(b-a).normalized()*(w/2.)
        if side.length < 1e-6:
            raise ValueError('Use box for vertical members')
        pts = [a-side,b-side,b+side,a+side]
        top = [p+UP*height for p in pts]
        for p in pts:
            p.z = .012 if footing else max(.012, p.z)
        self.m.face(self.label,paint,pts[::-1])
        self.m.face(self.label,paint,top)
        for i in range(4):
            self.m.face(self.label,paint,[pts[i-1],pts[i],top[i],top[i-1]])

    def rod(self, paint, a, b, r=.026, n=8, cap=False, end=None):
        p,q = self.at(*a),self.at(*b)
        axis = (q-p).normalized()
        if axis.length < 1e-6:
            raise ValueError((self.label,a,b))
        u = axis.orthogonal().normalized()
        v = axis.cross(u)
        offsets = [u*cos(tau*i/n)+v*sin(tau*i/n) for i in range(n)]
        bottom = [p+off*r for off in offsets]
        top = [q+off*(end if end else r) for off in offsets]
        vs, fs, colors, coords, smooth = self.m.data[self.label]
        # Weld each cylinder along its circumference and leave the caps sharp.
        first = len(vs)
        vs.extend(bottom+top)
        coords.extend([(i/n, z) for z in (0.,(q-p).length) for i in range(n)])
        for i in range(n):
            a,b = first+i, first+(i+1)%n
            fs.append((a,b,b+n,a+n))
            colors.append(paint)
            smooth.append(n>=6)
        if cap:
            self.m.face(self.label,paint,bottom[::-1])
            self.m.face(self.label,paint,top)

    def path(self, paint, nodes, r=.026, n=8):
        for a,b in zip(nodes,nodes[1:]):
            self.rod(paint,a,b,r,n)

    def rail(self, a, b, h=1.02, count=4, paint=SILVER, pitch=1.45, r=.039):
        a,b = V(a),V(b)
        steps=max(1,ceil((b-a).length/pitch))
        for k in range(steps+1):
            p=a.lerp(b,k/steps)
            self.rod(paint,p,p+UP*h,r*.77,6)
            if self.high and h>.75:
                self.rod(paint,p,p+.053*UP,r*1.81,8,True)
        for i in range(1,count+1):
            dy=UP*h*i/count
            self.rod(paint,a+dy,b+dy,r if i==count else r*.46,8 if i==count else 5)

    def lamp(self, x,d,h,r=.15):
        self.rod(SILVER,(x,d,h-.048),(x,d,h+.008),r,16,True)
        self.rod(LIGHT,(x,d,h-.055),(x,d,h-.044),r*.84,16,True)

    def lettering(self, text, x,d,z, width, height, paint, thickness=.036):
        # A single editable type object per sign. Only the deliverable receives
        # the converted outlines. No system font files are embedded.
        font = getattr(self.m, 'font', None)
        if font is None:
            choices = ['C:/Windows/Fonts/simhei.ttf','C:/Windows/Fonts/msyhbd.ttc',
                       '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc']
            self.m.font = font = bpy.data.fonts.load(next(t for t in choices if Path(t).is_file()))
        curve=bpy.data.curves.new(self.m.name+' '+text,'FONT')
        curve.body=text
        curve.font=font
        curve.resolution_u=2
        curve.align_x='CENTER'
        curve.align_y='CENTER'
        curve.space_character=1.12
        curve.extrude=thickness*.5
        obj=bpy.data.objects.new(curve.name,curve)
        self.m.collection.objects.link(obj)
        curve.materials.append(material(paint))
        bpy.context.view_layer.update()
        sx=width/max(.01,obj.dimensions.x)
        sy=height/max(.01,obj.dimensions.y)
        ctr=sum((V(p) for p in obj.bound_box),V((0.,0.,0.)))/8.
        basis=Matrix((self.u*sx, UP*sy, self.v)).transposed()
        obj.matrix_world=Matrix.Translation(self.at(x,d,z)-basis@ctr) @ basis.to_4x4()
        obj['inscription']=text
        self.m.text_objects.append(obj)

    def window(self, x, d, z, w, h, cols=5, rows=(.74,), frame=PATINA,
               glazing=PANE, trim=MILK, bar=.058, openers=False, skirt=True):
        """Recessed ribbon window with an actual return, sill and transom."""
        a,b=x-w/2,x+w/2
        self.panel(glazing,a,b,d,z,z+h)
        if not self.high:
            for k in range(1,cols):
                u=a+w*k/cols
                self.panel(frame,u-bar/2,u+bar/2,d+.032,z,z+h)
            if rows:
                y=z+rows[-1]*h
                self.panel(frame,a,b,d+.042,y-bar/2,y+bar/2)
            return
        if trim:
            for u in (a-.055,b+.055):
                self.box(trim,u,d+.038,z-.1,.11,.18,h+.2)
            for y in (z-.1,z+h):
                self.box(trim,x,d+.04,y,w,.18,.1)
            if skirt:
                self.box(CAP,x,d+.087,z-.135,w+.31,.36,.066)
        for k in range(cols+1):
            self.box(frame,a+w*k/cols,d+.048,z,bar,.112,h)
        for s in (0.,*rows,1.):
            self.box(frame,x,d+.064,z+s*h-bar/2,w+bar,.105,bar)
        if openers and rows:
            for k in range(1,cols,5):
                l=a+k*w/cols+.018
                r=l+w/cols-.036
                y=z+h*rows[-1]
                q=z+h
                self.face(BLINDS,(l,d+.36,y),(r,d+.36,y),(r,d+.13,q),(l,d+.13,q),
                          uv=[(0,y),(r-l,y),(r-l,q),(0,q)])
                for j in (l,r):
                    self.rod(frame,(j,d+.36,y),(j,d+.13,q),.031,6)
                    self.rod(SILVER,(j,d+.09,y+.08),(j,d+.30,y+.18),.014,5)
                self.box(frame,(l+r)/2,d+.36,y-.022,r-l,.055,.057)

    def entrance(self,x,d,z,width,n,frame=BRONZE,open_center=False):
        """Independent double doors with push bars, kick plates and upper lights."""
        step = width/n
        for i in range(n):
            u=x+(i+.5-n*.5)*step
            if open_center and self.high and i==n//2:
                self.window(u,d,z+2.39,step-.02,.54,2,(),frame,PANE,None,.065)
                for k in (-1,1):
                    leaf=self.sub(self.label+' | open doors',u+k*step*.48,d,z,k*pi*.5)
                    leaf.window(.56,0,0,1.12,2.36,1,(),frame,PANE,None,.051)
                    leaf.box(SILVER,.55,.13,1.02,1.07,.061,.052)
                continue
            self.window(u,d,z,step-.02,2.93,2,(.805,),frame,PANE,None,.078)
            if not self.high:
                continue
            self.box(frame,u,d+.07,z+.03,step-.08,.116,.095)
            for s in (-1,1):
                p=u+s*.117
                for h in (.9,1.59):
                    self.rod(SILVER,(p,d+.11,z+h),(p,d+.237,z+h),.019,7)
                self.rod(SILVER,(p,d+.237,z+.82),(p,d+.237,z+1.68),.024,9,True)
                self.box('Plain_1c4863',u+s*step*.25,d+.13,z+1.063,step*.437,.012,.052)
                self.box(GOLD,p,d+.134,z+1.31,.094,.016,.14)
            self.box(GRANITE,u,d+.17,z-.038,step-.025,.42,.052)

    def vent(self,x,d,z,w,h):
        self.panel(DARK,x-w*.5,x+w*.5,d,z,z+h)
        if not self.high:
            return
        for u in (x-w*.5,x+w*.5):
            self.box(PATINA,u,d+.008,z,.047,.109,h)
        count=max(2,int(h/.087))
        for j in range(count):
            a=z+j*h/count
            self.box(PATINA,x,d+.053,a,w,.116,.037)

    def pipe(self,x,d,h,base=.1,paint=CAP):
        self.rod(paint,(x,d,base),(x,d,h),.067,10)
        self.rod(paint,(x,d,h),(x,d-.31,h+.27),.067,9)
        self.rod(paint,(x,d,base),(x+.22,d,base),.072,9,True)
        for i in range(int((h-base)/2.4)):
            y=base+i*2.4+.62
            self.box(SILVER,x,d-.06,y,.196,.14,.041)
            self.rod(SILVER,(x,d,y),(x,d,y+.066),.077,10)

    def stairs(self, x,d,z,w,rise,run,count,rail=(),paint=STEP,open_below=True):
        """d is the top. Descend toward the viewer. No vertical block under an open flight."""
        lo=z-rise
        if open_below:
            self.beam(MILK,(x,d,z-.32),(x,d+run,lo-.32),w,.326)
        if self.high:
            for i in range(count):
                u=d+(i+.5)*run/count
                y=z-i*rise/count
                base=y-rise/count-.026 if open_below else lo-.032
                self.box(paint,x,u,base,w,run/count+.002,y-base)
                self.box(GRANITE,x,u+.5*run/count,y-.037,w+.021,.065,.039)
                if w>3:
                    self.box(JOINT,x,u+.5*run/count-.067,y,w-.18,.017,.004)
        else:
            self.beam(paint,(x,d,z-.081),(x,d+run,lo-.081),w,.16)
        for offset in rail:
            p=x+offset*w
            self.rail((p,d,z+.024),(p,d+run,lo+.06),1.01,5 if self.high else 1)
            if abs(offset)>.4:
                self.beam(MILK,(p,d,z-.27),(p,d+run,lo-.27),.164,.42)
        return d+run

