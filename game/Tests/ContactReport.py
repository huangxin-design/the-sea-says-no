from pathlib import Path
import numpy as np,json
import sys
s=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'Saved/Contact'
check=np.fromfile(s/'readback.raw',dtype=np.float32).reshape(-1,161*99+1,2)
assert len(check)==len(list(s.glob('P*.bin')))==81
stats=[]
from PIL import Image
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
    # A hit on the surround is a body hit. Colour only the active disc as a weak point.
    e=np.zeros((len(a),3),np.uint8)
    e[:]=[30,31,39];e[a&b]=[202,194,165];e[b&~a]=[246,156,26];e[a&~b]=[227,31,43]
    e[weak&a]=[21,255,205]
    Image.fromarray(e[1:].reshape(99,161,3)).save(s/(f.stem+'-qc.png'))
    stats.append(dict(name=f.stem,actual=int(sum(a)),missed=int(sum(a&~b)),extra=int(sum(b&~a)),source=keys[int(orig[0,3])],result=keys[int(record[0,0])],direct=direct,recognised=recognised,disc=bool(weak[0]),axisCos=round(float(facing[0]),5),centreErrorCm=round(float(radial[0])*100,3),gapCm=round(float(gap[0])*100,3)))
report=dict(views=len(stats),traces=161*99*81+81)
for k in ['actual','missed','extra','direct','recognised','disc']:report[k]=sum(x[k] for x in stats)
report['err']=round(report['extra']/(report['actual']+report['extra']),4)
print(report)
print('Worst offset (cm)',max(x['centreErrorCm'] for x in stats))
(s/'qc.json').write_text(json.dumps(dict(report=report,samples=stats),indent=1))
assert not report["missed"] and report["direct"]==report["recognised"]==report["disc"]==81 and report["err"]<.05
