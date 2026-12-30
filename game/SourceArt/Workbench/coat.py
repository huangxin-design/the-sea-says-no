"""Bake short-range self occlusion and exposed ridges per polygon corner. Shared UVs stay shared."""
import bpy, math
from pathlib import Path
S=Path(__file__).resolve().parents[2]/'Saved/Rebuilt/Breakers'
S.mkdir(exist_ok=True,parents=True)
def export(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
    v=bpy.ops.export_scene.fbx(filepath=str(S/(o.name+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=bool(o.data.uv_layers),colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    assert 'FINISHED' in v

def log(*a): print('STORM',*a,flush=True)
# Cosine-weighted Hammersley hemisphere, local tangent space.
N=48
rays=[]
for i in range(N):
    a=i*math.pi*(3-math.sqrt(5))
    r=math.sqrt((i+.5)/N)
    rays.append((r*math.cos(a),r*math.sin(a),math.sqrt(1-r*r)))
