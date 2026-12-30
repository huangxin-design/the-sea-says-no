"""Compare artist FBX manifests and authored hardpoints against the UE import report. No editor required."""
from pathlib import Path
import hashlib, json, re, struct, wave

P=Path(__file__).resolve().parents[1]
V=P/'Validation'
src=P/'SourceArt/Storm'

def read(f):
    return json.loads(f.read_text(encoding='utf-8-sig'))

def ue(v):
    return [v[1]*100,v[0]*100,v[2]*100]

def check(a,b,where):
    assert len(a)==len(b) and max(abs(x-y) for x,y in zip(a,b))<.03,(where,a,b)

current=read(V/'UE_Meshes_Storm.json')
files=read(V/'StormHashes.json')
assert len(current)==23 and len(files)==66
for key,digest in files.items():
    assert hashlib.sha256((P/'Content/Dock07'/key).read_bytes()).hexdigest()==digest,key
assert sorted(p.stem for p in src.glob('*.fbx'))==sorted(current)
assert sum(1 for p in src.glob('T_*.png'))==23
assert sum(1 for p in src.glob('S_*.wav'))==14
for p in src.glob('T_*.png'):
    with p.open('rb') as f:
        head=f.read(26)
    assert head.startswith(b'\x89PNG\r\n\x1a\n')
    w,h=struct.unpack_from('>II',head,16)
    assert 128<=w<=8192 and 128<=h<=8192,(p.name,w,h)
    if p.stem.endswith('_ORM') or p.stem.startswith('T_FX_'):
        assert head[25]==6,(p.name,'missing alpha')
for i in range(25,39):
    with wave.open(str(src/f'S_F{i:02d}.wav'),'rb') as wav:
        assert wav.getnframes()>0 and wav.getnchannels() in (1,2) and wav.getframerate()==48000,i
print('66 asset hashes, 23 texture headers, 14 WAV headers matched.')

code=(P/'Source/Dock07Run/Hardpoints.h').read_text(encoding='utf-8')
points=[]
for line in code.splitlines():
    if line.strip().startswith('{FVector('):
        points.append([[float(s.rstrip('f')) for s in v.split(',')] for v in re.findall(r'FVector\(([^()]+)\)',line)])
assert len(points)==15
for row,(catalog,k) in enumerate([('Hostile','Ray'),('Hostile','Spire'),('Site','Mill')],9):
    entry=read(src/(catalog+'.json'))[k]
    v=points[row]
    # Surviving axles use the original mounts. The Tripo housings have new sockets below.
    for i,part in enumerate(entry['parts']):
        if i:check(ue(part['offset_m']),v[4+i],k+' rotor')
        name=Path(part['mesh']).stem
        ref=current[name]
        assert part['triangles']==ref['tris'] and ref['material']=='M_'+k
        for side,raw in zip(('minimum','maximum'),part['bounds_local_m']):
            check(ue(raw),ref[side],name)
print('Original 9 parts and 6 retained axles matched.')
full={**read(V/'UE_Meshes_Fireline.json'),**current}
hands=read(src/'Hands.json')
for i,k in enumerate(['Carbine','Scatter','Marksman','Tesla','Kiln']):
    entry=hands[k]
    for a,b in [('Frame','body'),('Hand','hand'),('Mag','mag')]:
        name='SM_F_'+k+'_'+a
        ref=full[name]
        assert entry[b]['tris']==ref['tris'],name
        check(ue(entry[b]['min']),ref['minimum'],name)
        check(ue(entry[b]['max']),ref['maximum'],name)
    assert entry['triangles']==entry['body']['tris']+entry['hand']['tris'],k
    # Scatter's two nose studs project 2.515 mm past its authored 494 mm bore.
    if k=='Scatter':check(points[i][1],[49.4,0,-9.1],k+' bore')
    extension=.2515 if k=='Scatter' else 0
    assert abs(ue(entry['body']['max'])[0]-points[i][1][0]-extension)<.03,k
print('5 weapon receivers, grip meshes and magazines matched. Split conserved all triangles.')
print(len(current),'meshes with',sum(v['tris'] for v in current.values()),'triangles.')

