"""Compare front-disc coverage of offline FBX part hits and convex part hits on identical rays."""
from pathlib import Path
import numpy as np,json,sys
s=Path(sys.argv[1])
out=Path(sys.argv[2])
report=json.loads((s/'qc.json').read_text())
check=np.fromfile(s/'readback.raw',dtype=np.float32).reshape(-1,161*99+1,2)
assert len(check)==len(list(s.glob('P*.bin')))==81
stats=[]

for f,record in zip(sorted(s.glob('P*.bin')),check):
    orig=np.fromfile(f,dtype=np.float32).reshape(-1,5)
    info=json.loads(f.with_suffix('.json').read_text()); keys=[k[0] for k in info['parts']]+['-']
    a,b=orig[:,3]>=0,record[:,0]>=0
    need=f'F_Rack_{[1,3,2][int(f.name[1])-1]}'
    direct=need==keys[int(orig[0,3])]
    recognised=need==keys[int(record[0,0])]
    # The lock is in rack-local centimetres. Build the gameplay-facing basis in world metres.
    slot=int(need[-1])
    rack=keys.index(need)
    m=np.array(info['parts'][rack][2])
    centre=(np.linalg.inv(m)@[0,[0,270.7,256.7,231.7][slot],-131,1])[:3]
    basis=m[:3,:3]/np.linalg.norm(m[:3,:3],axis=1)[:,None]
    start=basis@(np.asarray(info['orig'])-centre)
    d=orig[:,:3]@basis.T
    facing=-d[:,1]
    toward=np.maximum(facing,.001)
    depth=start[1]-.149
    hit=start+(depth/toward)[:,None]*d
    radial=np.hypot(hit[:,0],hit[:,2])
    gap=(depth-.09)/toward-record[:,1]
    weak=(record[:,0]==rack)&(facing>.15)&(radial<=.47)&(gap<=.36)
    assert weak[0] and direct and recognised,f.name
    candidate=(facing>.15)&(radial<=.47)
    ref=(orig[:,3]==rack)&candidate&((depth-.09)/toward-orig[:,4]<=.36)
    assert ref[0] and weak[0]
    # Index 0 is the targeted ray already reported. Count the uniform grid on its own.
    phys=ref[1:]
    accepted=weak[1:]
    assert not np.any((a&~b))
    phys_hull=a[1:] & ~phys
    # How far away from a real silhouette are the extra body hits? Count grid steps, not screen pixels.
    near=a[1:].reshape(99,161)
    spare=(b[1:]&~a[1:]).reshape(99,161)
    outside={}
    for ring in range(1,5):
        padded=np.pad(near,1)
        near=np.logical_or.reduce([padded[i:i+99,j:j+161] for i in range(3) for j in range(3)])
        outside['beyond_'+str(ring)]=int(np.count_nonzero(spare&~near))
    stats.append(dict(name=f.stem,phase=int(f.name[1]),grid=int(phys.size),
        mesh_target=int(phys.sum()),hull_target=int(accepted.sum()),common=int(np.count_nonzero(phys&accepted)),
        to_body=int(np.count_nonzero(phys&~accepted)),to_weak=int(np.count_nonzero(~phys&accepted)),
        weak_without_mesh=int(np.count_nonzero(~a[1:]&accepted)),body=int(phys_hull.sum()),
        extra=int(spare.sum()),**outside))
def aggregate(r):
    t={k:sum(i[k] for i in r) for k in r[0] if k not in ('name','phase')}
    assert t['mesh_target']==t['common']+t['to_body'] and t['hull_target']==t['common']+t['to_weak']
    return t
all_views=aggregate(stats)
assert all_views['mesh_target']+all_views['body']+81==report['report']['actual']
assert all_views['extra']==report['report']['extra']
assert not any(all_views[k] for k in ('to_body','to_weak','weak_without_mesh','beyond_4'))
data={'scope':'On each 161x99 grid compare the same central front-disc test with triangular versus approximated first-contact parts. Excludes the 81 central confirmation rays. beyond_N counts extra body hits over N eight-neighbour grid steps from a mesh hit. Geometric diagnostic for the sampled angles only. No weapon spread, lag, motion or runtime gameplay.',
    'all':all_views,'phases':[aggregate([j for j in stats if j['phase']==i]) for i in (1,2,3)],'samples':stats}
out.write_text(json.dumps(data,indent=2)+'\n')
print(all_views)
