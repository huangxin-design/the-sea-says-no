"""Offline checks for this project's single-layer, triangulated Blender FBX exports. Needs NumPy."""
import json
import struct
import zlib
from pathlib import Path
import numpy as np

project = Path(__file__).resolve().parents[1]
source = project / 'SourceArt' / 'Surge'
basis = json.loads((source / 'Basis.json').read_text())
basis['SM_T_Medic'] = json.loads((source.parent / 'Rescue/MedicBake.json').read_text())['basis']
for k in ('Pistol','Rocket'):
    basis['SM_B_'+k+'_Frame'] = json.loads((source.parent / 'Breakers' / (k+'Bake.json')).read_text())['basis']


def values(data, name, dtype, width):
    key = bytes([len(name)]) + name + dtype
    assert data.count(key) == 1, name
    start = data.index(key) + len(key)
    length, encoding, size = struct.unpack_from('<III', data, start)
    chunk = data[start+12:start+12+size]
    assert encoding in (0, 1)
    if encoding:
        chunk = zlib.decompress(chunk)
    a = np.frombuffer(chunk, dtype='<f8' if dtype == b'd' else '<i4')
    assert len(a) == length
    return a.reshape(-1, width)


def area2(q):
    u = q[:, 1] - q[:, 0]
    v = q[:, 2] - q[:, 0]
    return np.abs(u[:, 0]*v[:, 1] - u[:, 1]*v[:, 0])


def check(name, expected):
    folder = source.parent / 'Breakers' if name.startswith('SM_B_') else source.parent / 'Rescue' if name == 'SM_T_Medic' else source
    if name.startswith('SM_Q_'):folder = source.parent / 'Quay'
    width = 4096 if folder.name in ('Surge','Quay') else 2048
    height = 2048 if name in ('SM_Q_Bell','SM_Q_Skiff') else width
    data = (folder / (name+'.fbx')).read_bytes()
    uv = values(data, b'UV', b'd', 2)
    ids = values(data, b'UVIndex', b'i', 3)
    assert ids.min() >= 0 and ids.max() < len(uv)
    assert ids.size == expected['corners']
    q = uv[ids].astype(np.float32)
    assert np.isfinite(q).all() and q.min() >= 0 and q.max() <= 1
    if name.startswith('SM_Q_'):
        pad = (q.reshape(-1,2)*[width,height]) % 2048
        assert (pad>=7.99).all() and (pad<=2040.01).all()
    half = q.astype(np.float16).astype(np.float32)
    a = area2(q)
    degenerate = area2(half) < 1e-14
    assert np.all(a >= 1e-14)
    assert degenerate.sum() == expected['uv16']
    t, b = [values(data, n, b'd', 3) for n in (b'Tangents', b'Binormals')]
    for v in (t, b, values(data, b'Normals', b'd', 3)):
        assert np.max(abs(np.linalg.norm(v, axis=1) - 1)) < .001
    assert len(t) == len(b) == ids.size
    assert np.max(np.abs((t*b).sum(axis=1))) < .001
    # The importer reported a one-triangle discrepancy on K7. Check geometry separately from UVs.
    positions = values(data, b'Vertices', b'd', 3).astype(np.float32)*100
    indices = values(data, b'PolygonVertexIndex', b'i', 3).copy()
    assert (indices[:, :2]>=0).all() and (indices[:, 2]<0).all()
    indices[:, 2] = ~indices[:, 2]
    assert len(indices) == len(q)
    tri = positions[indices]
    area = np.linalg.norm(np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0]), axis=1)/2
    assert (area > 0).all()
    best = int(np.argmax(a*degenerate))
    return dict(triangles=len(q), uv16=int(degenerate.sum()), uv32=0,
                min_area_cm2=float(area.min()), minimum_face=int(np.argmin(area)),
                bounds=[float(q.min()), float(q.max())], corners=len(t),
                sample=dict(face=best, full=q[best].tolist(), half=half[best].tolist(),
                            px2=float(a[best])*width*height/2))


if __name__ == '__main__':
    checks = {k: check(k, v) for k, v in sorted(basis.items())}
    totals = {k: sum(v[k] for v in checks.values()) for k in ('triangles','uv16','uv32','corners')}
    assert len(checks) == 19 and totals['triangles'] == 287160
    report = project / 'Validation' / 'UVPrecision.json'
    report.write_text(json.dumps(dict(parts=checks, totals=totals), indent=2), encoding='utf-8')
    print('FBX UV and tangent basis', totals)

    quay = json.loads((source.parent / 'Quay/Baked.json').read_text())
    props = {k: check(k, v['basis']) for k,v in sorted(quay.items())}
    assert len(props)==6 and all(r['triangles']==quay[k]['reduced'] for k,r in props.items())
    total = {k: totals[k]+sum(v[k] for v in props.values()) for k in totals}
    (project/'Validation/QuayUV.json').write_text(json.dumps(dict(parts=props,all_25=total),indent=2)+'\n')
    print('All 25 Tripo meshes',total)
