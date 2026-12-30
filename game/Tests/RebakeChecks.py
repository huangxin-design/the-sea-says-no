"""Compare raw FBX buffers, not timestamped container bytes. Needs NumPy."""
import json,sys
from pathlib import Path
import numpy as np
from UVPrecision import source, values, basis
trial=Path.cwd()/'BakeReview'
expected=json.loads((source/'TripoBake.json').read_text())['parts']
results={}
expected['SM_T_Medic']=json.loads((source.parent / 'Rescue/MedicBake.json').read_text())
guns=('Pistol','Rocket')
for k in guns:expected['SM_B_'+k+'_Frame']=json.loads((source.parent/'Breakers'/(k+'Bake.json')).read_text())
for k in (sys.argv[1:] or [name[5:].removesuffix('_Frame') for name in expected]):
    name='SM_B_'+k+'_Frame' if k in guns else 'SM_T_'+k
    rec=json.loads((trial/(k+'-low.json')).read_text())
    ref=expected[name]
    for prop in rec:
        if prop!='basis':assert rec[prop]==ref[prop],(k,prop)
    x=(trial/(name+'.fbx')).read_bytes()
    folder=source.parent/'Breakers' if k in guns else source.parent/'Rescue' if k=='Medic' else source
    y=(folder/(name+'.fbx')).read_bytes()
    stats={}
    for attr,dt,n in [(b'Vertices',b'd',3),(b'PolygonVertexIndex',b'i',3),(b'UV',b'd',2),(b'UVIndex',b'i',3),(b'Normals',b'd',3),(b'NormalsIndex',b'i',3),(b'Tangents',b'd',3),(b'Binormals',b'd',3),(b'Colors',b'd',4),(b'ColorIndex',b'i',3)]:
        a=values(x,attr,dt,n);b=values(y,attr,dt,n)
        delta=np.abs(a-b)
        stats[attr.decode()]=[int(np.count_nonzero(delta.max(1)>1e-5)),float(delta.max())]
    assert rec['basis']['hardened']==basis[name]['hardened']
    assert all(v[0]==0 for v in stats.values()),(name,stats)
    results[k]=stats
if len(results)==19:
    out=source.parents[1]/'Validation'/'Rebake.json'
    out.write_text(json.dumps(dict(tolerance=.00001,per_buffer='rows outside tolerance, maximum absolute change',parts=results),indent=1))
print('Checked',len(results),'files. Max buffer delta',max(v[1] for s in results.values() for v in s.values()))
