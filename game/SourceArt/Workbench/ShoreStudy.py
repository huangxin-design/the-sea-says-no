"""Offline proof layouts for the shoreline, evaluated against the actual source geometry.
Blender 5.3, run after BakeShore.py. Use -- pilot or -- proof, followed by optional view names.
"""
from pathlib import Path
import sys,bpy,runpy,json,math,time
from mathutils import Vector as V,Quaternion as Q
from math import radians,tan,pi,sin
home=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
args=sys.argv[sys.argv.index('--')+1:]
kind=args[0] if args else 'pilot'
art=home.parent;dst=art.parent/'Saved'/'Views';dst.mkdir(parents=True,exist_ok=True)
passes={'Arrival':'Arrival','EntryPlate':'EntryPlate','EntryGone':'EntryGone','Screen':'Screen','Credit':'Screen',
        'Notice':'Arrival','Ban':'EntryGone','Parcel':'Port','Return':'Port','Port':'Port','Machine':'Port',
        'Zero':'Port','Single':'Port','Quiet':'Port','One':'Port','Lids':'Port','Lens':'Port','Net':'Port','Cleared':'Port','Slip':'EntryPlate'}
states={'Return':1.78,'One':1.40,'Port':3.06,'Zero':3.06,'Single':3.06,'Quiet':.43,'Lids':1.09,'Lens':1.73,'Net':1.50,'Cleared':2.64}
def point(cam,pos,target,fov):
    cam.data.lens=18/tan(radians(fov*.5))
    cam.location=pos
    cam.rotation_euler=(V(target)-V(pos)).to_track_quat('-Z','Y').to_euler()
def fixture():
    sys.argv=['blender','--','layout']
    ctx=runpy.run_path(str(home/'BuildViews.py'),run_name='__main__')['setup'].__globals__
    path=art/'Shore'
    with bpy.data.libraries.load(str(path/'Shore.blend'),link=False) as (src,data):
        data.meshes=[k for k in src.meshes if k.startswith('SM_E_')]
    lib={o.name[5:].split('.')[0]:o for o in data.meshes}
    for im in bpy.data.images:
        folder=art/'Rigging' if im.name.startswith('T_H_') else path if im.name.startswith('T_E_') else None
        if folder:im.filepath=str(folder/bpy.path.basename(im.filepath))
    stage=ctx['collection']('Coast / wildlife')
    def item(k,parent=None):
        o=ctx['add']('Coast / '+k,stage,lib[k],parent)
        return o
    # Exclude the masked ink from Freestyle so only the foreground surfaces generate ink outlines.
    ink=ctx['collection']('Coast / masked ink')
    ctx['effects'].children.link(ink)
    def stencil(k,parent=None):
        o=ctx['add']('Paint / '+k,ink,lib[k],parent)
        o.visible_shadow=False
        return o
    cell=item('DryCell')
    stencil('Stencil')
    for j,plate in enumerate(ctx['walls'][2][1][2:]):stencil('Skin'+str(j),plate)
    pipe=item('Outfall');pipe.location=(6.39,83.60,-.23)
    waste=item('Runoff');waste.location=(9.39,82.88,.94)
    seats=[V((8.88+.14*i,77.45+1.55*i,-1.46)) for i in range(3)]
    pens=[]
    for i,loc in enumerate(seats):
        net,gate,fish=[item(k) for k in ('Net','Hatch','Mackerel')]
        net.location=gate.location=loc
        pens.append((net,gate,fish))
    ctx.update(pens=pens,spout=waste,cell=cell,inkcoast=ink,poseat=seats,home_carrier=ctx['carrier'].matrix_world.copy())
    return ctx
