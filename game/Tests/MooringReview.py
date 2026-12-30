"""Portable verification for the material, sound and combat presentation in 0.5.8. No Unreal entry point."""
import json, hashlib, wave, re, sys, math, struct, array
from pathlib import Path
from collections import Counter
p=Path(__file__).resolve().parents[1]
a=p/'SourceArt'
content=p/'Content/Dock07'
src=p/'Source/Dock07Run'
v=p/'Validation'
read=lambda f: f.read_text(encoding='utf-8-sig')
parse=lambda f: json.loads(read(f))
def sha(f):
    with f.open('rb') as stream: return hashlib.file_digest(stream,'sha256').hexdigest()
def sequence(s,*parts):
    i=0
    for phrase in parts:
        assert phrase in s[i:],phrase
        i=s.index(phrase,i)+len(phrase)
files={f.name:read(f) for f in src.glob('*.cpp')}
body='\n'.join(files.values())
# The former all-purpose hinge cue remains in the historical bank.
selector=read(src/'WeaponFX.h').split('inline constexpr FClack Reload(',1)[1].split('\n}',1)[0]
assert 'ReloadStart+Slot*3' in selector and 'SeatedK7:SeatedP8' in selector
assert 'DockSFX::Hinge' not in body
sequence(files['Recovery.cpp'],'Foley=DockForge::Reload(Current,bEmptyReload)','Cue(Foley.Release','Cue(Foley.Seat','Cue(Foley.Lock')
rig=parse(a/'Rigging/Baked.json')
imported=parse(v/'UE_Meshes_Rigging.json')
rh=parse(v/'RiggingHashes.json')
rhset={f.relative_to(content).as_posix() for f in (content/'Rigging').glob('*.uasset')}
assert set(rig)==set(imported)=={f.stem for f in (a/'Rigging').glob('SM_H_*.fbx')} and len(rig)==31
assert len(rh)==35 and set(rh)==rhset
for key,item in imported.items():
    before=rig[key]
    assert item['tris']==before['tris']==item['expected']>0 and item['hulls']==0
    assert item['material']==before['paint'] and 'REPLACE' in item['colors']
    assert key[3:] in body,key
    for i,j in enumerate((1,0,2)):
        delta=before['max_m'][j]-before['min_m'][j]
        assert abs(100.*delta-item['size_cm'][i])<.05,key
for m in ('Wire','Lead'):
    item=rig['SM_H_'+m]
    assert abs(item['min_m'][2])<.0002 and abs(1.-item['max_m'][2])<.0002
for name in ('T_H_Dents_N','T_H_Forging'):
    data=(a/('Rigging/'+name+'.png')).read_bytes()
    assert struct.unpack('>II',data[16:24])==(1024,1024)
areas=parse(a/'Rigging/Placement.json')
assert len(areas)==12
for key,x,y,z,pitch,yaw,s in areas:
    line=f'Place(TEXT("H_{key}"),FVector({x},{y},{z}),{pitch},{yaw},{s:.2f});'
    assert line in files['Rigging.cpp'],line
sounds=parse(a/'Mooring/Cues.json')
bank=sounds['items']
waves=parse(v/'UE_Sounds.json')['waves']
mh=parse(v/'RemixHashes.json')
names=re.search(r'Tide=59,(.*?PrimerTick),',read(src/'DockSound.h'),re.DOTALL)[1]
names=['Tide']+[nm.strip() for nm in names.split(',')]
assert len(names)==len(bank)-59 and [x['id'] for x in bank]==list(range(158))
assert len(waves)==len(mh)==len(set(x['sha256'] for x in bank))==158
assert set(waves)==set(mh) and len(list((content/'Mooring').glob('*.uasset')))==43
for asset,digest in (rh|mh).items():assert sha(content/asset)==digest,asset
peak=-96.
for row in bank:
    i=row['id']
    if i>=59: assert names[i-59]==row['name'],row['name']
    f=a/row['file']
    rel=row['file'][:-4]+'.uasset'
    file=content/rel
    audit=waves[rel]
    assert sha(f)==row['sha256']==audit['source'] and audit['asset']==mh[rel]
    assert hashlib.md5(f.read_bytes()).hexdigest().encode() in file.read_bytes(),f.name
    assert audit['id']==i and abs(row['duration']-audit['duration'])<.002
    assert row['loop']==audit['loop']==(i in (0,59,60))
    assert row['mono']==(i>0)
    with wave.open(str(f)) as w:
        assert w.getnchannels()==audit['channels']==(1 if i else 2)
        assert w.getsampwidth()==2 and w.getframerate()==48000
        n=w.getnframes()
        assert abs(n/48000.-row['duration'])<1e-5
        data=array.array('h',w.readframes(n))
    if sys.byteorder!='little': data.byteswap()
    level=20*math.log10(max(abs(min(data)),abs(max(data)))/32768.)
    assert abs(level-row['peak'])<.03 and -32.<level<=-4.5
    peak=max(peak,level)
    if i<115:assert row['sha256']!=row['original']
    else:
        assert row['onset_ms']<6 and ('DockSFX::'+row['name'] in body or (i==136 and row['name']=='Hinge')),row['name']
    if i in (156,157):assert n==41280
    if not row['loop']:assert abs(data[0])<=1 and abs(data[-1])<=1,(i,data[0],data[-1])
