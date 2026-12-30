"""Check release receipts without running UE or the game. Optional argument is an extracted Dock07 content folder."""
from pathlib import Path
import json, sys, csv, hashlib, wave
from PIL import Image
root=Path(__file__).resolve().parents[1]
S=root/'Source/Dock07Run'
A=root/'SourceArt'
V=root/'Validation'
def text(p):return p.read_text(encoding='utf-8-sig')
def data(p):return json.loads(text(p))
def record(k):return data(V/(k+'.json'))
def sha(p):
    with p.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def ordered(src,*tokens):
    pos=0
    for token in tokens:pos=src.index(token,pos)+len(token)
bank=data(A/'Hammer/Cues.json')['items']
indices={r['id'] for r in bank}
assert len(indices)==len(bank)==53 and indices==set(range(61,75))|set(range(158,197))
source=record('HammerSight')
audio=record('HammerAudio')
for key,digest in source['source'].items():
    if key in ['FirstShift.cpp','Recovery.cpp','Capacitor.cpp']:
        assert record('R4_R5')['code'][key]==digest,key
    else:assert sha(S/key)==digest,key
for part in record('R5_R6')['carried']:
    src=text(S/part['file'])
    segment=src[src.index(part['start']):src.index(part['end']) if part['end'] else None]
    assert hashlib.sha256(segment.encode('utf8')).hexdigest()==part['sha256']
assert sha(V/'Impulse.csv')==source['sample_sha']
assert sum(row['poses']for row in source['extra'].values())==660
assert all(not row['blocked'] and not row['cuts']for row in source['extra'].values())
assert source['total']==sum(q['frames']for m in source['frames'].values()for q in m.values())==17325
assert sum(m['r4_1']['fails'] for m in source['frames'].values())==76
assert sum(m['fire_1']['frames'] for m in source['frames'].values())==1155
for m in source['frames'].values():
    for k,row in m.items():
        if k!='r4_1':assert not row['fails']
        assert row['minimum']>source['near_cm']
for key,digest in source['plates'].items():
    p=root/'Review/Hammer'/(key+'.png')
    assert sha(p)==digest
    with Image.open(p)as im:
        assert im.size==(3840,2160)
        im.verify()
for key,digest in audio['files'].items():assert sha(root/'Review/Hammer'/key)==digest
assert '2352 single and 3136 burst' in text(V/'ImpulseChecks.txt')
assert '44036 mix combinations, 37 priority cues' in text(V/'MixChecks.txt')
with (V/'Impulse.csv').open(encoding='utf8',newline='')as f: rows=list(csv.DictReader(f))
assert len(rows)==7*241
peaks=[]
for k in range(7):
    q=[r for r in rows if int(r['slot'])==k]
    assert len(q)==241
    time=lambda key:round(float(max(q,key=lambda r:float(r[key]))['t'])*1000)
    assert time('r4_pitch')==58
    peak=time('pitch')
    assert peak not in peaks
    peaks.append(peak)
    assert max(abs(float(r['ads_lift'])) for r in q)<=max(abs(float(r['lift']))for r in q)*.281
    for key in ['rear','lift','roll','action']:assert abs(float(q[-1][key]))<.0001
