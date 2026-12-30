"""Dock 07. Mooring cable, attack mechanisms and dock salvage. Geometry in cm, authored +Z down each line.
Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python BakeRigging.py
"""
from pathlib import Path
import json,sys,random,math
import bpy,bmesh,numpy as np
from math import sin,cos,tau,pi,sqrt,radians
from mathutils import Vector as V,Matrix as M,Euler
from mathutils.bvhtree import BVHTree
art=Path(__file__).resolve().parents[1]
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
dest=Path(args[0]) if args else art.parent/'Saved/Rebuilt/Rigging'
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
rng=random.Random(78567)
U=rng.uniform
Z=V((0,0,1))
def N(v):return V(v).normalized()
def radial(a,z=0):return V((cos(a),sin(a),z))
def frame(d):
    w=N(d)
    u=w.orthogonal().normalized()
    return u,w.cross(u),w

def rgb(s,ex=0):
    if not isinstance(s,str):return s
    nums=[int(s[k:k+2],16)/255 for k in (0,2,4)]
    return tuple(max(.0012,((f+.055)/1.055)**2.4) for f in nums)+(ex,)
def shade(s,a):
    v=rgb(s)
    return tuple(min(1,t*a) for t in v[:3])+(v[3],)
def polygon(p,col):
    p=[V(z) for z in p]
    # Fans keep all hard facets and give each triangle a non-degenerate planar UV.
    for j in range(1,len(p)-1):
        v=(p[0],p[j],p[j+1])
        d=(v[1]-v[0]).cross(v[2]-v[0])
        if d.length<.003:continue
        faces.append((v,rgb(col)))
def tube(a,b,r,t,c,n=7,twist=0):
    a,b=V(a),V(b)
    u,v,w=frame(b-a)
    sides=[u*cos(i*tau/n+twist)+v*sin(i*tau/n+twist) for i in range(n)]
    for i,h in enumerate(sides):
        k=sides[(i+1)%n]
        polygon([a+r*h,a+r*k,b+t*k,b+t*h],shade(c,.64+.38*max(0,h.z+.4)))
    polygon([a+r*s for s in sides[::-1]],shade(c,.56))
    polygon([b+t*s for s in sides],shade(c,1.2))
def block(mid,span,col,rot=(0,0,0),bevel=0):
    mid=V(mid);R=Euler(tuple(map(radians,rot))).to_matrix()
    x,y,z=[s/2 for s in span]; e=min(bevel,min(x,y)*.82)
    q=[(x-e,y),(-x+e,y),(-x,y-e),(-x,-y+e),(-x+e,-y),(x-e,-y),(x,-y+e),(x,y-e)] if e else [(x,y),(-x,y),(-x,-y),(x,-y)]
    slab=lambda h,s:[mid+R@V((i*s,j*s,h)) for i,j in q]
    rim=min(e*.48,z*.46)
    rings=[slab(-z,1),slab(z-rim,1)]
    if rim:rings.append(slab(z,1-min(.16,rim/max(x,y))))
    for l,(a,b) in enumerate(zip(rings,rings[1:])):
        for i in range(len(q)):
            polygon([a[i-1],a[i],b[i],b[i-1]],shade(col,U(1.2,1.72) if l else U(.48,.94)))
    polygon(rings[0][::-1],shade(col,.52))
    polygon(rings[-1],col)
def cord(points,r,c,n=5):
    for a,b in zip(points,points[1:]):tube(a,b,r,r,c,n)
def hoop(center,outer,inner,h,c,n=12):
    p=V(center)
    for i in range(n):
        a=radial(tau*i/n);b=radial(tau*(i+1)/n)
        v=[p+a*inner,p+a*outer,p+b*outer,p+b*inner]
        q=[e+Z*h for e in v]
        polygon(q,c);polygon(v[::-1],shade(c,.5))
        for j in (0,2):
            polygon([v[j],v[j+1],q[j+1],q[j]],shade(c,.61))
def shard(o,axis,w,h,c,light=None,ratio=.35):
    # A chisel tip, broad in one plane and dark on the facets facing away.
    o,d=V(o),V(axis)
    u,v,_=frame(d)
    m=o+d*ratio
    sides=[m+u*w,m+v*h,m-u*w,m-v*h]
    for i in range(4):
        polygon([o,sides[i],sides[i-1]],shade(c,.65))
        polygon([sides[i-1],sides[i],o+d],light if i==1 and light else shade(c,[.68,.83,1,.51][i]))
def pluck(c,r,low,mid,top,n=1):
    p=V(c)
    for v in balls[n]:
        xyz=[p+V(tuple(a*b for a,b in zip(l,r))) for l in v]
        normal=sum(v,V())/3
        z=normal.dot(V((-.31,-.46,.86)))
        tone=top if z>.43 else mid if z>-.27 else low
        polygon(xyz,shade(tone,.88+.15*z))
balls={}
for k in (1,2):
    bm=bmesh.new()
    bmesh.ops.create_icosphere(bm,subdivisions=k,radius=1.)
    balls[k]=[[z.co.copy() for z in f.verts] for f in bm.faces]
    bm.free()

