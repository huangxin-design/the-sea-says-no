"""Physical and visual checks of the high banks and tide pool. Only FBX data, no game process."""
from pathlib import Path
import ast, json, re
import numpy as np
from QuayWalk import fbx,expanded,scan
p=Path(__file__).resolve().parents[1]
s=p/'SourceArt/Quay'
plan=json.loads((s/'Plan.json').read_text(encoding='utf-8'))
hulls,decks=expanded(plan)
ucx={k:h for k,h in hulls.items() if k.startswith(('W','D'))}
tree=ast.parse((p/'Tests/LootAccess.py').read_text(encoding='utf8'))
tree.body=[n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=='clear']
exec(compile(tree,'LootAccess.py','exec'))
# A panel is 1.8-2.1 m wide. Probe two openings, every horizontal bar, the posts and actual warning plates.
holes=[];solids=[];safety=[];records=[]
for name in ('Breakers','Intake','Gantry'):
    (model,tri),=[r for r in fbx(s/('SM_Q_'+name+'.fbx'),True) if not r[0][0].startswith('UCX')]
    faces=tri['PolygonVertexIndex'].reshape(-1,3)
    verts=tri['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    mesh=verts[np.where(faces<0,-1-faces,faces)]
    for k,x,y,z,x1,y1,z1 in plan['walls']:
        if k not in ('cut','ledge') or name!=('Breakers' if x< -8250 else 'Intake' if x< -3920 else 'Gantry'):continue
        dx,dy=x1-x,y1-y
        wide=dx>dy
        length=max(dx,dy)
        axis=np.array([float(wide),float(not wide),0])
        side=axis[[1,0,2]]
        start=np.array([(x+x1)*.5,(y+y1)*.5,z])-axis*(length*.5)
        height=z1-z-5
        n=max(1,round(length/192))
        a=(mesh.min(1)<np.array([x1+20,y1+20,z1+1])).all(1)
        b=(mesh.max(1)>np.array([x-20,y-20,z])).all(1)
        section=mesh[a&b]
        def probe(table,distance,up):
            center=start+axis*distance+[0,0,up]
            a,b=center-side*27,center+side*27
            table.append([a,b])
            # Intersect the actual visible triangles on the same line. Two-sided for signs.
            origin,e1,e2=section.transpose((1,0,2))
            e1=e1-origin;e2=e2-origin
            h=np.cross(side,e2)
            det=(e1*h).sum(1)
            inv=1/np.where(abs(det)>1e-8,det,1.)
            q=np.cross(a-origin,e1)
            u=inv*((a-origin)*h).sum(1)
            v=inv*(side*q).sum(1)
            t=inv*(e2*q).sum(1)
            visible=((abs(det)>1e-8)&(u>=-1e-5)&(v>=-1e-5)&(u+v<=1.00001)&(t>=0)&(t<=54)).any()
            assert visible==(table is solids),(name,k,center,visible)
        for j in range(n):
            d=length*(j+.23)/n
            for h in (.34,.76):probe(holes,d,h*height)
            for h in (11.,.5*height,height):probe(solids,d,h)
            probe(solids,length*j/n,.355*height)
            if j%5==1 and k=='cut':probe(solids,length*(j+.5)/n,.68*height)
            point=start+axis*d+[0,0,40.5]
            safety.append([point-side*64,point+side*64])
        records.append((name,k,n))
def blocked(table,radius=0):
    a,b=np.array(table).transpose((1,0,2))
    return int((~clear(a,b,radius)).sum())
result=dict(rails=len(records),spans=len(safety),open_rays=len(holes),solid_rays=len(solids),
    invisible_stops=blocked(holes),missed_steel=len(solids)-blocked(solids),blocked_3cm=blocked(holes,3),
    spider_leaks=len(safety)-blocked(safety,32),player_leaks=len(safety)-blocked(safety,34))
# Real firing lines from connected upper decks to each sector's lowest target.
_,reachable,heights,_=scan(hulls,(-11900,-2300,8600,2120),10,decks,plan['spawn'])
expr=(p/'Source/Dock07Run/Patrol.cpp').read_text(encoding='utf8').split('const FVector Points[]={')[1].split('};')[0]
loc=np.array([[float(n) for n in vec.split(',')] for vec in re.findall(r'FVector\(([-\d.,]+)\)',expr)])[-9:]
windows=[]
for deck,index in zip([213,245,263],[2,3,6]):
    y,x=np.where(reachable & (abs(heights-deck)<.1))
    eyes=np.column_stack((x*10-11895,y*10-2295,np.full(len(x),deck+165.)))[::5]
    rays=clear(eyes,np.broadcast_to(loc[index],eyes.shape))
    windows.append(dict(target=index+13,eyes=len(rays),open=int(rays.sum())))
result['upper']=windows
print(json.dumps(result))
assert result['rails']==14 and result['open_rays']>=100
assert not any(result[k] for k in ['invisible_stops','missed_steel','blocked_3cm','spider_leaks','player_leaks']),result
(p/'Validation/RailShots.json').write_text(json.dumps(result,indent=2)+'\n')
