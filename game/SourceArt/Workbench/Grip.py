"""Right firing grip. Uses the existing uniform cuff and rig atlas. All paths use local UE cm.
Blender --background --factory-startup --disable-autoexec --python Grip.py -- output-folder
"""
from pathlib import Path
from math import sin,cos,tau,pi,sqrt
import bpy,bmesh,json,sys
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
dest=Path(args[0]) if args else root.parent/'Saved/Rebuilt/Foundry'
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
with bpy.data.libraries.load(str(root/'Breakers/Iron.blend'),link=False) as (src,dst):
    dst.meshes=['SM_B_Pistol_Hand']
arm=dst.meshes[0]
name='SM_V_Grip'
m=bpy.data.meshes.new(name)
ob=bpy.data.objects.new(name,m)
bpy.context.scene.collection.objects.link(ob)
verts=[];faces=[];uvs=[]
def point(p):
    x,y,z=p
    verts.append((y*.01,x*.01,z*.01))
    return len(verts)-1
def face(idx,uv):
    faces.append(idx)
    uvs.extend(uv)
def sleeve():
    # Independent rigid islands in the support arm. Keep only the uniform and hardware.
    parent=list(range(len(arm.vertices)))
    def top(i):
        while parent[i]!=i:i=parent[i]
        return i
    for e in arm.edges:
        i,j=e.vertices
        parent[top(j)]=top(i)
    groups={}
    for v in arm.vertices:groups.setdefault(top(v.index),[]).append(v.index)
    assert len(groups)==72
    ids={}
    for g in list(groups.values())[:35]:
        for i in g:
            yy,xx,zz=arm.vertices[i].co*100
            # Mirror the cuff, bias the elbow away from the grip and the eye.
            x=xx-2.39
            ids[i]=point((-6.14+.926*x,3.71-(yy+5.77)*.926,-17.1+.953*(zz+16.81)+.083*x))
    layer=arm.uv_layers.active.data
    for p in arm.polygons:
        if p.vertices[0] in ids:
            face([ids[i] for i in reversed(tuple(p.vertices))],[tuple(layer[j].uv) for j in reversed(tuple(p.loop_indices))])
