"""Dock 07 R4. Paint and bake single-sided discharge meshes and spent cases.
Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python ForgeDischarge.py -- output
Coordinates are authored in cm. Forward is +Z. Shell pivots are at half length.
"""
from pathlib import Path
from math import cos,sin,sqrt,pi,tau
import sys,json,random
import bpy
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
dest=Path(args[0]) if args else Path(__file__).resolve().parents[2]/'Saved/Rebuilt/Discharge'
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
U=random.Random(907041).uniform
Z=V((0,0,1))
O=V((0,0,0))
faces=[]
inventory={}

def radial(a):
    return V((cos(a),sin(a),0))

def basis(d):
    w=d.normalized()
    u=w.orthogonal().normalized()
    return u,w.cross(u)

def ink(hexcode,gain=0):
    def srgb(c):
        return ((c+.055)/1.055)**2.4 if c>.04045 else c/12.92
    return tuple(srgb(int(hexcode[j:j+2],16)/255) for j in (0,2,4))+(gain,)

def shade(c,f):
    return tuple(min(1.,max(0.,x*f)) for x in c[:3])+(c[3],)

def ring(p,r,sides):
    return [p+s*r for s in sides]

def band(a,b,paint,s0=0,s1=1):
    # Collapse a zero-radius ring to an actual tip. Keep both end seams closed.
    n=len(a)
    for i in range(n):
        j=(i+1)%n
        u=.01+.98*i/n
        v=.01+.98*(i+1)/n
        color=paint[i%len(paint)]
        if a[i]!=a[j]:
            faces.append(((a[i],a[j],b[j]),color,((u,s0),(v,s0),(v,s1))))
        if b[i]!=b[j]:
            faces.append(((a[i],b[j],b[i]),color,((u,s0),(v,s1),(u,s1))))

def stroke(path,radii,palette,twist=0,flat=1.):
    # Parallel sections keep the corners of a bolt sharp at every bend.
    u,v=basis(path[-1]-path[0])
    n=len(palette)
    sides=[cos(twist+i*tau/n)*u+sin(twist+i*tau/n)*v*flat for i in range(n)]
    prev=ring(path[0],0,sides)
    for i in range(1,len(path)):
        nxt=ring(path[i],radii[i],sides)
        band(prev,nxt,palette)
        prev=nxt

def spear(start,end,r,colors,f=.36,skew=None,flat=.82):
    p=start.lerp(end,f)
    if skew is not None:p+=skew
    stroke([start,p,end],[0,r,0],colors,U(0,tau),flat)

def drop(mid,d,r,colors):
    # Asymmetric teardrops have a convex head and a thin trailing neck.
    stroke([mid-d*1.2,mid-d*.15,mid+d*.42,mid+d*.86],
           [0,r*.77,r,0],colors,U(0,tau))

def material(name,lit):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    graph=mat.node_tree
    graph.nodes.clear()
    node=graph.nodes.new
    link=graph.links.new
    out=node('ShaderNodeOutputMaterial')
    attr=node('ShaderNodeVertexColor')
    attr.layer_name='Paint'
    if lit:
        shader=node('ShaderNodeBsdfPrincipled')
        link(attr.outputs['Color'],shader.inputs['Base Color'])
        shader.inputs['Roughness'].default_value=.49
        link(attr.outputs['Alpha'],shader.inputs['Metallic'])
    else:
        shader=node('ShaderNodeEmission')
        gain=node('ShaderNodeMath')
        gain.operation='MULTIPLY_ADD'
        link(attr.outputs['Alpha'],gain.inputs[0])
        gain.inputs[1].default_value=5.2
        gain.inputs[2].default_value=.82
        link(gain.outputs[0],shader.inputs['Strength'])
        link(attr.outputs['Color'],shader.inputs['Color'])
    link(shader.outputs[0],out.inputs['Surface'])
    return mat

paints={False:material('M_X_Ink',False),True:material('M_X_Cinder',True)}

