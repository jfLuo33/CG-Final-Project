"""Blender background script. Open Campus-Atelier.blend before running.
Produces same-camera architectural mesh studies. Never writes the open .blend.
"""
import bpy,sys
from pathlib import Path
from mathutils import Vector as V
from math import radians

def draw(directory):
    scene=bpy.context.scene
    directory.mkdir(parents=True,exist_ok=True)
    scene.render.engine='CYCLES'
    scene.cycles.samples=8
    scene.cycles.max_bounces=3
    scene.cycles.diffuse_bounces=1
    scene.cycles.use_denoising=True
    scene.render.resolution_x=1552
    scene.render.resolution_y=880
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='JPEG'
    scene.render.image_settings.quality=97
    scene.render.threads_mode='FIXED'
    scene.render.threads=7
    # Keep colour coding by material family. Draw actual triangle edges.
    for material in list(bpy.data.materials):
        if not material.use_nodes: continue
        nodes=material.node_tree.nodes
        links=material.node_tree.links
        bs=nodes.get('Principled BSDF')
        if not bs: continue
        tint=material.diffuse_color
        glass=material.name.split('_')[0] in ('Atrium','Retail','GreenPane','Curtain','Frost')
        base=(.223,.418,.416,1) if glass else tuple(.39+.57*x for x in tint[:3])+(1,)
        bs.inputs['Metallic'].default_value=0.
        bs.inputs['Coat Weight'].default_value=0.
        for link in list(bs.inputs['Normal'].links):
            links.remove(link)
        bs.inputs['Roughness'].default_value=.92
        bs.inputs['Emission Strength'].default_value=0.
        wire=nodes.new('ShaderNodeWireframe')
        wire.use_pixel_size=True
        wire.inputs['Size'].default_value=.708
        mix=nodes.new('ShaderNodeMixRGB')
        mix.inputs[1].default_value=base
        mix.inputs[2].default_value=(.021,.069,.063,1)
        links.new(wire.outputs[0],mix.inputs[0])
        links.new(mix.outputs[0],bs.inputs['Base Color'])
    cam=scene.camera
    cam.data.type='ORTHO'
    scene.view_settings.exposure=.29
    sun=bpy.data.lights['Afternoon sun']
    sun.angle=radians(6.5)
    sun.energy=2.43
    for site,eye,aim,width in [('M11',(15,-171,87),(-66,1,6),172.),('Z11',(218,-98,89),(66,-5,6),144.)]:
        cam.location=eye
        cam.rotation_euler=(V(aim)-V(eye)).to_track_quat('-Z','Y').to_euler()
        cam.data.ortho_scale=width
        for lod in ('near','far'):
            name=site+'_'+lod
            for col in scene.collection.children:
                if col.name.startswith('Studio'): continue
                col.hide_render=col.hide_viewport=col.name!=name
            bpy.context.view_layer.update()
            scene.render.filepath=str(directory/(name+'.jpg'))
            bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    draw(Path(sys.argv[sys.argv.index('--')+1]).resolve())