surface=P/'SourceArt/Surge'
sources=P/'SourceArt/Tripo'
jobs=read(sources/'Jobs.json')
records=read(surface/'TripoBake.json')
basis=read(surface/'Basis.json')
newdata=read(V/'UE_Meshes_Surge.json')
hashes=read(V/'SurgeHashes.json')
assert len(newdata)==50 and len(hashes)==106
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
for rel,h in hashes.items():assert digest(P/'Content/Dock07'/rel)==h,rel
assert len(jobs)==len({row['task_id'] for row in jobs})==19
assert sum(row['credits'] for row in jobs)==records['totals']['cost']+150==950
rescue=P/'SourceArt/Rescue'
added=read(V/'UE_Meshes_Rescue.json')
rescued=read(V/'RescueHashes.json')
assert len(added)==6 and len(rescued)==11
for rel,h in rescued.items():assert digest(P/'Content/Dock07'/rel)==h,rel
assert {p.stem for p in rescue.glob('*.fbx')}==set(added)
med=read(rescue/'MedicBake.json')
row=next(job for job in jobs if job['k']=='Medic')
assert med['id']==row['task_id'] and med['source']==row['dir']
assert digest(sources/'tripo-out'/row['dir']/'model.glb')==med['glb_sha256']
assert digest(rescue/'SM_T_Medic.fbx')==med['fbx_sha256']
assert med['basis']['uv32']==0 and med['basis']['min_axis']>.985
assert med['original']>med['reduced']==added['SM_T_Medic']['tris']
assert med['boundary_before']==med['boundary_after'] and med['basis']['corners']==3*med['reduced']
check(ue(med['dimensions']),added['SM_T_Medic']['size_cm'],'Medic')
for m,r in read(rescue/'Rounds.json').items():
    assert r['tris']==added[m]['tris'] and r['burn']>0 and added[m]['material']=='M_R_Alloy'
