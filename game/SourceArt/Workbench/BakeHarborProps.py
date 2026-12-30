"""Build the actual six H3.5 quay props with the same UV-seam retention and contact pass as the original cast."""
from pathlib import Path
import sys, math, struct, json
import bpy,bmesh,numpy as np
from mathutils import Matrix as M
from mathutils.bvhtree import BVHTree
here=Path(__file__).resolve().parent
S=here.parent/'Quay';raw=S/'tripo-out'
# dimensions in Blender metres. +Y maps to Unreal +X. Bottom of the fitted piece is the shared origin.
params=dict(specs={},groups=dict(Haul=['Baler','Fork','Shredder','Claw'],Sea=['Skiff','Bell']))
for name,yaw,w,d,h,budget in [
    ('Baler',-90,1.72,1.74,1.6,5270),('Fork',0,2.3,4.95,3.28,9700),
    ('Shredder',180,5.38,2.84,3.62,9750),('Claw',90,2.66,2.66,4.17,10200),
    ('Skiff',-90,5.82,14.24,8.22,12122),('Bell',-90,2.72,2.74,3.68,7350)]:
    params['specs'][name]=(yaw,[w,d,h],[0,0,h*.5],budget)
guns=()
back=(here/'RebakeTripo.py').read_text(encoding='utf8')
routines=back[back.index('def ingest('):back.index("    for prop in ('group','cell','original'")]
routines=routines.replace('dock07-','quay-').replace("N=48 if k in (*guns,'Medic') else 20","N=32")
routines=routines.replace("('M_B_' if k in guns else 'M_S_')+group","'M_Q_'+group").replace("'SM_T_'+k","'SM_Q_'+k")
routines=routines.replace("    m.uv_layers.active.data.foreach_set", "    if group=='Sea':uv[:,1]=(uv[:,1]-.5)*2.\n    m.uv_layers.active.data.foreach_set")
exec(compile(routines+'    return info\n','quay prop bake','exec'))
parts={}
for key in params['specs']:
    record=bake(key)
    assert record['boundary_after']>=record['boundary_before']*.97
    parts[record['name']]=record
    log(key,record['original'],record['reduced'],record['rays'])
(S/'Baked.json').write_text(json.dumps(parts,indent=2))
