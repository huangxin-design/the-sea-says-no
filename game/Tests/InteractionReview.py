"""Compare the shipping data, the isolated rule receipts, the imported geometry and actual HUD strings."""
from pathlib import Path
from collections import Counter
import csv, hashlib, json, re, struct
root=Path(__file__).resolve().parents[1]
code=root/'Source/Dock07Run'
v=root/'Validation'
art=root/'SourceArt/Aftermath'
def read(p):return p.read_text(encoding='utf-8-sig')
def report(name):return json.loads(read(v/(name+'.json')))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def before(src,*keys):
    start=0
    for key in keys:
        start=src.index(key,start)+len(key)
ue=report('UE_Static')
pkg=report('Package')
assert ue['passed'] and all(test[1] for test in ue['checks']) and not ue['references']['missing']
assert pkg['version']=='0.6.0' and not pkg['game_started'] and not pkg['cook_errors']
assert pkg['new_ue_assets']==120 and pkg['r6_added']==22 and pkg['r5_added']==39 and pkg['r5_updated']==14 and pkg['added_meshes']==24 and pkg['r4_added']==18 and pkg['r4_updated']==6
assert pkg['added_sounds']==72 and pkg['total_sounds']==234 and pkg['remastered']==115
assert pkg['packed_input_matches_source'] and pkg['startup_path_present']
names={p.name:read(p) for p in code.iterdir() if p.suffix in ('.cpp','.h','.inl') and p.name not in ('Marks.inl','StrikeShell.inl','SpiderRoute.inl')}
body='\n'.join(names.values())
marks=read(code/'Marks.inl').split('TEXT("')[1].split('")')[0]
literals=''.join(re.findall(r'TEXT\("([^"]*)"\)',body))
assert len(set(marks))==len(marks)==797 and not set(literals)-set(marks)
# Seven models share two hands. Check the engine bindings and save linkage as well as the rule tests.
assert pkg['weapon_slots']==2 and pkg['weapon_models']==7
assert 'DockCarry=2' in names['Arsenal.h'] and 'FDockWeapon Belt[DockCarry]' in names['Order.h']
assert all('EKeys::'+key+',' in names['FirstShift.cpp'] for key in ['One','Two','MouseScrollUp','MouseScrollDown','H'])
assert all('EKeys::'+key+',' not in names['FirstShift.cpp'] for key in ['Three','Four','Five','Six','Seven'])
assert 'D.Hand=EquippedSlot;' in names['Readouts.cpp'] and 'D.GunSlot=Current+1;' in names['Readouts.cpp']
before(names['Recovery.cpp'],'::Equip(int Index)','EquippedSlot=Index','Slot=int(Gun().Gun.Kind)','Current=Slot','DockGear::Model(Slot)','DockGear::Color(Gun().Gun.Element)')
before(names['Salvage.cpp'],'::Acquire(', 'Pack.Exchange(EquippedSlot,Item.Weapon)', 'Equip(EquippedSlot)', 'ColorDrop(Item)', 'if(!Item.Counted)', 'Item.Counted=true', 'Item.Life=0', 'AimDrop=-1')
assert 'Shot.Settle(Pack.ShotOwner(G)' in names['Metal.cpp'] and 'Shot.Settle(Pack.ShotOwner(G)' in names['Rockets.cpp']
before(names['HarborLedger.cpp'],'Schema==2?TEXT("R3"):TEXT("R6")', 'StoreLedger(int Index', 'Path=LedgerPath(Index)', 'R.Weapon=EquippedSlot', 'i<DockCarry', 'R.Pack[i].Take(Pack.Belt[i])', 'Legacy?R.SecondGun():1', 'Pack.Belt[1]=R.Pack[Second].Restore()', 'Equip(Legacy?0:R.Weapon)', 'if(Legacy)', 'Item.Weapon=W.Restore()', 'LootRNG.Initialize(R.Random)')
assert '1 - 7   滚轮' not in literals and '旧枪入包' not in literals
assert 'EFireFX::Wave' not in body and '充能 +18' not in literals
assert '再按 R 确认重开' in literals and '再按 Q 退出' in literals
assert '换回 %d 号位' in literals and '匣 %d   备 %d' in literals
assert 'L.Counted?L.Weapon.Loaded:-1,L.Weapon.Reserve' in names['Readouts.cpp']
assert '换下的枪落地' in literals and '替换 %d 号位' in literals and '精准换弹   /   充能 +%d' in literals
assert names['FirstShift.cpp'].count('EKeys::LeftControl,IE_Released,this,&ADockRunner::Stand).bExecuteWhenPaused=true')==1
before(names['FirstShift.cpp'],'::Pause()', 'Desk.Show(EDispatch::Pause)', 'ShowDesk()')
before(names['Dispatch.cpp'],'::ShowDesk()', 'ClearKeys(false)', 'SetGamePaused(this,true)', 'bShowMouseCursor=true')
before(names['Dispatch.cpp'],'::ReleaseDesk()', 'ClearKeys(false)', 'bShowMouseCursor=false', 'SetGamePaused(this,false)')
before(names['Recovery.cpp'],'const int Before=Gun().Loaded;', 'Gun().Load();', 'Cell.FinishReload(Gun().Loaded>Before)', 'GrantCharge(Bonus)')
before(names['Salvage.cpp'],'::Interact()', 'DockHandsFree(', 'ShownDrop=AimDrop', 'StepLoot(0);', 'AimDrop!=ShownDrop', 'Acquire(Drops[AimDrop])')
before(names['Salvage.cpp'],'::Interact()', 'if(!DockSupply(Pack,Kit) && !Surge)', 'F.Cooldown=18;', 'ResetDeck(true)')
before(names['Ordnance.cpp'],'++Kills;', 'Checkpoint=DockCheckpoint(Survivors)', 'GiveLoot(', 'DropScrap(')
before(names['DockMotion.cpp'],'::Respawn()', 'if(Kit.HP>0)', 'LastSweepY=', 'S.PreviousPlayer=', 'return;', 'Kit.Restore();', 'Protection=3.f')
before(names['DockMotion.cpp'],'StepBoss(dt)', 'if(Offline>0) return;', 'StepEnemyShots(dt)', 'if(Offline>0) return;', 'StepDrones(dt)', 'if(Offline>0) return;', 'StepGun(dt)', 'if(Offline>0) return;', 'StepMetal(dt)', 'if(Offline>0 || FinishTime>0) return;', 'StepShots(dt)', 'if(Offline>0) return;', 'StepPools(dt)', 'if(Offline>0) return;', 'StepLoot(dt)')
before(names['DockEffects.cpp'],'::Part(', 'SetGenerateOverlapEvents(false)', 'NoCollision', 'SetCanEverAffectNavigation(false)', 'SetCastShadow(false)')
before(names['Aftermath.cpp'],'if(!Found ||', 'if(!W.Mesh) W.Mesh=Part(Key)', 'W.Landing=Site')
before(names['Breakwater.cpp'],'FTide::Marked(Zones)','Tide.Schedule(Boss.Phase(),dt,Bombs || Protected || MuzzleBlocked,Relay.Wind>0)','LockDeck();')
before(names['Patrol.cpp'],'E.Anchored && FTide::Marked(Zones)','!Tide.Busy() && !Waiting','AimAttack(E,dt,Visible)')
before(names['Salvage.cpp'],'::Drain()', 'Archive.RetryAfter=0;', 'NoteProgress(0.f);', 'FinishTime=.001f;')
before(names['HarborLedger.cpp'],'Archive.Due(', 'SaveRun(0)', 'Archive.Record(Saved,Checkpoint,Boss.Cleared,Age)')
before(names['Quay.cpp'],'ADockRunner::GearLanding','Other.Destination)<100','Pile.Landing)<80','Block,nullptr,48','Room(Base)')
a=report('AftermathHashes')
mesh=report('UE_Meshes_Aftermath')
baked=json.loads(read(art/'Baked.json'))
assert len(mesh)==29 and len(a)==33 and set(mesh)==set(baked)=={p.stem for p in art.glob('SM_X_*.fbx')}
for rel,digest in a.items():
    assert sha(root/'Content/Dock07'/rel)==digest,rel
    assert '/Game/Dock07/'+rel.removesuffix('.uasset') in ue['references']['runtime'],rel
