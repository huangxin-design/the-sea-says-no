"""Probe the pier launch and camera clearance against exported FBX data. No engine calls."""
import json, math, struct, zlib
import numpy as np
from pathlib import Path
p=Path(__file__).resolve().parent
root=p.parent
src=root/'SourceArt'
ue=json.loads((root/'Validation/UE_Static.json').read_text(encoding='utf-8-sig'))
setup=json.loads((src/'Fireline/Site.json').read_text(encoding='utf-8-sig'))
def fbx(source,all=False):
    f=source.open('rb')
    assert f.read(23).startswith(b'Kaydara FBX Binary')
    ver=struct.unpack('<I',f.read(4))[0]
    header=struct.Struct('<QQQB' if ver>=7500 else '<IIIB')
    def get(size):
        return struct.unpack('<'+size,f.read(struct.calcsize('<'+size)))[0]
    def prop():
        code=f.read(1).decode()
        if code in 'CYILFD':return get(dict(C='?',Y='h',I='i',L='q',F='f',D='d')[code])
        if code in 'SR':return f.read(get('I')).split(b'\x00')[0].decode(errors='replace')
        n,enc,size=struct.unpack('<III',f.read(12))
        data=f.read(size)
        if enc: data=zlib.decompress(data)
        return np.frombuffer(data,dtype=dict(f='f4',d='f8',i='i4',l='i8',b='?',c='u1')[code])
    def children(end):
        while f.tell()<end:
            e,count,size,m=header.unpack(f.read(header.size))
            if not e: return
            key=f.read(m).decode()
            if key in ['Objects','Connections','Properties70','Geometry','Model','P','Vertices','PolygonVertexIndex','C']:
                values=[prop() for _ in range(count)]
                if key not in ['Geometry','Model'] or (values[2]=='Mesh' and (all or values[1].startswith('UCX'))):
                    yield key,values,list(children(e))
            f.seek(e)
    nodes=list(children(source.stat().st_size))
    models={};g={};mapping={}
    for k,v,z in nodes:
        if k=='Objects':
            for w,pr,ch in z:
                if w=='Model':models[pr[0]]=(pr[1],{u[0]:u[4:] for _,_,a in ch for _,u,_ in a})
                if w=='Geometry':g[pr[0]]=(pr[1],{t:u[0] for t,u,_ in ch if u})
        if k=='Connections':
            mapping.update({val[1]:val[2] for _,val,_ in z if val[0]=='OO'})
    f.close()
    return [(models[mapping[id]],d) for id,(tag,d) in g.items()]
raw=fbx(src/'Print/SM_Run_Pier.fbx')


