"""A self-contained studio rig. No cameras or lights are part of OBJ interchange."""
from math import radians
import bpy
from mathutils import Vector as V

def look(obj, eye, aim):
    obj.location=V(eye)
    obj.rotation_euler=(V(aim)-V(eye)).to_track_quat('-Z','Y').to_euler()
    return obj

class Studio:
    def __init__(self, scene, ground=-.014):
        self.scene=scene
        scene.unit_settings.system='METRIC'
        scene.unit_settings.scale_length=1
        scene.render.engine='CYCLES'
        scene.cycles.samples=20
        scene.cycles.use_denoising=True
        scene.cycles.max_bounces=5
        scene.cycles.diffuse_bounces=2
        scene.cycles.glossy_bounces=2
        scene.cycles.transparent_max_bounces=12
        scene.render.resolution_x=2304
        scene.render.resolution_y=1296
        scene.render.resolution_percentage=100
        self.col=bpy.data.collections.new('Studio | cameras and light')
        scene.collection.children.link(self.col)
        scene.world=bpy.data.worlds.new('Clear afternoon')
        scene.world.use_nodes=True
        node=scene.world.node_tree
        bg=node.nodes.get('Background')
        # Gentle sky gradient, using the world normal instead of an external HDRI.
        tex=node.nodes.new('ShaderNodeTexCoord')
        sep=node.nodes.new('ShaderNodeSeparateXYZ')
        ramp=node.nodes.new('ShaderNodeValToRGB')
        ramp.color_ramp.elements[0].color=(.692,.780,.883,1.)
        ramp.color_ramp.elements[1].color=(.207,.391,.716,1.)
        ramp.color_ramp.elements[1].position=.84
        tex.location=(-890,140)
        sep.location=(-660,140)
        ramp.location=(-470,140)
        node.links.new(tex.outputs['Normal'],sep.inputs[0])
        node.links.new(sep.outputs['Z'],ramp.inputs[0])
        node.links.new(ramp.outputs['Color'],bg.inputs['Color'])
        bg.inputs['Strength'].default_value=.74
        sun=bpy.data.lights.new('Afternoon sun','SUN')
        sun.energy=3.16
        sun.color=(1.,.896,.741)
        sun.angle=radians(3.2)
        look(self.link(sun),(68,-95,102),(0,0,0))
        if ground is not None:
            m=bpy.data.meshes.new('Plinth | render only')
            m.from_pydata([(a,b,ground) for a,b in [(-2500,-2500),(2500,-2500),
                           (2500,2500),(-2500,2500)]],[],[(0,1,2,3)])
            paint=bpy.data.materials.new('Pale stone')
            paint.diffuse_color=(.51,.493,.452,1)
            m.materials.append(paint)
            self.link(m)
        scene.view_settings.look='AgX - Medium High Contrast'

    def link(self,data):
        obj=bpy.data.objects.new(data.name,data)
        self.col.objects.link(obj)
        return obj

    def camera(self,name,eye,aim,ortho=0,lens=44,near=.05):
        data=bpy.data.cameras.new(name)
        data.clip_end=3800
        data.clip_start=near
        if ortho:
            data.type='ORTHO'
            data.ortho_scale=ortho
        else:
            data.lens=lens
        obj=look(self.link(data),eye,aim)
        if not self.scene.camera:
            self.scene.camera=obj
        return obj

    def finish(self,center,distance,vertex=False):
        bpy.context.view_layer.update()
        # One static view per frame. Arrow keys work without an add-on,
        # an external camera rig or any embedded script execution.
        views=sorted((o for o in self.col.objects if o.type=='CAMERA'),key=lambda o:o.name)
        for i,cam in enumerate(views,1):
            self.scene.timeline_markers.new(cam.name,frame=i).camera=cam
        self.scene.frame_start=1
        self.scene.frame_end=len(views)
        self.scene.frame_set(1)
        self.scene.camera=views[0]
        info=bpy.data.texts.new('READ ME | 模型与相机.txt')
        info.write('中山大学东校园 · 生活区外观及公共空间\n\n')
        info.write('按小键盘 0 进入相机视图，时间线每一帧对应一台相机。左右方向键翻页，F12 渲染。\n')
        info.write('模型使用近似米制。楼高、屋面、背立面与遮挡部分为估计。\n\n')
        if vertex:
            info.write('向东 +X，向北 +Y，高度 +Z。按四园分组，楼栋自定义属性含编号和建模依据。\n')
            info.write('实体视图显示代理树冠，渲染启用已打包的叶片和店招。外围远景只在漫游程序里。\n\n')
        else:
            info.write('近景集合 _near 默认显示。若切换到 _far，请先关闭对应近景集合的显示和渲染。\n')
            info.write('建筑在这里分开展示，实际相对位置见 Campus-District.blend。\n\n')
        info.write('\n'.join(cam.name for cam in views))
        for obj in self.col.objects:
            obj.hide_set(True)
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type!='VIEW_3D':
                    continue
                sp=area.spaces.active
                sp.shading.color_type='VERTEX' if vertex else 'MATERIAL'
                sp.shading.show_cavity=True
                sp.shading.cavity_type='BOTH'
                sp.shading.show_shadows=True
                sp.shading.background_type='WORLD'
                sp.overlay.show_floor=False
                sp.overlay.show_axis_x=False
                sp.overlay.show_axis_y=False
                sp.overlay.show_cursor=False
                sp.region_3d.view_perspective='ORTHO'
                sp.region_3d.view_rotation=self.scene.camera.rotation_euler.to_quaternion()
                sp.region_3d.view_distance=distance
                sp.region_3d.view_location=center
                sp.clip_end=4800
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.object.select_all(action='DESELECT')

def workshop(scene):
    s=Studio(scene)
    s.camera('01 | Dining halls',(175.24,-308.56,140),(-1.76,-17.56,6),278.)
    s.camera('02 | M11 | terraces',(-33,-46,5.6),(-19,-4,6.9),lens=36.)
    s.camera('03 | M11 | portico',(-155,-45,7.1),(-126,-22,7.5),lens=28.)
    s.camera('04 | Z11 | east elevation',(135,-27,10),(98,-11,7),lens=29.)
    s.camera('05 | Z11 | south drum',(112,-94,12),(97,-57,8.1),lens=33.)
    s.camera('06 | Bicycle',(1.72,-51.08,1.46),(0,-48,.6),lens=52.,near=.009)
    s.finish((-1.76,-17.56,6),178.)