def material(name,lit):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    nt=m.node_tree;nt.nodes.clear();new=nt.nodes.new;join=nt.links.new
    o=new('ShaderNodeOutputMaterial')
    vc=new('ShaderNodeVertexColor');vc.layer_name='Paint'
    if lit:
        s=new('ShaderNodeBsdfPrincipled')
        join(vc.outputs['Color'],s.inputs['Base Color'])
        # Vertex alpha below 0.84 is metalness. At 1 it is a narrow enamel retroreflector.
        t=new('ShaderNodeMath');t.operation='SUBTRACT';join(vc.outputs['Alpha'],t.inputs[0]);t.inputs[1].default_value=.84
        g=new('ShaderNodeMath');g.operation='MAXIMUM';join(t.outputs[0],g.inputs[0]);g.inputs[1].default_value=0.
        p=new('ShaderNodeMath');p.operation='MULTIPLY_ADD';join(g.outputs[0],p.inputs[0]);p.inputs[1].default_value=8.4;p.inputs[2].default_value=.105
        join(vc.outputs['Color'],s.inputs['Emission Color']);join(p.outputs[0],s.inputs['Emission Strength'])
        s.inputs['Roughness'].default_value=.66
        s.inputs['Metallic'].default_value=.27
    else:
        s=new('ShaderNodeEmission')
        join(vc.outputs['Color'],s.inputs['Color'])
        k=new('ShaderNodeMath');k.operation='MULTIPLY_ADD'
        join(vc.outputs['Alpha'],k.inputs[0]);k.inputs[1].default_value=2.75;k.inputs[2].default_value=.86
        join(k.outputs[0],s.inputs['Strength'])
    join(s.outputs[0],o.inputs['Surface'])
    return m