assert max(peaks)-min(peaks)>120
bands=record('HammerBands')['tests']
assert len(bands)==3 and all(row['pairs']==row['closest_match']==42 for row in bands)
assert audio['dry_stacks']==595 and audio['worst_stack_dbfs']<0
assert record('MixOverlap')['cases']==8820 and record('MixOverlap')['max_dbfs']<0
assert record('SoundQuality')['files']==219
assert audio['voices']==53 and audio['pcm_bytes']==2229600
# Cross-check call order, shot selection, slot safety and save compatibility.
gun=text(S/'Recovery.cpp')
cams=text(S/'DockMotion.cpp')
ordered(gun,'::Equip(int Index)','BurstIndex=0','LastShot=1','Recoil={}')
ordered(gun,'::Fire()','if(!Gun().Spend())','++BurstIndex','DockSFX::Shot(Current,BurstIndex,Gun().Loaded==0)','Ignite(G,false)','LastShot=0','Recoil.Strike(Current,BurstIndex','FireDelay+=G.Interval')
ordered(gun,'::StepGun','Foley=DockForge::Reload(Current,bEmptyReload)','Cue(Foley.Release','Gun().Load()','Cue(Foley.Seat','Cue(Foley.Lock')
assert 'if(bEmptyReload) Cue(' not in gun
ordered(text(S/'Capacitor.cpp'),'::Discharge()','DockSFX::Weapon(Current,true)','Recoil.Strike(Current,++BurstIndex')
ordered(cams,'::StepCamera','LastShot+=dt','Recoil.Advance(','Recoil.Pose(','Kick=GunStroke.Action','StepHands(LoadP)')
ordered(cams,'::Respawn','Recoil={}','LastShot=1','StepCamera(dt)','StepGun(dt)')
assert 'RetryAt[DockSFX::LastCue+1]' in text(S/'FirstShift.h')
ordered(text(S/'FirstShift.cpp'),'DockSFX::PrimerTick','i=DockSFX::CycleA;i<=DockSFX::SeatedP8','/Game/Dock07/Hammer/S_M%d','i=DockSFX::DentA;i<=DockSFX::LastCue','/Game/Dock07/Contact/S_C%d','ShoreCalls.Add')
assert 'Schema==2?TEXT("R3"):TEXT("R6")' in text(S/'HarborLedger.cpp')
assert '/Game/Dock07/Hammer' in text(root/'Config/DefaultGame.ini')
assert 'v0.6.0 R6' in text(S/'BattleUI.inl') and 'V0.6.0 R6' in text(S/'DeskUI.inl')
for n,k in [(14,1),(17,2),(21,6)]:assert f'Index=={n}) GiveLoot(E.Pos,EDockLoot::Weapon,{k},' in text(S/'Ordnance.cpp')
assert 'F.Index==0?3:F.Index==1?4:' in text(S/'Salvage.cpp')
package=record('Package')
ue=record('UE_Static')
readback=record('CookReadback')
pair=record('R5_R6')
assert package['iteration']=='R6' and not package['game_started'] and not package['cook_errors']
assert package['r5_added']==39 and package['r5_updated']==14 and package['total_sounds']==234
assert package['checked_cooked_assets']==610 and readback['runtime']==len(ue['references']['runtime'])==607
assert ue['passed'] and all(row[1] for row in ue['checks']) and len(ue['sounds'])==223
assert len(ue['checks'])==package['static_checks']
assert readback['app']==package['app_sha256']==record('WindowsReceipt')['app']==pair['new']['application']!=pair['old']['application']
assert pair['old']['application']==record('R4_R5')['new']['application']
assert not set(pair['changed'])&{'Arsenal.h','Impulse.h','Handling.h','FieldGuide.h','WeaponFX.cpp','DockMotion.cpp','Order.h'}
assert {'Threat.h','HarborLedger.cpp','Ordnance.cpp','Metal.cpp','HitResponse.cpp','Squad.h'}<=set(pair['changed'])
for name,fp in pair['code'].items():assert sha(S/name)==fp,name
assert len(readback['hammer'])==readback['hammer_verified']==53
assert len(readback['hashes'])==readback['members']==readback['matched']
assert not ue['references']['missing']
cooked=Path(sys.argv[1])if len(sys.argv)>1 else None
checks={}
for item in bank:
    rel=Path(item['file'])
    name=rel.with_suffix('').as_posix()
    file=name+'.uasset'
    payload=name+'.uexp'
    assert '/Game/Dock07/'+name in ue['references']['runtime']
    assert ue['sounds'][name][:3]==[item['id'],item['duration'],False]
    assert sha(root/'Content/Dock07'/file)==record('HammerHashes')[file]
    assert sha(A/rel)==item['sha256']
    assert readback['hashes'][payload]==readback['hammer'][file]
    if cooked:
        assert sha(cooked/file)==readback['hashes'][file]
        assert sha(cooked/payload)==readback['hashes'][payload]
        datafile=(cooked/payload).read_bytes()
        with wave.open(str(A/rel))as stream:pcm=stream.readframes(stream.getnframes())
        position=datafile.find(pcm)
        checks[name]=dict(offset=position,pcm_bytes=len(pcm),pcm_sha256=hashlib.sha256(pcm).hexdigest(),export_sha256=readback['hashes'][payload])
if cooked:
    assert len(checks)==53
    exact=sum(v['offset']>=0 for v in checks.values())
    (V/'HammerReadback.json').write_text(json.dumps(checks,indent=1)+'\n',encoding='utf8')
else:
    checks=record('HammerReadback')
    assert set(checks)=={item['file'][:-4]for item in bank}
    for name,rec in checks.items():
        assert rec['export_sha256']==readback['hashes'][name+'.uexp']
        with wave.open(str(A/(name+'.wav')))as stream:pcm=stream.readframes(stream.getnframes())
        assert hashlib.sha256(pcm).hexdigest()==rec['pcm_sha256']
    exact=sum(v['offset']>=0 for v in checks.values())
assert exact==53 and sum(row['pcm_bytes']for row in checks.values())==audio['pcm_bytes']
out=dict(app=package['app_sha256'],game_started=False,static_checks=len(ue['checks']),
         compiled_models=7,peaks_ms=peaks,projection=source['blocked'],resident_clips=53,
         exported_samples_exact=exact,pcm_bytes=audio['pcm_bytes'],checked_assets=package['checked_cooked_assets'],
         exported_files=readback['matched'],windows_pak=readback['pak'],contact_tests=record('MixOverlap')['cases'],stacks=audio['dry_stacks'],
         scope='Recorded source, object, package and numerical checks. No gameplay, listening device, framerate or user-response measurement.')
(V/'HammerReview.json').write_text(json.dumps(out,indent=1)+'\n',encoding='utf-8')
print('R6',out['app'][:14],'samples in export',exact,'of 53, peaks',peaks,'files',out['exported_files'])
