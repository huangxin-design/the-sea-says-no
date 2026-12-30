"""Focused geometry only. Feed it --hulls output from SpiderRouteBake.py.
No actors or movement. The airborne poses are design samples, not an engine trajectory."""
from pathlib import Path
import math, json, re, sys
import numpy as np
r=Path(__file__).resolve().parents[1]
patrol=(r/'Source/Dock07Run/Patrol.cpp').read_text(encoding='utf-8-sig')
anchors=json.loads((r/'SourceArt/placement.json').read_text(encoding='utf-8-sig'))['objects']
def place(i):
    x,y,z=anchors['E%d'%i]['p']
    return (100*y,100*x,100*z)
ucx={}
with Path(sys.argv[1]).open() as f:
    for i in range(int(f.readline())):
        key,flag,n=f.readline().split()
        h=np.array([[float(x) for x in f.readline().split()] for _ in range(int(n))])
        if int(flag) and not (175 & int(flag)):continue
        ucx[key]=h
def floor(xy,top,depth):
    out=np.full(len(xy),-10000.)
    for h in ucx.values():
        a=h[:,2];up=a>1e-6; dn=a<-1e-6;flat=~(up|dn)
        s=h[:,3]-xy@h[:,:2].T
        roof=(s[:,up]/a[up]).min(1)
        base=(s[:,dn]/a[dn]).max(1)
        on=((s[:,flat]>=-1e-6).all(1)&(roof>=base-.001)&(base<top)&(roof>=top-depth))
        out[on]=np.maximum(out[on],np.minimum(roof,top)[on])
    return out
def clear(start,end,size=0):
    hit=np.zeros(len(start),dtype=bool)
    for h in ucx.values():
        d=(end-start)@h[:,:3].T
        s=h[:,3]+size-start@h[:,:3].T
        t=s/np.where(abs(d)>1e-7,d,1)
        low=np.maximum(0,np.where(d<-1e-7,t,-1e5).max(1))
        high=np.minimum(1,np.where(d>1e-7,t,1e5).min(1))
        hit|=(low<high+.00000001)&((abs(d)>1e-7)|(s>=0)).all(1)
    return ~hit
def spawn():
    exp=patrol.split('const FVector Points[]={')[1].split('};')[0]
    assert 'E.Home=E.Pos=FVector(6060,-215,77)' in patrol
    block={'FromMap[0]':place(1),'FromMap[2]':place(3),'FromMap[3]':[6060,-215,77]}
    for i,vec in enumerate(re.findall(r'FVector\([-\d.,]+\)|FromMap\[\d\]',exp)):
        if i==13:break  # QuaySights.py covers the incoming routes over the new tide pool.
        home=np.array(block[vec] if vec in block else [float(x) for x in vec[8:-1].split(',')])
        for j in range(24):
            t=j*math.pi/6
            x,y,z=home
            if i in (2,9):x+=73*math.sin(t);y+=35*math.sin(.71*t)
            elif i not in (4,8):
                x+=86*math.sin(.71*t)
                y+=([168,234,0,97,0,48,97,61,0,0,97,48,97][i])*math.sin(.81*t)
                y=max(-415,min(416,y))
                z+=18*math.sin(t)
                if i==1:z+=55*math.cos(t)
                if i in (5,11):z+=51+41*math.sin(t*1.4)
            for q in ([0.] if i in (0,4,8) else [0.,.2,.33,.49,.73,.93]):
                xx,yy,zz=np.array([x,y,z])*(1-q*q*(3-2*q))+np.array([home[0],1630,-118])*q*q*(3-2*q)
                zz+=367*math.sin(math.pi*q)
                if yy>487:yy=144;zz=max(366.,zz)
                yield i,xx,yy,zz,34 if i<5 or i in (6,9,10,12) else 21
    for i,c in enumerate([q for q in json.loads((r/'SourceArt/Fireline/Site.json').read_text(encoding='utf-8-sig')) if q['kind']=='Cache']):
        yield 13+i,c['y']*100,c['x']*100,110,34
arr=np.array(list(spawn()))
assert set(arr[:,0])==set(range(16))
xy=arr[:,1:3]
zf=floor(xy,arr[:,3]+15,915)
zf[zf==-10000]=0
obj=np.column_stack((xy,zf+arr[:,4]))
idx=np.sort(np.unique(np.round(np.column_stack((arr[:,0],obj)),3),axis=0,return_index=True)[1])
arr,xy,obj=arr[idx],xy[idx],obj[idx]
# Multiple candidate eye heights, all rays aimed at the exact centre of the collectible.
near=np.zeros(len(obj),dtype=int)
for radius in (105,182,251):
    for a in np.arange(16)*math.pi/8:
        c=xy+np.array([math.cos(a),math.sin(a)])*radius
        eye=np.column_stack((c,np.full(len(c),165.)))
        valid=((c[:,0]>42)&(c[:,0]<8500)&(c[:,1]<539)&(c[:,1]>-616)&(np.linalg.norm(eye-obj,axis=1)<=328))
        valid&=clear(eye-[0,0,121],eye-[0,0,16],42)&clear(eye,obj)
        near+=valid
bad=np.where(near==0)[0]
if len(bad):raise AssertionError(obj[bad[:6]])
assert np.allclose(obj[-3:,2],104,atol=.08)
result=dict(scope='Sampled centre visibility from standing capsule columns. All 3 panels and 3 live barrels present. No path, animation, physics or button test.',
    hulls=len(ucx),samples=len(arr),angles=16,radii_cm=[105,182,251],lost=len(bad),min_views=int(near.min()),
    lockers=near[-3:].tolist(),by_source=[int(sum(arr[:,0]==i)) for i in range(16)])
(r/'Validation/LootAccess.json').write_text(json.dumps(result,indent=2)+'\n')
print('Static loot access:',len(arr),'samples',len(bad),'lost. Minimum',int(near.min()),'views. Locker views:',near[-3:].tolist())