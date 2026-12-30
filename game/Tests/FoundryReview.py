"""Offline integrity of R4 surface bakes, moving parts, FX, test results and shipped content."""
from pathlib import Path
import hashlib
import json
from PIL import Image

root = Path(__file__).resolve().parents[1]
source = root/'Source/Dock07Run'
art = root/'SourceArt'
reports = root/'Validation'


def text(path):
    return path.read_text(encoding='utf-8-sig')


def report(key):
    return json.loads(text(reports/(key+'.json')))


def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


ue = report('UE_Static')
bake = json.loads(text(art/'Foundry/ForgeAudit.json'))
assert ue['passed'] and len(ue['foundry']) == 18
assert bake['parts'] == len(bake['uv']) == 28 and bake['triangles'] == 275926
assert bake['routed'] == 19 and bake['branch_crossings'] == 0
assert sum('branch_crossings' in item for item in bake['uv'].values()) == bake['routed']
for item in bake['uv'].values():
    bank = 'Surge' if item['file'].startswith('SM_S_') else 'Breakers'
    assert sha(art/bank/item['file']) == item['sha256'] and not item.get('branch_crossings', 0)
for path, digest in bake['rig'].items():
    assert sha(art/path) == digest
assert len(bake['maps']) == 9
for name, item in bake['maps'].items():
    bank = 'Foundry' if name.startswith('T_V') else 'Breakers'
    path = art/bank/name
    info = ue[bank.lower()][path.stem]
    assert info['source'] == name and info['present'] and sha(path) == item['sha256']
    with Image.open(path) as im:
        assert list(im.size) == info['extent'] == [item['width'], item['height']]
        assert im.size == ((4096, 2048) if bank == 'Foundry' else (2048, 2048))
        im.verify()
    key = path.stem.split('_')[-1]
    assert info['srgb'] == (key == 'BC') and 'WEAPON' in info['lod']
    assert {'BC':'TC_BC7', 'NRM':'TC_NORMALMAP', 'ORM':'TC_MASKS'}[key] in info['compression']
    if key == 'NRM':
        assert not info['flip_green'] and not item['negative_z'] and item['max_length_error'] < .007
    if key == 'ORM' and bank == 'Breakers':
        assert not item['occlusion_or_lamp_changed_pixels']
for frame in bake['frames']:
    path = art/'Breakers'/('T_B_'+frame['model']+'_ORM.png')
    with Image.open(path) as im:
        for channel, field in [('R','occlusion'), ('A','lamps')]:
            assert hashlib.sha256(im.getchannel(channel).tobytes()).hexdigest() == frame[field]
    for k, v in frame['result'].items():
        assert v == bake['maps'][k]['sha256'] and v != frame['source'][k]

geometry = report('FoundryGeometry')
imported = report('UE_Meshes_Foundry')
assert len(imported) == 14 and set(imported) == set(geometry['models'])
links = report('BlenderLinks')
assert links['status'] == 'verified' and links['count'] == len(list(art.rglob('*.blend')))
blend_tris = {k:n for scene in links['files'].values() for k,n in scene.get('triangles',{}).items()}
assert blend_tris == {k:info['tris'] for k,info in imported.items()}
for k, obj in geometry['models'].items():
    path = art/obj['file']
    asset = ue['foundry'][k]
    assert sha(path) == obj['sha256'] and path.name == asset['source'] and asset['present']
    assert imported[k]['tris'] == obj['triangles'] == asset['triangles'] == imported[k]['expected']
    assert asset['materials'] == [imported[k]['material']] == [obj['material']]
    assert not imported[k]['hulls'] and not asset['collision'] and 'REPLACE' in imported[k]['colors']
assert sum(i['tris'] for i in imported.values()) == 25340
assert sum(i['tris'] for i in geometry['discharge'].values()) == 5514
assert len(geometry['axial']) == 8
for views in geometry['axial'].values():
    assert len(views) == 4 and all(0 < t['ink_pct'] < 100 and not t['unpaired_px'] for t in views.values())

poses = report('FoundryProjection')
vision = report('Visibility')
brass = report('CaseProjection')
# The R4 illustrations keep their original fingerprints. Check the unchanged
# R5 geometry/feed code and the separate R5 moving sight projection as well.
baseline = report('R3_R4')['code']
for entry in [poses, vision, brass]:
    for name, digest in entry['source'].items():
        if name=='Ballistics.h':
            assert report('R4_R5')['code'][name] == digest
        elif name in ('Handling.h','DockMotion.cpp','WeaponFX.h','FirstShift.h','Metal.cpp'):
            assert baseline[name] == digest, name
        else:
            assert sha((root if name.startswith('Tests/') else source)/name) == digest, name
for part in report('HammerInheritance')['unchanged_sections']:
    src = text(source/part['file'])
    value = src[src.index(part['start']):src.index(part['end']) if part['end'] else None]
    assert hashlib.sha256(value.encode('utf8')).hexdigest() == part['sha256']
