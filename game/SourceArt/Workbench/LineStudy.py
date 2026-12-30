"""Blender layout for the rigging samples. Uses the real FBX source meshes at game scale.
Axes are mirrored between Blender and Unreal. Geometry in this file is in metres.
"""
from math import pi,sin,radians
from mathutils import Matrix as M,Vector as V,Quaternion as Q
import json,bpy
Z=V((0,0,1));Y=V((0,1,0));X=V((1,0,0))
def load(art,target):
    global library,collection
    collection=target
    directory=art/'Rigging'
    with bpy.data.libraries.load(str(directory/'Rigging.blend'),link=False) as (source,parts):
        parts.meshes=[n for n in source.meshes if n.startswith('SM_H_')]
    library={m.name.split('.')[0][5:]:m for m in parts.meshes}
    assert len(library)==31
    for im in bpy.data.images:
        f=directory/bpy.path.basename(im.filepath)
        if im.name.startswith('T_H_') and f.is_file():im.filepath=str(f)
    for name,x,y,z,pitch,yaw,size in json.loads((directory/'Placement.json').read_text()):
        turn=Q(Z,-radians(yaw))@Q(X,radians(pitch))
        make(name,V((y,x,z))*.01,size,turn).visible_shadow=True
def make(name,p,size=1.,q=None):
    o=bpy.data.objects.new('Rig / '+name,library[name])
    collection.objects.link(o)
    o.location=p
    o.scale=(size,)*3 if type(size) in [float,int] else size
    o.rotation_mode='QUATERNION'
    if q is not None:o.rotation_quaternion=q
    o.visible_shadow=False
    return o
def hand(a,eye,green=False):
    base=eye-Z*.69
    h=a-base;h.z=0
    s=min(1.,h.length/1.72);h.normalize()
    return base+s*(h*(.61 if green else .64)+Z.cross(h)*(.27 if green else .33)+Z*(.29 if green else .335))
def facing(direction,side):
    w=direction.normalized()
    y=w.cross(side).normalized()
    return M((y.cross(w),y,w)).transposed().to_quaternion()
def pose(a,b,eye,green,opening,slack,age):
    delta=b-a;L=delta.length
    if L<.07:return []
    side=Z.cross(delta).normalized()
    if side.length<.01:side=X
    rot=facing(delta,side)
    segments=[]
    count=max(1,min(18,int(L/(.65 if green else .98)+.5)))
    last=a
    for j in range(count):
        u=(j+1)/count
        f=4.*u*(1.-u)*min(1.,L/3.6)*(.68 if green else 1.)
        sag=f*(.06+.31*slack)
        lateral=f*((.015+.13*slack)*sin(3*pi*u-17*age)+(.05 if green else -.03))
        here=a+delta*u+side*lateral-Z*sag
        bone=here-last
        rot=facing(bone,side)
        r=min(1.,max(.63,(here-eye).length/1.75))
        segments.append(('Lead' if green else 'Wire',last-bone.normalized()*.0044,(r,r,bone.length+.0088),rot))
        last=here
    s=(.69 if green else 1.)*min(1.,max(.46,(b-eye).length/1.48))*min(1.,L/.31)
    segments.append(('Plug' if green else 'Shuttle',b,s,rot))
    for k in range(2):
        base=rot@Q(Z,k*pi)
        pin=b+base@(V((.0564,0,.0141))*s)
        segments.append(('Clip' if green else 'Jaw',pin,s,base@Q(Y,.73*opening-.108)))
    if opening<=0.:
        pivot=b+rot@(Z*.161*s)
        to=a-(eye-Z*.69);to.z=0.;to.normalize()
        floor=eye-Z*.88+to*.14+Z.cross(to)*.19
        strap=pivot-floor
        segments.append(('TowEye',pivot,(s,s,strap.length),facing(strap,Z.cross(to))))
    return segments
def tether(a,eye,green,u=1.,locked=True,age=.43):
    goal=hand(a,eye,green)
    seat=a if green else a+(goal-a).normalized()*.32
    v=u*(1.55-.55*u)
    tip=seat.lerp(goal,v)
    slack=.19+.81*(1-v) if green else (0. if locked else 1.-.7*v)
    return [make(*r) for r in pose(a,tip,eye,green,0. if locked else 1.,slack,age)]
