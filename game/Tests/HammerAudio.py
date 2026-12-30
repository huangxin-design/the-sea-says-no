"""Dry, single listener 48 kHz source checks. No engine or sound output."""
import json, wave, hashlib
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
v=root/'Validation'
art=root/'SourceArt'
preview=root/'Review/Hammer'
def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def pcm(path):
    with wave.open(str(path)) as w:
        assert w.getframerate()==48000 and w.getsampwidth()==2 and w.getnchannels()==1
        return np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768
def peak(x):return round(float(20*np.log10(np.max(abs(x)))),3)
def play(buf,cue,t,gain):
    start=round(t*48000)
    n=min(len(buf)-start,len(waves[cue]))
    assert n>0
    buf[start:start+n]+=waves[cue][:n]*gain
clip=read(art/'Hammer/Cues.json')
rows={r['id']:r for r in clip['items']}
assert sorted(rows)==[*range(61,75),*range(158,197)]
assert len({r['sha256']for r in rows.values()})==53
assert all(k in clip['sources'] for k in ['Shot','Steel','Utility','Power','Workshop'])
waves={}
imports=read(v/'UE_Hammer.json')['waves']
assets=read(v/'HammerHashes.json')
assert len(imports)==len(assets)==53
checks={r['id']:r for r in read(v/'SoundQuality.json')['rows']}
for i,r in rows.items():
    file=art/r['file']
    key=r['file'].replace('.wav','.uasset')
    asset=root/'Content/Dock07'/key
    rec=imports[key]
    assert r['sha256']==sha(file)==rec['source'] and assets[key]==sha(asset)==rec['asset']
    assert hashlib.md5(file.read_bytes()).hexdigest().encode() in asset.read_bytes()
    assert rec['id']==i and rec['pcm'] and rec['inline'] and not rec['loop'] and rec['channels']==1
    assert abs(r['duration']-rec['duration'])<.001
    assert not r['loop'] and r['mono'] and r['rate']==48000 and r['onset_ms']<=4
    x=waves[i]=pcm(file)
    assert abs(len(x)/48000-r['duration'])<1.e-5 and abs(peak(x)-r['peak'])<.025
    assert checks[i]['peak_4x_dbfs']<0 and checks[i]['seam_or_end_lsb']<=1
    assert all(str(line[0]) in clip['sources'] and len(line)==len(clip['layers']) for line in r['layers'])
assert read(art/'Mooring/Cues.json')['items'][61:75]==clip['items'][:14]
voicing=['K7','Scatter','Marksman','Arc','Flame','Pistol','Rocket']
for k,key in enumerate(voicing):
    group={i:r['event'] for i,r in rows.items() if r['model']==key}
    wanted={61+k:'Open',68+k:'Drive',158+k:'CycleA',165+k:'CycleB',174+3*k:'Release',175+3*k:'Seat',176+3*k:'Lock'}
    if k in (0,5):wanted.update({172+(k==5):'Last',195+(k==5):'Retain'})
    assert group==wanted,(key,group)
# Sector, front, rear and character sounds excluded. Check worst overlapping feed
# action, accelerated yellow-window reload, repeated shots and the powered triplet.
period=[1/9,.55,.50,1/5.5,1/6,.245,1.1]
timing=[1.52,2.35,2.1,2.04,2.38,1.45,2.66]
release=[.145,.168,.134,.112,.172,.106,.154]
seat=[.56,.68,.59,.52,.67,.53,.65]
volume=[.75,.82,.86,.71,.82,.78,.88]
rate=[24,30,60,90,120,144,240]
cases=[]
for k,model in enumerate(voicing):
    for hz in rate:
        for interval in (period[k]*.97/1.14,period[k],period[k]*1.03):
            for hold in (False,True):
                for quick in (False,True):
                    n=(16,5,6,10,10,8,2)[k]
                    b=np.zeros(10*48000)
                    for j in range(n):
                        t=np.ceil(j*interval*hz-1.e-7)/hz
                        cue=(61+k) if not j else 158+k+7*((j-1)%2)
                        if not hold and j==n-1 and k in (0,5):cue=172+(k==5)
                        play(b,cue,t,.83 if k==4 else .91)
                    start=t+(0 if hold else interval)
                    reload=timing[k]*.95*.85
                    for j,u in enumerate([release[k],seat[k],seat[k]+.096]):
                        offset=.33+(u-.33)/2.6 if u>.33 and quick else u
                        latch=hold and k in (0,5) and j==2
                        cue=195+(k==5) if latch else 174+3*k+j
                        stamp=np.ceil(hz*(start+reload*offset)-1.e-7)/hz
                        play(b,cue,stamp,.5 if latch else [.77,.86,volume[k]][j])
                    cases.append(peak(b))
                    assert cases[-1]<0,(model,hz,interval,hold,quick,cases[-1])
    b=np.zeros(48000*2)
    for j in range(3 if not k else 1):play(b,68+k,.096*j,.9)
    cases.append(peak(b))
    assert cases[-1]<0
# Compare the distributable deterministic dry reference against the in-project samples.
record=pcm(preview/'Seven.wav')
pair=pcm(preview/'Pair.wav')
assert len(record)==28*48000 and len(pair)==2*len(record)
assert np.array_equal(record,pair.reshape(7,2,-1)[:,1,:].ravel())
shots=[6,2,2,4,5,3,1]
check=np.zeros_like(record)
for k,n in enumerate(shots):
    base=k*4+.06
    for j in range(n):
        i=61+k if not j else 158+k+7*((j-1)%2)
        if k in (0,5) and j==n-1:i=172+(k==5)
        play(check,i,base+j*period[k],.83 if k==4 else .91)
    reload_at=base+max(.88,(n-1)*period[k]+.305)
    for j,point in enumerate((release[k],seat[k],seat[k]+.096)):
        play(check,174+k*3+j,reload_at+point*timing[k],[.77,.86,volume[k]][j])
assert np.max(abs(check*32767-record*32768))<=.50001
summary=dict(scope='Source PCM, 1x pitch. No room, PA, other effects or device. Conservative early reload including the quickest feed. No game invocation.',
    voices=len(rows),transients_ms=max(row['onset_ms']for row in rows.values()),
    pcm_bytes=2*sum(len(x)for x in waves.values()),shots=30,feed=23,models=voicing,
    worst_sinc_dbfs=max(checks[i]['peak_4x_dbfs']for i in rows),dry_stacks=len(cases),worst_stack_dbfs=max(cases),
    audible_reference_seconds=28,reference_peak_dbfs=peak(record),files={f.name:sha(f)for f in preview.glob('*')if f.suffix in ('.wav','.mp3')})
assert len(summary['files'])==4
(v/'HammerAudio.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf8')
print(len(cases),'peak tests, max dry mix',max(cases),'dBFS. Preview PCM matches.')
