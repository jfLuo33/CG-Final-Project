"""Rebuild Campus-District.blend from Campus --model. Uses Blender's own NumPy."""
from pathlib import Path
import sys
import csv
import bpy
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
from studio import Studio,look
from finishes import PANE, PITCH, Surface, packed

ROOT=Path(__file__).resolve().parents[2]
CODES='Plain Grass Asphalt Paving Windows Brick Roof Glass Foliage Bark Dorm Plaster Letter Mosaic StripTile GreenPane Steel WalkBrick Lamp Blade Fixture Water Herringbone Atrium Curtain Retail Frost BodyPaint'.split()
ZONES={'M':'01 | 明德园', 'G':'02 | 格致园', 'S':'03 | 慎思园', 'Z':'04 | 至善园'}
DT=np.dtype([('co','<f4',(3,)),('uv','<f4',(2,)),('rgb','u1',(3,)),('mat','u1')])
assert DT.itemsize==24

def read_csv(name):
    with open(name,encoding='utf-8-sig') as fp:
        return list(csv.DictReader(fp))

def setup(name,colour):
    group=bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(group)
    group.color_tag='COLOR_%02d'%colour
    return group

def paint(idx):
    name=CODES[idx]
    m=bpy.data.materials.new('%02d | %s'%(idx,name))
    m.use_nodes=True
    n=m.node_tree.nodes
    join=m.node_tree.links.new
    def add(kind,x,y):
        item=n.new('ShaderNode'+kind)
        item.location=(x,y)
        return item
    bs=n.get('Principled BSDF')
    bs.location=(100,320)
    n.get('Material Output').location=(440,320)
    attr=add('VertexColor',-780,440)
    attr.layer_name='Albedo'
    colour=attr.outputs['Color']
    glossy=name in PANE
    if glossy:
        bs.inputs['Roughness'].default_value=.167 if name!='Frost' else .38
        bs.inputs['Metallic'].default_value=.274
        bs.inputs['Coat Weight'].default_value=.36
    elif name in ('Steel','BodyPaint'):
        bs.inputs['Roughness'].default_value=.317
        bs.inputs['Metallic'].default_value=.35 if name=='Steel' else .077
    else:
        bs.inputs['Roughness'].default_value=.74
    if name in ('Lamp','Fixture'):
        join(colour,bs.inputs['Emission Color'])
        bs.inputs['Emission Strength'].default_value=9. if name=='Fixture' else .671

    def texture(path,x,y,mask=False):
        tex=add('TexImage',x,y)
        tex.image=packed(path,mask)
        return tex
    def tint(value,strength):
        mix=add('MixRGB',-218,361)
        mix.blend_type='MULTIPLY'
        mix.inputs[0].default_value=strength
        join(colour,mix.inputs[1])
        join(value,mix.inputs[2])
        return mix.outputs[0]
    if name=='Foliage':
        tex=texture(ROOT/'assets/leaves.png',-668,219)
        colour=tint(tex.outputs['Color'],1.)
        join(tex.outputs['Alpha'],bs.inputs['Alpha'])
    if name=='Letter':
        tex=texture(SOURCE/'signs.png',-668,219,True)
        join(tex.outputs['Color'],bs.inputs['Alpha'])
    normal=None
    if name in PITCH or name in ('Grass','Asphalt','Brick','Bark','Plaster'):
        # World mapping keeps the stone/grass scale consistent across building origins.
        world=add('NewGeometry',-1190,41)
        mul=add('VectorMath',-945,33)
        mul.operation='SCALE'
        mul.inputs['Scale'].default_value={'Grass':.148,'Asphalt':.229,'Bark':.72,'Paving':.203}.get(name,.28)
        join(world.outputs['Position'],mul.inputs[0])
        tile={'Grass':'grass','Asphalt':'asphalt','Brick':'brick','Bark':'bark','Paving':'pavers'}.get(name,'stone')
        image=texture(ROOT/('assets/'+tile+'_diff.jpg'),-669,102)
        image.projection='BOX'
        image.projection_blend=.121
        join(mul.outputs[0],image.inputs[0])
        if name in ('Grass','Asphalt'):
            # Project XY normal maps only on the horizontal site surfaces.
            detail=texture(ROOT/('assets/'+tile+'_nor_gl.jpg'),-667,-263,True)
            join(mul.outputs[0],detail.inputs[0])
            relief=add('NormalMap',-204,-101)
            relief.space='WORLD'
            relief.inputs['Strength'].default_value=.66 if name=='Asphalt' else .53
            join(detail.outputs['Color'],relief.inputs['Color'])
            normal=relief.outputs['Normal']
        else:
            bump=add('Bump',-207,-47)
            bump.inputs['Strength'].default_value=.39 if name=='Bark' else .225
            bump.inputs['Distance'].default_value=.091 if name=='Bark' else .033
            join(image.outputs['Color'],bump.inputs['Height'])
            normal=bump.outputs['Normal']
        fac={'Grass':.72,'Asphalt':.8,'Paving':.39,'Bark':.87,'Plaster':.12}.get(name,.184)
        colour=tint(image.outputs['Color'],fac)
    if name in PANE or name in PITCH:
        Surface(name).apply(m,bs,colour,normal)
    else:
        if normal is not None:
            join(normal,bs.inputs['Normal'])
        join(colour,bs.inputs['Base Color'])
    return m

