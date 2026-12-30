# Matched-level, time/frequency comparison of single shots in the final primary bank.
# No game and no mixer. This is a signal test, not a human intelligibility score.
from pathlib import Path
import json,wave
import numpy as np
P=Path(__file__).resolve().parents[1]
A=P/'SourceArt'
def data(p):return json.loads(p.read_text(encoding='utf8'))
def pcm(path):
    with wave.open(str(path))as w:return np.frombuffer(w.readframes(w.getnframes()),'<i2')/32768.
bank={row['id']:pcm(A/row['file'])for row in data(A/'Hammer/Cues.json')['items']if row['event'] in ['Open','CycleA','CycleB']}
def profile(x,lo,hi,ratio=1):
    y=np.interp(np.arange(48000)*ratio,np.arange(len(x)),x,right=0)
    blocks=np.concatenate([y[n:n+4800] for n in range(0,43201,2400)]).reshape(-1,4800)
    mag=abs(np.fft.rfft(blocks*np.sqrt(np.hanning(4800))))**2
    bins=np.fft.rfftfreq(4800,1/48000)
    bands=np.geomspace(lo,hi,18)
    cells=np.stack([mag[:,(bins>=u)&(bins<v)].sum(axis=1)for u,v in zip(bands,bands[1:])])
    return np.sqrt(cells/cells.sum()).ravel()

def signatures(first,lo,hi,ratio=1):
    return np.stack([profile(bank[i],lo,hi,ratio)for i in range(first,first+7)])
results=[]
for lo,hi in [(60,15000),(220,7800),(350,5300)]:
    attempts=hits=0
    margin=1.
    for rate in (.963,1.,1.039):
        models=signatures(61,lo,hi,rate)
        for offset in (158,165):
            distances=signatures(offset,lo,hi)@models.T
            for i,line in enumerate(distances):
                hits+=int(np.argmax(line)==i)
                attempts+=1
                margin=min(margin,line[i]-np.max(np.delete(line,i)))
    base=signatures(61,lo,hi)
    score=round(float(base[0]@base[5]),4)
    assert attempts==hits==42 and margin>0 and score<.82
    results.append(dict(hz=[lo,hi],pairs=attempts,closest_match=hits,worst_margin=round(float(margin),4),K7_P8=score))
summary=dict(scope='Primary single shots, 19 windows of 100 ms spaced 50 ms apart, 17 log-spaced energy bands, sum-normalized, square-root inner product. Does not estimate listener accuracy or playback-device response.',
             onset_variants=[.963,1.,1.039],tests=results)
(P/'Validation/HammerBands.json').write_text(json.dumps(summary,indent=2)+'\n')
print('Single shot / cycle signatures',sum(q['closest_match']for q in results),'of',sum(q['pairs']for q in results))
