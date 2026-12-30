"""Render the new baked attack components in isolation for the development reel.
Blender --background --factory-startup --disable-autoexec --python InsertStudy.py -- sample
Blender --background --factory-startup --disable-autoexec --python InsertStudy.py -- film
"""
from pathlib import Path
import sys,json,math,time,bpy
from math import radians,pi,sin,cos
from mathutils import Quaternion as Q,Vector as V
t=Path(__file__).resolve().parent
arg=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
mode=arg[0] if arg else 'sample'
assert mode in ('sample','frame','film','cpu')
dst=Path(arg[1]) if len(arg)>1 else t.parents[1]/'Saved/InsertStudy'
dst=dst/mode
dst.mkdir(exist_ok=True,parents=True)
art=t.parent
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
with bpy.data.libraries.load(str(art/'Rigging/Rigging.blend'),link=False) as (source,parts):
    parts.meshes=[m for m in source.meshes if m.startswith('SM_H_')]
models={m.name[5:]:m for m in parts.meshes}
assert len(models)==31
for im in bpy.data.images:
    if im.name.startswith('T_H_'):
        p=art/'Rigging'/bpy.path.basename(im.filepath)
        assert p.is_file()
        im.filepath=str(p)
with bpy.data.libraries.load(str(art/'Rescue/Rounds.blend'),link=False) as (source,parts):
    parts.meshes=['SM_R_Slag','SM_R_SawDisc']
alloy=bpy.data.materials.new('Alloy')
alloy.use_nodes=True
nt=alloy.node_tree;bs=nt.nodes['Principled BSDF']
node=nt.nodes.new('ShaderNodeVertexColor');node.layer_name='Alloy'
nt.links.new(node.outputs[0],bs.inputs['Base Color']);nt.links.new(node.outputs[0],bs.inputs['Emission Color'])
bs.inputs['Metallic'].default_value=.66;bs.inputs['Roughness'].default_value=.385
gain=nt.nodes.new('ShaderNodeMath');gain.operation='MULTIPLY_ADD';gain.inputs[1].default_value=3.28;gain.inputs[2].default_value=.227
nt.links.new(node.outputs[1],gain.inputs[0]);nt.links.new(gain.outputs[0],bs.inputs['Emission Strength'])
for m in parts.meshes:
    m.materials.clear();m.materials.append(alloy)
    models[m.name[5:]]=m
for sub in ('Reactor','Magnet','Reclaimed'):
    with bpy.data.libraries.load(str(art/('Surge/'+sub+'.blend')),link=False) as (source,parts):
        parts.meshes=[k for k in source.meshes if k=='SM_S_Mine']
    if parts.meshes:
        models['Mine']=parts.meshes[0]
        break
assert 'Mine' in models
with bpy.data.libraries.load(str(art/'Aftermath/Aftermath.blend'),link=False) as (source,parts):
    parts.meshes=['SM_X_Surf']
models['Surf']=parts.meshes[0]
for im in bpy.data.images:
    if not im.filepath or im.packed_file:continue
    for sub in ('Surge','Aftermath','Rigging'):
        f=art/sub/bpy.path.basename(im.filepath)
        if f.is_file():
            im.filepath=str(f)
            break
s.render.engine='CYCLES'
s.render.threads_mode='FIXED';s.render.threads=4
s.render.use_persistent_data=True
s.cycles.samples=6 if mode=='sample' else 32
s.cycles.max_bounces=4;s.cycles.use_denoising=True
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_threshold=.013;s.cycles.adaptive_min_samples=8
s.cycles.use_animated_seed=False;s.cycles.seed=1107
s.render.film_transparent=True
s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
s.render.image_settings.compression=20
s.render.resolution_percentage=100
s.render.resolution_x,s.render.resolution_y=(480,348) if mode=='sample' else (1280,928)
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.render.fps=30
if mode!='cpu':
    cp=bpy.context.preferences.addons['cycles'].preferences
    cp.compute_device_type='OPTIX';cp.refresh_devices()
    if any(d.type=='OPTIX' for d in cp.devices):
        for d in cp.devices:d.use=(d.type=='OPTIX')
        s.cycles.device='GPU'
# Widths are in authored metres. All view moves are real three-dimensional rotations.
clips={
    'Brake':  (57, .66,-28,32,15), 'Plug':   (90,.60,-23,23,28),
    'Cryo':   (72, .79,-31,37,22), 'Primer': (69,.71,-62,-14,32),
    'Clinker':(69, .56,-25,22,39), 'Hub':    (69,1.0,-26,32,48),
    'Post':   (33,1.92,-40,49,18), 'Iris':   (42,.54,-27,30,51),
    'Injector':(69,.52,-30,33,19), 'Vent':   (75,.48,-29,32,54),
    'Pod':    (69, .62,-41,38,25), 'Foam':   (60,4.31,-34,22,18),
    'Shears': (57,1.18,-34,38,37), 'Fin':    (66,1.0,-34,26,34)
}
rig=create('Inspection carriage')
def ease(x):
    k=max(0.,min(1.,x));return k*k*(3-2*k)
