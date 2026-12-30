"""Blender-only movement study for the coastal receipt. Source geometry; no UE process or game images.
Run with -- rehearsal|film [output folder]. Film resumes finished frames when interrupted.
"""
from pathlib import Path
import sys,runpy,time,math,json,bpy
from math import sin,cos,radians,pi
from mathutils import Vector as V,Quaternion as Q
home=Path(__file__).resolve().parent
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
mode=args[0] if args else 'rehearsal'
assert mode in ('rehearsal','sample','film')
dst=Path(args[1]) if len(args)>1 else home.parents[1]/'Saved/ShoreMotion'
dst=dst/mode
dst.mkdir(exist_ok=True,parents=True)
sys.argv=['blender','--','layout']
study=runpy.run_path(str(home/'ShoreStudy.py'),run_name='coast')
d=study['fixture']();layout=study['layout']
S=d['S'];cam=d['cam'];Z=V((0,0,1))
S.render.engine='CYCLES';S.render.threads_mode='FIXED';S.render.threads=3
if mode!='rehearsal':d['device'](S)
S.render.use_persistent_data=True
S.render.use_freestyle=False
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB';S.render.image_settings.compression=21
S.render.resolution_percentage=100;S.render.fps=30
S.render.resolution_x,S.render.resolution_y,S.cycles.samples=(960,540,3) if mode=='rehearsal' else (3840,2160,22)
S.cycles.use_denoising=True;S.cycles.use_adaptive_sampling=True
S.cycles.adaptive_threshold=.018;S.cycles.adaptive_min_samples=min(S.cycles.samples,10)
S.cycles.max_bounces=4;S.cycles.use_animated_seed=False;S.cycles.seed=58
# Use the source spray sheet on a camera-facing quad, as in the port's splash event.
def water():
    m=bpy.data.materials.new('Break water');m.use_nodes=True
    nt=m.node_tree;nt.nodes.clear()
    def node(name):return nt.nodes.new('ShaderNode'+name)
    im=node('TexImage');im.image=bpy.data.images.load(str(home.parent/'Surge/T_FX_Splash.png'),check_existing=True)
    color=node('MixRGB');color.blend_type='MULTIPLY';color.inputs[0].default_value=1
    color.inputs[2].default_value=(.45,.82,.85,1)
    emit=node('Emission');emit.inputs[1].default_value=1.9
    clear=node('BsdfTransparent');mix=node('MixShader');out=node('OutputMaterial')
    for a,b in [(im.outputs[0],color.inputs[1]),(im.outputs[1],mix.inputs[0]),(color.outputs[0],emit.inputs[0]),
                (clear.outputs[0],mix.inputs[1]),(emit.outputs[0],mix.inputs[2]),(mix.outputs[0],out.inputs[0])]:
        nt.links.new(a,b)
    me=bpy.data.meshes.new('Wave crest')
    me.from_pydata([(-.5,-.5,0),(.5,-.5,0),(.5,.5,0),(-.5,.5,0)],[],[(0,1,2,3)])
    me.update();me.uv_layers.new().data.foreach_set('uv',[0,0,1,0,1,1,0,1]);me.materials.append(m)
    spray=[]
    for j in range(3):
        o=d['add']('Release spray',d['cell'].users_collection[0],me);o.visible_shadow=False
        o.rotation_mode='QUATERNION';o.hide_render=True;spray.append(o)
    return spray
