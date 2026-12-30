"""Open one of the two .blend files before running this Blender script.
It checks packed data and camera markers, then renders proof images to -- <dir>.
Pass optional one-based view numbers after the directory to render only a subset.
"""
from pathlib import Path
import bpy
import sys
import json

def check(ok, message):
    if not ok:
        raise RuntimeError(message)

def validate(folder, views):
    folder.mkdir(parents=True,exist_ok=True)
    scene=bpy.context.scene
    check(not bpy.data.libraries, 'Unexpected external library')
    for font in bpy.data.fonts:
        check(font.filepath in ('<builtin>','') or font.packed_file, 'External font')
    images=[]
    for i in bpy.data.images:
        if i.source=='FILE' and i.filepath:
            check(i.packed_file is not None, 'Unpacked image '+i.name)
            check(i.size[0]>0 and i.size[1]>0, 'Empty image '+i.name)
            images.append(i.name)
    check(scene.camera and scene.world, 'Camera or environment missing')
    objects=list(scene.objects)
    for o in objects:
        if o.type=='MESH':
            check(not o.data.validate(verbose=False), 'Invalid mesh '+o.name)
    cams=sorted((o for o in objects if o.type=='CAMERA'),key=lambda o:o.name)
    data={'file':Path(bpy.data.filepath).name, 'objects':len(objects), 'images':images,
          'materials':len(bpy.data.materials),'views':[o.name for o in cams], 'collections':[]}
    print('SCENE',data['file'],len(objects),'objects',data['materials'],'materials',
          len(images),'packed images',len(cams),'cameras')
    for col in scene.collection.children:
        faces=sum(len(o.data.polygons) for o in col.objects if o.type=='MESH')
        data['collections'].append(dict(name=col.name,objects=len(col.objects),polygons=faces,
                                        render=not col.hide_render))
        print('COL',col.name,len(col.objects),faces,col.hide_render)
    numbers={o.get('building_id'):o for o in objects if 'building_id' in o}
    if numbers:
        check(len(numbers)==32 and len(cams)==24,'District coverage')
        check(all(o.get('reference') and o.get('limits') for o in numbers.values()),'Sources')
        for o in numbers.values():
            check(o.data.attributes.get('sharp_edge') is not None and o.data.normals_domain!='POINT',
                  'Rounded architectural corners on '+o.name)
        for site in ('M11','Z11'):
            obj=numbers[site]
            # M11 has a two-sided ceiling slab at 13.40..13.455 m, below its roof.
            large=[p for p in obj.data.polygons if p.center.z>13 and p.area>195]
            roofs=[p for p in large if obj.material_slots[p.material_index].name=='06 | Roof']
            if site=='M11':
                for z,direction in ((13.4,-1),(13.455,1)):
                    slab=[p for p in large if abs(p.center.z-z)<.001]
                    check(len(slab)>=2 and all(not p.use_smooth and p.normal.z*direction>.999 for p in slab),
                          'Incorrect dining ceiling at '+str(z))
            check(roofs and all(not p.use_smooth and p.normal.z>.999 for p in roofs),
                  'Roof must be horizontal, flat shaded and face up on '+site)
        check({'sky.hdr','leaves.png','signs.png'}<=set(images),'Packed site textures')
        proxy=bpy.data.objects['Canopies | workbench only']
        check(proxy.hide_render and len(proxy.data.polygons)==979*80,'Crown proxy count')
        data['building_ids']=sorted(numbers)
    else:
        check(len(cams)==13,'Workshop coverage')
        for site in ('M11','Z11','Bike'):
            near,far=[bpy.data.collections[site+suffix] for suffix in ('_near','_far')]
            check(near.objects and far.objects and not near.hide_render and far.hide_render,'LOD groups')
    check(len(scene.timeline_markers)==scene.frame_end==len(cams),'View count')
    scene.render.engine='CYCLES'
    scene.cycles.samples=4
    scene.cycles.use_denoising=True
    scene.render.resolution_x=768
    scene.render.resolution_y=432
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='JPEG'
    scene.render.image_settings.quality=96
    scene.render.threads_mode='FIXED'
    scene.render.threads=7
    scene.cycles.max_bounces=3
    scene.cycles.diffuse_bounces=1
    scene.cycles.glossy_bounces=1
    for i,camera in enumerate(cams,1):
        scene.frame_set(i)
        check(scene.camera==camera, 'Frame does not switch camera '+camera.name)
        if views and i not in views:
            continue
        scene.render.filepath=str(folder/f'test{i}.jpg')
        bpy.ops.render.render(write_still=True)
    (folder/'check.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
    print('PASS')

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    validate(Path(args[0]).resolve(),set(int(arg) for arg in args[1:]))