for key,m in mesh.items():
    b=baked[key]
    assert m['tris']==m['expected']==b['tris']>0 and not m['hulls'] and m['material']==b['paint']
    assert (art/(key+'.fbx')).stat().st_size>1024,key
    if key=='SM_X_Cable':
        # Retain the archived mesh, but never draw it over the articulated winch or repair cable.
        assert 'X_Cable' not in body and 'H_Wire' in names['Rigging.cpp'] and 'H_Lead' in names['Rigging.cpp']
    else:
        assert key[3:] in body,key
    # The FBX basis swaps the two horizontal axes.
    for i,j in enumerate((1,0,2)):
        assert abs(m['size_cm'][i]-(b['max_m'][j]-b['min_m'][j])*100)<.05,key
    if key.startswith('SM_X_Waste'):
        assert -0.004<=b['min_m'][2]<.004 and b['rays']>0 and b['fragment']
        assert any(path.endswith('/'+b['fragment']) for path in ue['references']['runtime'])
tex={}
for p in art.glob('T_*.png'):
    with p.open('rb') as f:header=f.read(24)
    assert header[:8]==b'\x89PNG\r\n\x1a\n'
    tex[p.stem]=struct.unpack('>II',header[16:24])
assert set(tex)=={'T_X_Patina','T_X_Chips_N'} and len(set(tex.values()))==1
rows=list(csv.DictReader((v/'AftermathChecks.csv').open(encoding='utf-8-sig')))
families=Counter(r['blast'] for r in rows)
assert len(families)==6 and all(('SM_'+r['key']) in baked and float(r['wide'])>0 for r in rows)
assert all({int(r['slot']) for r in rows if r['blast']==b}=={1,2,3,4} for b in families)
for item in report('SpiderPaths')['source']:
    assert sha(root/item['Path'])==item['Hash'].lower()