sleeve()
leather,rubber,cloth,steel,safety=9,8,10,1,5
def loft(path,material=leather,n=10,up=(0,0,1)):
    # Sections follow the knuckle centres. Radial UVs share the worn leather trim.
    p=[V(q[:3]) for q in path]
    rows=[]
    for i,q in enumerate(path):
        axis=(p[min(i+1,len(p)-1)]-p[max(0,i-1)]).normalized()
        u=axis.cross(V(up)).normalized()
        v=u.cross(axis).normalized()
        assert u.length>.99
        row=[point(p[i]+u*(cos(tau*j/n)*q[3])+v*(sin(tau*j/n)*q[4])) for j in range(n)]
        rows.append(row)
    def uv(s,t,k):return ((k%4+.045+s*.555)*.25,1.-(k//4+.045+t*.555)*.25)
    for i,(a,b) in enumerate(zip(rows,rows[1:])):
        k=path[i][5] if len(path[i])>5 else material
        for j in range(n):
            h=(j+1)%n
            face([a[j],a[h],b[h],b[j]],[uv(z/n,y/(len(rows)-1),k) for z,y in ((j,i),(j+1,i),(j+1,i+1),(j,i+1))])
    for row in (rows[0],rows[-1]):
        face(row,[uv(.5+.48*cos(tau*j/n),.5+.48*sin(tau*j/n),material) for j in range(n)])
# Heel of hand and thumb web. Keep the magazine floor free for the supporting hand.
loft([(-7.8,4,-17,2.9,3.17),(-5.9,3.69,-17,3.15,3.69),(-4.47,2.86,-16.6,2.81,4.06),
      (-3.04,2.89,-16.24,2.36,4.16),(-1.3,3.59,-16.42,1.91,4.25),(.8,3.61,-16.66,1.74,4.09),
      (2.04,3.31,-16.86,1.44,3.53),(2.84,3.05,-16.81,.46,2.71)],n=14)
loft([(-5.7,2.13,-15.72,1.92,2.92),(-4.46,.65,-15.29,1.76,2.93),(-3.51,-.21,-14.75,1.33,2.68),
      (-2.21,-1.89,-13.76,1.57,1.75),(-.76,-2.56,-12.95,1.35,1.55,rubber),(.26,-2.62,-12.66,1.17,1.37),
      (1.41,-2.51,-12.4,1.06,1.21),(2.16,-2.39,-12.07,.67,.93),(2.48,-2.31,-11.96,.25,.52)],n=12)
loft([(-3.97,-1.32,-14.54,.18,.52),(-2.68,-2.63,-13.86,.53,1.19),(-1.39,-3.39,-13.25,.41,.9),(-.76,-3.42,-13.02,.16,.69)],rubber,8)
loft([(-.32,-3.42,-12.72,.34,.8),(.61,-3.37,-12.53,.4,.78),(1.66,-3.17,-12.19,.24,.57)],steel,8)
# The index rests on the side of the trigger guard, above the three folded fingers.
loft([(-1.46,3.27,-13.81,1.41,1.94),(.82,3.1,-13.22,1.34,1.49),(2.92,3.11,-12.68,1.23,1.18),
      (4.37,2.87,-12.62,1.09,1.07,rubber),(4.81,2.81,-12.62,1.12,1.06),
      (6.02,2.23,-12.62,.96,1.),(7.34,1.28,-12.54,.93,.94,rubber),(8.07,.49,-12.59,.94,.95),
      (8.61,-.46,-12.44,.85,.85),(8.67,-1.1,-12.34,.5,.52)])
for i,(z,x,r) in enumerate([(-15.48,4.98,1.04),(-17.69,4.28,1.),(-19.71,3.6,.85)]):
    loft([(x-5.28,3.53,z+.17,1.28,r*1.1),(x-3.3,3.26,z,1.27,r*1.06),
          (x-1.78,2.83,z-.09,1.26,r),(x-.69,2.06,z-.17,1.24,r,rubber),
          (x-.26,1.32,z-.21,1.08,r),(x,.38,z-.19,1.04,r),(x,-.44,z-.15,1.04,r,rubber),
          (x-.36,-1.66,z-.12,1.11,r),(x-1.18,-2.44,z-.09,1.01,r),
          (x-2.55,-2.78,z,.93,r*.9,rubber),(x-3.19,-2.74,z+.12,.7,r*.72),
          (x-3.56,-2.71,z+.16,.42,r*.45)])
    loft([(x-4.61,4.14,z,.42,.61*r),(x-3.2,4.18,z,.58,.86*r),
          (x-1.66,3.76,z-.12,.46,.87*r),(x-1.26,3.45,z-.14,.38,.78*r)],rubber,8)
    loft([(x-2.51,-3.52,z-.11,.19,r*.57),(x-1.61,-3.2,z-.17,.25,r*.67),
          (x-.9,-2.81,z-.21,.2,r*.48)],rubber,8)
# Reinforced back and wrist tab.
loft([(-5.47,5.53,-16.43,.31,2.1),(-4.23,5.29,-16.46,.53,2.93),
      (-.13,5.04,-16.54,.68,3.12),(.86,4.84,-16.52,.28,2.34)],rubber)
loft([(-4.19,5.59,-16.53,.47,2.49),(-2.04,5.55,-16.57,.6,2.65),(-1.31,5.6,-16.54,.5,2.26)],steel,8)
loft([(-5.52,4.19,-13.6,.91,.31),(-4.17,3.8,-13.3,1.03,.32),(-3.55,3.72,-13.17,1.,.31)],safety,8)
m.from_pydata(verts,[],faces)
m.update()
uv=m.uv_layers.new(name='UVMap')
for j,st in enumerate(uvs):uv.data[j].uv=st
bm=bmesh.new()
bm.from_mesh(m)
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
bmesh.ops.triangulate(bm,faces=list(bm.faces))
assert all(e.is_manifold for e in bm.edges)
assert bm.calc_volume(signed=True)>0
bm.to_mesh(m)
bm.free()
m.update()
# Per-vertex ambient occlusion; all islands retain the same hand-drawn cloth and pad channels.
tree=BVHTree.FromPolygons([v.co for v in m.vertices],[tuple(f.vertices) for f in m.polygons],all_triangles=True)
wear=m.color_attributes.new(name='Wear',type='FLOAT_COLOR',domain='CORNER')
N=32
values=[]
for v in m.vertices:
    n=v.normal.normalized()
    t=n.orthogonal().normalized()
    b=n.cross(t)
    oc=0.
    for i in range(N):
        a=i*pi*(3-sqrt(5))
        r=sqrt((i+.5)/N)
        d=t*(r*cos(a))+b*(r*sin(a))+n*sqrt(1.-r*r)
        length=tree.ray_cast(v.co+n*.00008,d,.025)[3]
        if length is not None:oc+=(1-length/.025)**1.6
    values.append(max(.12,1.-1.07*oc/N))
for f in m.polygons:
    for j in f.loop_indices:
        i=m.loops[j].vertex_index
        edge=max(0.,1.-m.vertices[i].normal.dot(f.normal))
        wear.data[j].color=(values[i],min(.167,edge*.37)*values[i],0.,1.)
m.color_attributes.active_color=wear
m.materials.append(arm.materials[0])
m.update()
S=dest
def export(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
    v=bpy.ops.export_scene.fbx(filepath=str(S/(o.name+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=bool(o.data.uv_layers),colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    assert 'FINISHED' in v

export(ob)
data={name:dict(tris=len(m.polygons),min_m=[min(p[i] for p in verts) for i in range(3)],
                 max_m=[max(p[i] for p in verts) for i in range(3)],paint='M_S_Tool',rays=len(values)*N)}
(dest/'Grip.json').write_text(json.dumps(data,indent=2)+'\n')
bpy.ops.outliner.orphans_purge(do_recursive=True)
for im in bpy.data.images:
    if im.source=='FILE' and im.filepath:im.filepath='//../Surge/'+bpy.path.basename(im.filepath)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Grip.blend'),compress=True,relative_remap=False)
print(name,len(m.vertices),len(m.polygons),len(values)*N)