def hull(data,offset=(0,0,0),yaw=0):
    (tag,settings),mesh=data
    v=mesh['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    a=math.radians(yaw)
    c,s=math.cos(a),math.sin(a)
    v=v@np.array([[c,s,0],[-s,c,0],[0,0,1]])+offset
    planes=[];f=[]
    for i in mesh['PolygonVertexIndex']:
        f.append(int(i if i>=0 else -1-i))
        if i>=0: continue
        p,q,r=v[f[:3]]
        n=np.cross(q-p,r-p)
        n=n/np.linalg.norm(n)
        h=n@p
        if n@v.mean(0)>h:n,h=-n,-h
        assert np.max(v@n-h)<.02,tag
        planes.append([*n,h]); f=[]
    return np.array(planes)
hulls={rec[0][0][-2:]:hull(rec) for rec in raw}
fixtures=ue['interaction']['fixtures']
for r,xyz in zip(fixtures,setup):
    col=fbx(src/f'Fireline/SM_F_{xyz["kind"]}.fbx')
    assert len(col)==1
    hulls[r['key'][9:]]=hull(col[0],(xyz['y']*100,xyz['x']*100,xyz['z']*100),xyz['yaw'])
assert len(hulls)==64
def art():
    obj=next(d for d in fbx(src/'Print/SM_Run_Pier.fbx',True) if not d[0][0].startswith('UCX'))
    (name,model),mesh=obj
    v=mesh['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    idx=mesh['PolygonVertexIndex']
    assert (idx[2::3]<0).all() and (idx[:2]>=0).all()
    ts=v[np.where(idx<0,-1-idx,idx).reshape(-1,3)]
    return ts

t=art();lo=t.min(1);hi=t.max(1)
def capsule(a,b,T,r=34,n=55):
    a=np.array(a);b=np.array(b)
    u=np.linspace(0,1,n)[:,None]
    pts=a*(1-u)+b*u
    pts[:,2]+=490.*T*T*u[:,0]*(1-u[:,0])
    hit=[]
    for key,planes in hulls.items():
        if key in ('06_Cap','13_Cap'):continue
        nr=planes[:,:3];h=planes[:,3]+r+(96-r)*np.abs(nr[:,2])
        touch=(pts@nr.T<=h).all(1)
        if touch.any():hit.append([key,float(u[np.argmax(touch),0])])
    return hit,pts
def mesh_clearance(pts, radius=34, halfheight=96):
    # A vertical segment swept by a ball. For a triangle intersecting the height slab,
    # test its clipped edges against the axis, then both spherical caps against its face.
    stem = halfheight-radius
    low=pts.min(0)-[radius,radius,halfheight]; high=pts.max(0)+[radius,radius,halfheight]
    loc=((hi>=low).all(1)&(lo<=high).all(1))
    L=lo[loc];H=hi[loc];ts=t[loc]
    a0=np.flatnonzero(loc)
    def clip(P,d,v,b,c):
        if abs(d[2])<1e-12:
            return (b,c) if abs(P[2])<=v else (2.,1.)
        e=(-v-P[2])/d[2];f=(v-P[2])/d[2]
        return (max(min(e,f),b), min(max(e,f),c))
    out=[]
    def dot(v):return v@v
    for j,p0 in enumerate(pts):
        near=(H>=p0-[radius,radius,halfheight]).all(1)&(L<=p0+[radius,radius,halfheight]).all(1)
        for ix in np.flatnonzero(near):
            tri=ts[ix]-p0
            best=float("inf")
            for i,a in enumerate(tri):
                d=tri[(i+1)%3]-a
                b,c=clip(a,d,stem,0.,1.)
                if c>=b:
                    dd=dot(d[:2])
                    u=b if dd<1e-10 else max(b,min(c,-a[:2]@d[:2]/dd))
                    best=min(best,dot(a[:2]+d[:2]*u))
                for z in (-stem,stem):
                    q=a-np.array([0.,0.,z])
                    u=max(0.,min(1.,-q@d/max(1e-12,dot(d))))
                    best=min(best,dot(q+d*u))
            a,b,c=tri; n=np.cross(b-a,c-a);nn=dot(n)
            if nn>1e-13:
                # Minimize distance to the plane over the interior segment.
                z=max(-stem,min(stem,a@n/n[2])) if abs(n[2])>1e-12 else 0.
                for z in (z,stem,-stem):
                    q=np.array([0.,0.,z])
                    dist=(q-a)@n
                    pt=q-n*(dist/nn)
                    if all(np.cross(tri[(ii+1)%3]-v,pt-v)@n>=-1e-6 for ii,v in enumerate(tri)):
                        best=min(best,dist**2/nn)
            if best<radius*radius-.001:out.append([j,int(a0[ix]),round(math.sqrt(best)-radius,2)])
    return out
# Check the launch corridor after the spring has centered the player. Units are centimetres.
move=(root/'Source/Dock07Run/Magnet.cpp').read_text(encoding='utf-8')
assert all(k in move for k in ('Time=1.355','2510,-1017,298','Abs(P.X-2350)<=90','Abs(P.Y+220)>3'))
out=[]
for x in (2260,2305,2350,2395,2440):
    for y in (-223,-220,-217):
        origin=[x,y,98]
        obstacle, path=capsule(origin,[2510,-1017,298],1.355,r=34,n=821)
        visual=mesh_clearance(path)
        eye=mesh_clearance(path+[0,0,69],8,8)
        assert not eye,(origin,eye)
        if y==-220:assert not visual,(origin,visual)
        out.append(dict(start=origin, hulls=obstacle, art=visual, eye=eye))
        assert not obstacle,(origin,obstacle)
report=dict(origin='UCX + static mesh data',g_cm=980,seconds=1.355,points=821, eye_radius=8,
            excluded=['06_Cap','13_Cap'],end=[2510,-1017,298],capsule=[34,96],
            runs=out, maxZ=round(float(np.max(path[:,2])),2))
print('Checked',len(out),'launches,',len(hulls),'input hulls, mesh contacts',sum(len(v['art']) for v in out))
(root/'Validation/Lift.json').write_text(json.dumps(report,indent=2))
