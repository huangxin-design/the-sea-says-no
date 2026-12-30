"""Dock 07. Bake fracture chips from the approved Tripo wrecks, build painted salvage and 3D attack shapes.
Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python BakeAftermath.py
"""
from pathlib import Path
import json,sys,random,math
import bpy,bmesh,numpy as np
from math import sin,cos,tau,pi,sqrt,radians
from mathutils import Vector as V,Matrix as M,Euler
from mathutils.bvhtree import BVHTree
art=Path(__file__).resolve().parents[1]
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
dest=Path(args[0]) if args else art.parent/'Saved/Rebuilt/Aftermath'
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
rng=random.Random(73241)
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
    return tuple(max(.003,((f+.055)/1.055)**2.4) for f in nums)+(ex,)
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
        s.inputs['Roughness'].default_value=.66
        s.inputs['Metallic'].default_value=.27
    else:
        s=new('ShaderNodeEmission')
        join(vc.outputs['Color'],s.inputs['Color'])
        k=new('ShaderNodeMath');k.operation='MULTIPLY_ADD'
        join(vc.outputs['Alpha'],k.inputs[0]);k.inputs[1].default_value=5.2;k.inputs[2].default_value=.82
        join(k.outputs[0],s.inputs['Strength'])
    join(s.outputs[0],o.inputs['Surface'])
    return m
