"""blender -b --factory-startup -P tools/atelier/build.py -- <output directory>"""
import bpy, bmesh
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from parts import Model, V
import mingde
import zhishan
import bicycle
import dining

def generate(out, projects):
    out.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1.
    scene.render.engine='CYCLES'
    scene.cycles.samples=24
    groups=[]
    for code, make, offset in projects:
        for high in (True,False):
            name=code+('_near' if high else '_far')
            model=Model(name,high)
            make(model)
            dining.dining(model)
            col=model.finish()
            groups.append((col,offset,high))
            bpy.ops.object.select_all(action='DESELECT')
            for obj in col.objects:
                obj.select_set(True)
            bpy.context.view_layer.update()
            if model.text_objects:
                # Bake the inscription outlines, rather than linking a machine-specific font.
                bpy.context.view_layer.objects.active=model.text_objects[0]
                bpy.ops.object.convert(target='MESH')
            # All objects are relative to the surveyed CSV centre. Export before
            # placing the individual collections side by side for the DCC workspace.
            bpy.ops.wm.obj_export(filepath=str(out/(name+'.obj')),export_selected_objects=True,
                export_uv=True,export_normals=True,export_materials=True,export_triangulated_mesh=True,
                forward_axis='NEGATIVE_Z',up_axis='Y',apply_modifiers=True)
            print('Built',name,len(col.objects),'parts')
    bpy.ops.object.select_all(action='DESELECT')
    for col,offset,visible in groups:
        for obj in col.objects:
            obj.location += V(offset)
            # Join abutting edges within each editable piece after interchange.
            # Corners remain sharp via flat-shaded faces and per-corner UVs.
            mesh = obj.data
            bm = bmesh.new()
            bm.from_mesh(mesh)
            bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.000005)
            bm.to_mesh(mesh)
            bm.free()
            mesh.update()
        col.hide_viewport=col.hide_render=not visible
    bpy.data.orphans_purge(do_recursive=True)
    for curve in list(bpy.data.curves):
        if curve.users==0:
            bpy.data.curves.remove(curve)
    for f in list(bpy.data.fonts):
        if f.users==0:
            bpy.data.fonts.remove(f)
    from studio import workshop
    workshop(scene)
    from finishes import workbench_finishes
    workbench_finishes(scene)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Campus-Atelier.blend'),relative_remap=False,compress=True)

if __name__=='__main__':
    out=Path(sys.argv[sys.argv.index('--')+1]).resolve() if '--' in sys.argv else Path.cwd()/'atelier-build'
    projects=[('M11',mingde.build,(-63,0,0)), ('Z11',zhishan.build,(74,0,0)),
              ('Bike',bicycle.build,(0,-48,0))]
    generate(out, projects)