for name,fields in [('SalvoChecks',['sweep warning samples=25218']+['phase=%d trials=468 conflicts=0 hidden=0 cancelled=0'%phase for phase in (1,2,3)]),('MixChecks',['bank pairs=28482 original pier levels=2011','44036 mix combinations','37 priority cues']),('RiggingChecks',['26977 joint samples']),('InteractionChecks',['swaps=2744 supply=21952 dismantle=21952 hands=404','empty hints=56 capped charge=101','1616 combinations, missing charge denied 0']),('TransitionChecks',['checkpoint transitions=92274688, fuses=81','retorts=9 cadences']),('DispatchChecks',['4224 pointer targets','352 focus moves']),('ArchiveChecks',['114688 seeded weapons','7 checkpoints','8 awards']),('StormChecks',['10752 active segments','917504 rolls']),('ArmsChecks',['198 rocket sweeps']),('EnemyShotChecks',['9 cadences'])]:
    msg=read(v/(name+'.txt'))
    assert all(key in msg for key in fields),name
access=report('LootAccess')
assert access['samples']==1344 and not access['lost'] and access['min_views']>=7
assert 'escorts=44 rosters=960 blocked=0' in read(v/'ArrivalProof.txt')
assert 'wing crawlers=132 blocked=0' in read(v/'SpiderRouteChecks.txt')
assert 'spread=50176' in read(v/'ReactionChecks.txt')
assert '100663296 boolean cases; 22 valid guide cases' in read(v/'ArrivalProof.txt')
assert len(report('FitAndSight')['spacing_cm'])==62 and report('BlenderLinks')['count']>=32
test_files=['InteractionChecks.cpp','TransitionChecks.cpp','ArrivalProof.cpp','AftermathChecks.cpp','HUD/Compose.cpp','RiggingChecks.cpp','MixChecks.cpp','ImpulseChecks.cpp','ReactionChecks.cpp','LootAccess.py','ControlWindows.py','ArchiveChecks.cpp','DispatchChecks.cpp','SpiderRouteChecks.cpp','QuayWalk.py','QuaySights.py','SalvoChecks.cpp','RailShots.py','HUD/PinProof.py','HUD/LabelCheck.py','PaceChecks.cpp','ShieldChecks.cpp','EnemyShotChecks.cpp','EnemyPressure.cpp']
evidence=dict(scope='Static source consistency, file integrity and isolated test receipts only. No game startup or frame capture.',
    game_started=False,checks=len(ue['checks']),runtime=len(ue['references']['runtime']),package=pkg['app_sha256'],
    glyphs=len(marks),used_glyphs=len(set(literals)),meshes=len(mesh),ue_assets=len(a),
    loot_debris=sum(name.startswith('SM_X_Waste') for name in mesh),triangles=sum(m['tris'] for m in mesh.values()),
    bake_rays=sum(b['rays'] for b in baked.values()),textures=tex,live_samples=len(rows),per_family=families,
    tests={f:sha(root/'Tests'/f) for f in test_files},source={k:sha(code/k) for k in sorted(names)},
    generated_assets={f.name:sha(f) for f in sorted(art.glob('*')) if f.is_file()})
print('Verified',*[str(k)+'='+str(evidence[k]) for k in ('checks','runtime','glyphs','meshes','loot_debris','triangles','bake_rays','textures','live_samples')])
(v/'InteractionReview.json').write_text(json.dumps(evidence,indent=2)+'\n',encoding='utf-8')
