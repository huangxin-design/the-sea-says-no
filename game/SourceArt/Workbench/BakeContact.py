"""Blender background build. Tight local query boxes for the moving parts, in UE centimetres."""
from pathlib import Path
import sys
import bpy, numpy as np, json
T=Path(__file__).resolve().parent
root=T.parents[1]
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
out=Path(args[0]).resolve() if args else root/'Saved/Contact'
out.mkdir(exist_ok=True,parents=True)
info={}
for f in ('UE_Meshes_Fireline','UE_Meshes_Surge','UE_Meshes_Rescue','UE_Meshes_Storm'):
    info.update(json.loads((root/'Validation'/(f+'.json')).read_text(encoding='utf-8-sig')))
bpy.ops.wm.read_factory_settings(use_empty=True)
spec=dict(T_Leviathan=137,T_Carapace=79,T_Crusher=72,S_Carapace=22,S_Cuff=18,S_Dish=34,S_Furnace=22,
          F_Rack_1=32,F_Rack_2=32,F_Rack_3=32,F_Eye_L=8,F_Eye_R=8,F_Heavy=24,T_Ray=18,T_Spire=17)
for key,n in spec.items():
    name='SM_'+key
    folder='Fireline' if key.startswith('F_') else 'Surge'
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.fbx(filepath=str(root/'SourceArt'/folder/(name+'.fbx')),use_anim=False, use_custom_normals=False, use_image_search=False)
    objs=[o for o in bpy.context.selected_objects if o.type=='MESH']
    assert len(objs)==1,(name,len(objs))
    o=objs[0];m=o.data
    p=np.array([o.matrix_world@v.co for v in m.vertices],dtype=np.float64)*100.
    pts=p*[1,-1,1] if key.startswith(('F_Rack','F_Eye')) else p[:,(1,0,2)]
    diff=np.max(np.abs(np.array([pts.min(0),pts.max(0)])-[info[name]['minimum'],info[name]['maximum']]))
    assert diff<.01, (key,diff)
    m.calc_loop_triangles()
    tri=pts[np.array([f.vertices[:] for f in m.loop_triangles])]
    np.save(out/(key+'.npy'),tri)
    bpy.data.objects.remove(o,do_unlink=True)
(out/'alloc.json').write_text(json.dumps(spec))

src=out
def clip(g,a,t,side):
    # Clip a triangle soup to one half space. Split the resulting quads along the shorter code path.
    ok=(g[:,:,a]-t)*side>=0
    heads=ok.sum(1);out=[g[heads==3]]
    for count in (1,2):
        hit=heads==count
        if not hit.any():continue
        f=g[hit];one=(ok[hit]==(count==1)).argmax(1)
        p,q,r=(f[np.arange(len(f)),(one+j)%3] for j in range(3))
        def cut(s):
            d=s-p
            return p+d*((t-p[:,a])/d[:,a])[:,None]
        u,v=cut(q),cut(r)
        if count==1:out.append(np.stack((p,u,v),1))
        else:out.extend((np.stack((q,r,u),1),np.stack((r,v,u),1)))
    return np.concatenate(out,axis=0)
def bounds(g):
    p=g.reshape(-1,3)
    return p.min(0),p.max(0)
def volume(b):return np.prod(b[1]-b[0])
diag=np.array([[1,1,0],[1,-1,0],[1,0,1],[1,0,-1],[0,1,1],[0,1,-1],
               [1,1,1],[1,1,-1],[1,-1,1],[1,-1,-1]],dtype=np.float64).T
def enc(g):
    p=g.reshape(-1,3);q=p@diag
    lo=np.floor(np.r_[p.min(0),q.min(0)]*10.-.4).astype(int)
    hi=np.ceil(np.r_[p.max(0),q.max(0)]*10.+.4).astype(int)
    return [*lo[:3].tolist(),*hi[:3].tolist(),*np.stack([lo[3:],hi[3:]],axis=1).ravel().tolist()]
def build(tri,limit):
    def split(g):
        b=bounds(g)
        lo,hi=b;best=0;choice=None
        for a in range(3):
            if hi[a]-lo[a]<5:continue
            for f in (.17,.33,.5,.66,.83):
                t=lo[a]+f*(hi[a]-lo[a])
                pair=[clip(g,a,t,s) for s in (-1,1)]
                diff=volume(b)-sum(volume(bounds(h)) for h in pair)
                if diff>best:best=diff;choice=pair
        return b,best,choice,enc(g)
    pool=[split(tri)]
    while len(pool)<limit:
        at=max(range(len(pool)),key=lambda i:pool[i][1])
        if pool[at][1]<2:break
        pool.extend(split(x) for x in pool.pop(at)[2])
    return [bounds(tri)]+[c[0] for c in pool],[enc(tri)]+[c[-1] for c in pool]
start=['// Baked from the authored FBX surfaces by Workbench/BakeContact.py. Local mm, broad phase first.']
report={}
for name,limit in spec.items():
    g=np.load(src/(name+'.npy'))
    scale={'T_Leviathan':6,'T_Carapace':3,'T_Crusher':4,'S_Dish':6,'S_Furnace':3,'S_Cuff':3,'S_Carapace':5,'F_Rack_2':5}
    result,boxes=build(g,round(limit*scale.get(name,2)))
    assert np.max(np.abs(np.array(boxes)))<32767
    np.save(src/(name+'-fit.npy'),(np.array(boxes)[:,:6]/10).reshape(-1,2,3))
    start.append('static constexpr FDockBounds '+name+'[]={')
    for x in boxes:
        start.append('    {'+','.join(map(str,x[:6]))+',{'+','.join(map(str,x[6:]))+'}},')
    start.append('};')
    report[name]=dict(triangles=len(g),boxes=len(boxes)-1,remaining=round(sum(volume(b) for b in result[1:])/volume(result[0]),3))
    print(name,report[name],flush=True) if name=='T_Leviathan' else None
(src/'StrikeShell.inl').write_text('\n'.join(start)+'\n')
(src/'baked.json').write_text(json.dumps(report,indent=1))

path=root/'Source/Dock07Run/StrikeShell.inl'
print('STORM',len(report),'parts',sum(q['boxes'] for q in report.values()),'hulls',flush=True)
assert (src/'StrikeShell.inl').read_text()==path.read_text(), 'Rebake differs. Inspect the two files before replacing the header.'
print('STORM Verified',path.name,flush=True)
