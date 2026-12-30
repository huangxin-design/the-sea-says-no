"""Orthographic harbour plan derived from the ground and obstacle UCX planes in the actual FBX files."""
from pathlib import Path
from itertools import combinations
import sys,json,numpy as np
p=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(p.parent/'Tests'))
from QuayWalk import expanded
plan=json.loads((p/'Quay/Plan.json').read_text(encoding='utf-8'))
hulls,decks=expanded(plan)

def sides(q):
    # Compute extreme XY vertices before reducing to an overhead polygon.
    p=np.unique(np.round(q,6),axis=0)
    a=p[list(combinations(range(len(p)),3))]
    a=a[np.abs(np.linalg.det(a[:,:,:3]))>.000001]
    corners=np.linalg.solve(a[:,:,:3],a[:,:,3,None]).reshape(-1,3)
    points=corners[((corners@p[:,:3].T-p[:,3])<.04).all(1)]
    assert len(points)>3
    pts=sorted(set(tuple(map(float,v[:2].round(1))) for v in points))
    def cross(a,b,c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    def edge(seq):
        r=[]
        for v in seq:
            while len(r)>=2 and cross(r[-2],r[-1],v)<=.1:r.pop()
            r.append(v)
        return r[:-1]
    return edge(pts)+edge(pts[::-1]),float(points[:,2].min()),float(points[:,2].max())

areas=[]
for name,q in hulls.items():
    shape,low,top=sides(q)
    if name not in decks and (top<5 or low>400): continue
    if name in decks: kind='walk' if top<35 else 'rise'
    elif name.startswith('F'):kind='fitting'
    else:kind='wall'
    areas.append(dict(key=name,poly=shape,kind=kind,z=int(round(top))))
for row in areas:
    if row['kind'] in ('walk','rise') and not row['key'].startswith('D'): print(row)
(p/'Quay/Chart.json').write_text(json.dumps(areas,separators=(',',':')),encoding='utf8')
print('chart',len(areas),'hulls',len(decks),'floors')