def mesh_object(label,group,pts,faces,colors,keys,uv,origin):
    mesh=bpy.data.meshes.new(label)
    count=len(faces)
    mesh.vertices.add(len(pts))
    mesh.vertices.foreach_set('co',np.ascontiguousarray(pts,dtype=np.float32).ravel())
    mesh.loops.add(3*count)
    mesh.loops.foreach_set('vertex_index',np.ascontiguousarray(faces,dtype=np.int32).ravel())
    mesh.polygons.add(count)
    mesh.polygons.foreach_set('loop_start',np.arange(0,3*count,3,dtype=np.int32))
    swatches,ids=np.unique(keys,return_inverse=True)
    for i in swatches:
        mesh.materials.append(MATERIALS[int(i)])
    mesh.polygons.foreach_set('material_index',ids.astype(np.int32).ravel())
    color=mesh.color_attributes.new(name='Albedo',type='BYTE_COLOR',domain='CORNER')
    rgba=np.ones((len(colors),4),np.float32)
    rgba[:,:3]=colors*(1./255.)
    color.data.foreach_set('color_srgb',rgba.ravel())
    del rgba
    mesh.color_attributes.active_color_index=0
    if uv is not None:
        mesh.uv_layers.new(name='Metres').data.foreach_set('uv',np.ascontiguousarray(uv,dtype=np.float32).ravel())
    mesh.update(calc_edges=True)
    mesh.validate(verbose=False)
    mesh.update()
    # RNA polygons default to smooth shading. A welded stair tread must not
    # borrow the normal of its riser. Preserve tangent continuity on the drum,
    # handrails and branches, with crisp corners on the orthogonal masonry.
    if uv is not None:
        mesh.set_sharp_from_angle(angle=.728 if label!='Tree trunks' else 1.13)
        # Very broad coplanar triangles can still self-shadow in Cycles with
        # smooth interpolation even when their split loop normals are vertical.
        # Keep roofs and pavements truly flat. Do this *after* validation, as
        # coincident faces may have been removed during the positional weld.
        normals=np.empty(len(mesh.polygons)*3,np.float32)
        mesh.polygons.foreach_get('normal',normals)
        smooth=np.abs(normals[2::3])<.99995
        mesh.polygons.foreach_set('use_smooth',np.ascontiguousarray(smooth))
        mesh.update()
    if not len(mesh.polygons):
        raise ValueError('No geometry in '+label)
    obj=bpy.data.objects.new(label,mesh)
    group.objects.link(obj)
    obj.location=origin
    return obj