spray=water()
initial={}
def pose(view,i,count):
    t=i/30;bat=1 if view=='one' else 3
    key={'press':'EntryPlate','cell':'Screen','one':'One','coast':'Return'}[view]
    first=view!=initial.get('view')
    initial['view']=view
    a=t+.62 if view=='one' else t+.001 if view=='coast' else 0.
    if first or view in ('one','coast'):layout(d,key,a,bat,reset=first)
    data=dict(view=view,frame=i,time=round(t,6))
    if view=='press':
        parts=d['walls'][2][1]
        if first:initial['panels']=[(o.location.copy(),o.rotation_euler.to_quaternion()) for o in parts]
        for j in (1,3,4):
            o=parts[2+j];origin,rot=initial['panels'][2+j]
            u=max(0,t-.2)
            v=V((1.21*(1-j*.4),-1.7,2.46))
            q=origin+v*u-Z*4.9*u*u
            h=-d['walls'][2][0].location.z+.096
            # A single damped contact with the concrete is enough for this short window.
            if u and q.z<h:
                disc=max(0,v.z*v.z+19.6*(origin.z-h))
                hit=(v.z+math.sqrt(disc))/9.8
                q.z=max(h,h+.32*math.sqrt(disc)*(u-hit)-4.9*(u-hit)**2)
            o.location=q;o.rotation_mode='QUATERNION'
            o.rotation_quaternion=rot@Q(V((407,196,-283)).normalized(),u*radians(V((407,196,-283)).length))
        data['tile']=list(parts[5].location)
    if view=='cell':
        b=d['cell']
        cam.location.y=5.73+.74*min(t/.48,1)
        u=min(1.,max(0,(t-.48)/.34));f=u*u
        goal=cam.location+cam.rotation_euler.to_quaternion()@V((-.36,-.39,-.52))
        origin=V((-1.72,7.92,.398+.03*sin(t*3)))
        b.location=origin.lerp(goal,f)+Z*(.24*sin(pi*f))
        b.rotation_euler=(.27+radians(230*f),.1,-.49+radians(82*t))
        b.scale=(1-.93*f,)*3;d['visible'](b,u<1)
        data['pull']=round(u,5);data['cell']=list(b.location)
    if view in ('one','coast'):
        seen=[]
        for j,o in enumerate(spray):
            u=a-.62-.345*j-1.48
            o.hide_render=not(0<=u<.42 and j<bat)
            if not o.hide_render:
                o.location=d['poseat'][j]+V((-.75,-2.88-.90*j,.04+u*(3.02-6.7*u)))
                o.rotation_quaternion=cam.rotation_euler.to_quaternion()@Q(Z,3*u)
                o.scale=(1.06*(.26+.74*sin(pi*u/.42)**.5)*(1-u/.42)**.24,)*3
            fish=d['pens'][j][2]
            if not fish.hide_render:seen.append([j,*list(fish.location)])
        data['fish']=seen;data['outro']=round(a,5)
    bpy.context.view_layer.update()
    data['cam']=list(cam.location)
    return data
views={'press':24,'cell':30,'one':64,'coast':90}
chosen={'press':[0,12,22],'cell':[0,19,27],'one':[17,47],'coast':[13,45,54,66,83]}
if mode=='film':chosen={key:list(range(count)) for key,count in views.items()}
if mode=='sample':chosen={'press':[12],'cell':[18],'coast':[53]}
tasks=[(key,j) for key in chosen for j in chosen[key]]
timeline=[]
resume=(dst/'state.json').is_file()
begin=time.monotonic()
def state(stage,index=0,shot='',err=''):
    info=dict(status=stage,done=index,total=len(tasks),view=shot,elapsed=round(time.monotonic()-begin,2),error=err)
    f=dst/'state.json'
    f.with_suffix('.tmp').write_text(json.dumps(info))
    f.with_suffix('.tmp').replace(f)
try:
    for n,(key,j) in enumerate(tasks):
        tag=key+'_%03d'%j
        state('working',n,tag)
        seq=pose(key,j,views[key])
        f=dst/(tag+'.png')
        if mode!='film' or not resume or not f.exists() or f.stat().st_size<512*1024:
            S.render.filepath=str(f)
            bpy.ops.render.render(write_still=True)
        assert f.is_file(),tag
        timeline.append(seq)
    (dst/'Timeline.json').write_text(json.dumps(timeline,indent=2))
    state('done',len(tasks))
    print('STORM',mode,len(tasks),'frames',round(time.monotonic()-begin,2),'s',flush=True)
except Exception as e:
    state('failed',len(timeline),err=str(e))
    raise
