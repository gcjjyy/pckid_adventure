"""Blender 4.3 headless model, rigid skin and animation for GPT Image pose input.
Use bpy 4.3 with CPython 3.11, NumPy 1.26, and ImageMagick montage.
"""
import bpy as b
from math import radians as rad
from mathutils import Vector
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
out = Path(__file__).resolve().parents[1] / 'art' / 'hero'
out.mkdir(parents=True, exist_ok=True)
b.ops.wm.read_factory_settings(use_empty=True)
s = b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=5
s.cycles.use_denoising=True
s.cycles.max_bounces=2
s.render.resolution_x=s.render.resolution_y=320
s.render.resolution_percentage=100
s.render.film_transparent=True
s.view_settings.view_transform='Standard'
s.render.fps=12
s.world=b.data.worlds.new('Studio')
s.world.use_nodes=True
s.world.node_tree.nodes['Background'].inputs[0].default_value=(.64,.73,.91,1)
rig=b.data.objects.new('PC Kid',b.data.armatures.new('Kid rig'))
s.collection.objects.link(rig)
b.context.view_layer.objects.active=rig
rig.select_set(True)
b.ops.object.mode_set(mode='EDIT')
def joint(name, xyz, parent=None):
    bone=rig.data.edit_bones.new(name)
    bone.head=xyz
    bone.tail=Vector(xyz)+Vector((0,0,.25))
    if parent: bone.parent=rig.data.edit_bones[parent]
joint('pelvis',(0,0,.94))
joint('spine',(0,0,1),'pelvis')
joint('head',(0,0,1.72),'spine')
for side,sign in [('L',-1),('R',1)]:
    joint('thigh'+side,(sign*.255,0,.92),'pelvis')
    joint('leg'+side,(sign*.255,0,.59),'thigh'+side)
    joint('shoe'+side,(sign*.255,0,.24),'leg'+side)
    joint('arm'+side,(sign*.52,0,1.59),'spine')
    joint('forearm'+side,(sign*.56,0,1.26),'arm'+side)
b.ops.object.mode_set(mode='OBJECT')
rig.show_in_front=True
colors={}
def mat(hexcode):
    if hexcode not in colors:
        m=b.data.materials.new(hexcode)
        m.diffuse_color=tuple((c/255)**2.2 for c in bytes.fromhex(hexcode))+(1,)
        colors[hexcode]=m
    return colors[hexcode]
def skin(part,bone,c):
    part.data.materials.append(mat(c))
    part.name=bone+' • '+part.name
    part.parent=rig
    part.parent_type='BONE'
    part.parent_bone=bone
    matx=rig.data.bones[bone].matrix_local.copy()
    matx.translation=rig.data.bones[bone].tail_local
    part.matrix_parent_inverse=matx.inverted()
    for face in getattr(part.data,'polygons',[]): face.use_smooth=True
    return part
def ball(name,pos,r,c,angle=0):
    b.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=16,location=pos)
    ob=b.context.object
    ob.scale=r
    ob.rotation_euler.y=rad(angle)
    return skin(ob,name,c)
def line(coords,c,d=.021):
    path=b.data.curves.new('line','CURVE')
    path.dimensions='3D'; path.bevel_depth=d; path.bevel_resolution=3
    spl=path.splines.new('BEZIER'); spl.bezier_points.add(len(coords)-1)
    for v,p in zip(spl.bezier_points,coords):
        v.co=p;v.handle_left_type=v.handle_right_type='AUTO'
    ob=b.data.objects.new('Face',path)
    s.collection.objects.link(ob)
    skin(ob,'head',c)
    return ob