for row in jobs:
    if row['k'] in ('Medic','Pistol','Rocket'):continue
    key='SM_T_'+row['k']
    low=records['parts'][key]
    assert low['id']==row['task_id'] and low['source']==row['dir'] and row['status']=='success'
    original=sources/'tripo-out'/row['dir']
    assert row['task_id'] in (original/'task.json').read_text(encoding='utf-8')
    assert digest(original/'model.glb')==low['glb_sha256']
    assert digest(surface/(key+'.fbx'))==low['fbx_sha256']
    assert basis[key]['uv32']==0 and basis[key]['min_axis']>.985
    assert basis[key]['corners']==3*low['reduced'] and low['reduced']<low['original']
    assert newdata[key]['material']=='M_S_'+low['group']
    assert newdata[key]['tris']==low['reduced']-int(key=='SM_T_K7'),key
    assert max(abs(x-y) for x,y in zip(ue(low['dimensions']),newdata[key]['size_cm']))<.15,key
    for j in range(2):
        left=[low['cell']%2,1-low['cell']//2][j]*2048
        assert low['uv_min'][j]*4096>=left+7.99 and low['uv_max'][j]*4096<=left+2040.01
for k in ('original','reduced','rays'):
    assert sum(p[k] for p in records['parts'].values())==records['totals'][k]
parts=records['parts']
print('FBX',sum(x['reduced'] for x in parts.values()),'/ UE LOD0',sum(newdata[k]['tris'] for k in parts),
      'K7 pump only:',parts['SM_T_K7']['reduced'],'FBX,',newdata['SM_T_K7']['tris'],'imported triangles.')
print('First 17 Tripo GLBs and FBXs, full precision UVs, 5 ballistic meshes and 117 UE asset hashes matched.')
assert {p.stem for p in surface.glob('*.fbx')}==set(newdata)
for w,slot in zip(('Carbine','Scatter','Marksman','Tesla','Kiln'),range(5)):
    for part in ('Frame','Mag','Hand'):
        k='SM_S_'+w+'_'+part
        if part!='Frame':assert newdata[k]['tris']==read(surface/'CornerBake.json')['files'][k]['tris'],k
    assert abs(newdata['SM_S_'+w+'_Frame']['maximum'][0]-points[slot][1][0]-(.2515 if w=='Scatter' else 0))<.04
expected={5:[-48,0,8],7:[-70,0,0],8:[-42,-1,9],9:[-86,0,14],10:[-54,0,13],11:[-52,0,4],12:[-36,0,-22]}
for i,xyz in expected.items():check(points[i+2][2],xyz,i)
print('5 muzzle depths and 7 updated enemy weak spots matched.')
breakers=P/'SourceArt/Breakers'
newmeshes=read(V/'UE_Meshes_Breakers.json')
iron=read(breakers/'Iron.json')
assert len(newmeshes)==14 and len(iron)==16
assert sum(key.startswith('SM_B_Aim') for key in iron)==7
assert sum(q['rays'] for q in iron.values())==4690176
for name,ref in iron.items():
    mesh=(newdata if name.startswith('SM_S_') else newmeshes)[name]
    assert mesh['tris']==ref['tris'] and mesh['hulls']==0
    check(ue(ref['min_m']),mesh['minimum'],name)
    check(ue(ref['max_m']),mesh['maximum'],name)
for k,slot in [('Pistol',5),('Rocket',6)]:
    bake=read(breakers/(k+'Bake.json'))
    key=bake['name']
    member=next(r for r in jobs if r['k']==k)
    assert member['task_id']==bake['id'] and member['dir']==bake['source']
    assert digest(sources/'tripo-out'/member['dir']/'model.glb')==bake['glb_sha256']
    assert digest(breakers/(key+'.fbx'))==bake['fbx_sha256']
    assert bake['basis']['uv32']==0 and bake['basis']['corners']==3*bake['reduced']
    assert newmeshes[key]['tris']==bake['reduced']<bake['original']
    assert abs(newmeshes[key]['maximum'][0]-points[slot][1][0])<.06
    for channel in ['BC','ORM','NRM']:
        with (breakers/('T_B_'+k+'_'+channel+'.png')).open('rb') as fp:hdr=fp.read(26)
        assert struct.unpack_from('>II',hdr,16)==(2048,2048)
        if channel=='ORM':assert hdr[25]==6
for name,meta in read(breakers/'Warhead.json').items():
    assert meta['tris']==newmeshes[name]['tris']==1204 and newmeshes[name]['material']=='M_R_Alloy'
assert set(newmeshes)=={f.stem for f in breakers.glob('*.fbx')}
for section,count in [('Breakers',25),('Acoustic',56)]:
    items=read(V/(section+'Hashes.json'))
    assert len(items)==count
    for rel,h in items.items():assert digest(P/'Content/Dock07'/rel)==h,rel
print('19 Tripo sources, 7 sights, 7 muzzles and 81 new UE asset hashes matched.')
audio=P/'SourceArt/Acoustic'
bank=read(audio/'Bank.json')['cues']
assert {row['id'] for row in bank.values()}==set(range(59,115))
assert {k for k,q in bank.items() if q['loop']}=={'Tide','Shed'}
assert len({q['sha256'] for q in bank.values()})==56
for name,q in bank.items():
    f=audio/q['file']
    assert f.name==('S_A%02d.wav'%q['id']) and digest(f)==q['sha256']
    with wave.open(str(f),'rb') as w:
        assert (w.getframerate(),w.getnchannels(),w.getsampwidth())==(48000,1,2)
        assert abs(w.getnframes()/48000-q['duration'])<.000002
    assert -40<q['rms']< -9 and q['peak']< -1
print('56 processed effects, 48 kHz mono PCM, two seamless beds and unique hashes matched.')
lines=read(surface/'Radio.json')
srcdir=P/'Source/Dock07Run'
calls=['Welcome','Salvage','Squad','Hoist','Arrival','Brood','Fury','Release','Rebuilt','Lift']
header=(srcdir/'FirstShift.h').read_text(encoding='utf-8')
order=re.search(r'enum class EPortCall : uint8 \{([^}]+)\}',header)[1]
assert [x.strip() for x in order.split(',')]==calls
code=(srcdir/'FirstShift.cpp').read_text(encoding='utf-8')
pa=code.split('void ADockRunner::Announce(')[1].split('void ADockRunner::StepRadio')[0]
assert re.findall(r'TEXT\("([^"]+)"\)',pa)==[row['zh'] for row in lines]
lengths=re.search(r'float Length\[\]=\{([^}]+)\}',pa)[1].split(',')
assert [float(x.rstrip('f')) for x in lengths]==[row['duration'] for row in lines]
assert 'Cues[48+Id]' in pa and 'for(int i=39;i<=58;++i)' in code
events='\n'.join(f.read_text(encoding='utf-8') for f in srcdir.glob('*.cpp'))
runtime=read(V/'UE_Static.json')['references']['runtime']
for i,call in enumerate(calls,49):
    assert 'Announce(EPortCall::'+call+')' in events,call
    assert f'/Game/Dock07/Surge/S_F{i}' in runtime
print('10 PA triggers, cue order, caption durations and referenced UE sound assets matched.')
for i in range(39,59):
    with wave.open(str(surface/f'S_F{i:02d}.wav'),'rb') as w:
        assert w.getframerate()==48000 and w.getnchannels() in (1,2) and w.getnframes()>0
        if i>=49:
            line=lines[i-49]
            assert line['cue']==f'S_F{i:02d}.wav'
            assert abs(w.getnframes()/48000-line['duration'])<.002
for k in ['Crew','Cable','Wreck','Mods']:
    for typ in ('BC','NRM','ORM'):
        with (surface/f'T_S_{k}_{typ}.png').open('rb') as f:hdr=f.read(26)
        assert struct.unpack_from('>II',hdr,16)==(4096,4096)
        if typ=='ORM':assert hdr[25]==6
print('12 packed 4K maps, 20 sound headers and 10 subtitle lines matched.')

# Match the sample used in the explainer to the radius printed by the game HUD.
combat=(P/'Source/Dock07Run/Ordnance.cpp').read_text(encoding='utf-8')
readout=(P/'Source/Dock07Run/Readouts.cpp').read_text(encoding='utf-8')
demo=(P/'Tests/HUD/Compose.cpp').read_text(encoding='utf-8')
radius=float(re.search(r'Tank\?([\d.]+)f:',combat)[1])/100
label=re.search(r'燃料桶[^"]+?([\d.]+) m',demo)
assert label[0] in readout and float(label[1])==radius
print('Barrel trigger label and enemy radius:',radius,'m.')
