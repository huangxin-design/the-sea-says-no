"""Offline convex-geometry tests at the three new yards. No player or engine simulation."""
import ast, json, re
from pathlib import Path
import numpy as np
from QuayWalk import scan, expanded
base=Path(__file__).resolve().parents[1]
src=base/'Source/Dock07Run'
v=base/'Validation'
plan=json.loads((base/'SourceArt/Quay/Plan.json').read_text(encoding='utf8'))
ue=json.loads((v/'UE_Static.json').read_text(encoding='utf8'))['quay']
def code(s):return (src/s).read_text(encoding='utf-8-sig')
def vectors(s):
    return np.array([[float(n) for n in vec.split(',')] for vec in re.findall(r'FVector\(([-\d.,]+)\)',s)])
patrol=code('Patrol.cpp')
places=vectors(patrol.split('const FVector Points[]={')[1].split('};')[0])[-9:]
switches=vectors(code('Quay.cpp').split('const FVector Stations[]={')[1].split('};')[0])
assert np.array_equal(places,[e[0] for e in ue['drone_bodies']])
assert np.array_equal(switches,[e[1] for e in ue['panels']])
hulls,decks=expanded(plan)
# Use static FBX planes only. The old dock's moving props cannot intrude into any of these zones.
ucx={k:g for k,g in hulls.items() if k.startswith(('D','W')) or k=='02'}
assert len(ucx)==256
tree=ast.parse((base/'Tests/LootAccess.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('clear','floor')]
exec(compile(tree,'LootAccess.py','exec'))
step=10
_,reachable,heights,_=scan(hulls,(-11900,-2300,8600,2120),step,decks,plan['spawn'])
row,col=np.where(reachable & (np.indices(reachable.shape)[1]<1190))
eye=np.column_stack((col*step-11895,row*step-2295,heights[row,col]+165.))
def views(a,b):
    return clear(a,np.broadcast_to(b,a.shape))
def sector(q):
    return (q[:,0]>=-8250).astype(int)+(q[:,0]>=-3920)
result=dict(scope='Static mesh surfaces within the new first three zones. Heights in cm. Aim at the centre. No game or timing data.',
    enemies=[],consoles=[],routes=ue['paths'])
# At the normal panel position, use the true standing height, configured 93-degree FOV and 16:9 aperture.
def projected(eye,look,targets,fov=93):
    a=look-eye
    a/=np.linalg.norm(a,axis=1)[:,None]
    right=np.column_stack((-a[:,1],a[:,0],np.zeros(len(a))))
    right/=np.linalg.norm(right,axis=1)[:,None]
    up=np.cross(a,right)
    n=len(targets)
    delta=targets[None,:,:]-eye[:,None]
    def local(axis):return (axis[:,None]*delta).sum(2)
    size=np.tan(np.radians(fov/2))*local(a)
    show=(abs(local(right))<size)&(abs(local(up))<size*9/16)
    eyes=np.repeat(eye,n,axis=0)
    vision=np.tile(targets,(len(eye),1))
    valid=clear(eyes,vision).reshape((len(eye),n))
    return show&valid
t=np.linspace(.04,.96,30)[:,None]
p=np.array([ue['panels'][1][0]],dtype=float)
assert p[0,2]==165
before=[-5522,-402,-181]+t*[366,-18,0]+[0,0,879]*t*(1-t)
quay=code('Quay.cpp')
assert all(k in quay for k in ['CatchBin(-5175,-583,-149)','Flight=1.72f','Drift(337,0,0)','490*T*(Flight-T)'])
after=[-5175,-583,-181]+t*[337,0,0]+[0,0,490*1.72**2]*t*(1-t)
v0=int(projected(p,np.array([-5832,-1389,97]),before).sum())
v1=int(projected(p,switches[1],after).sum())
assert v0==0 and v1>=10,(v0,v1)
result['fish']=dict(fov=93,aspect=[16,9],eye=p.tolist()[0],samples=len(t),before=v0,after=v1)
for i,p in enumerate(switches):
    eyes=eye[np.linalg.norm(eye-p,axis=1)<=325]
    ok=eyes[views(eyes,p)]
    assert len(ok)>20,('switch',i,len(ok))
    result['consoles'].append(len(ok))
for i,p in enumerate(places):
    # Every role must have a clear angle from the bypass AND the main floor. A single position need not cover the wave.
    q=eye[::5]
    local=q[(sector(q)==i//3)&(np.linalg.norm(q-p,axis=1)<2400)]
    visible=local[views(local,p)]
    hi=np.sum(visible[:,2]>346)
    lo=np.sum(visible[:,2]<169)
    assert min(hi,lo)>2,(i+13,hi,lo)
    result['enemies'].append(dict(id=13+i,high=int(hi),ground=int(lo)))
# Sample home, incoming, strafe limits, body-screen positions, the filter spillway, spiders on connected ground and the grab reward.
rng=np.random.default_rng(331)
samples=[]
for i,p in enumerate(places):
    srcid=i+13
    if srcid in (15,20):
        q=eye[sector(eye)==i//3]
        poses=q[rng.choice(len(q),48),:2]
    else:
        t=np.arange(48)*np.pi/10
        poses=p[:2]+np.column_stack((86*np.sin(t*.71),[168,97,0,97,48,61,35,0,97][i]*np.sin(t*.81)))
        if srcid==19:poses=p[:2]+np.column_stack((73*np.sin(t),35*np.sin(t*.71)))
        if srcid==16:poses=np.concatenate((poses,[[p[0]+x,y] for x in (-167,0,184) for y in (131,468,854)]))
        if srcid not in (13,19):
            poses=np.concatenate((poses,p[:2]+[35,0]+(poses-p[:2]-[35,0])*.5))
    samples.append(poses)
samples.append(np.array([[-2110,0]]))
xy=np.concatenate(samples)
def pit(x,y):return (x>-7510)&(x< -4700)&(y>-753)&(y< -51)&((x< -6300)|(x> -5890))
at_risk=pit(*xy.T)
xy[at_risk,1]=np.where(xy[at_risk,1]<-441,-914.,145.)
assert at_risk.sum()>=48
assert 'P.Y=P.Y< -441?-914.:145.' in code('Quay.cpp')
def deck(q):
    x,y=q.T
    z=np.zeros(len(q))
    for a,b,c,d,h,k,_ in plan['decks']:
        on=(x>=a)&(x<=c)&(y>=b)&(y<=d)
        z[on]=h+(k-h)*(x[on]-a)/(c-a)
    return z
cases=np.zeros((len(xy),3))
used=np.zeros(len(xy),bool)
for j in range(29):
    if used.all():break
    idx=np.where(~used)[0]
    r=72*(1+(j-1)//7) if j else 0.
    a=np.radians(j*137.5)
    q=xy[idx]+np.array([np.cos(a),np.sin(a)])*r
    z=deck(q)
    z1=floor(q,z+77,91)
    p=np.column_stack((q,z1))
    valid=~pit(*q.T)&(np.abs(z1-z)<9.01)&clear(p+[0,0,54],p+[0,0,153],48)
    ok=idx[valid]
    cases[ok]=p[valid]
    used[ok]=True
for i in np.where(~used)[0]:
    x=xy[i,0]
    cases[i]=[-10078,4,0] if x< -8250 else [-6146,282,0] if x< -3920 else [-2265,-19,0]
# Compare the measured rotation radius to the earlier 39 cm probe, using the same positions.
from QuayWalk import fbx
raw=fbx(base/'SourceArt/Fireline/SM_F_Case.fbx',True)[0][1]['Vertices'].reshape(-1,3)*100.
sweep=np.linalg.norm(raw,axis=1).max()
assert 45<sweep<46 and 'Block,nullptr,48' in quay and 'Other.Destination)<100' in quay
def restricted(samples):
    return int((~clear(samples+[0,0,54],samples+[0,0,153],sweep)).sum())
assert restricted(cases)==0
# Force four simultaneous rewards onto the same deck point. Check the corrected positions
# with the same direct pickup sight lines used for the single-reward probes below.
groups=[]
for location in [[-2110.,0.],[-6110.,-387.],[-9555.,201.],[-5120.,431.],[-10470.,16.],[-3401.,-33.]]:
    j=np.arange(29)
    angles=np.radians(j*137.5)
    q=location+np.column_stack((np.cos(angles),np.sin(angles)))*(72*((j+6)//7))[:,None]
    z=deck(q)
    z1=floor(q,z+77,91)
    p=np.column_stack((q,z1))
    ok=~pit(*q.T)&(abs(z1-z)<9.01)&clear(p+[0,0,54],p+[0,0,153],48)
    ok&=clear(np.tile(p[0]+[0,0,41],(len(p),1)),p+[0,0,41])
    group=[]
    for trial in p[ok]:
        if all(np.linalg.norm(trial[:2]-other[:2])>=100 for other in group):group.append(trial)
        if len(group)==4:break
    assert len(group)==4,(location,group)
    groups.append(group)
result['case_radius_cm']=round(float(sweep),3)
result['cluster_cases']=sum(map(len,groups))
result['cluster_min_spacing_cm']=round(float(min(np.linalg.norm(a[:2]-b[:2]) for q in groups for i,a in enumerate(q) for b in q[i+1:])),2)
cases=np.concatenate([cases,*groups])
# Ensure each piece has a LOS to a reachable eye in pickup range. Use both aid and gun case heights.
candidates=[]
for p in cases:
    i,j=int((p[1]+2300)//step),int((p[0]+11900)//step)
    offsets=np.arange(16)*np.pi/8
    slices=[]
    for d in (115,186,243):
        y=i+np.rint(np.sin(offsets)*d/step).astype(int)
        x=j+np.rint(np.cos(offsets)*d/step).astype(int)
        ok=(x>=0)&(y>=0)&(x<reachable.shape[1])&(y<reachable.shape[0])
        x=x[ok];y=y[ok]
        cells=reachable[y,x]
        slices.append(np.column_stack((x*step-11895,y*step-2295,heights[y,x]+165.))[cells])
    candidates.append(np.concatenate(slices))
indices=np.repeat(np.arange(len(candidates)),[len(q) for q in candidates])
eyes=np.concatenate(candidates)
mins=[]
for z in (21,34):
    drops=cases[indices]+[0,0,z]
    valid=(np.linalg.norm(drops-eyes,axis=1)<328)&clear(eyes,drops)
    seen=np.bincount(indices[valid],minlength=len(cases))
    assert np.all(seen>0),cases[seen==0][:4]
    mins.append(int(seen.min()))
result.update(drop_samples=len(cases),sea_cut=int(at_risk.sum()),fallback=int((~used).sum()),lost=0,min_aid_views=mins[0],min_case_views=mins[1])
(v/'QuaySights.json').write_text(json.dumps(result,indent=2)+'\n')
print('Canal jump',v0,'to',v1,'of',result['fish']['samples'],'visible. Clear angles at all',len(places),'drone homes, console cells',result['consoles'],'drop samples',len(cases),'redirected from water',at_risk.sum(),'fallback',result['fallback'],'min views',mins)
