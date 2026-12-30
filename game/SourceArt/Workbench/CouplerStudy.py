"""Compare a neutral grey mock-up to the imported, vertex-baked hawser pieces.
Blender --background --factory-startup --disable-autoexec --python CouplerStudy.py -- full
"""
from pathlib import Path
import sys,json
import bpy
from math import pi
from mathutils import Vector as V, Quaternion as Q
t=Path(__file__).resolve().parent
arg=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
draft=not arg or arg[0]=='preview'
p=t.parent/'Rigging'
folder=Path(arg[1]) if len(arg)>1 else t.parents[1]/'Saved/CouplerStudy'
dst=folder/('draft' if draft else 'plates')
dst.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.world=bpy.data.worlds.new('Dark steel')
s.world.use_nodes=True
s.world.node_tree.nodes['Background'].inputs[0].default_value=(.16,.19,.24,1)
s.world.node_tree.nodes['Background'].inputs[1].default_value=.40
def create(name,block=None):
    o=bpy.data.objects.new(name,block)
    s.collection.objects.link(o);o.rotation_mode='QUATERNION'
    return o
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
def lamp(name,loc,tint,power,size):
    a=bpy.data.lights.new(name,'AREA')
    a.shape='DISK';a.color=tint;a.energy=power;a.size=size
    o=create(name,a);o.location=loc
    o.rotation_quaternion=(-V(loc)).to_track_quat('-Z','Y')
lamp('Large softbox',(-2.5,-3.8,4.1),(1.,.855,.687),389,2.9)
lamp('Fill',(3.9,-2.,.66),(.67,.805,1.),117,2.7)
lamp('Sun edge',(1.8,2.2,2.57),(1.,.664,.335),427,1.25)
lamp('Port bounce',(-2.,2.1,-1.32),(.40,.78,1.),302,1.7)
cam=create('Rig camera',bpy.data.cameras.new('Insert ortho'))
s.camera=cam;cam.data.type='ORTHO';cam.data.clip_start=.001;cam.data.clip_end=100.
with bpy.data.libraries.load(str(p/'Rigging.blend'),link=False) as (source,parts):
    parts.meshes=[m for m in source.meshes if m.startswith('SM_H_')]
models={m.name[5:]:m for m in parts.meshes}
assert len(models)==31
for im in bpy.data.images:
    if im.name.startswith('T_H_'):
        imagefile=p/(im.name.removesuffix('.png')+'.png')
        assert imagefile.is_file()
        im.filepath=str(imagefile)
        im.colorspace_settings.name='Non-Color'
# Neutral clay only in the reference pass. Objects, camera, lights and backdrop are shared.
clay=bpy.data.materials.new('Raw metal')
clay.use_nodes=True
bs=clay.node_tree.nodes['Principled BSDF']
bs.inputs['Base Color'].default_value=(.296,.3,.32,1.)
bs.inputs['Roughness'].default_value=.54
bs.inputs['Metallic'].default_value=.34
s.render.engine='CYCLES'
s.cycles.device='CPU'
s.cycles.samples=6 if draft else 48
s.cycles.max_bounces=4
s.cycles.use_denoising=True
s.cycles.adaptive_threshold=.012
s.cycles.seed=710
s.render.threads_mode='FIXED'
s.render.threads=2
s.render.resolution_x,s.render.resolution_y=(768,432) if draft else (2304,1296)
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGB'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
pivot=V((-.056,0,.015))
cam.location=(.48,-1.27,.35)
cam.rotation_quaternion=(pivot-cam.location).to_track_quat('-Z','Y')@Q(Z,-.252)
cam.data.ortho_scale=.825
R=Q(Y,pi/2)
objects=[]
def place(key,at,rot=R):
    ob=create(key,models[key])
    ob.location=at
    ob.rotation_quaternion=rot
    objects.append(ob)
    return ob
wire=place('Wire',(-.615,0,0))
wire.scale.z=.469
place('Shuttle',(0,0,0))
for i in range(2):
    base=R@Q(Z,i*pi)
    place('Jaw',base@V((.0564,0,.0141)),base@Q(Y,.73*.82-.108))
# A dim pad is outside the painted objects and stays unchanged for the control.
graphite=bpy.data.materials.new('Backdrop')
graphite.use_nodes=True
m=graphite.node_tree.nodes['Principled BSDF']
m.inputs['Base Color'].default_value=(.014,.021,.052,1)
m.inputs['Roughness'].default_value=.79
bpy.ops.mesh.primitive_plane_add(size=8,location=(0,0,-.24))
stand=bpy.context.object
stand.data.materials.append(graphite)
inventory=json.loads((p/'Baked.json').read_text())
stats=dict(tris=sum(inventory[o.data.name]['tris'] for o in objects),unique_rays=sum(inventory[name]['rays'] for name in {o.data.name for o in objects}))
stats['objects']=[o.data.name for o in objects]
for item in ('Paint','Clay'):
    if item=='Clay':
        for ob in objects:
            slot=ob.material_slots[0]
            slot.link='OBJECT';slot.material=clay
    s.render.filepath=str(dst/(item+'.png'))
    bpy.ops.render.render(write_still=True)
(dst/'info.json').write_text(json.dumps(stats,indent=1))
print('STORM',stats,flush=True)