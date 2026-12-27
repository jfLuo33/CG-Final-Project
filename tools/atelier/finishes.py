"""Metric Cycles finishes shared by the study and the full model.
Attach after OBJ interchange so that glTF-style node conversions cannot change
the material keys or neutral colours consumed by the OpenGL pipeline.
"""
from pathlib import Path
import bpy

ROOT=Path(__file__).resolve().parents[2]
PITCH={
    'Mosaic':(.067,.067,.00155,0.),
    'StripTile':(.186,.06,.00161,0.),
    'WalkBrick':(.225,.11,.0024,.5),
    'Paving':(.613,.612,.0035,0.),
    'Roof':(1.14,1.14,.0045,0.),
    'Herringbone':(.243,.119,.0026,.5),
}
PANE={'Glass','Windows','Atrium','GreenPane','Curtain','Retail','Frost'}

def packed(path,mask=False):
    # Reuse the image even after replacing its absolute path with a packed one.
    path=Path(path)
    img=bpy.data.images.get(path.name)
    if img is None:
        img=bpy.data.images.load(str(path),check_existing=True)
        if mask:
            img.colorspace_settings.name='Non-Color'
        img.pack()
        img.filepath='//textures/'+path.name
    if not img.packed_file:
        raise RuntimeError('External texture '+path.name)
    return img