paints={False:material('M_X_Ink',False),True:material('M_X_Cinder',True)}
inventory={}
faces=[]
def finish(key,lit=False,ground=False,origin=''):
    code='SM_X_'+key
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
            col=shade(col,amt*max(.22,1-dark*.069))
        for loop in f.loop_indices:
            p=mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv=(.5+p[l]*1.83,.5+p[r]*1.83)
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
    obj.location=(len(inventory)%6*2.7,len(inventory)//6*2.7,0)
    faces.clear()

black='211f25';rubber='392e30';steel=rgb('797977',.82);edge=rgb('c5ac83',.57);gun=rgb('51474a',.82)
bone='dec599';rust='913d25';red='ca4424';yellow='ec9c18';cold='487878';blue='39556e'
def clip(k):
    # Pair each authored silhouette with a broken piece cut directly out of its gameplay FBX.
    key='SM_T_'+k
    path=art/('Rescue' if k=='Medic' else 'Surge')
    sheet='Medic' if k=='Medic' else 'Crew' if k in ['Scout','Guard','Spire','Spider'] else 'Cable'
    tex=bpy.data.images.load(str(path/('T_S_'+sheet+'_BC.png')))
    w,h=tex.size
    texels=np.empty(w*h*4,dtype='f')
    tex.pixels.foreach_get(texels)
    texels=texels.reshape(h,w,4)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.fbx(filepath=str(path/(key+'.fbx')),colors_type='LINEAR',use_image_search=False)
    obj=next(o for o in bpy.context.selected_objects if o.type=='MESH')
    bpy.context.view_layer.objects.active=obj
    mod=obj.modifiers.new('Extract','DECIMATE')
    mod.ratio=min(1,1360/len(obj.data.polygons))
    bpy.ops.object.modifier_apply(modifier=mod.name)
    mesh=obj.data
    mesh.calc_loop_triangles()
    pos=np.array([list(v.co) for v in mesh.vertices])
    inds=np.asarray([tuple(f.vertices) for f in mesh.loop_triangles],dtype='i')
    pts=pos[inds].mean(1)
    axis=np.array([.63,-.32,.79])
    kept=pts@axis>np.quantile(pts@axis,.69)
    lo=pos[inds[kept]].min((0,1));hi=pos[inds[kept]].max((0,1))
    pos=(pos-lo)/(hi-lo).max()
    pos=pos*np.array([27,28,11])
    pos=pos+np.array([-32,-12,.22])
    uv=mesh.uv_layers.active.data
    for i in np.where(kept)[0]:
        tr=mesh.loop_triangles[int(i)]
        c=np.mean([list(uv[j].uv) for j in tr.loops],axis=0)
        sample=texels[min(h-1,max(0,int(c[1]*h))),min(w-1,max(0,int(c[0]*w))),:3]
        polygon(pos[inds[i]],tuple(float(s) for s in np.clip(sample*np.array([.43,.375,.315])+.006,.003,.9))+(.32,))
    bpy.data.images.remove(tex)
    bpy.data.objects.remove(obj,do_unlink=True)
    return key
def electronics():
    for i in range(11):
        x=U(-31,28);y=U(-19,18)
        block((x,y,1.3),(U(3,8),U(2,6),U(.52,1.75)),rng.choice([rust,gun,steel,black]),(0,0,U(-32,18)))
    block((-14,14,1),(20,11,.86),'355350',(0,0,0),.92)
    for x in range(-21,-6,4):block((x,15,2),(2.3,4.2,1),black)
    for y in (12,18):block((-13,y,1.63),(15,.32,.19),edge)
    cord([(-18,10,3),(-27,17,4),(-32,15,3),(-35,9,1.7),(-36,2,1.5)],.82,rubber)
    block((-36,1,2),(4,5,3.6),black,(0,0,0),.48)
    for x in (-37,-35):block((x,-3,2),(.58,3,1.3),edge)
    # Solder tabs, one coiled lead, a cracked component and a second ragged conductor.
    for i in range(7):
        block((-19+i*1.48,9.5,1.55),(.74,2.2,.35),rgb('baa366',.49))
    pts=[(-26,-2,3.1),(-25,-11,2),(-19,-16,1.49),(-12,-17,1.48),(-7,-14,2),(-4,-9.5,3),(-7,-6,3)]
    cord(pts,1.08,rubber)
    cord([(-7,-6,3),(-8,-4,2.1),(-14,-3,1.5)],.5,rgb('a25123',.51))
    cord([(-24,-1,3),(-25,-10,1.4),(-19,-14,1.26),(-15,-14,1.55),(-14,-12,1.9)],.48,rust)
    for x,y in [(22,13),(-18,4),(-22,-12)]:
        tube((x,y,.7),(x,y,2.3),1.46,1.3,black,6)
        tube((x,y,2.3),(x,y,2.9),1.15,1.15,steel,6)
        block((x,y,3.03),(1.48,.37,.19),rubber,(0,0,23))
def crt():
    block((6,-2,6),(32,24,11),rubber,bevel=2.7)
    block((6,-2,12),(34,25,4.8),bone,bevel=2.7)
    block((5.9,-2.9,14.3),(29,19,1.12),black,bevel=2.3)
    block((5.9,-3,15),(25,16,.67),'2a3a41',bevel=1.9)
    for i in range(7):
        q=radial(i*.88)
        cord([(4,-2,15.42),q*3+V((3,-1.6,15.5)),q*7+V((4,-2,15.46))],.195,edge,4)
    for a,b in [((6.5,1.6),(11,6)),((-2,-4),(-5,-7)),((.4,2),(-1,5)),((8,-5),(15,-9))]:
        tube((*a,15.54),(*b,15.47),.16,.065,'75898a',4)
    for i in range(5):block((-5+i*2,8,14.6),(1,1.4,.51),gun)
    for x in (-8,20):
        for y in (-12.8,8.36):tube((x,y,14.25),(x,y,14.78),.55,.46,gun,7)
    block((17,8,14.6),(4,1.8,.6),rust)
    block((27,-6,4.3),(6,16,7.6),bone,(0,0,-18),.72)
    for j in range(5):block((27.7-j*.5,-3-j*1.5,8.3),(4.4,.8,.29),black,(0,0,-18))
def saw():
    block((7,5,6),(30,23,9),gun,(0,0,16),1.9)
    block((7,5,11),(28,22,3),rust,(0,0,16),2.4)
    p=V((12,-4,13))
    hoop(p,13,6,2.2,steel)
    for i in range(10):
        d=radial(i*tau/10)
        shard(p+d*10+Z,d*6+V((d.y*4,-d.x*4,0)),3.5,1.7,edge,steel,.21)
    tube(p-Z*3,p+Z*4,7,5,black,10)
    tube(p+Z*3,p+Z*5,3.5,3,yellow,6)
def ray():
    for a,b,c in [((-12,2,8),(28,-15,1.1),(9,13,4)),((-21,-4,9),(-4,-17,4),(8,4,7))]:
        polygon([a,b,c],yellow)
        polygon([V(a)+Z,V(b)+Z,V(c)+Z],blue)
        for e,f in ((a,b),(b,c),(c,a)): tube(e,f,1,1.4,gun,5)
    tube((-6,0,6),(12,0,7),6,4,black,7)
    block((21,8,3.5),(14,7,5),'829034',(0,0,28),1.3)
    for x in range(5):block((4+3.3*x,-4,6.3-.3*x),(1.1,10,.8),edge,(-13,10,-29))
def optic():
    tube((-12,-5,8),(26,-5,8),4.6,6,gun,10)
    for x,c,r in [(2,yellow,5.8),(16,black,6.6),(23,bone,7),(26,steel,7),(29,black,7.5),(31,rust,5.3)]:
        tube((x-2.6,-5,8),(x,-5,8),r,r,c,10)
    for z in (3,6,9):tube((-7,z+4,4),(31,z+6,2),1.36,1,steel)
    block((-4,-2,9),(11,16,13),blue,(0,0,-9),1)
    block((-4,-2,16),(6,6,1),black)
    block((-7,-13,3),(8,8,5.2),yellow,(0,0,32))
def reel():
    p=V((12,0,1))
    hoop(p,14,4,2,black,12)
    c=rgb('b45928',.54)
    for j in range(5):hoop(p+Z*(2+2*j),10,6,1.72,c,10)
    hoop(p+Z*12,14,4,2.3,yellow,12)
    hoop(p+Z*14.3,7,3,1.5,gun,10)
    for i in range(5):
        a=tau*i/5
        block(p+radial(a)*10.5+Z*14.6,(5,2,.7),rubber,(0,0,i*72))
    cord([(21,3,7),(32,6,1),(34,13,1),(24,18,1),(15,17,1),(10,15,1)],.84,c)
def guard():
    for i,(x,a) in enumerate(((-2,7),(16,-8))):
        block((x,-2,4+i*4),(17,35,4.7),black,(0,0,a),1.62)
        block((x,-2,7+i*4),(15,32,3.9),blue,(0,0,a),1.4)
        for j in range(2):
            block((x-.4,-8+11*j,9.3+i*4),(15,4.6,1.1),yellow,(0,0,(1-2*i)*24))
        for y in (-14,10):
            block((x+1.2,y,9.25+i*4),(11,.68,.7),rubber,(0,0,a))
            tube((x,y,7+i*4),(x,y,9.9+i*4),1.5,1.3,steel,6)
    tube((24,-14,2),(28,8,2.4),1.7,1.7,steel,6)
def arthropod(brood=False):
    p=V((4,0,6))
    pluck(p,(12,10,6),black,rubber,rust if brood else gun,2)
    for i in range(5 if brood else 7):
        a=(1.25 if brood else .9)*i
        d=radial(a)
        b=p+d*9
        f=p+d*U(14,18)+Z*U(1,6)
        k=V((f.x+cos(a+.41)*U(4,12),f.y+sin(a+.41)*7,1.7))
        tube(b,f,2.9,2.1,rust if brood else steel,6)
        tube(b,(b+f)*.51,3.1,2.5,red if brood else yellow,6)
        tube(f,k,2.1,.95,red if brood else black,5)
        pluck(f,(2.8,2.8,2.9),black,gun,rust if brood else yellow)
    if brood:
        shard((8,-7,9),(19,4,-5),6,3.5,red,bone,.53)
        shard((12,0,7),(16,-5,-6),3,2.4,rust,bone)
    else:
        block((6,1,11),(13,9,7),yellow,(2,12,17),1.6)
        for j in range(3):block((-4,4-j*2.41,11),(2.1,1.1,3.4),gun,(0,-9,23))
        block((6,1,14.7),(8.5,4,.9),black,(2,12,17))
        for j in range(3):block((3.5+j*2.2,.3+.66*j,15.6-j*.4),(1.1,2.5,.8),rust,(2,12,17))
def medic():
    for x,q in [(3,-1),(17,1)]:
        v=V((q*3,12,1));p=V((x,-2,7))
        tube(p-v,p+v,5,5.3,cold,10)
        tube(p-v*.75,p+v*.67,5.4,5.4,bone,10)
        for j in (-1,1):tube(p+j*v,p+j*v*1.16,4.7,3.4,gun,8)
    for x in (3,17):
        for y in (-8,5):block((x,y,12.24),(5,.87,.5),rubber,(0,0,0))
        tube((x,-14,7),(x,-17,7),2.3,2.3,rust,7)
    for d in ((3,9,1.2),(9,3,1.25)):block((3,-1,12.8),d,'288c71',(0,0,14))
    cord([(6,11,6),(8,18,6),(17,17,3),(21,10,6)],.83,black)
for k,fn in [('Scout',crt),('Guard',guard),('Spider',arthropod),('Spire',optic),('Ray',ray),('Mill',reel),('Heavy',saw),('Medic',medic),('Brood',lambda:arthropod(True))]:
    source=clip('Mill' if k=='Heavy' else k)
    electronics();fn()
    # Weld a few scratches and chipped paint into upward-facing panels.
    for tri,col in list(faces):
        a,b,c=tri
        normal=(b-a).cross(c-a)
        if normal.z<22 or (min(a.z,b.z,c.z)<3):continue
        n=normal.normalized()
        for _ in range(min(6,1+int(normal.z/77))):
            f=U(.08,.82);v=U(.07,.91-f)
            p=a+(b-a)*f+(c-a)*v+n*.105
            d=(c-a).normalized()*U(.55,2.35)
            w=n.cross(d).normalized()*U(.12,.48)
            polygon([p,p+d,p+d*.54+w],black)
            polygon([p+d*.54+w,p+d,p+d*.84+w*1.32],edge)
    finish('Waste'+k,True,True,source)
block((0,0,0),(13,6,3),gun,(15,0,-8),1.1)
block((1,1,1),(10,5,2),rust,(17,20,13))
tube((-4,2,1),(-6,2,4),1,1,edge,6)
finish('Chip',True)
# Solid, irregular ink shapes. Local Z always points out of the impact face.
soot='26212e';umber='532d30';seam='ab3821'
hot=rgb('ff7617',.26);gold=rgb('ffb419',.38);white=rgb('fff0a1',.85)
fire=rgb('f3380b',.12)
jade=rgb('9fdd1e',.19);sap='395820';sour=rgb('ffff61',.55)
frost='216cad';snow=rgb('cdffff',.48);ice=rgb('4fdbff',.29)
def lightning(path,r,c,core):
    for j,(a,b) in enumerate(zip(path,path[1:])):
        w=r*(1-j*.14)
        tube(a,b,w,w*.7,c,4)
        tube(a+Z*.32,b+Z*.32,w*.52,w*.32,core,3)
for j in range(12):
    a=j*tau/12+U(-.13,.13);d=radial(a)
    l=U(17,36);h=U(16,46)
    p=d*U(11,19)+Z*U(7,20)
    R=U(8,15)
    pluck(p,(R,R,R*1.09),umber,fire,hot)
    v=d*l+Z*h
    shard(-d*4+Z*5,v,U(7,13),U(6,9),fire,hot)
    shard(Z*4,v*.83,7,6,hot,white)
pluck((0,0,13),(21,21,22),hot,gold,white,2)
for i in range(6):
    d=radial(i*tau/6)
    shard(d*9,d*18+Z*U(21,50),6,7,gold,white)
finish('Ignition')
# Fragmented shell of the pop, stretching horizontally out of the blast.
for i in range(21):
    a=tau*i/21+U(-.1,.1)
    d=radial(a)
    s=d*U(10,17)+Z*U(0,6)
    path=d*U(18,39)+Z*U(2,26)
    shard(s,path,U(1.4,5.9),2.4,hot if i%3 else umber,white,.18)
    if i%3==0:
        shard(s+path*.7+Z*2,path*.5,1.12,.65,white,gold,.52)
finish('Splinter')
for i in range(9):
    v=radial(i*2.4)
    p=v*(7 if i>5 else U(10,25))+Z*(28 if i>5 else U(3,14))
    r=U(10,20)
    pluck(p,(r,r*.9,r*1.041),soot,'534449','937364',2)
    if i<5:
        shard(p-v*6,v*27+Z*U(6,19),4,3,'423238','ad6b42')
finish('Soot')
# Low flyaway dust, with negative space between each plume.
for i in range(7):
    n=radial(2.39996*i)
    side=V((n.y,-n.x,0))
    start=n*U(15,26)
    pluck(start+Z*4,(9,8,7),'60464a','937364','c09472')
    shard(start,n*U(18,28)+Z*U(1,5),U(3.5,7.4),1.15,'99694d','d2a57e')
    shard(start+side*6,n*U(12,22)+Z*6,2,1,'ae815f','ddb786')
finish('Grit')
# Directional metal spray, aimed down its local Z.
for i in range(22):
    normal=radial(i*2.39996)
    d=(normal*U(8,41)+Z*U(53,106))
    slot=U(.015,.34)
    shard(d*slot,d*U(.24,.73),U(.59,2.08),.56,gold if i%3 else fire,white,.13)
    if i%5==0:shard(d*.85,d*.08,1.17,.73,white)
finish('Sparks')
# Molten wake behind a pellet or a launched fireball. Length one metre.
for j in range(7):
    d=radial(j*tau/7)
    shard(d*6,Z*U(51,98)+d*U(4,13),U(3,7),3,fire if j%3 else hot,gold,.19)
shard((0,0,0),(0,0,82),9,8,gold,white,.11)
finish('Exhaust')
for i in range(7):
    d=radial(i*tau/7)
    v=V((d.y,-d.x,0))
    a=d*4+Z*6;b=d*17+Z*U(3,11)+v*6;c=d*23+Z*U(16,28)-v*5
    e=d*U(37,51)+Z*U(4,21)+v*5
    lightning([a,b,c,e],2.1,frost,snow)
    shard(c,e-c+v*12-Z*5,1.22,.85,ice,snow,.16)
    shard(c+(e-c)*.53,V((d.x,d.y,1))*11,.78,.6,snow)
finish('Fault')
for i in range(9):
    a=i*tau/9+U(-.12,.12);d=radial(a)
    v=V((d.y,-d.x,0));p=d*U(7,17)
    dir=d*U(10,31)+Z*U(11,49)
    shard(p,dir,U(3.6,8.8),U(4.1,7.5),frost,ice,.36)
    shard(p+d*4+Z*3,dir*.72+v*3,2.7,1.1,ice,snow,.27)
    lightning([d*12+Z*.4,d*23-v*8+Z*.5,d*U(36,50)+Z*.6],1.2,ice,snow)
    shard(p+Z*22+d*13,Z*U(3,13)+v*4,1.7,1.,ice,snow)
finish('Rime')
# Each acid tendril bows in an arc, then breaks up into drops.
for i in range(7):
    d=radial(i*tau/7+U(-.25,.25))
    height=U(14,39);length=U(25,48)
    curve=[d*(2+length*t)+Z*(height*(4*t-3.5*t*t)+1) for t in (0,.12,.27,.43,.59,.76,.95)]
    for j in range(4):
        tube(curve[j],curve[j+1],6.6-j*1.25,5.5-j*1.23,jade,5)
    for j in (4,5,6):
        r=6-j*.6
        pluck(curve[j],(r,r,r*1.33),sap,jade,sour)
    shard(d*11+Z*3,d*28+Z*U(2,10),3,2,jade,sour)
finish('AcidJet')
for i in range(24):
    v=radial(tau*i/24);w=radial(tau*(i+1)/24)
    R=48+2*cos(i*2.61);S=48+2*cos((i+1)*2.61)
    polygon([Z*.5,v*R,w*S],sap if i%3 else '568428')
    polygon([v*R-Z*.49,w*S-Z*.49,w*S,v*R],jade)
    p=v*U(7,38)
    r=U(1,5)
    pluck(p+Z*.67,(r*1.29,r,r*.41),sap,'92bc2b',jade)
    shard(p+Z*1.27,radial(tau*i/24+.927)*U(6,14),1.2,.68,jade,sour)
finish('Slick')
# Saw blade streaks curve in tangents to the disc.
for j in range(4):
    offset=j*tau/4
    for i in range(6):
        a=i*.17+offset; q=radial(a);r=radial(a+.17)
        h=Z*(j%2*1.5)
        polygon([q*(48-i*.55)+h,q*50+h,r*50+h,r*(47.5-i*.55)+h],gold if i>3 else fire)
        if i==5:shard(q*47+h,(r-q)*103,1.4,.9,white)
finish('SawWake')
# Coiled throwing cable and the hot inner line of a sniper shot.
for j in range(2):
    path=[radial(i*.83+j*pi)*2+Z*(i*5) for i in range(21)]
    cord(path,1.22,edge if j else gun,4)
for i in range(4):tube(Z*(i*25),Z*(i*25+3),3.66,3.66,gold,6)
finish('Cable')
for i in range(5):
    d=radial(i*tau/5)
    shard(Z*U(0,6)+d*3,Z*U(79,96)+d*U(3.1,6.6),2,.62,rgb('ff351f',.55),white,.19)
tube((0,0,0),(0,0,100),1.14,.71,rgb('ffbaa0',.68),6)
finish('Lance')
# Broadside attacks. Forward UE X is local Blender Y.
for i in range(17):
    y=-50+100*i/17
    z=17+U(1,12)
    p=V((0,y,0))
    d=p+V((-U(5,16),U(-2,2),z))
    v=V((0,6.2,0))
    polygon([p,d,d+v,p+v],frost if i%3 else '135288')
    polygon([d,d+v,d+v+V((-6,1,-6)),d+V((-6,0,-6))],ice)
    pluck(d,(5.3,4.6,U(3,6)),'2986a1',ice,snow)
    if i%2:shard(d+Z*3,(-6,3,7),1.55,1,snow)
finish('Surf')
for i in range(13):
    y=-50+100*i/13
    p=V((0,y,0))
    d=p+V((-12,U(-3,3),U(-5,5)))
    polygon([p,d,p+V((0,7.7,0))],gold if i%2 else fire)
    shard(p+Z*1.1,d-p-V((12,1,0)),1.31,.86,hot,white)
tube((0,-50,0),(0,50,0),2.6,2.6,fire,5)
tube((0,-50,-1.57),(0,50,-1.57),1.42,1.42,white,4)
finish('Shear')
# Hazard marks are sparse inward brackets at the exact gameplay boundary.
for code,n,tone,coldmark in [('Teeth',10,fire,False),('Chill',6,ice,True),('Lock',4,fire,False),('Caustic',7,jade,False)]:
    for i in range(n):
        a=i*tau/n;d=radial(a);side=V((-d.y,d.x,0))
        width=7.5 if n>7 else 11.5
        for j in (-1,1):
            points=[d*40,d*46+side*width*j,d*48+side*width*j,d*44]
            polygon(points,tone)
            if coldmark:polygon([d*38,d*44+side*4*j,d*32+side*4*j],snow)
            elif code=='Lock':polygon([d*34,d*27+side*j*7,d*32+side*j*8],gold)
        tube(d*48-Z*.1,d*49.8+Z*.16,1.2,.73,snow if coldmark else gold,4)
    finish(code)
# Tiled oxidised rough metal, data channels R shade, G roughness, B metallic. No lights baked into the surface.
import zlib,struct
def png(name,pixels):
    pixels=np.uint8(np.rint(255*np.clip(pixels,0.,1.)))
    h,w,c=pixels.shape
    def part(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
    raw=b''.join(b'\0'+row.tobytes() for row in pixels)
    head=struct.pack('>IIBBBBB',w,h,8,2,0,0,0)
    (dest/(name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+part(b'IHDR',head)+part(b'IDAT',zlib.compress(raw,7))+part(b'IEND',b''))
n=512
randoms=np.random.default_rng(73074)
def noise(grid):
    q=randoms.standard_normal((grid,grid))
    v=np.arange(n)*(grid/n);i=v.astype(int);f=v-i;f=f*f*(3.-2.*f);j=(i+1)%grid
    a=q[:,i]*(1-f)+q[:,j]*f
    return a[i,:]*(1-f[:,None])+a[j,:]*f[:,None]
grain=noise(390)
oxide=noise(12)*.47+noise(38)*.4+noise(124)*.26+grain*.18
wear=np.clip((oxide-.59)*4,0.,1.)
cuts=np.zeros_like(grain)
for j in range(285):
    ux,uy=U(0,n),U(0,n);d=U(0,tau)
    for h in range(rng.randint(5,33)):cuts[round(uy+h*cos(d))%n,round(ux+h*sin(d))%n]=U(.26,.72)
rough=.63+.064*grain+.19*wear-.17*cuts
diffuse=.924+grain*.052-.39*wear+.09*oxide-.54*cuts
metal=.74-.36*wear+cuts*.23
png('T_X_Patina',np.stack([diffuse,rough,metal],-1))
height=oxide*.072+grain*.025-cuts*.37-wear*.14
dx,dy=[np.roll(height,1,k)-np.roll(height,-1,k) for k in (1,0)]
norm=np.stack([dx,dy,np.ones_like(dx)],-1)
norm/=np.linalg.norm(norm,axis=2)[:,:,None]
png('T_X_Chips_N',norm*.5+.5)
# Keep the saved Blender file portable.
for src,mode in [('T_X_Patina','Non-Color'),('T_X_Chips_N','Non-Color')]:
    tex=bpy.data.images.load(str(dest/(src+'.png')))
    tex.colorspace_settings.name=mode
    tex.filepath='//'+src+'.png'
    nt=paints[True].node_tree
    new=nt.nodes.new;join=nt.links.new
    s=next(q for q in nt.nodes if q.type=='BSDF_PRINCIPLED')
    t=new('ShaderNodeTexImage');t.image=tex
    if src.endswith('_N'):
        a=new('ShaderNodeNormalMap')
        join(t.outputs[0],a.inputs['Color']);join(a.outputs[0],s.inputs['Normal'])
    else:
        sep=new('ShaderNodeSeparateColor');join(t.outputs[0],sep.inputs[0])
        join(sep.outputs[1],s.inputs['Roughness'])
        vc=next(q for q in nt.nodes if q.type=='VERTEX_COLOR')
        mix=new('ShaderNodeMixRGB');mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1
        join(vc.outputs['Color'],mix.inputs[1]);join(sep.outputs[0],mix.inputs[2]);join(mix.outputs[0],s.inputs['Base Color'])
        k=new('ShaderNodeMath');k.operation='MULTIPLY'
        join(vc.outputs['Alpha'],k.inputs[0]);join(sep.outputs[2],k.inputs[1]);join(k.outputs[0],s.inputs['Metallic'])
bpy.ops.outliner.orphans_purge(do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Aftermath.blend'),compress=True,relative_remap=False)
(dest/'Baked.json').write_text(json.dumps(inventory,indent=1))
print('STORM baked',len(inventory),'meshes',sum(q['tris'] for q in inventory.values()),'tris, AO rays',sum(q['rays'] for q in inventory.values()))
