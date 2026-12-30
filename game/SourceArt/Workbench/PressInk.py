import ast,json,math,re,struct,zlib
from pathlib import Path
import numpy as np
here=Path(__file__).resolve().parent
root=here.parents[1]
src=root/'SourceArt'
tree=ast.parse((root/'Tests/PierPaths.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('fbx','hull','art')]
exec(compile(tree,'PierPaths.py','exec'))
def tris(f):
    [((_,_),data)]=fbx(f,True)
    v=data['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    idx=data['PolygonVertexIndex']
    return v[np.where(idx<0,-1-idx,idx)].reshape(-1,3,3)
def plane(t):
    n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); a=np.linalg.norm(n,axis=1)
    return n/np.maximum(1e-8,a[:,None]),a/2
# Interpolate on the two actual (sometimes noncoplanar) triangles of each tagged pier surface.
from PIL import Image,ImageDraw
dest=src/'Shore'
T=art()
ink=np.asarray(Image.open(dest/'T_E_Writ.png'))[...,3]>133
records={}
surface=[]
rays=[]
def quad(label,i,j,uv,view,shift,reverse=False):
    a,b=T[i],T[j]
    # quads: first face BR TL BL; second BR TR TL. Office: BL TR TL; BL BR TR.
    assert np.linalg.norm(a[0]-b[0])+np.linalg.norm(a[1]-b[2])<.01
    pairs=[[(1,1),(0,0),(0,1)],[(1,1),(1,0),(0,0)]] if not reverse else [[(0,1),(1,0),(0,0)],[(0,1),(1,1),(1,0)]]
    left,top,w,h=uv
    for m,k in enumerate([i,j]):
        U=np.array(pairs[m])*[w,h]+[left,top]
        p=T[k]
        if label=='Office':
            # This is an enamel plate sitting over two riveting patches, above the foot of the ramp.
            s=T[j][0];d1=T[j][1]-s;d2=T[i][2]-s
            p=np.array([s+d1*(.053+.864*x)+d2*(.58+.436*(1-y)) for x,y in pairs[m]])
        if label=='Pier':
            # Keep both the fish and the battery clear of the tyre near x=962.
            s=T[i][0];d1=T[i][2]-s;d2=T[j][1]-s
            p=np.array([s+d1*(.035+.58*(1-x))+d2*(.15+.699*(1-y)) for x,y in pairs[m]])
        surface.append({'face':k,'tag':label,'xyz':(p+np.array(view)*shift).round(6).tolist(),'uv':U.tolist()})
    v=np.mean(T[[i,j]],(0,1));rays.append([label,v.tolist(),view,shift])
quad('Office',8051,111041,(2104,8,1960,785),(-1,0,0),8.75,True)
quad('Pier',8536,111702,(2,1540,2040,498),(0,-1,0),1.39)
quad('Rampart',9848,113510,(2112,821,1961,451),(0,-1,0),1.81)
quad('Waybill',30704,139342,(2100,1311,1970,710),(-1,0,0),.94)
records['Stencil']=surface
p=tris(src/'Surge/SM_S_Peel.fbx')
n,area=plane(p)
front=(n[:,0]>.12)&(area>.002)
q=p[front]
coverage=[]
for tile in range(6):
    r=2-tile//2;l=tile%2
    # Taper the painted field to respect the torn bottom edges on the game mesh.
    v=(17.22-q[:,:,2])/37.25
    u=(q[:,:,1]+19.03+5.25*v)/42.
    usr=np.stack((l*1024+u*1024,r*512+v*512),axis=2)
    polys=[];visible=Image.new('1',(1024,512))
    for i,(xyz,b) in enumerate(zip(q,usr)):
        ImageDraw.Draw(visible).polygon([tuple(c) for c in b-[l*1024,r*512]],1)
        # Keep all fragments in their own atlas rectangle, including the slivers near the torn edge.
        b=np.clip(b,[l*1024+4,r*512+4],[l*1024+1020,r*512+508])
        if abs(np.linalg.det((b[1:]-b[:1])))<.12:continue
        polys.append({'xyz':(xyz-[.32,0,0]).round(6).tolist(),'uv':b.round(4).tolist()})
    a=ink[r*512:r*512+512,l*1024:l*1024+1024]
    frac=(np.asarray(visible)&a).sum()/a.sum()
    coverage.append(round(float(frac),6))
    records['Skin%d'%tile]=polys
(dest/'Press.json').write_text(json.dumps(records,separators=(',',':')))
print('Projecting 4 murals, 6 individual panel pieces',coverage)
(root/'Validation/ShorePress.json').write_text(json.dumps({'atlas_coverage':coverage,'seats':rays,'total_tris':sum(map(len,records.values()))},indent=1))