def layout(b,key,t=None,bat=None,reset=True):
    if reset:b['setup'](passes[key])
    cam=b['cam'];show=b['visible']
    t=states.get(key,0.) if t is None else t
    bat=(0 if key in ('Zero','Quiet') else 1 if key in ('Single','One') else 3) if bat is None else bat
    cell=b['cell'];show(cell,key in ('Screen','Credit'))
    if key in ('Screen','Credit'):
        cell.location=(-1.72,7.92,.394);cell.rotation_euler=(.27,.1,-.49)
        cell.scale=(1,1,1)
    if key=='Credit':
        cam.location.y+=.74
        w=cam.rotation_euler.to_quaternion()
        goal=cam.location+w@V((-.36,-.39,-.52))
        f=.66**2
        cell.location=cell.location.lerp(goal,f)+V((0,0,.24*sin(pi*f)))
        cell.rotation_euler.x+=radians(230*f)
        cell.scale=(1-.93*f,)*3
    if key=='Notice':point(cam,(-4.49,7.65,1.78),(-5.86,12.03,1.82),61)
    if key=='Ban':point(cam,(.95,25.39,1.58),(4.49,27,.58),58)
    if key=='Parcel':point(cam,(-2.07,75.05,1.58),(-2.03,82.6,1.48),66)
    if key=='Slip':
        for j in [1,3,4]:
            p=b['walls'][2][1][2+j];age=.167+.021*(j%3)
            p.location+=V((1.21*(1-j*.4),-1.7,2.46-4.9*age))*age
            p.rotation_euler=tuple(radians(c*age) for c in [407,196,-283])
    eff=b['spout'];vol=max(0,1-t/.56)
    show(eff,vol>0)
    k=max(.001,.97*vol)
    eff.scale=(k,k,1);eff.location.z=.94-2.54*(1-vol)**2
    for i,(net,gate,fish) in enumerate(b['pens']):
        a=t-.62-.345*i;u=a/1.48
        opened=max(0,min(1,1+a/.38)) if i<bat else 0.
        gate.location=net.location+V((-1.31*opened,0,0))
        show(fish,i<bat and 0<u<1)
        if i<bat and 0<u<1:
            drift=V((-.75,-2.88-.90*i,0))
            fish.location=net.location+V((0,0,-.30))+drift*u+V((0,0,4.9*a*(1.48-a)))
            pitch=drift/1.48+V((0,0,4.9*(1.48-2*a)))
            fish.rotation_mode='QUATERNION'
            fish.rotation_quaternion=pitch.to_track_quat('Y','Z')@Q((0,1,0),radians(18*sin(u*pi*2)))
            fish.scale=(1-.12*i,)*3
    car=b['carrier'];homepose=b['home_carrier'];lift=min(1,t*.57)
    travel=max(0,min(1,(t-1)*.26))
    car.matrix_world=homepose.copy()
    car.location=homepose.translation+homepose.to_quaternion()@V((3.65,1.84,0))*travel+V((0,0,.23*lift))
    car.rotation_mode='QUATERNION';car.rotation_quaternion=Q((0,0,1),-radians(15*lift))@homepose.to_quaternion()
    if key in ('Return','One','Port','Cleared','Lids','Lens','Zero','Single','Quiet'):
        u=max(0,min(1,(t-(1.81 if bat else .44))/(1.12 if bat else 1.86)));u=u*u*(3-2*u)
        p=V((4.74,76.30,2.05))
        q=V((9.40,77.30,-.2)).lerp(car.location+V((0,0,3.3)),u)
        point(cam,p,q,93+u*3)
    if key=='Machine':point(cam,(6.45,74.59,1.64),(9.01,82.32,.36),55)
    if key=='Net':point(cam,(7.62,73.52,1.1),(9.39,78.26,-.47),69)
    bpy.context.view_layer.update()
# Local planar occluder just under the broad dock slab. Suppress far strokes in Freestyle only.
def quay_occluder(b):
    g=bpy.data.meshes.new('Quay inner face')
    x0,x1=5.43,7.549
    nx,ny=6,34
    p=[(x0+(x1-x0)*i/nx,67.001+16.998*j/ny,-.051) for i in range(nx+1) for j in range(ny+1)]
    q=[(i*(ny+1)+j) for i in range(nx) for j in range(ny)]
    g.from_pydata(p,[],[(i,i+ny+1,i+ny+2,i+1) for i in q]);g.update()
    obj=b['add']('Quay ink depth',b['cell'].users_collection[0],g)
    obj.visible_shadow=False
def proof():
    ctx=fixture();ctx['kind']=kind
    if kind in ('pilot','draft'):ctx['device']=lambda s:None
    quay_occluder(ctx)
    names=args[1:] or list(passes)
    status=dst/('coast-'+kind+'.json')
    def report(state,k,i):status.write_text(json.dumps(dict(status=state,view=k,done=i,total=len(names),time=int(time.time()))))
    for i,key in enumerate(names):
        report('working',key,i)
        layout(ctx,key)
        ctx['cam'].data.clip_start=.15 if key in ('Return','One','Port','Cleared','Lids','Lens','Zero','Single','Quiet') else .0055
        ctx['proofshot'](key)
    report('ready',names[-1],len(names))
if __name__=='__main__':proof()