def place(name,group,raw,origin=(0,0,0)):
    # Exact-position welding. Keep all UV and paint discontinuities on loops.
    p=np.ascontiguousarray(raw['co'],dtype='<f4')
    p[p==0]=0.0
    _,first,index=np.unique(p.view('V12').ravel(),return_index=True,return_inverse=True)
    pts=p[first]-np.array(origin,dtype=np.float32)
    del p,first
    faces=index.astype(np.int32).reshape((-1,3))
    keys=raw['mat'][::3]
    return mesh_object(name,group,pts,faces,raw['rgb'],keys,raw['uv'],origin)

def make_canopies(rows,group):
    # Solid crowns only in the workbench view. The render uses alpha-cut leaves.
    rng=np.random.default_rng(379)
    t=(1.+5**.5)*.5
    icos=np.array([[-1,t,0],[1,t,0],[-1,-t,0],[1,-t,0],[0,-1,t],[0,1,t],
                   [0,-1,-t],[0,1,-t],[t,0,-1],[t,0,1],[-t,0,-1],[-t,0,1]],np.float32)
    icos/=np.linalg.norm(icos[0])
    triangles=np.array([(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),
        (5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),
        (3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)],dtype=np.int32)
    out,indices,colours=[],[],[]
    for row in rows:
        x,y,h=[float(row[k]) for k in ('east','north','height')]
        rot=rng.uniform(0,6.28)
        hue=rng.uniform(.82,1.16)
        for j in range(4):
            phase=rot+2.094*j
            r=.185*h if j<3 else 0.
            scale=rng.uniform(.197,.261)*h
            center=(x+r*np.cos(phase),y+r*np.sin(phase),(.604+.162*(j==3))*h)
            indices.append(triangles+12*len(out))
            out.append(icos*rng.uniform(.89,1.11,(12,1))*scale+center)
            colours.append(np.tile(np.array([81.,124.,68.])*hue*rng.uniform(.86,1.13),(60,1)))
    obj=mesh_object('Canopies | workbench only',group,np.vstack(out),np.vstack(indices),
               np.vstack(colours),np.zeros(20*len(indices),np.int32),None,(0,0,0))
    obj.hide_render=True
    return obj

def planar_union(raw):
    # On the GPU depth testing keeps the first triangle. In Cycles overlapping
    # caps cast black shadows on the straight segment. Constrain and retriangulate
    # the union, rejecting void cells with no source face. Preserve the material
    # and colour of the first triangle covering each resulting cell.
    from mathutils.geometry import delaunay_2d_cdt
    from mathutils import Vector
    tris=raw.reshape((-1,3))
    todo=np.isin(tris['mat'][:,0],[2,3,17,22]) & (np.ptp(tris['co'][:,:,2],axis=1)<1e-6)
    offsets=tris['co'][:,0,2]
    fixed=[tris[~todo]]
    for z in np.unique(offsets[todo]):
        level=tris[todo & (offsets==z)]
        for mat in np.unique(level['mat'][:,0]):
            selected=level[level['mat'][:,0]==mat]
            if len(selected)<4:
                fixed.append(selected)
                continue
            coords,inv=np.unique(selected['co'][:,:,:2].reshape((-1,2)),axis=0,return_inverse=True)
            pts=[Vector(xy) for xy in coords]
            vs,_,fs,_,_,_=delaunay_2d_cdt(pts,[],inv.reshape((-1,3)).tolist(),1,.00029,False)
            verts=np.array([list(pt) for pt in vs],np.float32)
            faces=verts[np.asarray(fs,dtype=np.int32)]
            centers=faces.astype(np.float64).mean(axis=1)
            owner=np.full(len(faces),-1,np.int32)
            # A ring of roads encloses a courtyard: the triangulator also
            # returns its interior. Use the constrained triangle centroids
            # to distinguish true source coverage from such enclosed voids.
            cx,cy=centers.T
            for i,triangle in enumerate(selected['co'][:,:,:2].astype(np.float64)):
                low,high=triangle.min(axis=0),triangle.max(axis=0)
                at=np.flatnonzero((owner<0)&(cx>=low[0])&(cx<=high[0])&(cy>=low[1])&(cy<=high[1]))
                if not len(at): continue
                a,b,c=triangle
                def turn(p,q):
                    return (q[0]-p[0])*(cy[at]-p[1])-(q[1]-p[1])*(cx[at]-p[0])
                s,t,u=turn(a,b),turn(b,c),turn(c,a)
                owner[at[((s>=0)&(t>=0)&(u>=0))|((s<=0)&(t<=0)&(u<=0))]]=i
            valid=owner>=0
            if not valid.any():
                raise ValueError('Invalid paving layer')
            merged=selected[owner[valid]].copy()
            merged['co'][:,:,:2]=faces[valid]
            merged['uv']=merged['co'][:,:,:2]
            if z>.07 and mat==2:
                a,b,c=np.moveaxis(faces[valid],1,0)
                u,v=b-a,c-a
                print('Paved area',float(abs(u[:,0]*v[:,1]-u[:,1]*v[:,0]).sum())*.5)
            fixed.append(merged)
    return np.concatenate(fixed).ravel()

