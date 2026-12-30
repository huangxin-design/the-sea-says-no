"""Offline dimensional checks on the moving front. Run from project root, with NumPy."""
from pathlib import Path
import json, re
import numpy as np
from UVPrecision import values, project

cpp=project/'Source/Dock07Run'
v=project/'Validation'
code=(cpp/'Breakwater.cpp').read_text(encoding='utf-8-sig')
main=(cpp/'FirstShift.cpp').read_text(encoding='utf-8-sig')
crabs=(cpp/'ShoreCrabs.cpp').read_text(encoding='utf-8-sig')
imported=json.loads((v/'UE_Meshes_Rigging.json').read_text())
def mesh(name):
    p=project/'SourceArt/Rigging'/('SM_H_'+name+'.fbx')
    x=values(p.read_bytes(),b'Vertices',b'd',3)*100
    assert np.max(abs(np.ptp(x,axis=0)[[1,0,2]]-np.array(imported[p.stem]['size_cm'])))<.05
    return x
water=mesh('Foam')
blade=mesh('Shears')
assert 'FQuat(FVector::UpVector,-.5*PI)' in code, 'Reorient the long foam axis along the moving front'
assert 'WaveEnds[16]' in (cpp/'FirstShift.h').read_text(encoding='utf-8-sig')
assert 'Cut?4887.5+215.*j:4995.+430.*j+69.*Beat' in code
assert 'Cut?Z+8.' in code and 'Cut?146.f:23.f' in code and 'Cut?9:14' in code
assert 'FVector(1.87,1.87,1.48)' in code and 'FVector(1.37,3.67,1.18)' in code
theta=np.radians(float(re.search(r'FVector::ForwardVector,FMath::DegreesToRadians\(([\d.]+)\)',code)[1]))
height=2*float(re.search(r'SetCrouchedHalfHeight\(([\d.]+)f\)',main)[1])
r=1.87*np.linalg.norm(blade[:,:2],axis=1)
center=146.+8.+blade[:,2]*1.48*np.cos(theta)
# Support extrema over every possible rotation of every vertex, not just a sample of phases.
bottom=(center-r*np.sin(theta)).min()
top=(center+r*np.sin(theta)).max()
gap=215.-2*r.max()
along=np.ptp(water[:,0])*3.67
deep=np.ptp(water[:,1])*1.37
assert bottom>height+10 and top<192 and gap>10
assert along>320 and deep<45
assert crabs.index('WasEarly=Fuse.Fuse<FCrabClock::Prime')<crabs.index('Fuse.Charge(Prime,Hold,dt,Chill>0)')<crabs.index('WasEarly && Fuse.Delayed && Fuse.Fuse>=FCrabClock::Prime')
data=dict(blade_vertices=len(blade),foam_vertices=len(water),low_cm=bottom,high_cm=top,crouch_height_cm=height,clearance_cm=bottom-height,axial_gap_cm=gap,foam_along_cm=along,foam_depth_cm=deep,platform='flat dock, exported geometry, full rotation, no runtime')
(v/'SweepChecks.json').write_text(json.dumps(data,indent=2)+'\n')
print(data)
