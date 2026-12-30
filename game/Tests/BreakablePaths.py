"""Offline geometry checks. Read exported FBX and source only, no engine calls."""
import ast,json,math,re,struct,zlib
from pathlib import Path
import numpy as np
here=Path(__file__).resolve().parent
root=here.parent
src=root/'SourceArt'
code=root/'Source/Dock07Run'
# Load just the file-format reader, without running the launcher-study report.
tree=ast.parse((root/'Tests/PierPaths.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('fbx','hull','art')]
exec(compile(tree,'PierPaths.py','exec'))
t=art();lo=t.min(1);hi=t.max(1)
hulls={rec[0][0][-2:]:hull(rec) for rec in fbx(src/'Print/SM_Run_Pier.fbx')}
site=json.loads((src/'Fireline/Site.json').read_text(encoding='utf-8-sig'))
for i,r in enumerate(site,1):
    hulls['%02d_%s'%(i,r['kind'])]=hull(fbx(src/f"Fireline/SM_F_{r['kind']}.fbx")[0],(r['y']*100,r['x']*100,r['z']*100),r['yaw'])
assert len(hulls)==64
def intersects(a,b,planes,radius=0,height=0):
    n=planes[:,:3];dist=planes[:,3]-n@a+radius+abs(n[:,2])*max(0,height-radius)
    z=n@(np.array(b)-a)
    if np.any((abs(z)<1e-10)&(dist<0)):return False
    up=z>1e-10;down=z< -1e-10
    return (dist[down]/z[down]).max(initial=0.)<=(dist[up]/z[up]).min(initial=1.)
def blockers(a,b,r=0,h=0):
    return [key for key,planes in hulls.items() if intersects(a,b,planes,r,h)]
def box(c,e):
    n=np.vstack((np.eye(3),-np.eye(3)))
    return np.column_stack((n,n@c+np.tile(e,2)))

# Derive placement, dimensions and mesh scale from the gameplay translation unit.
cpp=(code/'Breakable.cpp').read_text(encoding='utf-8-sig')
def vector(label):
    found=re.search(re.escape(label)+r'\(([-.,\d]+)\)',cpp)
    assert found,label
    return np.fromstring(found[1],sep=',')
half=vector('FVector Half')
centers=np.array([np.fromstring(v,sep=',') for v in re.findall(r'FVector\(([-.,\d]+)\)',cpp.split('Centers[]={')[1].split('};')[0])])
assert 'Face(0,i?0:90,0)' in cpp and centers.shape==(3,3)
assert 'FDockPanel Panels[3]' in (code/'FirstShift.h').read_text(encoding='utf-8-sig')
scale=float(re.search(r'W.Scale=FVector\(1,1,i==2\?([.\d]+):1.\)',cpp)[1])
extents=[half[[1,0,2]],half,half*[1,1,scale]]
walls=[box(c,e) for c,e in zip(centers,extents)]
for c,e in zip(centers,extents):
    # Ignore painted ground film up to 1.5 cm. Test an extra centimetre on all sides.
    assert not np.any((hi>c-e+[-1,-1,1.5]).all(1)&(lo<c+e+1).all(1)),c
    for name,g in hulls.items():
        n=g[:,:3]
        assert not np.all(n@c<g[:,3]+abs(n)@e-.1),(name,c)
assert all(s in cpp for s in ('SpawnActor<AActor>()','NewObject<UBoxComponent>(W.Stop)',
    'ECC_Visibility,ECR_Block','ECC_Pawn,ECR_Block','SetActorEnableCollision(false)','W.Stop->Destroy()',
    'W.Frame->DestroyComponent()','W.Shutter->DestroyComponent()','Tile.Skin->DestroyComponent()',
    'InitBoxExtent(DockBreach::Half*W.Scale)','Extent=DockBreach::Half*W.Scale',
    'FrameScale*W.Scale','ShutterScale*FVector(W.Scale.Z,1,1)','Local*W.Scale',
    'TileScale*W.Scale*FMath::Min','TileScale*W.Scale);'))

# Orthographic steel silhouette. Each sample represents a square centimetre.
def piece(part,scale,offset,pitch=False):
    [((_,_),data)]=fbx(src/f'Surge/SM_S_{part}.fbx',True)
    v=data['Vertices'].reshape(-1,3)[:,[1,0,2]]*100*scale
    if pitch:v=v[:,[2,1,0]]*[-1,1,1]
    v+=offset
    indices=data['PolygonVertexIndex']
    assert (indices[2::3]<0).all()
    return v[np.where(indices<0,-1-indices,indices)].reshape(-1,3,3)
masks=[piece('Ward',vector('FVector FrameScale'),[3.5,0,0]),piece('Lift',vector('FVector ShutterScale'),[7.5,0,0],True)]
for j in range(6):
    masks.append(piece('Peel',vector('FVector TileScale'),[-9.5,41.5 if j%2 else -41.5,3.5+(j//2-1)*61]))
def draw(ts,depth):
    offset=np.array(depth.shape)*.5
    for verts in ts:
        mn=(verts[:,1:].min(0)+offset).astype(int)
        mx=(verts[:,1:].max(0)+offset).astype(int)
        y,z=np.mgrid[mn[0]:mx[0]+1,mn[1]:mx[1]+1]
        a,b,c=verts
        B=b-a;C=c-a
        det=B[1]*C[2]-B[2]*C[1]
        if abs(det)<1e-6:continue
        y0=y+.5-offset[0]-a[1];z0=z+.5-offset[1]-a[2]
        u=(y0*C[2]-z0*C[1])/det
        v=(-y0*B[2]+z0*B[1])/det
        where=np.where((u>=0)&(v>=0)&(u+v<=1))
        x=a[0]+B[0]*u[where]+C[0]*v[where]
        depth[y[where],z[where]]=np.minimum(depth[y[where],z[where]],x)

assert np.array_equal(half,[15,105,107])
depth=np.full((210,214),100.)
for m in masks:
    assert np.all(abs(m)<=half)
    draw(m,depth)
assert not np.any(depth[8:-8,8:-8]>=100)
assert np.mean(depth<100)>.97
low=np.full((210,math.ceil(214*scale)),100.)
for m in masks:
    flat=m*[1,1,scale]
    assert np.all(abs(flat)<=extents[2])
    draw(flat,low)
assert not np.any(low[8:-8,8:-8]>=100)
assert np.mean(low<100)>.96

def shuts(a,b,r=0,h=0):
    return [j for j,w in enumerate(walls) if intersects(a,b,w,r,h)]
# All published paths use the same Pawn capsule. Sweeping the expanded boxes is
# conservative at the corners. Existing UE placement, not simulated live patrols.
plans={}
tree=ast.parse((root/'Tests/StaticLevel.py').read_text(encoding='utf-8-sig'))
for n in ast.walk(tree):
    if not isinstance(n,ast.Assign):continue
    lhs=n.targets[0]
    if isinstance(lhs,ast.Name) and lhs.id=='plans':
        plans.update({x.arg:ast.literal_eval(x.value) for x in n.value.keywords})
    if isinstance(lhs,ast.Subscript) and isinstance(lhs.value,ast.Name) and lhs.value.id=='plans':
        plans[ast.literal_eval(lhs.slice)]=ast.literal_eval(n.value)
assert len(plans)>=11
for name,points in plans.items():
    path=[[100*x,100*y,99.6+max(0,min(200,(x-6)*25,(37-x)*25))*(y< -6.2)] for y,x in points]
    for a,b in zip(path,path[1:]):assert not shuts(a,b,34,96),name
for x in (2260,2305,2350,2395,2440):
    for y in (-223,-220,-217):
        # Whole launch is bounded above by a 700 cm sweep of its horizontal projection.
        assert not shuts([x,y,300],[2510,-1017,300],34,700)
ue=json.loads((root/'Validation/UE_Static.json').read_text(encoding='utf-8-sig'))['interaction']
lanes=ue['lanes']
for key,d in lanes.items():
    a=d.get('standing_eye',d.get('eye'))
    b=lanes['patrol'+key[4:]]['centre'] if key.startswith('high') else d['centre']
    assert not shuts(a,b),key
for station in ue['stations']:assert not shuts(station['eye'],station['point'])
for item in ue['fixtures']:
    if 'eye' in item:assert not shuts(item['eye'],item['origin'])

# One deliberate breach on the catwalk, preserving the next clean firing angle.
eye=np.array([2540.,-915,365])
target=np.array([4140.,147,306])
assert not blockers(eye,target) and shuts(eye,target)==[0]
fwd=target-eye;fwd/=np.linalg.norm(fwd)
side=np.cross([0,0,1],fwd);side/=np.linalg.norm(side)
muzzle=target-46*fwd-side+9*np.cross(fwd,side)
assert not blockers(muzzle,eye-[0,0,33]) and shuts(muzzle,eye-[0,0,33])==[0]
# First squad, fully extended guard following the nominal firing lane.
guard=eye+(target-eye)*(3410-eye[0])/(target[0]-eye[0])
guard=np.clip(guard,[3243,-80,192],[3594,254,361])
face=guard-eye;face/=np.linalg.norm(face)
right=np.cross([0,0,1],face);right/=np.linalg.norm(right)
basis=np.array([face,right,np.cross(face,right)])
panel=guard-119*face
assert not intersects(basis@(eye-panel),basis@(target-panel),box([0,0,0],[13,163,108]))

# A 5.2 m crosscut, and a direct shot at the electric drum behind the lower shutter.
a,b,c,d=([4560,0,99.6],[4560,-245,99.6],[5080,-245,99.6],[5080,0,99.6])
for p,q,hit in ((a,b,[]),(b,c,[1]),(c,d,[])):
    assert not blockers(p,q,34,96) and shuts(p,q,34,96)==hit
assert blockers([4560,-245,165],[5520,-251,62])==['13_Cap']
assert shuts([4560,-245,165],[5520,-251,62])==[1]
for r in (0,5,17,32,42):
    assert shuts([6230,25,310],[4560,-245,132],r,r)==[1]

# Entrance. A stationary body makes the lead term zero. Use actual barrel and
# socket offsets with a nominal facing. Rolling and interpolation are not simulated.
actor=(code/'PortAttacks.cpp').read_text(encoding='utf-8-sig')
shots=(code/'EnemyShot.h').read_text(encoding='utf-8-sig')
assert all(q in actor for q in ('TraceWorld(A,B,Wall,nullptr,Size)','if(Id>=0) HitPanel(Id,S.Damage,Tip)',
    'FEnemyShot::Contact(','T<Wall.Time','Skill==EPortAttack::Beam?33:5'))
assert 'Saw?42.f:17.f' in shots and 'Saw?1540.:1340.' in shots
assert 'FVector(-53,0,8)' in (code/'Hardpoints.h').read_text(encoding='utf-8-sig')
assert np.allclose(centers[2]-extents[2],[590,55,0])
for x in (687,807):
    for y in (-386.5,-130.5):
        for z in (149,257):
            assert not shuts([118,-118,165],[x,y,z])
walk=[[539,0,99.6],[539,317,99.6],[675,317,99.6],[675,0,99.6]]
for a,b in zip(walk,walk[1:]):
    assert not blockers(a,b,34,96) and not shuts(a,b,34,96)
assert not blockers([539,160,99.6],[675,160,99.6],34,96)
assert shuts([539,160,99.6],[675,160,99.6],34,96)==[2]

def contact(a,b,center,extent,radius):
    # First contact of a swept sphere and a box, or an upright capsule when
    # X and Y extents are zero. Distance is convex along this segment.
    def distance(u):
        v=np.maximum(abs(a+(b-a)*u-center)-extent,0)
        return v@v
    l,h=0.,1.
    for _ in range(45):
        i=(l*2+h)/3;j=(l+2*h)/3
        if distance(i)<=distance(j):h=j
        else:l=i
    if distance(h)>radius**2:return 2.
    l=0.
    for _ in range(42):
        mid=(l+h)/2
        if distance(mid)>radius**2:l=mid
        else:h=mid
    return h
def ball(player,crt):
    eye=player+[0,0,69]
    forward=crt-eye;forward/=np.linalg.norm(forward)
    right=np.cross([0,0,1],forward);right/=np.linalg.norm(right)
    up=np.cross(forward,right)
    origin=crt-53*forward+8*up
    weak=crt-48*forward+8*up
    aim=player+[0,0,5]
    assert not shuts(weak,eye) and not blockers(weak,eye)
    assert not blockers(origin,aim,17,17)
    wall=contact(origin,aim,centers[2],extents[2],17)
    body=contact(origin,aim,player,[0,0,62],51)
    assert body<1
    return wall<body,origin,aim,wall,body
here_body=np.array(walk[1]);home=np.array(lanes['patrol1']['centre'])
safe,start,aim,hit_wall,hit_body=ball(here_body,home)
assert safe and not ball(np.array(walk[0]),home)[0]
blocked=sum(int(ball(here_body,home+[x,y,z])[0]) for x in (-86,0,86) for y in (-168,0,168) for z in (-18,0,18))
assert blocked>=14
ms=np.linalg.norm(start-aim)/1.34
entry=dict(half=extents[2].round(2).tolist(),height_scale=scale,front_pct=round(np.mean(low<100)*100,2),
    center_route_clearance_cm=21,body=here_body.tolist(),source=start.round(2).tolist(),aim=aim.tolist(),
    wall_hit_ms=round(hit_wall*ms,1),uncovered_body_ms=round(hit_body*ms,1),
    blocked_of_27_static_offsets=blocked,open_body=walk[0],after_break_crosscut_cm=136)

print(json.dumps(dict(scope='offline FBX and source geometry, no game execution',
    centers=centers.tolist(),extent=half.tolist(),tris_per_panel=sum(map(len,masks)),
    frontal_percent=round(100*np.mean(depth<100),2),inner_gaps_cm2=0,
    fixed_hulls=len(hulls),pier_triangles=len(t),published_paths=len(plans),original_sightlines=len(lanes),
    spring_launches=15,catwalk_eye=eye.tolist(),crosscut_cm=520,drum='13_Cap',
    incoming_radii_cm=[0,5,17,32,42],entry=entry),separators=(',',':')))
