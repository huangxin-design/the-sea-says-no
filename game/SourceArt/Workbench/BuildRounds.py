"""Lathe the three moving rounds and the heavy's open gear. Pigment, edge value and heat are stored per corner."""
import bpy,bmesh,math,json
from mathutils import Vector as V
from pathlib import Path
S=Path.cwd()/'BakeReview';S.mkdir(exist_ok=True)
def export(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
    v=bpy.ops.export_scene.fbx(filepath=str(S/(o.name+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=o.name.startswith('SM_T_'),colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    assert 'FINISHED' in v

def log(*a): print('STORM',*a,flush=True)
from math import cos,sin,tau
bpy.ops.wm.read_factory_settings(use_empty=True)
registry={};verts=[];faces=[];col=[]
ink=(.024,.019,.022,0); flank=(.069,.061,.073,0);steel=(.315,.303,.30,0)
nickel=(.69,.57,.39,0);chrome=(.79,.75,.59,0)
rust=(.37,.089,.018,0);red=(.71,.066,.014,0);amber=(.98,.405,.012,.13)
lit=(1.,.306,.011,1.);hot=(1.,.728,.27,.93);copper=(.61,.244,.038,0)
teal=(.19,.83,1.,.87)
def shade(c,f):return tuple(min(1.,v*f) for v in c[:3])+(c[3],)
def vertex(a,r,z,x=0,y=0):
    verts.append((.01*(x+cos(a)*r),.01*(y+sin(a)*r),.01*z));return len(verts)-1
def face(ids,c):
    faces.append(ids);col.append(c)
def wheel(n,prof,offset=0,x=0,y=0,loop=False):
    # Profile runs up a lathed side. Hues belong to the band above each knot.
    rings=[]
    for r,z,c in prof:
        rings.append([vertex(tau*i/n+offset,r,z,x,y) for i in range(n)])
    for j in range(len(prof) if loop else len(prof)-1):
        a=rings[j]; b=rings[(j+1)%len(rings)]
        for i in range(n):
            k=(i+1)%n;paint=prof[j][2]
            if callable(paint):paint=paint(i)
            face([a[i],a[k],b[k],b[i]],shade(paint,(1.,.96,.79,.89,.97)[i%5]))
    if not loop:
        face(rings[0][::-1],prof[0][2])
        face(rings[-1],prof[-1][2])
def plate(poly,z0,z1,sides,top):
    a=[vertex(q,r,z0) for q,r in poly];b=[vertex(q,r,z1) for q,r in poly]
    face(a[::-1],top);face(b,top)
    for i in range(len(a)):
        k=(i+1)%len(a);face([a[i],a[k],b[k],b[i]],sides[i%len(sides)])
def finish(key):
    name='SM_R_'+key;m=bpy.data.meshes.new(name)
    m.from_pydata(verts,[],faces);m.update()
    assert len(m.polygons)==len(col)
    layers=m.color_attributes.new(name='Alloy',type='FLOAT_COLOR',domain='CORNER')
    m.color_attributes.active_color=layers
    uv=m.uv_layers.new(name='UVMap')
    for f in m.polygons:
        n=f.normal
        proj=max(range(3),key=lambda i:abs(n[i]))
        for il,li in enumerate(f.loop_indices):
            v=m.vertices[m.loops[li].vertex_index].co
            uv.data[li].uv=(.5+.92*v[(proj+1)%3],.5+.92*v[(proj+2)%3])
            layers.data[li].color=col[f.index][il] if isinstance(col[f.index],list) else col[f.index]
    b=bmesh.new();b.from_mesh(m);bmesh.ops.recalc_face_normals(b,faces=list(b.faces))
    assert all(e.is_manifold for e in b.edges)
    bmesh.ops.triangulate(b,faces=list(b.faces),quad_method='SHORT_EDGE',ngon_method='BEAUTY')
    b.to_mesh(m);b.free()
    assert not m.validate(verbose=True,clean_customdata=False)
    m.update()
    m.color_attributes.active_color=m.color_attributes['Alloy']
    assert all(p.area>1.e-9 for p in m.polygons)
    obj=bpy.data.objects.new(name,m);bpy.context.scene.collection.objects.link(obj)
    obj.data.materials.append(bpy.data.materials.get("M_R_Alloy") or bpy.data.materials.new("M_R_Alloy"))
    bpy.context.view_layer.update();export(obj)
    registry[name]=dict(tris=len(m.polygons),cm=[round(q*100,3) for q in obj.dimensions],corners=len(m.loops),burn=sum(d.color[3]>.75 for d in m.color_attributes['Alloy'].data))
    log(name,registry[name])
    verts.clear();faces.clear();col.clear()
# Hollow chipped rim, alternating paint on fourteen teeth, seven pitched ribs.
teeth=14; pitch=tau/teeth
angles=[(i+t)*pitch for i in range(teeth) for t in (.0,.18,.51,.81)]
radii=[r for i in range(teeth) for r in (40,50,50,40)]
profiles=[(lambda r:30,-2.65),(lambda r:32,-3.8),(lambda r:37,-3.8),(lambda r:r-1,-3.34),(lambda r:r,-1.8),
          (lambda r:r,1.8),(lambda r:r-1,3.34),(lambda r:37,3.8),(lambda r:32,3.8),(lambda r:30,2.65)]
bands=[[vertex(a,f(r),z) for a,r in zip(angles,radii)] for f,z in profiles]
for j,ring in enumerate(bands):
    adj=bands[(j+1)%len(bands)]
    for i in range(len(ring)):
        k=(i+1)%len(ring)
        stripe=(amber if i//4%3 else red) if i%4!=3 else ink
        edge=nickel if (i%4)==2 else chrome if i%4==1 else steel if i%4==0 else ink
        pigment=[flank,stripe,steel,edge,flank,edge,steel,stripe,flank,ink][j]
        face([ring[i],ring[k],adj[k],adj[i]],shade(pigment,.79+.21*abs(math.sin(i*.67))))
for i in range(7):
    a=i*2*pitch
    plate([(a-.23,12),(a-.062,31),(a+.227,31),(a+.221,12)],-2.6,2.6,[ink,steel,ink,flank],rust)
    plate([(a-.11,14),(a+.016,29),(a+.16,29),(a+.12,14)],-2.88,2.88,[flank],amber if i%3 else lit)
    x,y=cos(a+.155)*34.5,sin(a+.155)*34.5
    wheel(6,[(1.85,-4.16,nickel),(2.2,-3.6,ink),(2.2,3.6,chrome),(1.85,4.16,steel)],a,x,y)
wheel(28,[(11,-4.41,ink),(13,-4.2,lit),(15,-3.68,steel),(16,-2.61,ink),(16,2.61,steel),
          (15,3.68,lit),(13,4.2,ink),(11,4.41,flank)])
wheel(8,[(7,-5.,hot),(9,-4.65,rust),(9,4.65,copper),(7,5.,lit)])
finish("SawDisc")
# Local +Z is forward. The primer at the rear remains a short point of light in ADS.
wheel(12,[(1.29,-7.2,hot),(1.84,-6.7,ink),(1.84,-5.8,lit),(1.81,-4.6,copper),(1.77,.9,nickel),(1.72,2.5,copper),(1.04,5.41,chrome),(.27,7.2,hot)])
wheel(10,[(.96,-7.4,lit),(1.03,-7.15,rust)])
finish("Slug")
wheel(8,[(.8,-1.94,hot),(1.63,-1.19,copper),(1.91,-.51,amber),(1.91,.53,ink),(1.59,1.19,nickel),(.69,1.91,steel)])
finish("Buck")
wheel(10,[(1.83,-17.99,teal),(2.16,-17.27,ink),(2.16,-15.89,hot),(1.79,-14.63,flank),(1.79,-3,copper),(2.58,-2,ink),(2.58,.75,nickel),(2.46,1.82,steel),(.22,18.7,chrome)])
for j in range(4):
    a=j*tau/4
    plate([(a-.19,1.58),(a-.047,4.65),(a+.047,4.65),(a+.19,1.58)],-16.,-10.36,[nickel,amber,steel,ink],amber)
finish("Dart")
# An irregular ball of burning circuit scrap. The moving core has a crust and a trailing corona.
import random
rng=random.Random(701)
def v3(pos):
    verts.append(tuple(q*.01 for q in pos));return len(verts)-1
import mathutils.noise as noise
bm=bmesh.new();bmesh.ops.create_icosphere(bm,subdivisions=4,radius=1.)
bm.verts.ensure_lookup_table();bm.verts.index_update()
rgb=[];heat=[]
for pt in bm.verts:
    n=pt.co.normalized();u=n*2.4+V((1.4,3.73,.41))
    f=noise.noise(u,noise_basis='PERLIN_NEW')
    b=noise.noise(u*2.63,noise_basis='PERLIN_NEW')
    v=min(1.,max(0.,.42+1.55*f+.67*b))
    heat.append(v)
    r=44+4.2*f+3.7*b+2.4*(1.-v)
    v3(n*r)
    if v<.17: rgb.append((.035+.16*v,.017,.026,0.))
    elif v<.32:rgb.append((.43,.031,.003,.21))
    elif v<.57:rgb.append((.99,.082,.001,.59))
    elif v<.75:rgb.append((1.,.282,.018,.95))
    else:rgb.append((1.,.76,.156,1.))
for poly in bm.faces:
    ids=[v.index for v in poly.verts]
    f=rng.uniform(.85,1.04)
    face(ids,[shade(rgb[i],f) for i in ids])
    if sum(heat[i] for i in ids)<.35 and rng.random()<.32:
        ps=[V(verts[i])*100 for i in ids]
        top=[v3(p*rng.uniform(1.06,1.149)) for p in ps]
        bot=[v3(p*.968) for p in ps]
        face(top,flank if rng.random()<.47 else (.139,.033,.014,0.))
        face(bot[::-1],ink)
        for j in range(3):
            k=(j+1)%3
            face([bot[j],bot[k],top[k],top[j]],(.79,.072,.002,.43) if j==0 else rust)
bm.free()
for q in range(11):
    angle=tau*(q+.136)/11
    z=-rng.uniform(76.,171.)
    spread=rng.uniform(8.,20.)
    rings=[]
    for i,(dist,w,h) in enumerate([(32.,.63,18.),(42.,1.,-6.),(51.,.56,z*.32),(53.,.19,z*.78),(55.,.048,z)]):
        turn=angle+i*.141
        rings.append([vertex(tau*j/5,w*spread,h,dist*cos(turn),dist*sin(turn)) for j in range(5)])
    face(rings[0],amber);face(rings[-1][::-1],lit)
    for i in range(4):
        for j in range(5):
            k=(j+1)%5
            face([rings[i][j],rings[i+1][j],rings[i+1][k],rings[i][k]],shade([lit,(1,.202,.005,.88),(.95,.064,.004,.67),(.44,.022,.005,.35)][i],rng.uniform(.69,1.14)))
finish("Slag")
assert sum(v['tris'] for v in registry.values())<5750
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(S/'Rounds.blend'),compress=True)
(S/'Rounds.json').write_text(json.dumps(registry,indent=2))
