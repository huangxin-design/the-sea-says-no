"""Validate the dispatch art, audio and harbor art against the staged build receipts."""
from pathlib import Path
from PIL import Image
import csv,hashlib,json,re,wave
import numpy as np
g=Path(__file__).resolve().parents[1]
v=g/'Validation'
art=g/'SourceArt'
q=art/'Quay'
d=art/'Dispatch'
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def report(k):return read(v/(k+'.json'))
def sha(p):
    with p.open('rb') as file:return hashlib.file_digest(file,'sha256').hexdigest()
pkg=report('Package');ue=report('UE_Static')
assert pkg['version']=='0.6.0' and pkg['iteration']=='R6' and not pkg['game_started']
assert pkg['coverage']==report('QuayArea') and not pkg['cook_errors']
assert pkg['app_sha256']==report('WindowsReceipt')['app']==report('MooringReview')['checked_binary']
assert report('ShoreReview')['package']==report('InteractionReview')['package']==pkg['app_sha256']
assert ue['passed'] and len(ue['checks'])==pkg['static_checks']
assert ue['quay']['paths']==report('QuaySights')['routes']
assert ue['quay']['rails']==dict(spans=94,open=188,steel=282,projectiles=188,player=94,spider=94)
assert ue['quay']['hulls']==dict(Breakers=57,Intake=142,Gantry=56,Bay=0)
assert len(ue['quay']['surfaces'])==10 and all(r['full_precision'] for r in ue['quay']['surfaces'].values())
assert not any(report('RailShots')[k] for k in ['invisible_stops','missed_steel','blocked_3cm','spider_leaks','player_leaks'])
assert not report('QuaySights')['lost'] and report('QuaySights')['cluster_min_spacing_cm']>=100
assert report('UVPrecision')['totals']['triangles']+sum(b['triangles'] for b in report('QuayUV')['parts'].values())==388482
assert report('QuayUV')['all_25']['uv32']==0
readback=report('CookReadback')
assert readback['app']==pkg['app_sha256'] and readback['members']==readback['matched']==len(readback['hashes'])
assert readback['runtime']==len(ue['references']['runtime']) and not ue['references']['missing']
needed={s.removeprefix('/Game/Dock07/') for s in ue['references']['runtime']}
headers={s for s in readback['hashes'] if s.endswith(('.uasset','.umap'))}
required={s+('.umap' if s.startswith('Maps/') else '.uasset') for s in needed}
assert required<=headers and {s+'.uexp' for s in needed}<=readback['hashes'].keys()
assert len(headers)==pkg['checked_cooked_assets'] and sorted(headers-required)==readback['extras']
assert 'Surge/T_FX_Lens' not in needed and {'Breakers/T_B_Kits','Breakers/T_B_Type'}<=needed
assert readback['bytes']==pkg['pak_files'][0]['bytes']
audit=report('R5_R6')['new']
assert audit['application']==pkg['app_sha256']
assert audit['hud']==report('PressureUI')['summary'] and audit['hud']['states']==28 and not audit['hud']['flags']
assert audit['pins']==report('PinProof') and audit['pins']['states']==880 and not audit['pins']['overlaps']
assert sum(r['trials'] for r in audit['salvo'])==1404 and not any(r['conflicts'] for r in audit['salvo'])
assert not audit['charge_denied'] and audit['rails']==report('RailShots')
for k,h in report('PortHashes').items():
    assert sha(g/'Content/Dock07'/k)==h
    assert '/Game/Dock07/'+k.rsplit('.',1)[0] in ue['references']['runtime']
# Use portable receipts so the shared archive does not need raw provider replies.
with (art/'Tripo/AssetTrail.csv').open(encoding='utf-8-sig',newline='') as source:
    trail=list(csv.DictReader(source))
ids={r['task_id'] for r in read(art/'Tripo/Jobs.json')}
assert len(trail)==len(ids)==19 and ids=={r['任务 ID'] for r in trail}
for row in trail:
    uri=row['UE 资产路径']
    assert uri in ue['references']['runtime']
    leaf=uri.removeprefix('/Game/Dock07/')
    assert sha(art/row['原件路径'])==row['GLB SHA256']
    assert sha(art/(leaf+'.fbx'))==row['FBX SHA256']
    assert sha(g/'Content/Dock07'/(leaf+'.uasset'))==row['UASSET SHA256']
baked=read(q/'Baked.json')
jobs=read(q/'Jobs.json')
assert len(jobs)==len(baked)==6
assert len(ids|{r['task_id'] for r in jobs})==pkg['tripo_assets']==25
cells=set()
for j in jobs:
    m='SM_Q_'+j['k']
    item=baked[m]
    assert sha(q/'tripo-out'/j['dir']/'model.glb')==j['sha256']
    assert item['source']==j['dir'] and item['reduced']==ue['quay']['lods'][j['k']][0]<item['original']
    assert report('UE_Meshes_Quay')[m]['tris']==ue['quay']['lods'][j['k']]
    rect=(item['group'],item['cell'])
    assert rect not in cells and min(item['uv_min'])>=0 and max(item['uv_max'])<=1
    cells.add(rect)
