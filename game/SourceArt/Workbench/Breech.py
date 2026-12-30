"""Extract an opening slide from the existing Tripo P8. No high-poly geometry in the runtime.
Blender --background --factory-startup --disable-autoexec --python Breech.py -- output-folder
"""
from pathlib import Path
import bpy,bmesh,json,sys
from math import tau,sin,cos
from mathutils import Vector
r=Path(__file__).resolve().parents[1]
a=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
S=Path(a[0]) if a else r.parent/'Saved/Rebuilt/Foundry'
S.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
with bpy.data.libraries.load(str(r/'Breakers/Pistol.blend'),link=False) as (src,dst):
    dst.meshes=['SM_B_Pistol_Frame']
model=dst.meshes[0]
assert len(model.polygons)==13198
report={}
def export(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
    v=bpy.ops.export_scene.fbx(filepath=str(S/(o.name+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=bool(o.data.uv_layers),colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    assert 'FINISHED' in v


# Samples in the existing 2K sheet that are free of decals, light masks and UV padding.
def uv(px,py,s,t):
    return ((px+4+8*s)/2048.,1.-(py+4+8*t)/2048.)
def bore(bm,uvmap,paint):
    # A dark rifled liner stays in place as the slide clears the front ledge.
    N=20
    steel=(272,1728); black=(768,1920); bronze=(1968,256); iron=(624,1600)
    rings=[(17.6,1.19,black),(22.2,1.19,steel),(22.34,1.17,iron),(22.79,1.17,black),
           (22.92,1.17,iron),(24.54,1.17,black),(24.7,1.18,steel),(25.17,1.18,bronze),
           (25.27,1.096,steel),(25.27,.989,black),(25.23,.921,black),(25.23,.606,black),
           (25.11,.554,black),(17.6,.554,black)]
    rows=[[bm.verts.new((.01*rad*cos(tau*j/N),.01*y,.01*(-5.35+rad*sin(tau*j/N)))) for j in range(N)] for y,rad,k in rings]
    for i,row in enumerate(rows):
        col=rings[i][2]
        following=rows[(i+1)%len(rows)]
        for j in range(N):
            h=(j+1)%N
            f=bm.faces.new((row[j],row[h],following[h],following[j]))
            for l,(s,t) in zip(f.loops,((0,0),(1,0),(1,1),(0,1))):
                l[uvmap].uv=uv(*col,s,t)
                l[paint]=(.21 if i>=10 else .82,.008 if col==black else .21,0.,1.)
def build(upper):
    name='SM_V_P8Top' if upper else 'SM_V_P8Base'
    cut=-.07635
    m=model.copy();m.name=name
    bm=bmesh.new()
    bm.from_mesh(m)
    uvmap=bm.loops.layers.uv.active
    paint=bm.loops.layers.float_color['Wear']
    ops=bmesh.ops
    ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=1e-7,
                     plane_co=(0.,0.,cut),plane_no=(0,0,1),clear_inner=upper,clear_outer=not upper)
    # Keep paired cut loops identical, with no sub-pixel slivers at the rail.
    for limit in (.000265,.00018):
        ops.remove_doubles(bm,verts=[v for v in bm.verts if abs(v.co.z-cut)<1.e-6],dist=limit)
    boundary=[e for e in bm.edges if e.is_boundary]
    assert boundary and all(abs(v.co.z-cut)<.00001 for e in boundary for v in e.verts)
    caps=ops.holes_fill(bm,edges=boundary,sides=0)['faces']
    assert caps and all(e.is_manifold for e in bm.edges)
    for f in caps:
        for l in f.loops:
            x,y,z=l.vert.co
            l[uvmap].uv=uv(768,1920,.5+x/.068,(y+.05)/.31)
            l[paint]=(.42,.008,0.,1.)
    for v in bm.verts:
        if abs(v.co.z-cut)<1e-6:v.co.z+=.000018 if upper else -.000018
    if not upper:bore(bm,uvmap,paint)
    ops.recalc_face_normals(bm,faces=list(bm.faces))
    ops.triangulate(bm,faces=list(bm.faces),ngon_method='BEAUTY')
    assert min(f.calc_area() for f in bm.faces)>5.1e-9
    assert all(e.is_manifold for e in bm.edges)
    assert bm.calc_volume(signed=True)>0
    bm.to_mesh(m)
    bm.free()
    m.update()
    assert not m.validate(clean_customdata=False) and m.uv_layers.active and m.color_attributes.get('Wear')
    m.color_attributes.active_color=m.color_attributes['Wear']
    ob=bpy.data.objects.new(name,m)
    bpy.context.scene.collection.objects.link(ob)
    export(ob)
    report[name]=dict(tris=len(m.polygons),paint='M_B_Pistol',cut_cm=cut*100,stroke_cm=2.6,
                      origin='SM_B_Pistol_Frame',caps=len(caps),min_m=[min(v.co[j] for v in m.vertices) for j in range(3)],
                      max_m=[max(v.co[j] for v in m.vertices) for j in range(3)])
build(True);build(False)
(S/'Breech.json').write_text(json.dumps(report,indent=2)+'\n')
bpy.ops.outliner.orphans_purge(do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(S/'Breech.blend'),compress=True,relative_remap=False)
print('Frame, moving top and base',13198,report['SM_V_P8Top']['tris'],report['SM_V_P8Base']['tris'])