class Surface:
    """Generate an editable node group, instanced by all paints of the same kind."""
    def __init__(self,kind):
        self.kind=kind
        self.glass=kind in PANE
        self.name='Campus | '+kind
        group=bpy.data.node_groups.get(self.name)
        if group is not None:
            self.tree=group
            return
        self.tree=bpy.data.node_groups.new(self.name,'ShaderNodeTree')
        pins=[('Tint','INPUT','Color'),('Colour','OUTPUT','Color')]
        if self.glass:
            pins.append(('Interior','OUTPUT','Color'))
        else:
            pins.extend([('Normal','INPUT','Vector'),('Normal','OUTPUT','Vector')])
        for name,direction,typ in pins:
            self.tree.interface.new_socket(name=name,in_out=direction,socket_type='NodeSocket'+typ)
        self.inlet=self.node('NodeGroupInput',-560,744,'Material')
        self.geo=self.node('NewGeometry',-2100,110,'World geometry')
        self.out=self.node('NodeGroupOutput',1320,355,'To surface')
        face=self.geo.outputs['Normal']
        point=self.geo.outputs['Position']
        if self.glass:
            point=self.recess(point,face)
        # Tangent along a vertical facade and height form metre-scale UVs.
        # For the horizontal caps switch to XY so tiles do not stretch to lines.
        tangent=self.node('VectorMath',-1020,33,'Horizontal tangent')
        tangent.operation='CROSS_PRODUCT'
        tangent.inputs[0].default_value=(0,0,1)
        self.wire(face,tangent.inputs[1])
        span=self.node('VectorMath',-790,-40,'Distance along the wall')
        span.operation='DOT_PRODUCT'
        self.wire(point,span.inputs[0])
        self.wire(tangent.outputs['Vector'],span.inputs[1])
        height=self.node('SeparateXYZ',-796,-310,'Elevation')
        self.wire(point,height.inputs[0])
        coords=self.node('CombineXYZ',-565,-91,'Elevation UV')
        self.wire(span.outputs['Value'],coords.inputs['X'])
        self.wire(height.outputs['Z'],coords.inputs['Y'])
        c=coords.outputs[0]
        if not self.glass:
            z=self.node('SeparateXYZ',-1350,284,'Face direction')
            self.wire(face,z.inputs[0])
            flat=self.math('ABSOLUTE',-1091,303,'Horizontal surface',z.outputs['Z'])
            top=self.node('VectorMath',-573,236,'Top UV minus wall UV')
            top.operation='SUBTRACT'
            self.wire(point,top.inputs[0])
            self.wire(c,top.inputs[1])
            blend=self.node('VectorMath',-335,219,'Projection')
            blend.operation='MULTIPLY_ADD'
            self.wire(top.outputs[0],blend.inputs[0])
            self.wire(flat,blend.inputs[1])
            self.wire(c,blend.inputs[2])
            c=blend.outputs[0]
        self.coords=c
        if self.glass:
            self.glazing()
        else:
            self.tiles()

    def node(self,kind,x,y,label):
        key=kind if kind.startswith('NodeGroup') else 'ShaderNode'+kind
        a=self.tree.nodes.new(key)
        a.location=(x,y)
        a.label=label
        return a

    def wire(self,a,b):
        if isinstance(a,bpy.types.NodeSocket):
            self.tree.links.new(a,b)
        else:
            b.default_value=a

    def math(self,op,x,y,label,*values):
        a=self.node('Math',x,y,label)
        a.operation=op
        for j,v in enumerate(values):
            self.wire(v,a.inputs[j])
        return a.outputs[0]

    def mix(self,x,y,title,op,f,a,b):
        n=self.node('MixRGB',x,y,title)
        n.blend_type=op
        self.wire(f,n.inputs[0])
        self.wire(a,n.inputs[1])
        self.wire(b,n.inputs[2])
        return n.outputs[0]

    def recess(self,p,n):
        # Intersect the view ray with a shallow plane behind the physical glass.
        ray=self.geo.outputs['Incoming']
        dp=self.node('VectorMath',-1853,-312,'Angle to glass')
        dp.operation='DOT_PRODUCT'
        self.wire(ray,dp.inputs[0])
        self.wire(n,dp.inputs[1])
        cosine=self.math('ABSOLUTE',-1640,-350,'Two sides',dp.outputs['Value'])
        safe=self.math('MAXIMUM',-1455,-358,'Limit grazing angles',cosine,.32)
        depth={'Frost':.037,'Curtain':.14,'Atrium':1.57,'Retail':.93}.get(self.kind,.62)
        travel=self.math('DIVIDE',-1272,-360,'Interior depth',depth,safe)
        along=self.node('VectorMath',-1460,-72,'Setback')
        along.operation='SCALE'
        self.wire(ray,along.inputs[0])
        self.wire(travel,along.inputs['Scale'])
        back=self.node('VectorMath',-1213,-58,'Inner plane')
        back.operation='SUBTRACT'
        self.wire(p,back.inputs[0])
        self.wire(along.outputs[0],back.inputs[1])
        return back.outputs[0]

    def courses(self,x,y,label,w,h,joint,offset,c1,c2,mortar):
        n=self.node('TexBrick',x,y,label)
        n.offset=offset
        n.offset_frequency=2
        for key,value in [('Vector',self.coords),('Scale',1.),('Brick Width',w),
                          ('Row Height',h),('Mortar Size',joint),('Mortar Smooth',.235),
                          ('Color1',c1),('Color2',c2),('Mortar',mortar)]:
            self.wire(value,n.inputs[key])
        return n.outputs['Color'],n.outputs['Fac']

    def tiles(self):
        w,h,joint,offset=PITCH[self.kind]
        grout=.6 if self.kind=='StripTile' else .44
        tile,seam=self.courses(-51,165,'Pitch in metres',w,h,joint,offset,
            (1.,.99,.961,1),(.754,.796,.771,1),(grout,grout,grout,1))
        # Suppress moire on the orthographic campus sheet and distant elevations.
        camera=self.node('CameraData',-239,613,'View distance')
        falloff=self.node('MapRange',-21,678,'Fade fine courses')
        falloff.clamp=True
        falloff.interpolation_type='SMOOTHERSTEP'
        self.wire(camera.outputs['View Distance'],falloff.inputs['Value'])
        for key,v in [('From Min',w*103+10),('From Max',w*350+39),('To Min',.93),('To Max',0.)]:
            falloff.inputs[key].default_value=v
        amount=falloff.outputs['Result']
        col=self.mix(365,629,'Individual tiles','MULTIPLY',amount,self.inlet.outputs['Tint'],tile)
        self.wire(col,self.out.inputs['Colour'])
        b=self.node('Bump',647,151,'Recessed joints')
        self.wire(self.math('MULTIPLY',361,246,'Grout depth',amount,.41),b.inputs['Strength'])
        b.invert=True
        b.inputs['Distance'].default_value=joint*1.8
        self.wire(seam,b.inputs['Height'])
        self.wire(self.inlet.outputs['Normal'],b.inputs['Normal'])
        self.wire(b.outputs[0],self.out.inputs['Normal'])

    def glazing(self):
        # The fine blinds are laid over a coarser grid of opaque room dividers.
        blinds=self.kind in ('Curtain','Frost')
        cell,_=self.courses(-310,571,'Room bays',2.67,3.81,.075,.5,
            (.965,.896,.761,1),(.285,.488,.553,1),(.154,.217,.184,1))
        slats,_=self.courses(-305,-12,'Curtains' if blinds else 'Sun shades',
            .138 if blinds else 1.31,3.85 if blinds else .237,.009 if blinds else .008,0.,
            (.997,.989,.949,1),(.419,.47,.502,1),(.129,.143,.141,1))
        light=self.mix(133,210,'Light through slats','MULTIPLY',.91 if blinds else .57,cell,slats)
        inner=self.mix(395,496,'Glazing tint','MULTIPLY',.84,self.inlet.outputs['Tint'],light)
        self.wire(inner,self.out.inputs['Colour'])
        self.wire(light,self.out.inputs['Interior'])

    def apply(self,mat,bs,base,normal=None):
        tree=mat.node_tree
        group=tree.nodes.new('ShaderNodeGroup')
        group.node_tree=self.tree
        group.label=self.name
        group.location=(72,313)
        group.width=211
        if base is not None:
            tree.links.new(base,group.inputs['Tint'])
        else:
            group.inputs['Tint'].default_value=bs.inputs['Base Color'].default_value
        tree.links.new(group.outputs['Colour'],bs.inputs['Base Color'])
        if self.glass:
            tree.links.new(group.outputs['Interior'],bs.inputs['Emission Color'])
            bs.inputs['Emission Strength'].default_value={
                'Frost':.126,'Curtain':.127,'Retail':.073,'Atrium':.052}.get(self.kind,.035)
            bs.inputs['Metallic'].default_value=.21
            bs.inputs['Coat Weight'].default_value=.44
            bs.inputs['Coat Roughness'].default_value=.084
        else:
            if normal is None:
                ng=tree.nodes.new('ShaderNodeNewGeometry')
                ng.location=(-202,118)
                normal=ng.outputs['Normal']
            tree.links.new(normal,group.inputs['Normal'])
            tree.links.new(group.outputs['Normal'],bs.inputs['Normal'])
            bs.inputs['Roughness'].default_value={'Mosaic':.457,'StripTile':.616}.get(self.kind,.75)
        bs.location=(365,313)
        tree.nodes.get('Material Output').location=(701,313)

def workbench_finishes(scene):
    # This step runs only after all OBJ and MTL files have been written.
    for m in list(bpy.data.materials):
        if not m.use_nodes:
            continue
        name=m.name.split('_')[0]
        if name in PITCH or name in PANE:
            bs=m.node_tree.nodes.get('Principled BSDF')
            Surface(name).apply(m,bs,None)
    scene.view_settings.exposure=.154
