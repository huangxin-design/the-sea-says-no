"""Estimate a simultaneous hook impact and gunshot from the shipped source WAVs.
This is intentionally an offline level probe. It never opens a mixer or game process.
"""
from pathlib import Path
import json, wave
import numpy as np

root=Path(__file__).resolve().parents[1]
art=root/'SourceArt'
proof=root/'Validation'
cfg=json.loads((proof/'MixDefaults.json').read_text(encoding='utf-8'))
clips=json.loads((art/'Mooring/Cues.json').read_text(encoding='utf-8'))['items']
clips+=json.loads((art/'Hammer/Cues.json').read_text(encoding='utf-8'))['items'][14:]
assert [r['id'] for r in clips]==list(range(197))
assert cfg['platform_db']==-3
assert cfg['MonoChannelUpmixMethod']['entry']=='Linear'
assert cfg['PanningMethod']['entry'] in ('EqualPower','Linear')
for key in ('PlatformHeadroomDB','PanningMethod','MonoChannelUpmixMethod'):
    for f in (root/'Config').rglob('*.ini'):
        assert key not in f.read_text(encoding='utf-8-sig'),(key,f)
code='\n'.join((root/'Source/Dock07Run'/k).read_text(encoding='utf-8-sig') for k in
    ('DockMix.h','DockMotion.cpp','PortAttacks.cpp','Recovery.cpp','Capacitor.cpp','DockAudio.cpp'))
for token in ('40,.94f','39,.79f','41,Loss.Broke?.84f:.97f','42,.54f','Bite,.89f','Winch,.69f',
              'Current==4?.83f:.91f','Weapon(Current,true),.9f','(1-.23f*Focus)','(1-.11f*Focus)','42?.84f:1.f'):
    assert token in code,token
def get(k):
    with wave.open(str(art/clips[k]['file'])) as stream:
        assert stream.getframerate()==48000 and stream.getnchannels()==1
        return np.frombuffer(stream.readframes(stream.getnframes()),dtype='<i2')/32768.
shots=[*range(61,75),*range(158,174)]
files={i:get(i) for i in [39,40,41,42,116,117,*shots]}
def db(x):return round(float(20*np.log10(max(1.e-12,x))),3)
def empty():return np.zeros(2*48000)
platform=10**(cfg['platform_db']/20)
local=.5
pans=[.5 if cfg['PanningMethod']['entry']=='Linear' else 2**(-.5),1.]
states=[[(39,.79)],[(40,.94),(41,.84)],[(40,.94),(41,.84),(42,.54)]]
checks=[]
for gain in pans:
    for damage in states:
        layer=empty()
        for k,base in damage:layer[:len(files[k])]+=files[k]*base*local*.84
        for k,base in [(116,.89),(117,.69*.89)]:layer[:len(files[k])]+=files[k]*base*gain
        mix=layer*platform
        # 2D firing and damage. Test one directly facing and one fully panned combination.
        peak=float(abs(mix).max())
        worst=(None,None)
        total=0
        for k in shots:
            shot=files[k]*local*(.83 if k in (65,162,169) else .90 if 68<=k<75 else .91)*.77*platform
            for tick in range(-24,25):
                shift=tick*400
                start=max(0,shift)
                length=len(shot)+min(0,shift)
                high=float(abs(shot).max())
                if length>0:
                    overlap=mix[start:start+length]+shot[max(0,-shift):]
                    high=max(float(abs(overlap).max()),high)
                if high>peak:peak=high;worst=(k,tick)
                total+=1
        assert peak<1 and total==1470,(gain,damage,db(peak))
        checks.append(dict(local_gain=local,spatial_gain=gain,damage=[p[0] for p in damage],
            scenarios=total,peak_dbfs=db(peak),highest_cue=worst[0],offset_ticks=worst[1]))
out=dict(scope='Offline approximation at 48 kHz. Fixed normal pitch, full warning envelope and no PA. '
    'No attenuation, engine effects, resampling, ambience, codec or other voices. Not a guarantee against clipping.',
    shot_offset_seconds_per_tick=1/120,windows_db=cfg['platform_db'],tests=checks,
    cases=sum(r['scenarios'] for r in checks),max_dbfs=max(r['peak_dbfs'] for r in checks))
(proof/'MixOverlap.json').write_text(json.dumps(out,indent=1)+'\n',encoding='utf-8')
print('Simultaneous hook, damage and one shot',out['cases'],'cases. Highest sample',out['max_dbfs'],'dBFS')