assert report('HammerSight')['blocked'] == dict(r4=76,r5=0,drive=0)
rows = [row for gun in poses['clearance'].values() for row in gun.values()]
cover = poses['coverage']
assert len(rows) == 28 and sum(r['poses'] for r in rows) == cover['pose'] == 7922
assert sum(r['tested'] for r in rows) == cover['testedMeshes'] == 45236
assert sum(sum(r['nearbyOutside'].values()) for r in rows) == cover['outside'] == 357
assert min(z for r in rows for z in r['minVisibleVertexCm']) > cover['nearClipCm'] and cover['visibleNearCut'] == 0
shots = [poses['projection'][k]['snapshots'] for k in ['E'+str(n) for n in range(7)]+['T0','T5']]
low = min(s[stage]['mag'] for s in shots for stage in ('extract', 'insert'))
assert low > 65000 and all(s['extract']['t'] < s['insert']['t'] < s['seat']['t'] < s['lock']['t'] for s in shots)
assert all(s['extract']['right'] > 0 and s['insert']['right'] > 0 for i,s in enumerate(shots) if i != 6)
for k, values in vision['adjusted'].items():
    assert len(values) == (4 if k == 'Kiln' else 7) and max(values) < 30
    assert all(0 < now < old for now,old in zip(values, vision['initial'][k]))

assert set(brass['adjusted']) == {'K7','12','M42','P8'}
assert brass['initial']['M42']['ADS']['30']['min_frames_in_view'] == 1
for model, views in brass['adjusted'].items():
    assert views['hip'] == brass['initial'][model]['hip']
    assert set(views['ADS']) == {'24','30','60','120','240'}
    for hz, p in views['ADS'].items():
        assert p['min_frames_in_view'] >= max(3,int(hz)*.09) and p['min_center_px'] > 384

recovery = text(source/'Recovery.cpp')
assert recovery.index('bEmptyReload=Gun().Loaded==0') < recovery.index('Cell.BeginReload()')
assert recovery.index('Cue(Foley.Release') < recovery.index('Gun().Load();') < recovery.index('Cue(Foley.Seat') < recovery.index('Cue(Foley.Lock')
assert 'V->AimAtFire=ADS' in text(source/'Metal.cpp')
effects = text(source/'WeaponFX.cpp')
trail = effects.split('::ShotTrail(')[1].split('::ElementHit(')[0]
assert 'V.AimAtFire' in trail and 'V.Shot.Roll' in trail
assert not any(k in trail for k in ('Gun()', 'Current', 'RNG.', 'Damage'))
assert all(k in effects for k in geometry['axial'])
assert all('ElementHit(' in text(source/f) for f in ['DockEffects.cpp', 'Metal.cpp', 'ShoreCrabs.cpp'])
assert text(reports/'FeedChecks.txt').startswith('PASS: 7 mechanisms, 2 load states, 28,014 poses')
assert text(reports/'WeaponFXChecks.txt').startswith('PASS: 19 legal combinations, 190 flash profiles, 960 swept trails, 21504 reloads, 2000 slide samples per state, 180 ejection paths.')

pkg = report('Package')
back = report('CookReadback')
pair = report('R5_R6')
app = pkg['app_sha256']
for name, digest in pair['code'].items():
    assert sha(source/name) == digest, name
assert pair['same_tuning'] and pkg['original_tuning_matches_release']
assert app == back['app'] == report('WindowsReceipt')['app'] == pair['new']['application'] != pair['old']['application']
assert not pkg['game_started'] and pkg['iteration'] == 'R6' and not pkg['cook_errors']
assert pkg['static_checks'] == len(ue['checks']) and back['runtime'] == len(ue['references']['runtime']) == 607
assert back['members'] == back['matched'] == len(back['hashes']) == 1467
assert back['hammer_verified'] == 53 and pkg['checked_cooked_assets'] == 610
assets = report('FoundryHashes')
assert len(assets) == back['forge_verified'] == 24 and pair['new']['forge']['reload'] == cover
for key, digest in assets.items():
    assert sha(root/'Content/Dock07'/key) == digest
    base = key.removesuffix('.uasset')
    assert '/Game/Dock07/'+base in ue['references']['runtime']
    assert key in back['hashes'] and base+'.uexp' in back['hashes']
plates = report('FoundryPlates')
assert len(plates['pictures']) == len(set(plates['pictures'].values())) == 14
for file, digest in plates['pictures'].items():
    p = root/'Review/Foundry'/file
    assert sha(p) == digest == poses['board'].get(file, digest)
    with Image.open(p) as im:
        assert im.size == (3840,2160)
        im.verify()
result = dict(game_started=False, app=app, ue_asset_hashes=len(assets), verified_bakes=len(bake['maps']),
              meshes=len(imported), triangles=sum(m['tris'] for m in imported.values()),
              blender_sources=links['count'], relative_references=links['references'],
              model_rays=sum(m['rays'] for m in geometry['models'].values()), poses=cover,
              min_feed_pixels=low, case_profiles=180, impact_range_cm=plates['distance_cm'], offline_4k=len(plates['pictures']),
              cooked_project_files=back['matched'], visibility_scope=vision['scope'])
(reports/'FoundryReview.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
print('R4 assets in the R6 package verified',app[:16],len(assets),'assets,',low,'minimum feed pixels,',result['offline_4k'],'plates.')
