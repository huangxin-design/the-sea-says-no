"""R6. Standalone receipts only. Pass an extracted cooked Content/Dock07 folder for PCM comparison."""
from pathlib import Path
from collections import Counter
import csv,hashlib,json,re,sys,wave
P=Path(__file__).resolve().parents[1]
V=P/'Validation'
S=P/'Source/Dock07Run'
A=P/'SourceArt'
def sha(file):
    with file.open('rb')as stream:return hashlib.file_digest(stream,'sha256').hexdigest()
def text(file):return file.read_text(encoding='utf-8-sig')
def data(file):return json.loads(text(file))
def rep(name):return data(V/(name+'.json'))
def save(name,body):(V/(name+'.json')).write_text(json.dumps(body,ensure_ascii=False,indent=1)+'\n',encoding='utf-8')
build=rep('Package')
ue=rep('UE_Static')
pak=rep('CookReadback')
pair=rep('R5_R6')
assert ue['passed'] and not ue['references']['missing'] and not build['game_started'] and build['iteration']=='R6'
assert len(ue['checks'])==build['static_checks'] and all(x[1]for x in ue['checks'])
assert build['app_sha256']==pak['app']==rep('WindowsReceipt')['app']==pair['new']['application']!=pair['old']['application']
assert len(pak['hashes'])==pak['matched']==pak['members'] and pak['contact_verified']==22
assert build['total_sounds']==234 and build['weapon_slots']==2 and build['weapon_models']==7
for k,v in pair['code'].items():assert sha(S/k)==v,k
# Allow only imported resident PCM with a corresponding asset, runtime reference and matching export.
clips=data(A/'Contact/Cues.json')['items']
waves=rep('UE_Contact')['waves']
assert [q['id']for q in clips]==list(range(197,219)) and len(set(q['sha256']for q in clips))==22
assert len(waves)==len(rep('ContactHashes'))==22 and rep('SoundQuality')['files']==219
samples=0
payload=Path(sys.argv[1])if len(sys.argv)>1 else None
results={}if payload else rep('ContactReadback')
for clip in clips:
    f=clip['file']
    tag=f[:-4]; header=tag+'.uasset'; body=tag+'.uexp'
    info=waves[header]
    assert info['pcm'] and info['inline'] and not info['loop'] and info['channels']==1
    assert sha(A/f)==info['source']==clip['sha256']
    assert rep('ContactHashes')[header]==info['asset']==sha(P/'Content/Dock07'/header)
    assert '/Game/Dock07/'+tag in ue['references']['runtime']
    assert ue['sounds'][tag]==[clip['id'],clip['duration'],False,clip['peak']]
    with wave.open(str(A/f))as w:
        assert w.getnchannels()==1 and w.getframerate()==48000 and w.getsampwidth()==2
        pcm=w.readframes(w.getnframes())
    if payload:
        assert sha(payload/body)==pak['hashes'][body] and sha(payload/header)==pak['hashes'][header]
        packed=(payload/body).read_bytes()
        results[tag]=dict(offset=packed.find(pcm),pcm_bytes=len(pcm),pcm_sha256=hashlib.sha256(pcm).hexdigest(),export_sha256=sha(payload/body))
    r=results[tag]
    assert r['offset']>=0 and len(pcm)==r['pcm_bytes'] and hashlib.sha256(pcm).hexdigest()==r['pcm_sha256']
    assert r['export_sha256']==pak['hashes'][body]
    samples+=len(pcm)//2
assert len(results)==22
if payload:save('ContactReadback',results)
for stem in ['Impact','Pair']:
    for ext in ['wav','mp3']:
        assert sha(P/'Review/Contact'/(stem+'.'+ext))==rep('ContactAudition')[stem][ext]
assert build['patch']==rep('WindowsReceipt')['patch']==1
plates=rep('ContactPlates')
assert sha(A/'Quay/Chart.json')==plates['backdrop']
assert sha(V/'ReactionChecks.txt')==plates['motion_samples'] and sha(V/'FaultVisibility.json')==plates['fault']
for name,expected in plates['renders'].items():
    file=P/'Review/Contact'/(name+'.png')
    assert sha(file)==expected
    with file.open('rb')as f:assert f.read(24)[16:]==bytes.fromhex('00000f0000000870')