paints={False:material('M_H_Flux',False),True:material('M_H_Forged',True)}
inventory={}
faces=[]
def finish(key,lit=False,ground=False,origin=''):
    code='SM_H_'+key
    raw=[tuple(round(q*.01,6) for q in p) for poly,c in faces for p in poly]
    lookup={};idx=[]
    height=min(q[2] for q in raw) if ground else 0
    for x,y,z in raw:idx.append(lookup.setdefault((x,y,z-height),len(lookup)))
    unique={}
    for n,row in enumerate(zip(idx[::3],idx[1::3],idx[2::3])):
        unique.setdefault(tuple(sorted(row)),(row,faces[n]))
    tris=[x[0] for x in unique.values()]
    faces[:]=[x[1] for x in unique.values()]
    assert all(len(set(t))==3 for t in tris)
    mesh=bpy.data.meshes.new(code)
    mesh.from_pydata(list(lookup),[],tris);mesh.update()
    # Shared coordinates between fragments occasionally leave duplicate caps. Remove those only.
    mesh.validate(verbose=False)
    assert len(mesh.polygons)==len(tris),(key,len(mesh.polygons),len(tris))
    ao=None
    if lit:ao=BVHTree.FromPolygons(list(lookup),tris,all_triangles=True)
    uv=mesh.uv_layers.new(name='Trim')
    paint=mesh.color_attributes.new(name='Paint',type='FLOAT_COLOR',domain='CORNER')
    rays=0
    for f,(_,col) in zip(mesh.polygons,faces):
        n=f.normal
        if n.length<.6:raise ValueError([key,f.index])
        i=max(range(3),key=lambda k:abs(n[k]))
        l=(i+1)%3;r=(i+2)%3
        if lit:
            u,v,w=frame(n)
            start=f.center+w*.0008
            dark=0.
            for j in range(12):
                z=(j+.5)/12;a=j*2.399963
                vec=(cos(a)*u+sin(a)*v)*sqrt(1-z)+w*sqrt(z)
                dist=ao.ray_cast(start,vec,.115)[3]
                if dist is not None:dark+=1-dist/.115
                rays+=1
            amt=min(1.,.55+f.center.z*7.7) if ground else 1.
            col=shade(col,amt*max(.28,1-dark*.061))
        for loop in f.loop_indices:
            p=mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv=(.5+p[l]*2.11,.5+p[r]*2.11)
            paint.data[loop].color=col
    obj=bpy.data.objects.new(code,mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(paints[lit])
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True);bpy.context.view_layer.objects.active=obj
    assert 'FINISHED' in bpy.ops.export_scene.fbx(filepath=str(dest/(code+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',bake_space_transform=False,
        axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,
        colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    lo,hi=np.min(list(lookup),axis=0),np.max(list(lookup),axis=0)
    inventory[code]=dict(tris=len(tris),min_m=lo.tolist(),max_m=hi.tolist(),paint=paints[lit].name,rays=rays,fragment=origin)
    obj.location=(len(inventory)%6*3.8,len(inventory)//6*3.8,0)
    faces.clear()

black='211f25';rubber='392e30';steel=rgb('797977',.82);edge=rgb('c5ac83',.57);gun=rgb('51474a',.82)
bone='dec599';rust='913d25';red='ca4424';yellow='ec9c18';cold='487878';blue='39556e'

# Wire, fairlead, spear and two self-closing tip halves. +Z points out of the reel.
X=V((1,0,0)); Y=V((0,1,0)); O=V((0,0,0))
coal='1c1822'; tar='29252e'; sand='f1cc89'; amber=rgb('ffa827',1.); oxide='a14325'
iron=rgb('544f51',.8); chrome=rgb('e3ceb0',.79); copper=rgb('c76b31',.65)
brass=rgb('edaa47',.71); bright=rgb('ffe5a5',.64); mint=rgb('28e59b',1.); aqua=rgb('75fbd0',1.); green='11866e'
fire=rgb('ff6123',.48); arc=rgb('ffcf39',.52); cyan=rgb('70f8ff',.65); lime=rgb('cafa34',1.)
def sleeve(z,h,r,c,n=10,at=O,r2=None):
    tube(at+Z*z,at+Z*(z+h),r,r if r2 is None else r2,c,n)
def flank(pt,r,span,c,axis=Y,n=8):
    tube(V(pt)-axis*span/2,V(pt)+axis*span/2,r,r,c,n)
def flashblock(center,span,col,a,angle=0,cut=0):
    block(M.Rotation(a,3,'Z')@V(center),span,col,(0,angle,math.degrees(a)),cut)
def winding(z0,z1,r0,r1,phase,n,col,step=.85):
    # A raised bevel strip rather than a flat painted spiral. The pitch returns to the same roll at each seam.
    def section(i):
        x=i/n; z=z0+(z1-z0)*x; a=phase+tau*x*2
        return (radial(a-step*.5)*r0+Z*z,radial(a)*r1+Z*z,radial(a+step*.5)*r0+Z*z)
    u=section(0)
    for i in range(1,n+1):
        v=section(i)
        for j in range(2):polygon([u[j],u[j+1],v[j+1],v[j]],shade(col,1.12 if not j else .53))
        u=v
sleeve(0,100,2.18,coal,8)
for j,c in enumerate([edge,iron,amber,steel,copper,chrome]):
    winding(0,100,2.10,3.18,tau*j/6,20,c,.94)
# The orange wire tracer stays visible against bleached concrete and dark doorways.
for a,b,r,c in [(44,12,3.36,coal),(45,1.55,3.35,chrome),(47,6,3.54,amber),(53.6,1.25,3.28,copper)]:
    sleeve(a,b,r,c,8)
finish('Wire',True,origin='Oil-black steel hawser / brass tracer / safety swage')
# Twin green insulated leads. A white diagonal identifies the return line.
for side in [-1,1]:
    sleeve(0,100,1.47,coal,7,X*side*1.25)
    for j in range(4):
        a=j*pi*.5
        sleeve(0,100,.55,mint if side==-1 else green,4,X*side*1.25+radial(a)*1.24)
for z in (22,72):
    block((0,0,z),(5.98,4.24,5.7),coal,bevel=.66)
    block((0,0,z),(6.13,4.6,2.08),aqua,(0,-12,0))
finish('Lead',True,origin='Two separate conductors with crimped ceramic wraps')
# Winch mouth. Wide rollers and lock pins brace the lip. Axis Z, origin at mouth.
for z,h,r,c in [(-23,10,16,coal),(-14,5,19,oxide),(-9,2,18,iron),(-7,3,16,edge),(-4,3,13,tar)]:
    sleeve(z,h,r,c,12)
for k in range(4):
    a=k*pi/2
    m=radial(a);side=radial(a+pi/2)
    for r,length,col in [(2.65,23,iron),(3.15,15,amber),(3.28,8,rust)]:
        flank(m*9.44-Z*2,r,length,col,side,9)
    for t in (-1,1):
        flashblock((11,9.5*t,-5),(7.5,4.2,17.9),oxide,a,0,1)
        sleeve(-.6,4.9,1.77,chrome,6,m*10+side*t*9.3)
    flashblock((12.1,0,-8.5),(6,13,5),coal,a)
    for j in range(4):
        sleeve(-6.3,1.7,1.23,bright,6,m*13+side*(j-1.5)*3)
finish('Fairlead',True,origin='Twin roller pairs on the Mill reel')
for greenline in (False,True):
    body=green if greenline else amber; warn=mint if greenline else rgb('ff5b19',1.)
    for z,h,r,rr,c in [(-23,5,3.1,4.8,iron),(-18,4,4.95,4.95,chrome),(-14.5,4,4.74,4.74,coal),
        (-11,3.7,5.65,6.35,body),(-7.3,2,6.7,6.8,tar),(-5.4,5.2,6.2,6.2,body),(-.2,1.7,6.6,5.8,edge),
        (1.4,3.6,4.8,4.49,iron),(5,2,4.95,4.95,warn),(7,6,4.6,2.1,coal)]:
        sleeve(z,h,r,c,9,r2=rr)
    for j in range(3):sleeve(-22.6+j*1.48,.78,4+j*.44,copper if j==1 else steel,9)
    for i in range(4):
        a=tau*i/4
        flashblock((5.6,0,-4),(3.8,4,10),iron,a,0,.58)
        flashblock((7.68,0,-4),(1,2.85,5.5),aqua if greenline else amber,a)
        sleeve(-1,1.7,1.3,chrome,6,radial(a)*5.8)
    if greenline:
        for q in [-1,1]:sleeve(9,8,1.23,copper,7,X*q*1.9)
    else:
        sleeve(10,8,2.64,chrome,6,r2=.15)
    finish('Plug' if greenline else 'Shuttle',True,origin='Spring socket / ferrule / cutout warning tabs')
    # One animated half. The opposite one is placed by a half turn around local Z.
    flank(O,3.42,5.71,tar)
    for d in (-1,1):
        flank(Y*d*3.24,2.54,1.24,chrome,Y,6)
        flank(Y*d*3.97,1.14,.46,iron,Y,6)
    if greenline:
        block((1.56,0,7.9),(4,4.22,14.5),mint,(0,12,0),.57)
        block((2.04,0,15.8),(4,3.71,5.56),copper,(0,-25,0))
        for j in range(3):
            block((-j*.57-.12,0,14.2+j*1.64),(3.67,3.45,.68),chrome,(0,-17,0))
    else:
        # Backward facing barb and a bright ground edge cut through the silhouette.
        block((2,0,6.55),(5.8,5.14,13.3),oxide,(0,17,0),1)
        block((3.96,0,9.8),(4.2,5.36,9),amber,(0,17,0),.64)
        block((4.15,0,14.86),(4,4.88,6),iron,(0,-34,0),.76)
        shard((4,0,16.57),(-8.8,0,2.65),2.67,2.21,edge,bright,.23)
        shard((.34,0,17.3),(-2.67,0,-4.9),1.84,1.45,steel,bright,.2)
        for j in (-1,1):
            block((2.76,2.74*j,9.7),(3.61,.53,2.26),tar,(0,31,0))
            block((3.54,2.71*j,12.23),(2.93,.41,.84),sand,(0,31,0))
    finish('Clip' if greenline else 'Jaw',True,origin='Pivot at captive bolt, mirrored in pairs')
# Load transfers to a D ring at the end of a short seat belt. Z points out of the player's harness.
block((0,0,-57),(8.8,1.43,86),coal,bevel=.45)
for side in [-1,1]:
    block((side*3.21,0,-57),(.72,1.7,86),oxide)
    for i in range(19):
        block((side*2.65,0,-17-i*4.4),(.22,1.8,1.45),bone)
for i in range(4):
    block((0,.91,-25-i*4.4),(5.56,.37,1.6),amber,(0,21,0))
    block((0,-.91,-25-i*4.4),(5.56,.37,1.6),amber,(0,-21,0))
block((0,0,-12.3),(10.25,4.5,10.4),gun,bevel=1.11)
for h in (-16,-11.67,-7.95):
    block((0,0,h),(11.31,5.12,1.63),copper if h<-14 else steel)
for x in [-3.51,3.51]:
    flank((x,0,-13.82),.88,5.73,bright,Y,6)
cord([(-4.47,0,-8.49),(-5.01,0,-1.59),(-3.34,0,2.66),(3.34,0,2.66),(5.01,0,-1.59),(4.47,0,-8.49)],1.39,chrome,8)
finish('TowEye',True,origin='D ring and stitched load-bearing safety strap / 100 cm to the lower anchor')

# A flying repair ampoule, a disposal canister, a shrouded optical sight and fuse shutters.
for z,h,r,c in [(-24,6,4,coal),(-18,4,7,green),(-14,1,7.4,edge),(-13,4,6,tar),
    (-9,17,6,mint),(8,4,6.8,iron),(12,2,5,aqua),(14,7,3,chrome),(21,3,1.4,brass)]:
    sleeve(z,h,r,c,10)
for k in range(4):
    a=pi*.5*k
    flashblock((5.95,0,-.4),(1.7,2.36,21),green,a)
    flashblock((7,0,-.4),(2,1.48,12),aqua,a)
    flashblock((5,0,-18.7),(6,2,9),bone,a,26)
    flashblock((7,0,.7),(1.84,8.9,1.8),aqua,a)
finish('Injector',True,origin='Medic | single pulse refill capsule')
# Four pop riveted seams in a dented caustic can, stencilled paint and an amber crimp.
for z,h,r,c in [(-27,6,5,iron),(-21,5,8,brass),(-16,4,12,coal),(-12,23,11,'798f27'),
     (11,5,12,coal),(16,3,10,bright),(19,6,8,tar),(25,2,6,lime)]:
    sleeve(z,h,r,c,9)
for k in range(3):
    a=k*tau/3
    flashblock((10.81,0,-.67),(3.2,3.34,22),tar,a)
    flashblock((12.64,0,-.4),(1.63,2.3,17),lime,a)
    flashblock((9.4,0,-18.3),(11.98,2.1,15.7),oxide,a,22,1)
    a+=pi/3
    flashblock((10.6,0,-.4),(1.62,10.65,10.65),lime,a)
    flashblock((11.5,0,.32),(.8,2.5,5.87),coal,a)
    flashblock((11.53,0,-3.65),(.8,2.6,1.4),coal,a)
finish('Pod',True,origin='Falling acid tank | blunt nose and three tail fins')
for i in range(13):
    p=radial(U(0,tau))*U(1,10)+Z*U(-42,-18)
    pluck(p,(U(.8,2.2),U(.85,3),U(3,8)),'3c781b','9db52b',lime)
finish('Drip',origin='Detached caustic drops')
# Lit ring around the original luminous projectile, open center for the hot core.
for k in range(11):
    a=k*tau/11
    p=radial(a);t=radial(a+pi/2)
    z=U(-9,4)
    shard(p*15+Z*z,p*U(2,4)+Z*U(-22,-11)+t*U(-6,7),U(1.7,4.7),3.5,coal,rust,.32)
    shard(p*14+Z*z,p*2+Z*U(10,19)-t*2,2.7,2.19,iron,amber,.53)
    pluck(p*16+Z*U(-17,1),(2,2,4),coal,oxide,amber)
    p=radial(a)*U(4,11)+Z*U(11,14)
    pluck(p,(4.46,3.26,3.07),coal,'631e18',red)
finish('Clinker',True,origin='Cracked carbon crust on the live CRT slag charge')
# Saw disc hub front and back. The rescued blade at radius 42 cm remains in place.
for s in (-1,1):
    for r,h,c in [(13.4,4,coal),(11.75,4.58,edge),(10,6,iron),(6.7,7.81,copper),(4.1,9.6,chrome),(2.1,10.3,coal)]:
        flank(Z*4*s,r,2*h,c,Z,8)
    for k in range(6):
        a=k*tau/6
        flashblock((18,0,4.75*s),(19.13,4.2,2.95),gun,a,0,.71)
        flashblock((18,0,6.32*s),(12.46,2,1.28),amber if k%2 else rust,a)
        flank(radial(a)*25+Z*7*s,1.84,2,chrome,Z,6)
        flashblock((31,0,3.81*s),(5.19,4.84,3.19),oxide,a,0,.6)
finish('Hub',True,origin='Balanced flywheel with removable brass lock nut')
# Long-range locking aperture has three folding arms, and a rear focusing collar.
for h,r,c in [(-7,10,coal),(-5,12,rust),(-3,11,steel),(-2,10,coal)]:hoop((0,0,h),r,6,2.2,c,12)
for i in range(3):
    a=tau*i/3
    for x,z,c in [(10,4,coal),(10,8,oxide),(7,12,edge)]:
        flashblock((x,0,z),(6.5,5.9,10.5),c,a,-18,.9)
    flashblock((7.2,0,15.14),(4,4.6,6),rgb('ff381e',1.),a,-20,.78)
    sleeve(16,1.51,1.8,sand,6,radial(a)*6.8)
    flashblock((14.9,0,1),(9,2,5),iron,a,35)
finish('Iris',True,origin='Three folding sniper baffles')
# Each active charge shows three exhaust cheeks, opening up as the fuse burns.
for n in range(3):
    a=(n+.5)*tau/3
    flashblock((14,0,2.76),(11,11.6,6.4),tar,a,-12,1.18)
    flashblock((15,0,6.13),(9,10.26,2.92),red,a,-12,.64)
    for h in (-3,0,3):
        flashblock((15,h,7.56),(5,1.44,2.89),coal,a,-12)
        flashblock((15,h,8.34),(3.3,1.03,2.16),amber,a,-12)
    sleeve(1,6,1.44,chrome,6,radial(a)*9.6)
finish('Vent',True,origin='Spider fuse | blow-out vents around an open battery')
# Wing rib on each side of the guard shield. Local +Z is up and the player is at -X.
block((0,0,0),(10,9,176),tar,bevel=1.45)
for h in [-70,-21,21,70]:
    block((-3,0,h),(14,14,24),iron,bevel=2.11)
    block((-8,0,h),(9.31,15.2,15.6),amber,bevel=1)
    for z in [-4,4]:
        flank((-13,0,h+z),2.1,2.4,coal,X,7)
        flank((-14.34,0,h+z),1.2,1.13,bright,X,6)
for z in [-43,0,43]:
    block((-5,0,z),(5.6,5.3,17.87),aqua)
finish('Post',True,origin='Shield edge sliders with captive bolts')
# Boss area control. Floating charge fins, high horizontal shears and low turbulent breakers.
for i in range(6):
    a=i*tau/6
    flashblock((32,0,0),(9,7,50),coal,a,18,2)
    flashblock((36,0,10),(6,9,26),steel,a,18,.9)
    flashblock((39,0,17),(6.2,10,8),oxide,a,18,.69)
    flashblock((34,0,-5.9),(5,8,10),aqua,a,18)
    shard(radial(a)*30-Z*22,radial(a)*13-Z*14,4,2,iron,chrome)
finish('Fin',True,origin='Ceramic legs on the suspended condenser')
# Road pins turn a circular lock into the footprint of a pneumatic pile driver.
for k in range(3):
    a=tau*k/3
    flashblock((37,0,9),(9,12,19),coal,a,0,1)
    flashblock((37,0,18),(8.4,11.6,7.76),amber,a,0,.86)
    sleeve(14.7,14,2.67,chrome,6,radial(a)*37)
    sleeve(28,4,3.67,tar,6,radial(a)*37)
    sleeve(31,2,2.85,rgb('ff4623',1.),6,radial(a)*37)
    for q in range(2):
        flashblock((32.36,0,6.24+q*6.46),(3.2,8.6,3.45),red,a)
finish('Stake',True,origin='Three splayed pile driver contacts centered on the impact point')
hoop((0,0,-2.56),39,31,5.12,gun,18)
hoop((0,0,2.51),39,34,1.4,rgb('fe3918',1.),18)
for i in range(12):
    a=i*tau/12
    q=radial(a);l=radial(a+.27)
    shard(q*36,q*10+l*8,4.49,1.91,steel,bright,.49)
    flashblock((32,0,0),(12.6,5.22,7.31),iron,a)
    if i%3==0:flashblock((18,0,0),(28,5,6.18),oxide,a)
sleeve(-5,10,12,coal,10)
sleeve(-6,12,6,brass,6)
finish('Shears',True,origin='Rotary cutters on the raised sweep')
for i in range(14):
    x=U(-48,48);y=U(-7,9);z=U(3,12)
    p=V((x,y,z));r=U(2.42,7)
    pluck(p,(r*1.52,r,U(3.2,6.6)),'226077','76c7cb','d2ebcb')
    shard(p,(U(-7,7),U(0,10),U(3,17)),r*.33,r*.59,'6ca8b8','c0f6dc',.35)
for i in range(4):
    p=V((U(-44,44),U(-8,3),U(6,16)))
    block(p,(U(3.7,10),1.6,2),[coal,oxide,steel,amber][i],(U(-35,35),U(-29,39),U(-50,50)))
finish('Foam',origin='Salt foam and torn flotsam below the jump line')

# Surface deposits. +Z aligns to the surface normal. Stains have irregular rims and a retained sliver of hot metal.
def stain(x,y,hot):
    # Continuous scalloped char and exposed aggregate, with detached specks beyond the rim.
    span=31 if hot else 16
    inner=[];mid=[];outer=[]
    for i in range(span):
        a=(i+U(.055,.73))*tau/span
        d=V((x*cos(a),y*sin(a),0))
        inner.append(d*U(.24,.44)+Z*U(.036,.11))
        mid.append(d*U(.51,.72)+Z*U(.12,.28))
        outer.append(d*U(.77,1.05)+Z*U(.045,.093))
    for i,p in enumerate(mid):
        a,b=inner[i-1],inner[i]
        polygon([Z*.017,a,b],shade('291f1e' if hot else '382929',U(.79,1.22)))
        polygon([a,mid[i-1],p,b],shade('49312c' if hot else '634939',U(.77,1.23)))
        polygon([mid[i-1],outer[i-1],outer[i],p],shade('734d39' if hot else '95705b',U(.77,1.21)))
        if i%4==0:
            d=N(p);side=Z.cross(d)*U(.08,.31)
            u=p*1.16+Z*.14;v=d*U(x*.8,x*1.26)+Z*.16
            polygon([u-side,v,u+side],coal)
    for i in range(46 if hot else 12):
        d=radial(U(0,tau));p=d*U(x*.92,x*1.31)+Z*.095
        e=d*U(.17,.94);t=Z.cross(d)*U(.08,.32)
        polygon([p-t,p+e,p+t,p-e*.59],shade('684737',U(.55,1.57)))
stain(10.78,11.75,True)
for k in range(14):
    q=radial(U(0,tau))
    p=q*U(2,6.7)+Z*.39
    shard(p,q*U(.42,2.4)+Z*U(.18,.92),.49,.33,'64392b',amber if k%5==0 else rust)
finish('Burn',True,origin='Heat scar and fired-off clinker')
for k in range(3):
    x=(k-1)*2.51
    pts=[V((x+U(-.27,.27),t,.13)) for t in [U(-16,-11),-9,-5.3,-2,1.6,4.4,9.3,U(10,15.7)]]
    for j,(u,v) in enumerate(zip(pts,pts[1:])):
        w=.23 if not j or j==6 else U(.41,.72)
        polygon([u-X*w,u+X*w,v+X*w,v-X*w],shade('452d26',U(.58,1.16)))
        polygon([u+X*w,v+X*w+X*U(.29,.58)+Z*U(.12,.37),v+X*w],edge if (k+j)%3==1 else 'a7886e')
        polygon([u-X*w,u-X*(w+.36)+Z*.12,v-X*w],shade('ae8768',U(.65,1.12)))
    for i in range(9):
        s=-1 if i%2 else 1
        q=V((x+s*U(.59,1.58),U(-12,11),.22))
        shard(q,(s*U(.5,1.26),U(.55,1.94),U(.13,.51)),.25,.24,steel,bone)
finish('Gouge',True,origin='Three ploughed grooves and raised burrs')
stain(3.15,3.42,False)
for i in range(7):
    q=radial((i+.1)*tau/7);shard(q*1.15+Z*.26,q*U(.68,1.28)+Z*.49,.28,.26,iron,edge if i%3 else sand)
finish('Spall',True,origin='Bullet strike on a fixed hard surface')
# Backlit spent cartridge with dark open mouth. Describes the shell as it tumbles.
sleeve(-2.64,.44,.84,copper,8)
sleeve(-2.19,.39,.66,iron,8)
sleeve(-1.85,3.76,.79,brass,8)
sleeve(1.89,.62,.79,chrome,8,r2=.57)
sleeve(2.47,.46,.57,copper,8)
sleeve(2.93,.06,.43,coal,8)
finish('Case',True,origin='Spent brass, mouth caved inward')
# Mooring hardware on barrier tops. Repeats the warp and yellow wire trace as a quiet prop.
def wirepath(path,r,c,K=7):
    loops=[]
    for i,v in enumerate(path):
        w=N(path[min(i+1,len(path)-1)]-path[max(i-1,0)])
        u=N(w.cross(Z if abs(w.z)<.92 else X));b=w.cross(u)
        ring=[v+(u*cos(i*tau/K)+b*sin(i*tau/K))*r for i in range(K)]
        if loops:
            for j in range(K):polygon([loops[j-1],loops[j],ring[j],ring[j-1]],shade(c,[.68,1,.73,.48][j%4]))
        loops=ring
for x in (-14,14):
    o=X*x
    block(o+Z*1.83,(27,23,3.66),tar,bevel=2.1)
    for z,h,r,c in [(3,4,11,iron),(6,24,7.75,oxide),(29,3,9.66,amber),(32,4,11.5,coal),(35,2,10,iron)]:
        sleeve(z,h,r,c,9,o)
    for a in (-1,1):
        for b in (-1,1):sleeve(3.5,1.94,1.43,edge,5,o+X*10*a+Y*8*b)
for i in range(3):
    path=[V((sin(tau*k/24)*25,cos(tau*k/24)*11,(i+k/24)*4.4+8.66))for k in range(25)]
    wirepath(path,2.27,('634937','ae7646','92613b')[i])
    block((-11,11+i*.18,11.34+i*4.44),(7.85,5.48,3.6),amber if i==2 else bone,(0,0,8))
wirepath([V(p) for p in [(0,11,21),(-18,14,19),(-27,8,17),(-31,0,8),(-32,-8,2)]],2.45,'866447')
finish('Bitts',True,origin='Twin dock bitts secured with three coils of faded line')
# A salvaged tire with worn tread and paired dock shackles. Origin on upper anchor. Width along X.
def tire():
    for k in range(24):
        a=tau*k/24
        q=V((cos(a),0,sin(a)))
        r=V((cos(a+tau/24),0,sin(a+tau/24)))
        layers=[(16,-4),(18,-8),(27,-9),(30,-6),(30,6),(27,9),(18,8),(16,4),(16,-4)]
        for n,((ri,y),(rr,z)) in enumerate(zip(layers,layers[1:])):
            polygon([q*ri+Y*y-Z*51,r*ri+Y*y-Z*51,r*rr+Y*z-Z*51,q*rr+Y*z-Z*51],['59433b',tar,iron,'24212a',rubber,tar,iron,tar][n])
        block(q*30.4-Z*51,(2.44,11.9,3.94),coal,(0,-k*15,0))
        if k%3==0:block(q*21.3-Y*9-Z*51,(2.5,1,3.9),bone if k%2 else oxide,(0,-k*15,0))
tire()
for i in (-1,1):
    for m in range(5):
        s=V((i*(9+m*.47),-6,-6-m*5.51))
        a=Y if m%2 else X
        cord([s+a*2.58+Z*3.8,s-a*2.58+Z*3.8,s-a*2.58-Z*3.8,s+a*2.58-Z*3.8,s+a*2.58+Z*3.8],1.27,iron if m%2 else rust)
    block((i*9,1,-2),(10,15,6),rust,bevel=1)
    flank((i*9,-7.97,-2),2.2,2.56,edge,Y)
finish('Fender',True,origin='Tyre fender hanging from rusty chain')
# Weathered junction enclosure and ragged cable harness for the gate.
block((0,0,0),(47,13,54),iron,bevel=2.67)
block((0,-7.43,0),(43,4,50),oxide,bevel=1.48)
block((0,-9.8,0),(39,1,45),rust)
block((0,-10.62,4),(27,1.6,25),amber,bevel=.86)
for i in (-1,1):
    for j in (-1,1):
        flank((17*i,-11,18*j),1.6,2.3,chrome,Y,6)
    for j in range(3):
        block((8*i,-11.8,-13-j*3.29),(12,3.26,1.87),tar,(8,0,0))
for x,z,a in [(-2,8,26),(0,3,90),(2,-1,24)]:
    block((x,-12.25,z),(3.78,.97,10.8),tar,(0,a,0))
for k in range(3):
    x=(k-1)*11
    sleeve(-36,12,3.7,gun,8,X*x)
    sleeve(-31,2,4.1,copper,8,X*x)
    wirepath([V((x+9*sin(q*pi/8),-5*sin(q*pi/10),-35-q*6.33+q*q*.083))for q in range(11)],2.07,[coal,'856639',tar][k])
finish('Cabinet',True,origin='Isolated shore power distribution box with hand-cut lightning stencil')

# Mounted parts. Local origin is the existing damage socket, never a new hit volume.
# A bolted, stepped brake housing frames the 48 x 22 cm critical opening.
block((0,13.,0),(53.,20.,30.),tar,bevel=3.8)
for side in (-1,1):
    block((side*25.3,6.4,0),(9.,26.,29.),iron,bevel=2.86)
    block((side*25.6,-6.,0),(8.,4.,23.8),oxide,bevel=1.19)
    block((side*31.,9.,4.),(4.,23.,27.1),steel,(0.,-side*9.,0.),1.1)
    for z in [-9,9]:
        flank((25.9*side,-8.67,z),1.94,2.1,chrome,Y,6)
        flank((25.9*side,-9.94,z),.86,1.1,iron,Y,6)
    flank((25.7*side,-8.34,0),4.86,1.72,tar,Y,8)
    flank((25.7*side,-9.14,0),3.11,2.36,brass,Y,6)
    block((0,4.4,12.48*side),(49.,19.,6.2),gun,bevel=2.3)
    block((0,-5.,12.49*side),(43.7,1.67,2.52),edge,bevel=.49)
    for i in range(6):
        block((-18.4+7.29*i,-6.1,12.49*side),(3.66,.625,2.66),black,(0,33,0))
    block((side*19.35,-5.6,0),(4.15,4.1,19.14),coal,bevel=1.04)
    for y in (-1,1):
        block((side*19.53,-8.26,4.16*y),(2.01,1.12,6.04),amber,(0,side*y*15,0))
    # Backplate and leads bridge to the actual cord anchor, 15 cm forward and 23 cm down.
    cord([(31*side,3.,6.),(36*side,-.32,-7.),(27*side,-3.,-18.),(13*side,-7.,-22.)],2.66,tar,7)
    tube((30.*side,-2.,-14.4),(27*side,-3.,-18.),3.14,3.41,copper,7)
block((0,12,-19.5),(36,39.1,16.9),tar,bevel=3.3)
block((0,-7.6,-22.9),(29.4,5.1,16.5),oxide,bevel=2.72)
finish('Brake',True,origin='Dark surround and service bolts on the Tripo Mill weak point')
# Hot steel barrel, asymmetrical ratchet dots and load stencils. Turns about the horizontal shaft.
flank(O,6.73,38.84,coal,X,12)
for i in (-1,1):
    flank(X*(i*16.3),8.47,2.57,copper,X,10)
    flank(X*(i*14.54),7.61,1.12,edge,X,10)
for i in range(11):
    flank(X*((i-5)*2.46),7.28,1.98,amber if i%4 else yellow,X,12)
for i in range(4):
    a=tau*(.08+i*.25)
    q=V((0,-cos(a),-sin(a)))
    block(q*7.34,(24.8,.96,1.71),oxide if i else tar,(math.degrees(a),0,0))
    if i%2==0:
        for sign in (-1,1):
            p=V((sign*5.36,-7.25,2.76))
            block(M.Rotation(a,3,'X')@p,(9.51,1.76,1.14),tar,(math.degrees(a),13.*sign,0))
finish('Spool',True,origin='Rotating yellow drum inside the weak-point opening')
# The battery remains visible and attackable on both variants.
for side in (-1,1):
    p=X*side*23.82
    for z,h,r,c in [(-16,2,5,steel),(-14,4,6.8,tar),(-10,18,6.27,'78919c'),(8,1.88,6.82,iron),(9.88,2.12,5.72,'eff5cc'),(12,3.8,4.03,chrome),(15.8,3.1,2.78,blue)]:
        sleeve(z,h,r,c,9,p)
    for z in [-8.12,-2.3,3.52]:
        sleeve(z,1.51,6.49,rgb('7edcff',1.),9,p)
    for i in range(3):
        q=p+V((side*2.92,1.-4.1*i,16.82))
        shard(q,(-1+side*(3.4+i*3),-i*1.43,7.51+4.84*i),2.73,2.31,blue,rgb('aff5ff',1.),.21)
    cord([p+Z*18.1,p+Z*24.8+X*side*4.11,X*side*14.46+Z*26.1,X*side*9.15+Z*17.3],1.63,cold)
block((0,12,-9.44),(54,13.81,6.22),steel,bevel=2.1)
finish('Cryo',True,origin='Twin frost canisters with broken ice above the valve')
for side in (-1,1):
    block((side*22,0,-2.),(7.74,22,22.3),iron,bevel=2.1)
    for y in (-7.,6.6):
        p=V((side*24.72,y,0))
        for z,h,r,c in [(-12.6,3.,5.17,tar),(-9.6,22.,4.72,red),(12.4,1.58,5.14,black),(13.98,3.58,3.57,brass),(17.56,4.14,1.58,steel)]:
            sleeve(z,h,r,c,8,p)
        for z in (-7.46,7.11):
            sleeve(z,2.11,4.93,rgb('ff5625',1.),7,p)
        cord([p+Z*21.51,p+V((2.*side,1.,26.31)),(.58*side*22,0,23.43),(.56*side*22,-2.88,13.4)],1.11,yellow if y>0 else tar)
    block((side*22,-11.8,0),(7.77,2.12,18.),oxide,bevel=.92)
    for j in range(3):
        block((side*22,-13.27,-5.26+j*5.24),(6.01,.84,2.23),sand,(0,-27,0))
finish('Primer',True,origin='Four pyrotechnic squibs and two return leads on blast crab')

# Tiled oxidised rough metal, data channels R shade, G roughness, B metallic. No lights baked into the surface.
import zlib,struct
def png(name,pixels):
    pixels=np.uint8(np.rint(255*np.clip(pixels,0.,1.)))
    h,w,c=pixels.shape
    def part(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
    raw=b''.join(b'\0'+row.tobytes() for row in pixels)
    head=struct.pack('>IIBBBBB',w,h,8,2,0,0,0)
    (dest/(name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+part(b'IHDR',head)+part(b'IDAT',zlib.compress(raw,7))+part(b'IEND',b''))
n=1024
randoms=np.random.default_rng(58071)
def noise(grid):
    q=randoms.standard_normal((grid,grid))
    v=np.arange(n)*(grid/n);i=v.astype(int);f=v-i;f=f*f*(3.-2.*f);j=(i+1)%grid
    a=q[:,i]*(1-f)+q[:,j]*f
    return a[i,:]*(1-f[:,None])+a[j,:]*f[:,None]
grain=noise(602)
oxide=noise(12)*.47+noise(38)*.4+noise(124)*.26+grain*.18
wear=np.clip((oxide-.59)*4,0.,1.)
cuts=np.zeros_like(grain)
for j in range(977):
    ux,uy=U(0,n),U(0,n);d=U(0,tau)
    for h in range(rng.randint(5,33)):cuts[round(uy+h*cos(d))%n,round(ux+h*sin(d))%n]=U(.26,.72)
rough=.53+.064*grain+.19*wear-.17*cuts
diffuse=.941+grain*.073-.53*wear+.107*oxide-.66*cuts
metal=.89-.36*wear+cuts*.23
png('T_H_Forging',np.stack([diffuse,rough,metal],-1))
height=oxide*.105+grain*.044-cuts*.45-wear*.235
dx,dy=[np.roll(height,1,k)-np.roll(height,-1,k) for k in (1,0)]
norm=np.stack([dx,dy,np.ones_like(dx)],-1)
norm/=np.linalg.norm(norm,axis=2)[:,:,None]
norm[:,:,1]*=-1 # DirectX tangent convention
png('T_H_Dents_N',norm*.5+.5)
# Keep the saved Blender file portable.
for src,mode in [('T_H_Forging','Non-Color'),('T_H_Dents_N','Non-Color')]:
    tex=bpy.data.images.load(str(dest/(src+'.png')))
    tex.colorspace_settings.name=mode
    tex.filepath='//'+src+'.png'
    nt=paints[True].node_tree
    new=nt.nodes.new;join=nt.links.new
    s=next(q for q in nt.nodes if q.type=='BSDF_PRINCIPLED')
    t=new('ShaderNodeTexImage');t.image=tex
    if src.endswith('_N'):
        a=new('ShaderNodeNormalMap')
        sep=new('ShaderNodeSeparateColor');join(t.outputs[0],sep.inputs[0])
        flip=new('ShaderNodeMath');flip.operation='SUBTRACT';flip.inputs[0].default_value=1;join(sep.outputs[1],flip.inputs[1])
        merge=new('ShaderNodeCombineColor');join(sep.outputs[0],merge.inputs[0]);join(flip.outputs[0],merge.inputs[1]);join(sep.outputs[2],merge.inputs[2])
        join(merge.outputs[0],a.inputs['Color']);join(a.outputs[0],s.inputs['Normal'])
    else:
        sep=new('ShaderNodeSeparateColor');join(t.outputs[0],sep.inputs[0])
        join(sep.outputs[1],s.inputs['Roughness'])
        vc=next(q for q in nt.nodes if q.type=='VERTEX_COLOR')
        mix=new('ShaderNodeMixRGB');mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1
        join(vc.outputs['Color'],mix.inputs[1]);join(sep.outputs[0],mix.inputs[2]);join(mix.outputs[0],s.inputs['Base Color'])
        k=new('ShaderNodeMath');k.operation='MULTIPLY'
        join(vc.outputs['Alpha'],k.inputs[0]);join(sep.outputs[2],k.inputs[1]);join(k.outputs[0],s.inputs['Metallic'])
bpy.ops.outliner.orphans_purge(do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Rigging.blend'),compress=True,relative_remap=False)
(dest/'Baked.json').write_text(json.dumps(inventory,indent=1))
print('STORM baked',len(inventory),'meshes',sum(q['tris'] for q in inventory.values()),'tris, AO rays',sum(q['rays'] for q in inventory.values()))
