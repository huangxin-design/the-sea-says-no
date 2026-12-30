"""Cable breakdown. Independent Blender animation of the authored meshes, not recorded gameplay.
Blender --background --factory-startup --disable-autoexec --python CableMotion.py -- rehearsal
Blender --background --factory-startup --disable-autoexec --python CableMotion.py -- film
"""
from pathlib import Path
import runpy,sys,math,json,random,time
from math import sin,cos,pi,radians
import bpy
from mathutils import Vector as V, Quaternion as Q
folder=Path(__file__).resolve().parent
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
mode=args[0] if args else 'rehearsal'
assert mode in ('rehearsal','film','sample')
dst=Path(args[1]) if len(args)>=2 else folder.parents[1]/'Saved/CableStudy'
dst=dst/mode
dst.mkdir(exist_ok=True,parents=True)
sys.argv=['blender','--','layout']
d=runpy.run_path(str(folder/'BuildViews.py'),run_name='dock_layout')
S=d['S'];rig=d['rig']
d['setup']('Snare')
X,Y,Z=rig.X,rig.Y,rig.Z
cam=d['cam'];winch=d['drones'][2]
clutter=d['clutter'];arm=d['arms'][0]
buttons=[o for o in winch.children if o.data in [d['meshes']['Mill_L'],d['meshes']['Mill_R']]]
assert len(buttons)==2
for item in list(clutter.objects):
    if item.name.startswith('Rig / ') and item.data.name.split('.')[0][5:] not in ('Fairlead','Spool','Brake'):
        bpy.data.objects.remove(item,do_unlink=True)
drum=next(o for o in clutter.objects if o.name.startswith('Rig / Spool'))
frame=winch.matrix_world.copy()
face=winch.rotation_quaternion.copy()
A=frame@V((0,-1.01,-.09))
slot=frame@V((0,-.86,.14))
start=frame@V((0,-7.64,.88))
toward=face@Y
seat=A+(rig.hand(A,start)-A).normalized()*.32
K=2.04
rate=30.
cam.rotation_mode='QUATERNION'
cam.data.dof.focus_object=None
arm.rotation_mode='QUATERNION'
hand=arm.location.copy()
handrot=arm.rotation_quaternion.copy()
active={}
def linked(rows):
    used={}
    for key,p,s,q in rows:
        i=used.get(key,0)
        pool=active.setdefault(key,[])
        if len(pool)<=i:pool.append(rig.make(key,p,s,q))
        o=pool[i];o.location=p;o.rotation_quaternion=q
        o.scale=(s,)*3 if isinstance(s,(float,int)) else s
        used[key]=i+1
    for key,pool in active.items():
        for j,o in enumerate(pool):o.hide_render=j>=used.get(key,0)
def sat(t):return max(0.,min(1.,t))
def ease(t):
    t=sat(t)
    return t*t*(3.-2.*t)
def tether(t,view):
    eye=start+toward*(4.8*max(0.,min(K,t)-1.08))
    if t<.74:
        tip=seat;opening=ease(t/.74);slack=0.
    elif t<1.08:
        u=(t-.74)/.34;u*=1.55-.55*u
        tip=seat.lerp(rig.hand(A,start),u);opening=1.;slack=1.-.7*u
    elif t<K:
        tip=rig.hand(A,eye);opening=0.;slack=.29*(1.-ease((t-1.08)/.13))
    else:
        u=ease(1-(t-K)/.26)
        kick=4.*u*(1-u)
        tip=A.lerp(rig.hand(A,eye),u)+Z*.43*kick
        opening=u;slack=.2+.8*kick
    items=rig.pose(A,tip,eye,False,opening,slack,t) if (tip-A).length>.07 else []
    # On the tracking insert the harness is already on the player as the jaws approach.
    if view=='clasp' and t<1.08:
        items.append(rig.pose(A,rig.hand(A,eye),eye,False,0.,.29,t)[-1])
    linked([r for r in items if view=='clasp' or t>=1.08 or r[0]!='TowEye'])
    return eye,tip
def spotlight(name,tint,size):
    m=bpy.data.lights.new(name,'POINT');m.color=tint;m.energy=0;m.shadow_soft_size=size
    return d['add'](name,d['effects'],m)
snap=spotlight('Contact discharge',(1.,.34,.09),.23)
fire=spotlight('K7 flash',(1.,.59,.27),.18)
spark=d['gesture']('Sparks',slot,1.,(0,-1,.2))
eject=d['gesture']('Sparks',A,1.,(0,-1,.2))
trigger=d['gesture']('Ignition',A,.15,(0,1,.1))
tracer=d['gesture']('Lance',slot,1.,(0,1,0))
chips=[]
rng=random.Random(7773)
for j in range(14):
    vel=face@V((rng.uniform(-3.3,3.3),-rng.uniform(.63,2.31),rng.uniform(-.5,2.89)))
    chip=d['gesture']('Chip',slot,1.,vel,rng.random()*pi)
    chips.append((chip,vel,rng.uniform(.38,.96)))
