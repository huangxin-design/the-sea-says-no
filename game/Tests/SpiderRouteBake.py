"""Bake the pier walk grid from UCX hulls. Default is a read-only comparison.
--write updates SpiderRoute.inl. --hulls PATH exports the standalone test input.
"""
import argparse,ast,json,math,re,struct,zlib
from collections import deque
from pathlib import Path
import numpy as np
here=Path(__file__).resolve().parent
root=here.parent
src=root/'SourceArt'
code=root/'Source/Dock07Run'
# Load just the file-format reader, without running the launcher-study report.
tree=ast.parse((root/'Tests/PierPaths.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('fbx','hull')]
exec(compile(tree,'PierPaths.py','exec'))

pier={rec[0][0][-2:]:rec for rec in fbx(src/'Print/SM_Run_Pier.fbx')}
hulls={k:hull(rec) for k,rec in pier.items()}
# A sphere on a bevel can clear the corner where expanded box planes overlap.
# Add support planes from the actual ramp/deck vertices to keep both joins open.
for k in ('05','06','07'):
    v=pier[k][1]['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    n=np.array([[0.,0,1],[-1,0,4],[1,0,4]])
    n/=np.linalg.norm(n,axis=1)[:,None]
    hulls[k]=np.vstack([hulls[k],np.column_stack((n,(n@v.T).max(1)))])
site=json.loads((src/'Fireline/Site.json').read_text(encoding='utf-8-sig'))
for i,r in enumerate(site,1):
    hulls['%02d_%s'%(i,r['kind'])]=hull(fbx(src/f"Fireline/SM_F_{r['kind']}.fbx")[0],(r['y']*100,r['x']*100,r['z']*100),r['yaw'])
assert len(hulls)==64
plan=json.loads((src/'Quay/Plan.json').read_text(encoding='utf8'))
for key in ['Breakers','Intake','Gantry']:
    for rec in fbx(src/('Quay/SM_Q_'+key+'.fbx')):
        h=hull(rec)
        # Approximate the rounded lip where a sloped collision volume meets a flat slab.
        v=rec[1]['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
        if v[:,2].min()< -54.9 and v[:,2].max()>1:
            n=np.array([[0.,0,1],[-.28,0,1],[.28,0,1],[-.35,0,1],[.35,0,1]])
            n/=np.linalg.norm(n,axis=1)[:,None]
            h=np.vstack([h,np.column_stack((n,(n@v.T).max(1)))])
        hulls[rec[0][0]]=np.unique(np.round(h,7),axis=0)
assert len(hulls)==64+len(plan['walls'])+len(plan['decks'])+sum(len(r)-1 for r in plan['rails'].values())

source=(code/'Breakable.cpp').read_text(encoding='utf-8-sig')
centers=[np.fromstring(v,sep=',') for v in re.findall(r'FVector\(([-.,\d]+)\)',source.split('Centers[]={')[1].split('};')[0])]
half=np.fromstring(re.search(r'FVector Half\(([-.,\d]+)\)',source)[1],sep=',')
short=float(re.search(r'W.Scale=FVector\(1,1,i==2\?([.\d]+)',source)[1])
assert len(centers)==3 and 'Face(0,i?0:90,0)' in source
normals=np.vstack((np.eye(3),-np.eye(3)))
for i,(c,e) in enumerate(zip(centers,[half[[1,0,2]],half,half*[1,1,short]])):
    hulls['wall'+str(i)]=np.column_stack((normals,normals@c+np.tile(e,2)))
caps=sorted((q['y'],'%02d_Cap'%i) for i,q in enumerate(site,1) if q['kind']=='Cap')
dynamic=['wall0','wall1','wall2']+[name for x,name in caps]
assert len(dynamic)==8
bits={name:1<<i for i,name in enumerate(dynamic)}
step,x0,y0=50,-11800,-2025
x,y=np.meshgrid(np.arange(x0,8522,step),np.arange(y0,1926,step))
z=40.5+np.clip(np.minimum((x-600)/4,(3700-x)/4),0,200)*(y<-620)
within=(x>=0)&(y>=-1180)&(y<=562)
for x1,y1,x2,y2,h1,h2,surface in plan['decks']:
    m=(x>=x1)&(x<=x2)&(y>=y1)&(y<=y2)
    within|=m
    z[m]=np.maximum(z[m],40.5+h1+(h2-h1)*(x[m]-x1)/(x2-x1))
p=np.stack([x,y,z],axis=2)
rows,cols=x.shape
# Inflate by an extra 5 cm for graph nodes. Verify each candidate edge with
# continuous clipping at 33 cm to catch oblique corners between adjacent nodes.
def occupancy(g):
    phi=p@g[:,:3].T-g[:,3]
    bad=(phi<=37).all(2)
    for axis in (0,1):
        heights=np.moveaxis(phi,axis,0)
        mask=np.moveaxis(bad,axis,0)
        start=heights[:-1]-33
        v=heights[1:]-heights[:-1]
        rise=v>1.e-8;fall=v< -1.e-8
        bound=-start/np.where(fall|rise,v,1.)
        lo=np.where(fall,bound,0.).max(2).clip(0,None)
        hi=np.where(rise,bound,1.).min(2).clip(None,1)
        blocked=(lo<=hi)&~((~(rise|fall))&(start>0)).any(2)
        mask[:-1]|=blocked&~mask[1:]
    return bad
fixed=np.logical_or.reduce([occupancy(g) for k,g in hulls.items() if k not in bits])
fixed|=~within
# A vertical deck edge cannot be climbed by crossing the non-ramp side.
for xa,ya,xb,yb,h,k,surface in plan['decks']:
    if not (h or k):continue
    fixed|=(x>=xa)&(x<=xb)&((abs(y-ya)<37)|(abs(y-yb)<37))&(h+(k-h)*(x-xa)/(xb-xa)>0)
# Discard disconnected pockets between double walls that the player cannot reach.
def islands(mask):
    rest=~mask
    i,j=(100-x0)//step,(-125-y0)//step
    assert rest[j,i]
    q=deque([(i,j)]);rest[j,i]=False
    while q:
        i,j=q.popleft()
        for a,b in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if 0<=a<cols and 0<=b<rows and rest[b,a] and abs(z[b,a]-z[j,i])<23:
                rest[b,a]=False;q.append((a,b))
    return rest
fixed|=islands(fixed)
layers=[(0,fixed)]+[(bits[k],occupancy(hulls[k])&~fixed) for k in dynamic]
# Merge identical horizontal runs into compact rectangles.
def compress(mask):
    rects=[]
    for j,row in enumerate(mask):
        for i,k in np.where(np.diff(np.r_[False,row,False]))[0].reshape(-1,2):
            r=next((v for v in rects if v[0]==i and v[2]==k-1 and v[3]==j-1),None)
            if r:r[3]=int(j)
            else:rects.append([int(i),int(j),int(k-1),int(j)])
    return rects
rects=[]
for bit,layer in layers:
    decoded=np.zeros_like(layer)
    for i,j,k,m in compress(layer):
        rects.append((i,j,k,m,bit))
        decoded[j:m+1,i:k+1]=True
    assert np.array_equal(decoded,layer)

def reach(active):
    free=~np.logical_or.reduce([layer for bit,layer in layers if not bit or bit&active])
    starts=[(3810,81),(5100,-75),(-9080,102),(-2510,-28),(-6088,-379),(-11552,-118)]
    for xx,yy in starts:assert free[round((yy-y0)/step),round((xx-x0)/step)]
    i0,j0=(100-x0)//step,(-125-y0)//step
    total=int(free.sum());q=deque([(i0,j0)]);free[j0,i0]=False
    while q:
        i,j=q.popleft()
        for a,b in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if 0<=a<cols and 0<=b<rows and free[b,a] and abs(z[b,a]-z[j,i])<23:
                free[b,a]=False;q.append((a,b))
    assert not free.any(),p[free][:5]
    return total
keep=(code/'Threat.h').read_text(encoding='utf-8-sig').split('bool DockKeepCan(')[1].split('}')[0]
live=7+sum(8<<int(i) for i in re.findall(r'Index==(\d+)',keep))
assert live==175, 'Update the standalone initial mask when the capacitor layout changes'
counts={active:reach(active) for active in range(256) if not active&~live}
output='// Generated by Tests/SpiderRouteBake.py from Dock 07 UCX collision. UE centimetres.\n'
output+=f'constexpr int Step={step}, X0={x0}, Y0={y0}, Cols={cols}, Rows={rows};\n'
output+='// Inclusive x0,y0,x1,y1, live blocker bit (0 means static).\n'
output+='constexpr unsigned short Rects[][5]={\n'
for i in range(0,len(rects),5):
    output+='    '+','.join('{%d,%d,%d,%d,%d}'%r for r in rects[i:i+5])+',\n'
output+='};\n'
args=argparse.ArgumentParser()
args.add_argument('--write',action='store_true');args.add_argument('--hulls',type=Path)
opt=args.parse_args()
dst=code/'SpiderRoute.inl'
if opt.write:dst.write_text(output,encoding='utf-8')
assert dst.read_text(encoding='utf-8-sig')==output,'Re-bake SpiderRoute.inl with --write'
if opt.hulls:
    with opt.hulls.open('w',encoding='ascii') as stream:
        print(len(hulls),file=stream)
        for name,g in hulls.items():
            print(name,bits.get(name,0),len(g),file=stream)
            np.savetxt(stream,g,fmt='%.12g')
print(json.dumps(dict(ucx=len(hulls)-3,panels=3,rows=rows,cols=cols,bytes=len(rects)*10,states=len(counts),reachable=[counts[live],counts[0]])))