ink='1f1434'; green='d5f962'; ivory='fff3bf'; shirt='ff7212'; shoe='ff5e11'
ball('spine',(0,0,1.32),(.57,.46,.51),shirt)
ball('pelvis',(0,0,.94),(.51,.4,.26),'243663')
ball('head',(0,0,2.69),(1.13,.98,1.08),green)
ball('head',(0,-.115,2.17),(1.08,.99,.67),ivory)
ball('head',(0,-1.095,2.14),(.17,.021,.091),ink)
ball('head',(0,-1.12,2.11),(.114,.02,.045),'f24944')
eyes=[]; lids=[]
for side,k in [('L',-1),('R',1)]:
    x=k*.255
    ball('thigh'+side,(x,0,.77),(.222,.205,.265),'243663')
    ball('leg'+side,(x,0,.46),(.152,.153,.217),ivory)
    ball('shoe'+side,(x,-.077,.207),(.234,.34,.20),shoe)
    ball('shoe'+side,(x,-.092,.086),(.239,.355,.080),'fff2d9')
    ball('shoe'+side,(x,-.306,.264),(.203,.071,.071),'fff2d9')
    ball('arm'+side,(k*.54,0,1.47),(.191,.207,.249),shirt)
    ball('forearm'+side,(k*.56,0,1.18),(.18,.18,.224),shirt)
    ball('forearm'+side,(k*.56,-.03,.96),(.177,.19,.181),ivory)
    ball('forearm'+side,(k*.55,-.187,1.04),(.09,.086,.082),ivory)
    ball('head',(k*1.055,-.35,2.32),(.166,.113,.18),ivory)
    ball('head',(k*1.04,0,3.41),(.41,.165,.173),green,-k*15)
    b.ops.mesh.primitive_cone_add(vertices=28,radius1=.148,radius2=.045,depth=.36,location=(k*.686,0,3.614))
    horn=skin(b.context.object,'head','fffbdd')
    horn.rotation_euler.y=rad(27*k)
    horn.modifiers.new('Soft tip','BEVEL').width=.049
    cheek=ball('head',(k*.619,-.922,2.31),(.187,.056,.091),'ff9984')
    cheek.rotation_euler.z=rad(k*30)
    eyes.append(ball('head',(k*.461,-.882,2.72),(.083,.06,.157),ink))
    eyes.append(ball('head',(k*.468,-.936,2.789),(.032,.021,.042),'ffffff'))
    line([(k*.325,-.880,2.963),(k*.50,-.828,3.036),(k*.667,-.716,3.018)],ink)
    lids.append(line([(k*.302,-.973,2.741),(k*.462,-.917,2.681),(k*.647,-.824,2.74)],ink,.032))
def pose(name,rx=0,ry=0,rz=0):
    p=rig.pose.bones[name]
    p.rotation_mode='XYZ'
    # Bone-space y is vertical and local z points toward the camera.
    p.rotation_euler=(rad(rx),rad(rz),rad(-ry))
    p.keyframe_insert('rotation_euler',frame=f)
# Locomotion keyframes are contact / passing / flight, alternating legs.
# Each side contains hip, knee, upper-arm, elbow rotations in degrees.
keys=[
 ('ready',0,0,0,(-9,8,10,-44),(10,2,-6,-50)),
 ('blink',0,-7,-.06,(-10,9,5,-30),(8,2,-4,-36)),
 ('run A',10,-2,0,(-59,28,61,-58),(35,43,-51,-46)),
 ('run B',12,1,-.10,(-11,35,17,-50),(-1,98,-16,-69)),
 ('run C',12,0,.015,(30,22,-48,-70),(-68,60,39,-70)),
 ('run D',10,-2,0,(35,43,-51,-46),(-59,28,61,-58)),
 ('run E',12,1,-.10,(-1,98,-16,-69),(-11,35,17,-50)),
 ('run F',12,0,.015,(-68,60,39,-70),(30,22,-48,-70)),
 ('rise',-6,6,.05,(-76,49,54,-16),(32,57,-128,-15)),
 ('fall',-5,2,.06,(16,49,71,-15),(-42,32,-56,-13)),
 ('throw',11,-6,-.08,(-37,25,-87,0),(37,10,70,-33)),
 ('hurt',-17,-15,0,(-43,40,-24,-62),(-50,32,-51,-70))]
for f,(name,lean,nod,lift,L,R) in enumerate(keys,1):
    s.timeline_markers.new(name,frame=f)
    p=rig.pose.bones['pelvis']
    p.location=(0,lift,0)
    p.keyframe_insert('location',frame=f)
    pose('pelvis',rz=57 if f>2 else 37)
    pose('spine',lean)
    pose('head',-lean*.74+nod,rz=-26 if f>2 else -11)
    for part,k in [(x,True) for x in eyes]+[(x,False) for x in lids]:
        part.hide_render=((f in (2,12))==k)
        part.keyframe_insert('hide_render',frame=f)
    for side,(hip,knee,arm,elbow) in [('L',L),('R',R)]:
        pose('thigh'+side,hip)
        pose('leg'+side,knee)
        pose('shoe'+side,-(hip+knee)*.53)
        pose('arm'+side,arm,8 if side=='L' else -8)
        pose('forearm'+side,elbow)
s.frame_start=1;s.frame_end=len(keys)
b.ops.object.camera_add(location=(0,-11,1.98),rotation=(rad(90),0,0))
s.camera=b.context.object
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=4.68
b.ops.object.light_add(type='AREA',location=(-3,-5,7))
light=b.context.object
light.data.energy=400
light.data.shape='DISK';light.data.size=5
light.rotation_euler=(Vector((0,0,1.8))-light.location).to_track_quat('-Z','Y').to_euler()
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=str(out/'kid.blend'),compress=True)
with TemporaryDirectory() as d:
    s.render.filepath=d+'/'
    b.ops.render.render(animation=True)
    run(['montage',*sorted(map(str,Path(d).glob('*.png'))),'-tile','4x3','-geometry','+0+0','-background','#303658',str(out/'poses.png')],check=True)