def create(target):
    global MATERIALS
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    materials={i:paint(i) for i in range(len(CODES))}
    MATERIALS=materials
    buildings={r['id']:r for r in read_csv(ROOT/'data/buildings.csv')}
    zones={k:setup(n,i+2) for i,(k,n) in enumerate(ZONES.items())}
    ground=setup('00 | 道路、下穿道与铺装',8)
    public=setup('05 | 街道设施与庭院',6)
    plants=setup('06 | 树木与灌木',7)
    cards=setup('07 | 渲染叶片与招牌',1)
    sheet=[]
    chunks=[]
    total=count=0
    entries=read_csv(SOURCE/'parts.csv')
    crowns=read_csv(SOURCE/'grove.csv')
    origins=[(float(r['origin_x']),float(r['origin_y'])) for r in entries if r['group']=='trees']
    xy=[(float(t['east']),float(t['north'])) for t in crowns]
    if len(xy)!=len(origins) or not np.allclose(origins,xy,atol=.00012,rtol=0.):
        raise ValueError('Canopy and trunk positions disagree. Re-export using Campus --model.')
    references={r['id']:r for r in read_csv(ROOT/'data/references.csv')}
    with open(SOURCE/'geometry.bin','rb') as f:
        for row in entries:
            category,name=row['group'],row['item']
            n=3*int(row['triangles'])
            raw=np.fromfile(f,dtype=DT,count=n)
            if len(raw)!=n or int(raw['mat'].max())>=len(CODES):
                raise ValueError('Unexpected part '+name)
            total+=n//3
            origin=(float(row['origin_x']),float(row['origin_y']),0.)
            if category=='trees':
                chunks.append(raw)
                continue
            if category=='building':
                b=buildings[name]
                group=zones[name[0]]
                label=name+' | '+b['name']
                count+=1
            elif category=='ground':
                group,label=ground,'Pavements | campus plan'
                # Lower the border skirt down to the presentation slab.
                pos=raw['co']
                pos[np.isclose(pos[:,2],-.27,atol=.00001),2]=-5.48
                raw=planar_union(raw)
            else:
                group,label=public,'Site %03d'%int(name)
                if abs(origin[0])+abs(origin[1])>10000:
                    raise ValueError(label)
            mask=(raw['mat']==8)|(raw['mat']==12)
            if mask.any():
                sheet.append((name,raw[mask],origin))
                raw=raw[~mask]
            if len(raw)==0: continue
            obj=place(label,group,raw,origin)
            if category=='building':
                obj['building_id']=name
                obj['usage']=b['use']
                obj['storeys_estimate']=int(b['levels'])
                for key in ('reference','level','description','limits'):
                    obj[key]=references[name][key]
                print('Building',name,len(obj.data.vertices),len(obj.data.polygons))
        if f.read(1) or count!=32:
            raise ValueError('Incomplete scene')
    # Trunks and canopies remain independent so the tree layer can be switched off.
    wood=np.concatenate(chunks)
    mask=(wood['mat']==8)
    if (~mask).any():
        place('Tree trunks',plants,wood[~mask])
    if mask.any():
        sheet.append(('Trees',wood[mask],(0,0,0)))
    make_canopies(crowns,plants)
    for name,raw,origin in sheet:
        if not len(raw): continue
        obj=place('Detail | '+name,cards,raw,origin)
        if name in buildings:
            parent=bpy.data.objects.get(name+' | '+buildings[name]['name'])
            obj.parent=parent
            obj.location=(0,0,0)
        obj.hide_set(True)
    bpy.data.orphans_purge(do_recursive=True)
    rig=Studio(s,-5.48)
    # The runtime and the campus study share the same packed CC0 sky.
    world=s.world.node_tree
    env=world.nodes.new('ShaderNodeTexEnvironment')
    env.location=(-416,495)
    env.image=packed(ROOT/'assets/sky.hdr')
    bg=world.nodes.get('Background')
    world.links.new(env.outputs['Color'],bg.inputs['Color'])
    # Sky energy for indirect light must not overexpose the visible sky.
    ray=world.nodes.new('ShaderNodeLightPath')
    ray.location=(-920,18)
    strength=world.nodes.new('ShaderNodeMath')
    strength.operation='MULTIPLY_ADD'
    strength.location=(-497,-114)
    strength.label='Sky and diffuse fill'
    world.links.new(ray.outputs['Is Camera Ray'],strength.inputs[0])
    world.links.new(strength.outputs[0],bg.inputs['Strength'])
    sun=bpy.data.objects['Afternoon sun']
    # Lighting of each static study. The first three views are the same model
    # from three directions, so keep a single shadow direction on those plates.
    lighting=[((68,-95,102),2.13,1.02)]*3+[
        ((-48,-94,69),2.56,1.13), ((116,-25,76),2.63,1.07),
        ((75,-45,79),2.04,1.07), ((-112,-63,65),2.31,1.14),
        ((-47,-105,87),2.58,1.04), ((26,-20,138),1.61,1.72),
        ((-103,-47,62),2.47,1.38), ((73,-27,94),1.93,1.29)]
    for index,(pos,intensity,sky) in enumerate(lighting,1):
        look(sun,pos,(0,0,0))
        sun.keyframe_insert(data_path='rotation_euler',frame=index)
        sun.data.energy=intensity
        sun.data.keyframe_insert(data_path='energy',frame=index)
        for slot,value in [(1,.641-sky),(2,sky)]:
            strength.inputs[slot].default_value=value
            strength.inputs[slot].keyframe_insert(data_path='default_value',frame=index)
    # The shaded gallery and dark ceilings need a longer exposure than the plaza.
    for frame,ev in ((1,.23),(11,.23),(12,.84),(13,1.24),(14,1.89),(15,.29),(16,1.42),(17,.23),(18,.83),(19,1.5),(20,1.15),(21,1.31),(22,.84),(23,.32),(24,1.98)):
        s.view_settings.exposure=ev
        s.view_settings.keyframe_insert(data_path='exposure',frame=frame)
    for node in list(world.nodes):
        if node.type in ('TEX_COORD','SEPRGB','SEPXYZ','VALTORGB'):
            world.nodes.remove(node)
    rig.camera('01 | All four gardens',(-567.1,-822.2,812),(68.9,-13.2,5.),858.)
    rig.camera('02 | Top | north up',(-22.48,5.43,1020),(-22.48,5.43,0),1552.)
    rig.camera('03 | Both halls',(297,-29,167),(33,-31,5),lens=32.)
    rig.camera('04 | M11 | terrace',(53.22,-2.09,2.14),(68.08,23.87,6.41),lens=23.)
    rig.camera('05 | Z11 | portico',(107.29,-103.32,1.77),(87.61,-92.55,6.13),lens=20.)
    rig.camera('06 | Zhishan garden',(184,-170,13),(115,-168,11),lens=27.)
    # Ground cameras share the OpenGL walk's measured plan anchors and FOVs.
    from math import radians,tan
    def street(name,eye,aim,fov):
        to_xyz=lambda p: ((p[0]-1360)*1.55,(979-p[1])*1.55,p[2])
        rig.camera(name,to_xyz(eye),to_xyz(aim),lens=10.125/tan(radians(fov*.5)))
    street('07 | M11 | south-west stair',(1320.12,983.32,1.72),(1332.31,976.02,7.85),55)
    street('08 | Z11 | glass drum',(1412.7,1082.7,2.09),(1413.8,1065.2,7.35),48)
    street('09 | Z1 | courtyard',(1496.83,989.92,11.56),(1505.92,983.37,9.46),63)
    street('10 | Mingde | arcade',(1244.99,857.25,1.74),(1254.17,857.16,3.73),50)
    street('11 | Central garden',(1449.84,1101.21,1.93),(1422.89,1090.31,4.21),45)
    street('12 | 至善园 1 号 · 红砖天井',(1493.1216,986.19425,1.774),(1513.85745,986.32945,7.79),72)
    street('13 | 至善园 1 号 · 四楼外廊',(1510.63784,989.49032,11.31),(1502.67349,990.26374,10.92),73)
    street('14 | 三饭 · 长桌、商铺与卡座',(1406.246912,1039.842137,2.644),(1405.228993,1025.846254,2.53),68)
    street('15 | 二饭 · 自选餐岛',(1341.663298,971.37142,6.25),(1344.188043,967.813705,5.89),73)
    street('16 | 三楼 · 吊灯与木桌',(1347.923163,969.810604,10.78),(1360.494018,963.041682,10.78),68)
    street('17 | 生活区 · 门岗（推定）',(1424.09563,965.98895,1.7),(1436.98907,961.88323,1.82),53)
    street('18 | 三饭 · 东侧梯口',(1416.3701, 1032.70893, 2.644),(1415.87504, 1024.91173, 5.75),68)
    street('19 | 二楼 · 原第四食堂（推定）',(1413.08026, 1022.84273, 6.82),(1401.28915, 1029.97516, 6.42),67)
    street('20 | 至善学生活动中心 · 门厅（推定）',(1413.4488, 1020.50177, 11.22),(1410.78923, 1024.73686, 11.29),70)
    street('21 | 活动中心 · 多功能厅（推定）',(1406.13357, 1032.25342, 11.22),(1393.9774, 1033.02524, 11.27),61)
    street('22 | 三饭 · 北门折返梯',(1398.03658, 1001.64799, 2.25),(1399.16684, 1005.03876, 4.16),74)
    street('23 | 三饭 · 西门与外楼梯',(1380.912666, 1050.814469, 1.7),(1389.222495, 1043.202289, 5.16),52)
    street('24 | 三饭 · 餐具回收与西门',(1398.545472, 1043.576349, 2.644),(1393.909952, 1044.588239, 2.646),74)
    rig.finish((68.9,-13.2,5.),555.,True)
    s['units_note']='1 Blender unit = 1 m. East +X, north +Y, elevation +Z. Placement is approximate.'
    s['view_note']='Solid view shows simplified crowns. Render uses packed foliage and sign textures.'
    s['site']='SYSU East Campus | study boundary | 32 buildings'
    target.parent.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(target),relative_remap=False,compress=True)
    print('DCC',count,'buildings',total,'source triangles',len(s.objects),'objects')

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    SOURCE=Path(args[0]).resolve()
    create(Path(args[1]).resolve() if len(args)>1 else SOURCE.parent/'Campus-District.blend')
