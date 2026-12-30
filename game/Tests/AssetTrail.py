"""Document each Tripo GLB, derived FBX and imported UE mesh without any network calls."""
from pathlib import Path
import argparse
import csv
import datetime as dt
import hashlib
import json

project = Path(__file__).resolve().parents[1]
art = project / 'SourceArt'
manifest = art / 'Tripo'
report = project / 'Validation'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--task-root', type=Path, default=manifest/'tripo-out', help='Local tripo-out containing the original private task replies')
task_root = parser.parse_args().task_root


def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))


def sha(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


jobs = read(manifest/'Jobs.json')
parts = read(art/'Surge/TripoBake.json')['parts']
parts['SM_T_Medic'] = read(art/'Rescue/MedicBake.json')
guns = ('Pistol', 'Rocket')
for k in guns:
    parts['SM_B_'+k+'_Frame'] = read(art/'Breakers'/(k+'Bake.json'))
static = read(report/'UE_Static.json')
hashes = read(report/'SurgeHashes.json') | read(report/'RescueHashes.json') | read(report/'BreakersHashes.json')
mesh = read(report/'UE_Meshes_Surge.json') | read(report/'UE_Meshes_Rescue.json') | read(report/'UE_Meshes_Breakers.json')
assert static['passed'] and len(jobs) == len(parts) == len({r['task_id'] for r in jobs}) == 19
columns = ['部件', '游戏用途', '任务 ID', '功能', '几何版本', '纹理版本', '完成时间 UTC+8', '积分',
           '原件路径', 'GLB 三角面', 'FBX 三角面', 'UE LOD0 三角面', '图集', '单元', 'UE 资产路径',
           'GLB SHA256', 'FBX SHA256', 'UASSET SHA256']
rows = []
for job in jobs:
    key = job['k']
    name = 'SM_B_'+key+'_Frame' if key in guns else 'SM_T_'+key
    low = parts[name]
    folder = 'Breakers' if key in guns else 'Rescue' if key == 'Medic' else 'Surge'
    entry = static[folder.lower()][name]
    model = manifest/'tripo-out'/job['dir']
    task = read(task_root/job['dir']/'task.json')
    assert task['type'] == job['type'] == 'text_to_model'
    assert task['status'] == job['status'] == 'success'
    assert task['credits_consumed'] == job['credits'] == 50
    assert task['task_id'] == job['task_id'] == low['id']
    assert task['input']['model_version'] == job['model']
    assert low['source'] == model.name
    when = dt.datetime.fromisoformat(task['completed_at']).astimezone(dt.timezone(dt.timedelta(hours=8)))
    uri = '/Game/Dock07/'+folder+'/'+name
    assert uri in static['references']['runtime'] and entry['source'] == name+'.fbx'
    assert entry['present'] and entry['precision'][:2] == [True, True]
    assert entry['triangles'] == mesh[name]['tris'] == low['reduced'] - int(key == 'K7')
    assert entry['materials'] == [('M_B_' if key in guns else 'M_S_')+low['group']]
    source = model/'model.glb'
    assert sha(source) == low['glb_sha256']
    assert sha(art/folder/entry['source']) == low['fbx_sha256']
    asset = folder+'/'+name+'.uasset'
    assert sha(project/'Content/Dock07'/asset) == hashes[asset]
    rows.append([key, job['name'], job['task_id'], job['type'], job['model'], task['input']['texture_version'],
                 when.strftime('%Y-%m-%d %H:%M:%S'), job['credits'], source.relative_to(art).as_posix(),
                 low['original'], low['reduced'], entry['triangles'], low['group'], low['cell'],
                 uri, low['glb_sha256'], low['fbx_sha256'], hashes[asset]])

assert sorted((r[12],r[13]) for r in rows if r[0] not in (*guns,'Medic')) == [(n,i) for n in ['Cable','Crew','Mods','Wreck'] for i in range(4)]
assert [sum(r[i] for r in rows) for i in (7,9,10,11)] == [950,1267380,287160,287159]
with (manifest/'AssetTrail.csv').open('w', encoding='utf-8-sig', newline='') as f:
    out = csv.writer(f)
    out.writerow(columns)
    out.writerows(rows)
print('19 task IDs, 57 file hashes, 4 atlases, 3 independent surfaces and 19 LOD0 counts verified.')
