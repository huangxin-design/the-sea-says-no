"""Check the actual chart shapes emitted by Compose.cpp with two arguments. No engine."""
from itertools import combinations
import math,sys,json
from pathlib import Path
rows=Path(sys.argv[1]).read_text().split('F ')[1:]
failed=[]
outside=[]
for row in rows:
    name,*cmds=row.splitlines()
    i,ang,mode,x,y,yaw,active,loose,nodes=map(float,name.split())
    assert 0<=i<=10 and 0<=ang<=15 and 0<=mode<=4
    points=[('player',x,y,25,25)]
    tip=False
    for c in cmds:
        t,*raw,ink=c.split()
        if t not in ('R','L'): continue
        a,b,w,h,*rest=map(float,raw)
        if b>748:continue
        if t=='L':
            if rest==[15.] and abs(w-x-math.cos(yaw)*17)<.001 and abs(h-y-math.sin(yaw)*17)<.001:tip=True
            continue
        if (w,h)==(44,38):points.append(('control',a+22,b+19,22,19))
        if (w,h)==(74,36):points.append(('outlet',a+37,b+18,37,18))
        if (w,h)==(30,30):points.append(('supply',a+15,b+15,15,15))
        if (w,h)==(14,24):points.append(('battery',a+7,b+12,7,15))
        if (w,h)==(10,10) and ink=='ff6f38ff':points.append(('drone',a+5,b+5,16,16))
    assert tip and len(points)==8+active+loose+(nodes==3),(name,points)
    bad=[(p[0],q[0])for p,q in combinations(points,2)
         if abs(p[1]-q[1])<p[3]+q[3] and abs(p[2]-q[2])<p[4]+q[4]]
    if bad:failed.append([name,bad])
    for kind,cx,cy,w,h in points:
        if not(60<=cx-w and cx+w<=1860 and 268<=cy-h and cy+h<740):
            outside.append([name,kind,cx,cy])
crowd="--crowd" in sys.argv
assert len(rows)==(220 if crowd else 880)
out=dict(states=len(rows),headings=4 if crowd else 16,locations=11,offsets=5,overlaps=len(failed),outside=len(outside),example=failed[:1]+outside[:1])
print(json.dumps(out))
if len(sys.argv)>2:Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+'\n')
assert not failed and not outside