sequence(files['FirstShift.cpp'],'i=1;i<=24','i=25;i<=38','i=39;i<=58','DockSFX::Tide;i<=DockSFX::Freeze','DockSFX::Cast;i<=DockSFX::PrimerTick','DockSFX::CycleA;i<=DockSFX::SeatedP8','DockSFX::DentA;i<=DockSFX::LastCue')
sequence(files['PortAttacks.cpp'],'const bool Locked','Skill==EPortAttack::Winch','E.Wind+dt>Freeze','DockSFX::Cast','ArmWinch')
sequence(files['PortAttacks.cpp'],'TouchesPlayer(A,Stop,Reel?17:5)','R.Captured=Hit','DockSFX::Bite','R.Motor=Cue(DockSFX::Winch','DamagePlayer(Damage,A)')
sequence(files['Ordnance.cpp'],'(Rotor || Critical)','Stun(E,1.27f)','E.Line.Rewind<=0','DockSFX::Snap')
sequence(files['Rigging.cpp'],'Rig.Motor.Get()','Motor->FadeOut','Rig.Motor.Reset()','DockSFX::LeadOff','DockSFX::Snap','DockSFX::Rebound','Rig.Rewind=DockLine::Recovery')
sequence(files['DockEffects.cpp'],'StepLines(dt)','M.Left-=dt','M.Mesh->SetVisibility(false)')
sequence(files['ShoreCrabs.cpp'],'void ADockRunner::HideCrab','StopFuseSound(C)','C.Jacket','ReleaseLine(C.Line,true')
sequence(files['ShoreCrabs.cpp'],'Fuse.Reel(','ClipOut','if(Fuse.Linked() && !R.Captured)','LeadOn','else if(R.Out) ReleaseLine(R,true)')
sequence(files['Readouts.cpp'],'Frost && (bAim || ADS>.15f)','松开瞄准横移   /   打蓝电池')
sequence(files['DockAudio.cpp'],'if(Volume()<=0 || !bDeskReady','Gap=DockMix::Gap','Now<RetryAt','Occluded=','Clear(From','SetLowPassFilterFrequency')
sequence(files['FirstShift.cpp'],'::ToggleAudio()','C.Component->Stop()','PlayingCues.Reset()','StepSound(0)')
sequence(files['DockEffects.cpp'],'FXMesh=Current==1?TEXT("V_Hull"):Current==5?TEXT("V_Cup"):TEXT("V_Brass")','Fx->ShellModel=FXMesh','F.Bounces','Cue(F.ShellSound','SurfaceTrace(F.ShellModel')
for shell in ['V_Hull','V_Cup','V_Brass']: assert 'Key==TEXT("'+shell+'")' in files['Rigging.cpp']
assert 'StepLines(dt);' in files['DockEffects.cpp']
assert 'UE_ARRAY_COUNT(ResidueMarks)' in files['Rigging.cpp']
assert 'E.Line.Outlet->SetVisibility(false)' in files['Ordnance.cpp']
assert 'E.Line.DrumAngle' in files['Patrol.cpp'] and 'H_Spool' in files['Patrol.cpp']
assert 'C.Jacket && Out.Crab!=i' in files['ShoreCrabs.cpp']
counts=dict(meshes=len(rig),triangles=sum(x['tris'] for x in rig.values()),ao_rays=sum(x['rays'] for x in rig.values()),
    shoreline=len(areas),sounds=len(bank),reworked=sum('original' in x for x in bank),new=len(bank)-115,
    duration=round(sum(x['duration'] for x in bank),3),multi_layer=sum(len(x['layers'])>1 for x in bank),
    source_takes=len(sounds['sources']),max_peak_dBFS=round(peak,2),mixer_groups=Counter(x['group'] for x in bank))
evidence=dict(scope='Exported meshes, C++ event order, uncompressed source, UE import receipts. No game startup.',**counts)
if '--package' in sys.argv:
    ue=parse(v/'UE_Static.json')
    pk=parse(v/'Package.json')
    assert pk['version']=='0.6.0' and not pk['game_started'] and not pk['cook_errors'] and ue['passed']
    for k in (rh|mh):assert '/Game/Dock07/'+k.removesuffix('.uasset') in ue['references']['runtime']
    assert len(ue['sounds'])==len(bank)+len(parse(a/'Shore'/'PA.json'))+39+22==223
    brief=parse(a/'Dispatch'/'Reads.json')
    assert pk['total_sounds']==len(ue['sounds'])+len(brief)+len(parse(a/'Dispatch'/'PortCalls.json'))==234
    evidence['checked_binary']=pk['app_sha256']
    evidence['assets']={x.relative_to(p).as_posix():sha(x) for d in ('Rigging','Mooring') for x in (a/d).glob('*') if x.is_file()}
    (v/'MooringReview.json').write_text(json.dumps(evidence,indent=1)+'\n',encoding='utf-8')
print(json.dumps(counts))