S.render.engine='CYCLES'
S.render.threads_mode='FIXED';S.render.threads=4
d['device'](S)
S.render.use_persistent_data=True
S.render.use_freestyle=False
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB'
S.render.image_settings.compression=21
S.render.resolution_percentage=100
S.render.fps=30
S.render.resolution_x,S.render.resolution_y,S.cycles.samples=(960,540,4) if mode=='rehearsal' else (3840,2160,22)
S.cycles.use_denoising=True
S.cycles.use_adaptive_sampling=True
S.cycles.adaptive_threshold=.018
S.cycles.adaptive_min_samples=min(S.cycles.samples,10)
S.cycles.max_bounces=4
S.cycles.use_animated_seed=False
S.cycles.seed=52
# Keep camera motion and the cast synchronized. 1.08s tell, 0.34s payout, interrupted haul and 0.26s return.
def pose(view,i,count):
    u=i/max(1,count-1)
    t=i/rate if view=='quay' else .77+u*.73 if view=='clasp' else .14+u*1.73
    player,tip=tether(t,view)
    carry=max(0.,min(K,t)-1.08)
    spin=-2.4*min(.74,t)+17.*max(0,min(1.08,t)-.74)-14.*carry
    drum.rotation_quaternion=face@Q(X,-spin)
    for k,o in enumerate(buttons):
        side=-1 if o.location.x<0 else 1
        o.rotation_quaternion=Q(Y,(.69+9.3*min(t,K)+.52*max(0.,t-K))*side)
    d['visible'](arm,view=='quay')
    lapse=t-K
    kick=0. if lapse<-.006 else math.exp(-10.*max(0,lapse))*sin(19.*(lapse+.015))
    hit=0. if t<1.08 else math.exp(-9.*(t-1.08))*sin((t-1.08)*17.)
    rock=sin((t-1.08)*15.)*ease((t-1.08)/.15)*(1.-ease((t-K)/.23))
    arm.location=hand+V((.0024*sin(t*3.11)+.009*hit,-.009*hit+.0029*rock,.04*kick+.011*hit))
    arm.rotation_quaternion=Q(X,.112*kick+.048*hit+.017*rock)@handrot
    cam.data.dof.use_dof=view!='quay'
    if view=='quay':
        origin=player+Z*(.007*sin(4*t)+.013*rock)
        goal=slot+Z*(.098*(1.-ease((t-.12)/.76))+.087*kick-.148*hit)
        lens=18./math.tan(radians(46.5))
        roll=.026*hit-.006*rock-.022*kick
    elif view=='clasp':
        # A travelling lens follows the terminal in three dimensions.
        reach=1.-ease((u-.10)/.39)
        pivot=tip+Z*.017+toward*.07
        origin=pivot+face@V((-.67-.95*reach,-.57-.63*reach,.23+.4*reach))
        goal=tip+toward*(.048+.14*reach)-Z*.018
        lens=34.+u*5.
        roll=-.11+.14*ease(u)
    else:
        goal=A.lerp(slot,.49)+Z*.03
        origin=goal+face@V((-.85+u*.47,-1.43+.5*u,.5-.2*u))
        lens=36.;roll=-.12+u*.13
    cam.location=origin;cam.rotation_quaternion=(goal-origin).to_track_quat('-Z','Y')@Q(Z,roll)
    cam.data.lens=lens
    cam.data.dof.focus_distance=(goal-origin).length
    cam.data.dof.aperture_fstop=7.1 if view=='clasp' else 5.8
    unclip=rig.hand(A,player)
    snap.location=slot-toward*.14
    bpy.context.view_layer.update()
    muzzle=arm.matrix_world@V((0,.612,-.087))
    axis=(slot-muzzle).normalized()
    fire.location=muzzle+axis*.043
    tracer.hide_render=not(-.041<lapse<0.)
    lead=sat((lapse+.041)/.041)
    tracer.location=muzzle.lerp(slot,.015+.70*lead)
    tracer.rotation_quaternion=axis.to_track_quat('Z','Y')
    tracer.scale=(.107,.107,.28+.19*lead)
    snap.data.energy=91.*max(0,1.-max(lapse,0)*13.) if lapse>=0 else 0.
    fire.data.energy=11. if -.045<lapse<.002 else 0.
    for o,p,gain,life,delay in [(spark,slot,.73,.21,0),(eject,unclip,.32,.143,0),(trigger,muzzle,.052,.052,-.043)]:
        f=(lapse-delay)/life
        o.hide_render=not (0.<=f<1.)
        o.location=p
        o.rotation_quaternion=(axis if o==trigger else -toward).to_track_quat('Z','Y')@Q(Z,2.*f)
        g=gain*(1.-sat(f))**.75
        o.scale=(g,g,g*1.32)
    for n,(o,v,w) in enumerate(chips):
        o.hide_render=not (0<lapse<.58)
        o.location=slot-toward*.09+v*lapse-Z*4.905*lapse*lapse
        o.rotation_quaternion=(v-Z*9.81*lapse).to_track_quat('Z','Y')@Q(Z,lapse*(15+n))
        o.scale=(w*.53,w*.4,w*.72)
    bpy.context.view_layer.update()
    return dict(view=view,frame=i,time=round(t,6),lens=round(lens,3),eye=list(player),cam=list(origin),tip=list(tip),source=list(A))
views={'quay':81,'clasp':48,'drum':39}
chosen={'quay':[0,26,31,36,55,60,62,65,70],'clasp':[0,18,23,43],'drum':[0,26]}
if mode=='film':
    chosen={key:list(range(count)) for key,count in views.items()}
if mode=='sample':chosen={'quay':[60],'clasp':[19]}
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