views=rep('FirstWing')
assert all(views['Solo'][k]==views['FirstWing'][k]for k in ('eye','target','width','fov','samples'))
assert set(views['Solo']['poses'])=={'13'} and set(views['FirstWing']['poses'])=={'13','35','57'}
assert all(v['sha256']==plates['renders'][k]for k,v in views.items())
assert len(plates['homes'])==66 and all(plates['homes'][w['slot']]==w['home']for w in ue['interaction']['wings'])
fault=rep('FaultVisibility')
assert all(sha(A/k)==v for k,v in fault['source_hashes'].items())
assert sha(S/'HitResponse.cpp')==fault['post_patch_code'] and 'Facing.RotateVector(Rig.Fault)'in text(S/'HitResponse.cpp')
assert fault['pre_patch']!=pak['app']
rays=fault['rays']
assert len({(tuple(mark),yaw,turn,tick)for mark,yaw,turn,tick,*_ in rays})==len(rays)==840
assert [sum(r[k]==0 for r in rays)for k in [4,5]]==fault['summary']['fully_occluded']==[798,0]
assert all(r[5]>r[4]for r in rays)
# Independent expected distribution and real editor collision checks.
body=text(S/'Threat.h')
lead=body.split('DockLeaders[]={')[1].split('};')[0]
roster=re.findall(r'EBot::(\w+)',lead)
slots=re.findall(r'\{EBot::(\w+),(-?\d+),(-?\d+),(\d+)\}',body.split('DockWings[]={')[1].split('};')[0])
assert len(roster)==22 and len(slots)==len(ue['interaction']['wings'])==44
assert build['patrol_count']==len(roster)+len(slots)==66 and build['save_schema']==3
assert pair['new']['local']==[9,9,9,9,15,15] and pair['old']['local']==[3,3,3,3,5,5]
assert len(set((x,y)for _,x,y,z in slots))==44
kinds=Counter(k for k,x,y,z in slots)
assert kinds=={'Scout':17,'Ray':8,'Spider':11,'Heavy':5,'Spire':3}
for i,((kind,x,y,z),seat) in enumerate(zip(slots,ue['interaction']['wings'])):
    assert seat['slot']==22+i and seat['leader']==i%22 and kind==seat['kind']
    assert seat['home']==[int(x),int(y),int(z)] and seat['body'] is None and seat['aim']=='clear'
    assert (seat['home']==seat['entry'])==(kind=='Spider')
assert slots[13][0]=='Spider' and slots[35][0]=='Ray'
assert all(z in text(S/'Patrol.cpp')for z in ['DockSquad::Join','DockSquad::Entry','DockSquad::Plan','PlanFlight(i,E)','E.Partner=DockAnchor(i)'])
assert 'ReserveWarning(E)' in text(S/'Formation.cpp') and 'ReserveWarning(E)'in text(S/'PortAttacks.cpp')
assert all(z in text(S/'Readouts.cpp')for z in ['侧翼·','电击瘫痪','击飞','灼烧 x%d','DockSector(i)!=D.Wave-1'])
assert 'FString::Printf(TEXT("第 %02d 波   %02d/%02d")' in text(S/'BattleUI.inl')
assert 'FDockTargets Passed' in text(S/'Ballistics.h')
d=text(S/'Ordnance.cpp'); start=d.index('++Kills;')
assert start<d.index('if(Index>=DockLeadCount)',start)<d.index('DropScrap(',start)<d.index('LootRNG.RandRange',start)
assert all(x in text(S/'HarborLedger.cpp') for x in ['TEXT("R6")','DockLedger::Upgrade(Prior)','Schema==1'])
for k,v in {
    'ReactionChecks':['spread=50176','poses=7 rates=9 flight=90 fire_ticks=6 arc=3'],
    'ArrivalProof':['escorts=44 rosters=960 blocked=0','100663296 boolean cases'],
    'SpiderRouteChecks':['wing starts=44 fly-ins=33','wing crawlers=132 blocked=0','attempts 2835 failed 0','swept arcs 12864'],
    'ArchiveChecks':['archive 3756 bytes','66 piles','23 prior checkpoints'],
    'TransitionChecks':['checkpoint transitions=92274688'],
    'MixChecks':['44036 mix combinations, 37 priority cues']}.items():
    assert all(w in text(V/(k+'.txt'))for w in v),k
pins=rep('FormationPins')
assert pins['states']==220 and not pins['outside'] and not pins['overlaps']
for name,count in [('LabelCheck',132),('PaceHUD',90),('PressureUI',28)]:
    summary=rep(name)['summary']
    assert summary['states']==count and not any(summary[key] for key in ('outside','text_overlap','panel_overlap','flags'))
assert len(rep('DeskCanvas')['hashes'])==9
for name,fp in rep('DeskCanvas')['hashes'].items():assert sha(P/'Review/Dispatch'/(name+'.png'))==fp
with (V/'PaceChecks.csv').open(encoding='utf8')as stream:
    pace={r['hit_pct']:r for r in csv.DictReader(stream)if r['mode']=='R6'}
assert len(pace)==6 and all(r['full_clear']==r['seeds']=='4096' for r in pace.values())
assert 180<=float(pace['45']['clear_p50'])<=300
out=dict(scope='Editor geometry and native standalone math checks. Unmeasured real gameplay, no input automation or game launch.',game_started=False,
         app=pak['app'],pak=pak['pak'],static_checks=len(ue['checks']),pcm_count=len(results),pcm_samples=samples,
         previous=Counter(roster),escorts=kinds,current=Counter(roster)+kinds,patrol_count=66,sector_sizes=pair['new']['local'],
         placements_checked=44,clear_arrivals=33,travel_samples=132,arithmetic_schedules=960,
         dense_chart=pins,arc_occlusion=fault['summary']['fully_occluded'],model_seconds={k:float(r['clear_p50'])for k,r in pace.items()})
save('ContactReview',out)
print('R6',pak['app'][:14],sum(out['current'].values()),'patrols, 44 additional positions, exact PCM samples',samples)