voices=read(d/'Reads.json')
raw=(g/'Source/Dock07Run/DeskUI.inl').read_text(encoding='utf-8-sig')
times=(g/'Source/Dock07Run/Dispatch.h').read_text(encoding='utf-8-sig')
calls=read(d/'PortCalls.json')
radio=(g/'Source/Dock07Run/FirstShift.cpp').read_text(encoding='utf-8-sig')
assert len(calls)==8
for cue in voices+calls:
    p=d/cue['file']
    assert sha(p)==cue['sha256']
    if cue in calls:
        assert cue['text'] in radio and str(cue['duration'])+'f' in radio and 'Announce(EPortCall::'+cue['key']+')' in radio
    else:
        assert all(x in raw for x in cue['text'])
        assert all(str(cue[i])+'f' in times for i in ['duration','switch'])
    with wave.open(str(p),'rb') as f:
        assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(1,2,48000)
        assert abs(f.getnframes()/48000-cue['duration'])<.001
        pcm=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(float)/32768
    assert abs(cue['peak']-20*np.log10(np.abs(pcm).max()))<.1
    assert abs(cue['rms']-10*np.log10(np.mean(pcm*pcm)))<.1
labels=report('LabelCheck')['summary']
assert labels['states']==132 and not labels['flags']
images=sorted((g/'Review/Dispatch').glob('*.png'))+sorted(d.glob('T_D_*.png'))
images+=sorted((g/'Review/Quay').glob('HUD_*.png'))
assert len(images)==22
images+=sorted((g/'Review/Quay').glob('FPS_*.png'))
assert len(images)==28
images+=sorted((g/'Review/Checks').glob('*.png'))
assert len(images)==32
current=g/'Review/Pace'
for file in ['01_Entrance','02_Intake','03_Hoist','04_Routes','05_Carry','06_Pressure','07_Field',
             'Receiver_01','Receiver_02','ShieldSight','HUD_Ammo','HUD_Flank','HUD_Replace','K7_Study']:
    images.append(current/(file+'.png'))
assert len(images)==46
sample=report('K7')
assert sample['resolution']==[3840,2160] and set(sample['projection'])=={'Entrance','Intake','Hoist'}
for item in sample['parts'].values():assert sha(art/item['file'])==item['sha256']
assert sum(x['triangles'] for x in sample['parts'].values())+2*12==audit['receiver']['added_triangles']['Carbine']
for view in sample['projection'].values():
    for key in ('K7 / Chamber','K7 / Charge'):assert view[key]['hit']==key
    assert view['Sight  /  AimK7']['hit'].startswith('SM_Q_')
assert audit['slots']==pkg['weapon_slots']==2 and not audit['stored'] and pkg['weapon_models']==7
assert audit['tutorial']==report('PaceHUD')['summary'] and audit['tutorial']['states']==90 and not audit['tutorial']['flags']
assert audit['exchange']['swaps']==2744 and audit['exchange']['supply']==21952
receiver=report('ReceiverProjection')['rows']
assert len(receiver)==7 and sum(z['poses'] for z in receiver.values())==audit['receiver']['poses']==1848
assert min(z['near_cm']for z in receiver.values())>.55 and min(z['aim_box_lower_bound_px']for z in receiver.values())>230
with (v/'ReceiverVisibility.csv').open(encoding='utf-8-sig') as sheet:
    poses=list(csv.DictReader(sheet))
assert len(poses)==28 and {(z['model'],z['pose']) for z in poses}=={(m,k) for m in receiver for k in ('hip','aim','shot','reload')}
assert all(min(int(z['cell_visible_px']),int(z['chamber_visible_px']))>0 for z in poses if z['pose']=='hip')
assert all(int(z['tris_added'])==audit['receiver']['added_triangles'][z['model']] for z in poses)
mounts=(g/'Source/Dock07Run/Rigging.cpp').read_text(encoding='utf-8-sig').split('ReceiverSlot=Current;')[0]
assert 'ReceiverParts[Id]' in mounts and 'SignalMaterial' in mounts and mounts.count('case EGunKind::')==7
assert 'StepReceiver(Progress)' in (g/'Source/Dock07Run/DockMotion.cpp').read_text(encoding='utf-8-sig')
parts=set(re.findall(r'TEXT\("(H_\w+)"\)',mounts))
assert len(parts)>=9 and {'Rigging/SM_'+k for k in parts}<=needed
cover=report('FrontRaysTripo')['asset']['cover']
assert len(cover)==8 and sum(t['peek']for pair in cover for t in pair)==audit['front']['peek']==56
sight=report('FrontShieldSight')['teams']['asset']
assert not sight['front']['clear_guard'] and all(sight[k]['clear_guard']>=12 for k in ('high','canal'))
assert audit['voice_edits']==len(calls)==8
disc=report('DiscCoverage')['all']
assert disc['common']==disc['hull_target']==disc['mesh_target'] and disc['beyond_4']==0
assert report('Contact')['report']['traces']==1291140 and report('Contact')['report']['missed']==0
for p in images:
    with Image.open(p) as im:
        assert im.size==(3840,2160)
        im.verify()
proof=dict(game_started=False,verified_tripo=len(trail)+len(jobs),verified_reference_hashes=3*len(trail),app=pkg['app_sha256'],tripo_original=sum(a['original'] for a in baked.values()),
    tripo_base=sum(a['reduced'] for a in baked.values()),tripo_far=sum(t[-1] for t in ue['quay']['lods'].values()),
    pressure=audit['hud'],pins=audit['pins'],cooked_files=readback['members'],rails=ue['quay']['rails'],
    placements=ue['quay']['placements'],shots_4k={p.relative_to(g).as_posix():sha(p) for p in images},
    receiver_samples=audit['receiver']['poses'],receiver_meshes=sorted(parts),tutorial=audit['tutorial'],environment_calls=len(calls),opening_seconds=round(sum(j['duration'] for j in voices),3),labels=labels,
    surface_samples=sum(a['samples'] for a in ue['quay']['paths'].values()))
(v/'PortReview.json').write_text(json.dumps(proof,indent=1)+'\n')
print('Port verified',proof['tripo_base'],proof['surface_samples'],proof['opening_seconds'],labels['glyphs'])
