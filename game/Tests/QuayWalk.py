import ast,json,math,re,struct,zlib
from pathlib import Path
import numpy as np
here=Path(__file__).resolve().parent
root=here.parent
src=root/'SourceArt'
tree=ast.parse((root/'Tests/PierPaths.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('fbx','hull','art')]
exec(compile(tree,'PierPaths.py','exec'))
from collections import deque
def old():
    raw=fbx(src/'Print/SM_Run_Pier.fbx')
    hulls={rec[0][0][-2:]:hull(rec) for rec in raw}
    for i,xyz in enumerate(json.loads((src/'Fireline/Site.json').read_text(encoding='utf-8-sig'))):
        if i in (5,12):continue
        col=fbx(src/f'Fireline/SM_F_{xyz["kind"]}.fbx')
        hulls['F'+str(i)]=hull(col[0],(xyz['y']*100,xyz['x']*100,xyz['z']*100),xyz['yaw'])
    return hulls
def scan(hulls,region,step,walkable,start):
    # Measure horizontal footprint at player capsule scale. Project raised routes once.
    # For slopes use the height of the load-bearing upper plane, not the base slab.
    x1,y1,x2,y2=region
    x,y=np.meshgrid(np.arange(x1+step*.5,x2,step),np.arange(y1+step*.5,y2,step))
    ground=np.full(x.shape,-1e4)
    for k in walkable:
        poly=hulls[k]
        a=np.broadcast_to(np.inf,x.shape).copy()
        for A,B,C,D in np.unique(np.round(poly,8),axis=0):
            if C>1.e-6:np.minimum(a,(D-A*x-B*y)/C,out=a)
            elif C>-.000001:a[A*x+B*y>D+1.e-5]=-1.e4
        for A,B,C,D in poly:
            if C<-1e-6:a[A*x+B*y+C*a>D+.002]=-1.e4
        np.maximum(a,ground,out=ground)
    z=ground+98.
    blocked=ground < -80
    for k,poly in hulls.items():
        if k in walkable:continue
        # Crop the common axis-aligned cases to each hull before testing its bevels.
        q=np.unique(np.round(poly,7),axis=0)
        def crop(col,anchor,n):
            lo,hi=0,n
            for plane in q:
                sign=plane[col]
                if abs(sign)!=1 or np.count_nonzero(plane[:3])!=1:continue
                edge=((plane[3]+34)/sign-anchor)/step
                if sign<0:lo=max(lo,int(edge)-1)
                else:hi=min(hi,int(edge)+2)
            return slice(lo,max(lo,hi))
        sl=(crop(1,y1,x.shape[0]),crop(0,x1,x.shape[1]))
        keep=~blocked[sl]
        # Minkowski expansion by 34 cm sphere + vertical 62 cm stem (conservative at corners).
        for A,B,C,D in q:
            keep &= A*x[sl]+B*y[sl]+C*z[sl] < (D+34+62*abs(C)-.0001)
        blocked[sl] |= keep
    reachable=np.zeros(x.shape,bool)
    def seed(p):return (int((p[1]-y1)//step),int((p[0]-x1)//step))
    i0,j0=seed(start)
    assert not blocked[i0,j0], (start,ground[i0,j0])
    stack=deque([(i0,j0)]);reachable[i0,j0]=True
    # Only walkable slopes or steps. Exclude any jump-only perches, containers and sea.
    H,W=x.shape
    while stack:
        i,j=stack.popleft()
        for ii,jj in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if ii<0 or jj<0 or ii>=H or jj>=W or reachable[ii,jj] or blocked[ii,jj]:continue
            if abs(ground[i,j]-ground[ii,jj])>43:continue
            reachable[ii,jj]=True
            stack.append((ii,jj))
    return float(reachable.sum()*step*step/10000),reachable,ground,seed
def baseline():
    a=old()
    # Restore the original shutter position for the reference footprint.
    a['02'][:,3]+=a['02'][:,0]*11900
    return a
def shape(x0,y0,x1,y1,z0,z1,base):
    s=(z1-z0)/(x1-x0)
    q=np.array([[-1.,0,0,-x0],[1,0,0,x1],[0,-1,0,-y0],[0,1,0,y1],[0,0,-1,-base],[-s,0,1,z0-s*x0]],float)
    q[-1]/=math.sqrt(1+s*s)
    return q
def expanded(plan):
    a=old()
    decks=['00','05','06','07']
    for i,(x0,y0,x1,y1,h,k,kind) in enumerate(plan['decks']):
        key='D'+str(i)
        decks.append(key)
        a[key]=shape(x0,y0,x1,y1,h,k,-55)
    for i,wall in enumerate(plan['walls']):
        for j,(x0,y0,z0,x1,y1,z1) in enumerate(plan['rails'].get(str(i),[wall[1:]])):
            a['W%d_%d'%(i,j)]=shape(x0,y0,x1,y1,z1,z1,z0)
    fo=fbx(src/'Print/SM_Run_Pier.fbx')
    shutter=next(rec for rec in fo if rec[0][0].endswith('_02'))
    shutter_x=shutter[1]['Vertices'].reshape(-1,3)[:,1]*100
    assert abs(shutter_x.max()+11867)<1.1
    remaining={k:v for k,v in a.items() if k[0] in ('D','W')}
    for k in ('Breakers','Intake','Gantry'):
        for rec in fbx(src/('Quay/SM_Q_'+k+'.fbx')):
            planes=hull(rec)
            xyz=rec[1]['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
            matches=[key for key,q in remaining.items() if len(q)==6 and
                np.max(np.abs((xyz@q[:,:3].T-q[:,3]).max(0)))<.13]
            assert len(matches)==1,(k,rec[0][0],matches)
            key=matches[0]
            del remaining[key]
            a[key]=planes
    assert not remaining
    return a,decks
def verify(plan,step):
    a=baseline()
    area0=scan(a,(0,-1280,8600,740),step,('00','05','06','07'),(118,-118))[0]
    h,d=expanded(plan)
    area,ok,z,at=scan(h,(-11900,-2300,8600,2120),step,d,plan['spawn'])
    for p in plan['home']+[[8088,32],[-10031,-1360],[-6030,-515],[-6754,1553],[-2360,-1402]]:
        assert ok[at(p)],p
    for p in plan['tools']:assert ok[at((p[0]-123,p[1]))],p
    return dict(grid_cm=step,original_m2=round(area0,2),area_m2=round(area,2),ratio=round(area/area0,4),main_axis_m=205)
if __name__=='__main__':
    import sys
    plan=json.loads((src/'Quay/Plan.json').read_text(encoding='utf8'))
    reports=[verify(plan,k) for k in ([int(sys.argv[1])] if len(sys.argv)>1 else (10,5))]
    print(reports)
    if len(reports)>1:
        assert all(3.95<=q['ratio']<=4.12 for q in reports)
        (root/'Validation/QuayArea.json').write_text(json.dumps(reports,indent=2))