def build(key):
    for o in list(rig.children):bpy.data.objects.remove(o,do_unlink=True)
    part={}
    def put(name,at=(0,0,0),size=1.,turn=None,alias=None):
        o=create(name,models[name]);o.parent=rig;o.location=at
        o.scale=(size,)*3 if isinstance(size,float) else size
        o.rotation_quaternion=turn if turn else Q()
        part[alias or name]=o
    put(key)
    if key=='Brake':
        put('Spool')
        put('Fairlead',(0,-.15,-.23),.83,Q(X,pi*.5))
    if key=='Plug':
        put('Lead',(0,0,-.36),(1.,1.,.22))
        for k in range(2):put('Clip',alias='Clip'+str(k))
    if key=='Clinker':put('Slag',size=.34)
    if key=='Hub':put('SawDisc',size=.84)
    if key in ('Cryo','Primer','Vent','Fin'):
        sizes={'Cryo':.51,'Primer':.456,'Vent':(.46,.566,.288),'Fin':1.}
        colors={'Cryo':(.03,.68,1.6),'Primer':(1.,.07,.016),'Vent':(1.,.516,.022),'Fin':(.016,.86,1.)}
        put('Mine',(0,0,-.047 if key in ('Cryo','Primer') else 0.),sizes[key],Q(Y,pi*.5 if key=='Primer' else 0.))
        obj=part['Mine'];mat=obj.data.materials[0].copy()
        mat.node_tree.nodes['Accent'].inputs[2].default_value=tuple(4.65*q for q in colors[key])+(1.,)
        obj.material_slots[0].link='OBJECT';obj.material_slots[0].material=mat
    if key=='Pod':put('Drip')
    if key=='Foam':
        part[key].scale=(3.67,1.37,1.18)
        put('Surf',(0,.12,-.05),(1.34,4.31,1.01),Q(Z,-pi*.5))
    return part
def pose(name,items,u):
    n,wide,a,b,elev=clips[name]
    theta=radians(a+(b-a)*(.38*u+.62*ease(u)))
    h=radians(elev+sin(u*pi)*6)
    cam.location=V((sin(theta)*cos(h),-cos(theta)*cos(h),sin(h)))*6.
    cam.rotation_quaternion=(-cam.location).to_track_quat('-Z','Y')
    if name=='Plug':
        angle=.73*(1.-ease((u-.185)/.08)+ease((u-.59)/.09))-.108
        for k in range(2):
            turn=Q(Z,k*pi)
            o=items['Clip'+str(k)]
            o.location=turn@V((.0564,0,.0141));o.rotation_quaternion=turn@Q(Y,angle)
    if name=='Foam':items['Foam'].location=(.42*sin(8*u),0,.034*sin(11*u))
    if name=='Fin':items['Fin'].scale=(.57+.48*ease((u-.12)/.33),)*3
    if name=='Vent':items['Mine'].rotation_quaternion=Q(Z,-2.17*u)
    if name=='Brake':items['Spool'].rotation_quaternion=Q(X,6.*min(.35,u)-4.*max(0,u-.35))
    spin={'Shears':-3.85,'Hub':4.86,'Iris':1.6,'Vent':2.17,'Fin':-2.6,'Clinker':3.1}.get(name,0.)
    slant={'Plug':1.065,'Injector':1.02,'Post':.88,'Pod':.36,'Clinker':.54,'Foam':-.16}.get(name,.0)
    rig.rotation_quaternion=Q(Y,slant)@Q(Z,spin*u)
    rig.scale=(1.86/wide,)*3
    rig.location=(0,0,0)
    bpy.context.view_layer.update()
def frame(name,items):
    # Fit a constant projection for the complete orbit. Compute centre in object space first.
    pose(name,items,0.)
    bounds=[o.matrix_local@v.co for o in items.values() for v in o.data.vertices]
    centre=V([(min(v[k] for v in bounds)+max(v[k] for v in bounds))*.5 for k in range(3)])
    full=0.
    for n in range(15):
        pose(name,items,n/14.)
        rig.location=rig.rotation_quaternion@(-centre*rig.scale[0])
        bpy.context.view_layer.update()
        inv=cam.rotation_quaternion.inverted().to_matrix()
        for o in items.values():
            mat=inv.to_4x4()@o.matrix_world
            for v in o.data.vertices:
                p=mat@v.co
                full=max(full,abs(p.x),abs(p.y)*1280/928)
    cam.data.ortho_scale=full*2.28
    return centre
begin=time.monotonic()
chosen={k:([n//2] if mode in ('sample','frame') else range(n)) for k,(n,*_) in clips.items()}
if len(arg)>2:chosen={k:chosen[k] for k in arg[2:]}
total=sum(len(n) for n in chosen.values())
done=0
def state(phase,name,err=''):
    info=dict(status=phase,done=done,total=total,shot=name,device=s.cycles.device,elapsed=round(time.monotonic()-begin,1),error=err)
    tmp=dst/'state.tmp';tmp.write_text(json.dumps(info));tmp.replace(dst/'state.json')
detail={}
try:
    for key,frames in chosen.items():
        n=clips[key][0]
        state('working',key)
        items=build(key);centre=frame(key,items)
        for i in frames:
            f=dst/('%s_%03d.png'%(key,i))
            if mode in ('sample','frame') or not f.is_file() or f.stat().st_size<14000:
                pose(key,items,i/(n-1))
                rig.location=rig.rotation_quaternion@(-centre*rig.scale[0])
                bpy.context.view_layer.update()
                s.render.filepath=str(f)
                bpy.ops.render.render(write_still=True)
            done+=1
            if done%12==0:state('working',key)
        detail[key]=dict(frames=len(frames),tris=sum(len(o.data.loop_triangles) for o in items.values()),assembly=[o.data.name for o in items.values()])
    (dst/'Studies.json').write_text(json.dumps(detail,indent=2))
    state('done','all')
    print('STORM',mode,done,'cutaway frames',round(time.monotonic()-begin,1),'s',flush=True)
except Exception as exc:
    state('failed',key,repr(exc))
    raise