def finish(key,lit=False):
    code='SM_V_'+key
    lookup={}
    tris=[]
    for pts,c,uv in faces:
        tri=tuple(lookup.setdefault(tuple(round(z/100,7) for z in p),len(lookup)) for p in pts)
        assert len(set(tri))==3, (code,tri)
        tris.append(tri)
    assert len(tris)==len(set(tuple(sorted(t)) for t in tris))
    verts=list(lookup)
    mesh=bpy.data.meshes.new(code)
    mesh.from_pydata(verts,[],tris)
    mesh.update()
    assert not mesh.validate() and len(mesh.polygons)==len(tris)
    trim=mesh.uv_layers.new(name='Trim')
    paint=mesh.color_attributes.new(name='Paint',type='FLOAT_COLOR',domain='CORNER')
    rays=0
    if lit:
        ao=BVHTree.FromPolygons(verts,tris,all_triangles=True)
    for face,(_,color,uvs) in zip(mesh.polygons,faces):
        assert face.area>1.e-10 and face.normal.length>.99
        if lit:
            # Sample on the shell scale. A large bias would jump through thin lips.
            w=face.normal
            u,v=basis(w)
            start=face.center+w*.000015
            dark=0
            for j in range(16):
                z=(j+.5)/16
                t=j*2.399963
                vec=(cos(t)*u+sin(t)*v)*sqrt(1-z)+w*sqrt(z)
                d=ao.ray_cast(start,vec,.008)[3]
                if d is not None:dark+=1-d/.008
                rays+=1
            color=shade(color,max(.22,1-dark*.053))
        for loop,uv in zip(face.loop_indices,uvs):
            trim.data[loop].uv=uv
            paint.data[loop].color=color
    obj=bpy.data.objects.new(code,mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(paints[lit])
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    assert 'FINISHED' in bpy.ops.export_scene.fbx(filepath=str(dest/(code+'.fbx')),check_existing=False,
        use_selection=True,object_types={'MESH'},global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=True,colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,
        add_leaf_bones=False)
    lo=[min(v) for v in zip(*verts)]
    hi=[max(v) for v in zip(*verts)]
    inventory[code]=dict(tris=len(tris),min_m=lo,max_m=hi,paint=paints[lit].name,rays=rays,fragment='')
    j=len(inventory)-1
    obj.location=(1.3*(j%4),0,-1.4*(j//4))
    faces.clear()

# Linear hard edges and cool dark undersides preserve saturation around white-hot tips.
soot=ink('301e28')
char=ink('6c2825')
copper=ink('d64923',.03)
red=ink('ff5218',.13)
gold=ink('ff9b27',.28)
hot=ink('ffd664',.51)
white=ink('fff4bb',.82)
blue=ink('186af2',.31)
cyan=ink('26d9ff',.47)
ice=ink('c2fcff',.81)
black=ink('252031')
sludge=ink('2d4727')
green=ink('629f22',.08)
acid=ink('a7ec1d',.18)
lime=ink('deff52',.4)
sour=ink('f9ffc4',.62)

def discharge(name,radius,length):
    # Give the caller the same 100 cm reference along the firing axis for every emitter.
    maxr=max(sqrt(p.x*p.x+p.y*p.y) for pts,_,_ in faces for p in pts)
    high=max(p.z for pts,_,_ in faces for p in pts)
    low=min(p.z for pts,_,_ in faces for p in pts)
    assert low>=-.0001,(name,low)
    for i,(pts,c,uv) in enumerate(faces):
        pts=tuple(V((p.x*radius/maxr,p.y*radius/maxr,p.z*length/high)) for p in pts)
        faces[i]=(pts,c,uv)
    finish(name)

def muzzle():
    # Three exhaust ports kick sideways. The core narrows behind the shock diamond.
    stroke([O,Z*7,Z*21,Z*29,Z*51,Z*100],[0,4.1,8.5,5.3,3.7,0],
           [hot,white,gold,white,hot,white],.43)
    for i in range(3):
        a=i*tau/3+.32
        d=radial(a)
        side=radial(a+pi/2)
        stroke([Z*2,Z*9+d*12,Z*10+d*16,Z*19+d*24+side*2],
               [0,4.4,2.8,0],[red,hot,white,gold,copper],a)
        spear(Z*11+d*6,Z*31+d*21-side*4,1.95,[gold,red,hot,red],.44)
    for i in range(6):
        d=radial(i*tau/6)
        z=U(47,76)
        spear(Z*11+d*4,Z*z+d*U(8,18),U(1.6,2.9),[red,gold,hot,copper],.37,d*5)
    for i in range(14):
        d=radial(U(0,tau))
        b=d*U(13,22)+Z*U(23,75)
        spear(b,b+d*U(2,4)+Z*U(4,15),U(.53,1.29),[gold,hot,red],.22)
    discharge('Blaze',22,100)

def bolt(pts,width,large=False):
    # A hard-colour spine alternates with smaller forked barbs.
    n=len(pts)-1
    taper=[0]+[width*(1.-.64*(i/n)**2) for i in range(1,n)]+[0]
    stroke(pts,taper,[cyan,ice,blue,ice,cyan,ice] if large else [cyan,ice,blue],U(0,tau))
    if large:
        for i in range(2,n,3):
            u,v=basis(pts[i+1]-pts[i-1])
            spear(pts[i-1],pts[i+1],.35*width,[blue,ice,cyan],.52,u*width*1.15+v*width*.54)

def leader():
    pts=[V(q) for q in [(0,0,0),(-1,1,6),(-3.8,1.2,13),(2.7,-3.1,16),(3,3.5,24),
                         (7.3,1.3,28),(-3.9,4.5,34),(-2.4,-3.7,43),(-6.3,-3.3,49),
                         (5.2,-1.2,56),(2.3,-5,61),(6,1.7,69),(1.4,4.4,71),(-1.7,-1.5,79),
                         (-6.,.9,83),(2.9,1.4,88),(-1.6,-1.4,92),(.8,.7,97),(0,0,100)]]
    bolt(pts,1.68,True)
    for i in (2,4,5,8,9,10,12,14,15):
        p=pts[i]
        a=radial(i*2.15)
        b=radial(i*2.15+pi/2)
        root=p+a*4+Z*3
        elbow=root-b*3.5+Z*.6
        fork=elbow+a*5+Z*5
        bolt([p,root,elbow,fork,fork-b*3+a*1.3+Z*2],.79)
        if i%2==0:
            bolt([elbow,elbow+b*1.2-Z*1.4,elbow+b*3+a*4-Z*3.6],.54)
    discharge('Leader',14,100)

def torch():
    # White ignition throat and a ragged streamer. Broken tongues drift off the outer sheet.
    stroke([O,Z*5,Z*16+radial(.6),Z*26-radial(.8)*2,Z*43+radial(1)*3,Z*66],
           [0,3.9,6.3,6.3,3.7,0],[hot,white,white,hot,white,gold],1.1)
    for i in range(6):
        a=i*tau/6
        d=radial(a)
        s=radial(a+pi/2)
        end=[97,62,85,69,92,66][i]
        curve=[Z*12+d*1.5,Z*23+d*4,Z*32+d*7+s*3,Z*43+d*9-s*1.8,
               Z*(end*.84)+d*U(6,12)-s*6,Z*end+d*U(3,12)+s*5]
        stroke(curve,[0,2.1,4.6,5.3,3.7,0],[gold,hot,red,gold,copper],a,.75)
        t=U(28,47)
        p=Z*t+d*7.5
        stroke([p,p+Z*7+s*3+d*4,p+Z*12-s+d*9,p+Z*27-s*4+d*11,p+Z*U(31,40)+s*3+d*7],
               [0,3.9,3.67,2.61,0],[copper,red,gold,red],a)
    for i in range(11):
        d=radial(i*2.39)
        p=d*U(11,21)+Z*U(51,81)
        spear(p,p+Z*U(7,17)+d*U(1,3),U(1.,2.65),[red,gold,copper],.35,radial(i)*3)
    discharge('Torch',19,100)

def spit():
    # A viscous neck separates into pearls. Highlights follow the head of each bead.
    stroke([O,Z*7,Z*14,Z*22+radial(.4)*3,Z*34+radial(1.6)*4,Z*45],
           [0,3.5,5.1,2.2,3.4,0],[sludge,acid,green,lime,acid],.51)
    for i in range(3):
        d=radial(i*2.094+.2)
        q=d*(2+i*.7)+Z*(49+i*21.5)
        a=d*.9+Z*(5.7+i*1.64)
        r=4.7+i*.1
        stroke([q-a*1.32,q-a*.38,q+a*.28,q+a*.65,q+a*.83],
               [0,r*.68,r,r*.78,0],[green,acid,lime,sour,lime,acid,lime],.83*i)
    for i in range(15):
        d=radial(i*2.39)
        p=d*U(4.5,13)+Z*U(16,89)
        drop(p,d*.91+Z*U(1.6,4.6),U(.89,2.16),[green,acid,sour,lime,acid])
    discharge('Spit',12,100)

muzzle()
leader()
torch()
spit()

def shards():
    # A glancing hit throws metal mostly to one side, with a smaller back-spall.
    for i in range(9):
        a=i*2.4
        d=radial(a)
        p=d*U(3,11)+Z*U(3,9)
        spear(O,p,min(p.z*.46,U(1.6,4.2)),[hot,white,gold,copper],.52)
    for i in range(13):
        a=U(-.79,1.21)+(pi if i<4 else 0)
        d=radial(a)
        s=radial(a+pi/2)
        h=U(12,42)
        p=d*U(7,15)+Z*4
        q=d*U(27,49)+Z*h
        spear(p,q,U(.68,1.66),[red,hot,white,gold],.82,s*U(.5,2.1))
        spear(q,q+d*U(2,5)+Z*U(2,7),U(.33,.99),[hot,white,copper],.18)
    for i in range(12):
        d=radial(i*2.4)
        p=Z*U(3,36)+d*U(8,27)
        spear(p,p+Z*U(4,9)+d*U(4,12),U(1.4,3.66),
              [black,char,ink('e8b886'),gold,black],.58,radial(i)*3,.58)
    discharge('Shards',45,50)

def fork():
    # Asymmetric surface tracks. The spikes are separate from the long arcs.
    for i in range(5):
        a=[.46,1.51,2.14,3.65,5.06][i]
        d=radial(a)
        s=radial(a+pi/2)
        k=[1.,.61,.93,.79,.94][i]
        def pt(x,y,z):
            return d*x*k+s*y*k+Z*z
        pts=[O,pt(4,-2,3.7),pt(12,1,2.2),pt(13,6,4.35),pt(24,5.4,6.6),
             pt(21,1.5,8.2),pt(29,-2,6.6),pt(34,1.5,9),pt(45,-1.2,6.3)]
        bolt(pts,1.71*k,True)
        bolt([pts[2],pt(9,-6,4),pt(16,-7,6),pt(19,-14,4),pt(22,-16,6.6)],1.04*k)
        bolt([pts[4],pt(28,10,8),pt(30,9,7.7),pt(39,16,9.3)],.87*k)
        spear(pts[0],pt(12,3,17),1.9,[blue,cyan,ice],.22)
    discharge('Fork',45,18)

def crown():
    for i in range(7):
        a=i*tau/7
        d=radial(a)
        s=radial(a+pi/2)
        h=[64,51,89,53,71,35,41][i]
        r=U(12,20)
        path=[d*U(.1,2),d*(.66*r)+Z*(h*.21),d*r+Z*(h*.45)+s*3,
              d*(.7*r)+Z*(h*.73)-s*3,d*(.53*r)+Z*h+s*5]
        stroke(path,[0,8.8,7.76,3.33,0],[red,char,copper,gold,hot],a)
        spear(path[0],path[2]+Z*U(0,15),5.6,[white,hot,gold,gold],.32,s*2)
    spear(O,Z*53,10,[white,hot,gold,white,hot],.45,radial(1)*4)
    for i in range(21):
        p=radial(2.39*i)*U(10,25)+Z*U(15,80)
        spear(p,p+radial(i)*5+Z*U(3,11),U(1.5,4.12),
              [soot,black,red,gold] if i%2 else [copper,gold,red],.46)
    discharge('Crown',26,90)

def pits():
    # Blackened cavities on the surface, raised viridian rims and flying globules.
    for i in range(7):
        a=i*2.4
        d=radial(a)
        r=U(5,10)
        p=Z*2.208+(d*U(6,18) if i else O)
        drop(p,Z*1.84,r,[sludge,sludge,green,acid,sludge,black])
        drop(p+Z*1.66,Z*.81,r*.64,[black,sludge,sludge,black,sludge])
    for i in range(9):
        d=radial(i*tau/9)
        h=U(9,35)
        p=d*U(11,30)+Z*h
        s=radial(i*tau/9+pi/2)
        stroke([d*7+Z*.41,d*11+Z*5,p-d*3-Z*3,p+d*3+Z*.45],
               [0,2.84,1.19,0],[green,acid,lime,acid],.54)
        drop(p+d*1.33+Z*1.72,Z*3.6+d*1.4,4.13,[green,acid,lime,sour,acid])
        drop(p+d*U(5,13)+Z*U(5,14)-s*2,Z*2.5+d*1.4,U(1.23,2.59),[lime,acid,green,sour])
    discharge('Pits',45,49)

shards()
fork()
crown()
pits()

# Contours start at the fired primer, go around the extractor, then back down the open mouth.
brass=ink('cc8b3f',.86)
glint=ink('ffdc8b',.77)
rim=ink('ebae59',.84)
shadow=ink('724228',.65)
iron=ink('ad9a7c',.77)
primer=ink('584435',.42)
wall=ink('452925',.31)
plastic=ink('c72e20',.05)
fold=ink('7c1d19',.02)
ridge=ink('fa5e31',.08)

def case(name,height,r,primer_r,profile,n):
    h=height/2
    contour=[(0,.065,black),(.046,.03,primer),(.088,.015,iron),(primer_r,.015,glint),
             (primer_r+.014,.024,shadow),(primer_r+.044,0,brass),(r*.946,0,glint),(r,.039,rim)]
    contour+=profile
    contour.append((0,.19,black))
    # Perimeter coordinates retain the same angular seam on each bevel.
    sides=[radial(i*tau/n) for i in range(n)]
    facets=[1.08,.91,.82,.77,.67,.85,1.,1.24,1.15,.89,.75,1.04]
    rings=[]
    for i,(radius,level,c) in enumerate(contour):
        row=ring(Z*(level-h),radius,sides)
        if name=='Hull' and level>height-.72:
            for j,p in enumerate(row):
                p.z-=.072*(j%2)
                p+=sides[j]*(.027 if j%2 else -.018)
        rings.append(row)
    for i,row in enumerate(rings[:-1]):
        c=contour[i][2]
        if c==plastic:cols=[shade(c,1.12 if j%2 else .73) for j in range(n)]
        else:cols=[shade(c,facets[j%12]) for j in range(n)]
        band(row,rings[i+1],cols,.02+.96*i/(len(rings)-1),.02+.96*(i+1)/(len(rings)-1))
    finish(name,True)

case('Brass',4.47,.48,.21,[
    (.48,.118,glint),(.414,.15,wall),(.414,.216,shadow),(.477,.312,rim),(.477,.38,brass),
    (.447,3.649,rim),(.43,3.72,glint),(.324,3.943,shadow),(.324,4.43,rim),
    (.321,4.47,glint),(.284,4.47,shadow),(.282,3.999,wall),(.407,3.649,black),
    (.414,.38,wall)],12)
case('Hull',6.75,1.124,.32,[
    (1.124,.125,rim),(1.057,.19,shadow),(1.016,.213,brass),(1.015,1.44,glint),
    (1.005,1.49,shadow),(.986,1.53,fold),(.986,1.61,plastic),(.991,5.74,ridge),
    (.986,5.8,fold),(.986,6.12,plastic),(.999,6.75,ridge),(.926,6.75,fold),
    (.903,5.99,wall),(.883,1.5,black),(.864,.55,wall)],16)
case('Cup',1.915,.498,.214,[
    (.498,.105,rim),(.44,.136,shadow),(.435,.191,wall),(.495,.285,glint),(.495,.33,brass),
    (.484,1.858,rim),(.482,1.915,glint),(.45,1.915,shadow),(.444,1.61,wall),
    (.427,.38,black)],12)

assert len(inventory)==11
(dest/'Baked.json').write_text(json.dumps(inventory,indent=1)+'\n',encoding='utf-8')
bpy.ops.outliner.orphans_purge(do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Discharge.blend'),compress=True,relative_remap=False)
print('Baked',len(inventory),sum(x['tris'] for x in inventory.values()),sum(x['rays'] for x in inventory.values()))
