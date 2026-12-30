"""Offline source checks only. Measure intermediate peaks and both ends of every rendered WAV."""
import hashlib, json, wave
from pathlib import Path

import numpy as np

proj=Path(__file__).resolve().parents[1]
sound=proj/'SourceArt'
items=json.loads((sound/'Mooring/Cues.json').read_text(encoding='utf-8'))['items']
assert [r['id'] for r in items]==list(range(158))
items+=json.loads((sound/'Hammer/Cues.json').read_text(encoding='utf-8'))['items'][14:]
assert [r['id'] for r in items]==list(range(197))
items+=json.loads((sound/'Contact/Cues.json').read_text(encoding='utf-8'))['items']
assert [r['id'] for r in items]==list(range(219))
# Three fractional positions between each pair of samples. This is an estimate on
# original PCM, separate from the engine's codec, real-time gain and speaker path.
support=np.arange(-16,17)
kernels=[np.sinc(support-phase)*np.blackman(len(support)) for phase in (.25,.5,.75)]
kernels=[h/h.sum() for h in kernels]
def mag(x):return float(np.max(np.abs(x)))
def db(x):return round(float(20*np.log10(max(x,1e-10))),3)
measure=[]
for row in items:
    f=sound/row['file']
    assert hashlib.sha256(f.read_bytes()).hexdigest()==row['sha256'],f
    with wave.open(str(f)) as w:
        count=w.getnframes()
        assert w.getframerate()==48000 and w.getsampwidth()==2
        v=np.frombuffer(w.readframes(count),dtype='<i2').reshape(-1,w.getnchannels())/32768.
    peak=mag(v)
    bound=peak
    loop=bool(row['loop'])
    for y in v.T:
        x=np.pad(y,(16,16),mode='wrap' if loop else 'constant')
        for h in kernels:bound=max(bound,mag(np.convolve(x,h,'valid')))
    edge=mag(v[0]-v[-1]) if loop else max(mag(v[0]),mag(v[-1]))
    assert edge<=(0 if loop else 1/32768.),(f,edge)
    assert 0<bound<1,(f,bound)
    measure.append(dict(id=row['id'],frames=count,channels=v.shape[1],loop=loop,peak_dbfs=db(peak),
                        peak_4x_dbfs=db(bound),seam_or_end_lsb=int(edge*32768),dc_dbfs=db(mag(v.mean(axis=0)))))
assert [r['id'] for r in measure if r['loop']]==[0,59,60]
report=dict(scope='Source PCM only. Blackman-windowed sinc, 33 taps. No playback, codec or real-time summation.',
            hz=48000,files=len(measure),frames=sum(r['frames'] for r in measure),
            maximum=max(measure,key=lambda r:r['peak_4x_dbfs']),seamless_endpoints=3,rows=measure)
(proj/'Validation/SoundQuality.json').write_text(json.dumps(report,indent=1)+'\n',encoding='utf-8')
print(report['files'],'waves,',report['frames'],'frames, peak',report['maximum'])
print('Highest DC',max(measure,key=lambda r:r['dc_dbfs']))
