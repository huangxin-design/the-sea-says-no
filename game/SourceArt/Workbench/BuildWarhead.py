"""Rocket visible along local +Z. Bake hot nozzle and paint IDs per corner."""
import bpy,bmesh,math,sys,json
from mathutils import Vector as V
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from coat import S,export,log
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
    name='SM_B_'+key;m=bpy.data.meshes.new(name)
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
wheel(18,[(1.6,-17,hot),(2.1,-16.9,lit),(2.52,-16,ink),(3.44,-16,flank),(3.54,-15.5,amber),(3.54,-14,ink),
          (3.31,-13.51,steel),(3.03,-13,flank),(3.04,-5,steel),(3.58,-4.5,ink),(3.58,-4.08,amber),(3.58,-3.57,ink),
          (3.58,-3.21,amber),(3.58,-2.18,ink),(3.58,-1.58,red),(4.21,-.69,red),(4.21,5.82,ink),
          (4.13,6.48,nickel),(3.93,7.24,amber),(3.65,7.58,ink),(3.4,7.87,red),(2.94,10.4,red),
          (1.24,15.071,ink),(1.07,15.611,steel),(.77,16.616,lit),(.3,17,hot)])
for i in range(4):
    a=i*tau/4+tau/8
    p=[(a-.087,2.89),(a-.031,5.481),(a+.039,5.481),(a+.087,2.89)]
    plate(p,-14.441,-6.71,[red,amber,red,steel],ink)
    plate(p,-10.34,-9.36,[nickel,hot,chrome,steel],ink)
    wheel(8,[(.48,-16.36,amber),(.44,-15.84,ink),(.36,-14.49,flank)],x=2.829*cos(a),y=2.829*sin(a))
finish('Rocket')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(S/'Warhead.blend'),compress=True)
(S/'Warhead.json').write_text(json.dumps(registry,indent=2))
