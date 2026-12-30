"""Harbor non-runtime checks. Needs numpy and Pillow. Add --draw-file for the isolated HUD draw stream."""
import argparse,hashlib,wave
from PIL import Image
import ast,json,math,re,struct,zlib
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
src=root/'SourceArt'
tree=ast.parse((root/'Tests/PierPaths.py').read_text(encoding='utf-8-sig'))
tree.body=[s for s in tree.body if isinstance(s,ast.FunctionDef) and s.name in ('fbx','hull','art')]
exec(compile(tree,'PierPaths.py','exec'))
def tris(f):
    [((_,_),data)]=fbx(f,True)
    v=data['Vertices'].reshape(-1,3)[:,[1,0,2]]*100
    idx=data['PolygonVertexIndex']
    return v[np.where(idx<0,-1-idx,idx)].reshape(-1,3,3)

val=root/'Validation'
code=root/'Source/Dock07Run'
coast=src/'Shore'
def obj(f):return json.loads(f.read_text(encoding='utf-8-sig'))
def sha(f):
    with f.open('rb') as h:return hashlib.file_digest(h,'sha256').hexdigest()
def read(k):return (code/k).read_text(encoding='utf-8-sig')
def sequence(body,*samples):
    i=0
    for sample in samples:i=body.index(sample,i)+len(sample)

parser=argparse.ArgumentParser()
parser.add_argument('--draw-file',type=Path)
parser.add_argument('--package',action='store_true')
options=parser.parse_args()
shore=read('Shore.cpp')
loot=read('Salvage.cpp')
display=read('Readouts.cpp')
motion=read('DockMotion.cpp')
hud=read('BattleUI.inl')
radio=read('FirstShift.cpp')

# Match the eligibility path, the irreversible credit, then inert debris. Only the ground item can be dismantled.
sequence(read('Aftermath.cpp'),'if(!Found','Brood?Shells[ShellSlot]:Waste.AddDefaulted_GetRef()','if(!Brood)','W.Battery=Part(TEXT("E_DryCell"))')
sequence(shore,'!W.Battery || W.Age<.61f','if(W.Pull<=0)','Dist>425','>116 || !Clear(Here,Origin)','if(Dist>275)','continue;','++Collected;',
         'W.Pull+dt/.34f','W.Battery=nullptr;','if(!Collected) return;','Returned+=Collected;','GrantCharge(8*Collected);','LastCharge=Cell.Level-Before;')
sequence(shore,'Offline>0 || FinishTime>0','W.Battery && W.Pull>0','W.Battery=nullptr;','if(FinishTime<=0','FMath::Min(3,Returned)',
         'FinishTime-.62f-.345f*i','T/1.48f','T>=.22f && FreedFish==i','++FreedFish;')
sequence(motion,'const float dt=FMath::Min(Delta,.1f)','StepCarrier(dt);','StepShore(dt);','if(FinishTime>0) return;','StepLoot(dt);','StepCells(dt);')
sequence(loot,'AimDrop!=Salvaging','StopSalvage();','ReclaimTime<.55f','if(Kit.Salvage(','Alert(RecycleReceipt(Ammo,Count))','Take(Item);',
         '::RecycleReceipt(','++RecycledGuns;','GrantCharge(32);')
assert loot.count('++RecycledGuns;')==1 and 'Pack.Recycle(' not in loot and loot.count('RecycleReceipt(Ammo,Count)')==1 and shore.count('++Collected;')==1
assert 'Returned>=3?EPortCall::Listen:Returned?EPortCall::Parcel:EPortCall::Release' in loot
assert 'D.Won=FinishTime>=3;' in display and 'D.FreedCrabs=FinishTime>=1.f && Boss.Cleared==3?1:0;' in display
sequence(hud,'行动完成','Items=D.Returned+D.RecycledGuns','Animals=D.FreedFish+D.FreedCrabs','解救动物','回收电子垃圾','寄居蟹','拆解武器')
# Discrete-time reference calculation, independent of UE.
rates=[10,24,30,45,60,90,120,144,240]
cases=0
for hz in rates:
    for cells in range(23):
        freed=0
        t=.001
        while t<3.1:
            t+=1/hz
            for i in range(min(3,cells)):
                if t-.62-.345*i>=.22 and freed==i:freed+=1
            if t>=3:assert freed==min(cells,3)
        cases+=1

# Sweep the actual FBX vertices at 2 ms intervals, against inflated rims and each other.
assert 'FVector(7745+155*Index,888+14*Index,-146)' in shore and 'Drift(-288-90*i,-75,0)' in shore
assert 'FVector(7730,940,-20)' in motion and 'Eye(7630,474,205)' in motion
tip=tris(src/'Shore/SM_E_Mackerel.fbx')
v=np.unique(tip.reshape(-1,3),axis=0)
def poses(j,time,drift,seat):
    u=time[:,None,None]/1.48
    d=np.array(drift,dtype='float64')
    z=np.array([0,0,1.])
    fw=d/1.48+z*490*(1.48-2*time[:,None,None])
    fw/=np.linalg.norm(fw,axis=-1,keepdims=True)
    rt=np.cross(z,fw);rt/=np.linalg.norm(rt,axis=2,keepdims=True)
    up=np.cross(fw,rt)
    w=-np.sin(2*np.pi*u)*math.pi/10
    pts=seat-[0,0,30]+d*u+z*490*u*(1-u)*1.48**2
    return pts+(1-.12*j)*(fw*v[None,:,0:1]+(rt*np.cos(w)+up*np.sin(w))*v[None,:,1:2]+(up*np.cos(w)-rt*np.sin(w))*v[None,:,2:])
def check(seats,ds):
    t=np.arange(0,1.48+.345*2,.002)
    shapes=[];report=[]
    for j in range(3):
        ts=t-.345*j
        ix=np.nonzero((ts>0)&(ts<1.48))[0]
        time=ts[ix]
        f=poses(j,time,ds[j],np.array(seats[j]))
        aa=np.full((len(t),2,3),np.nan)
        aa[ix,0]=f.min(1);aa[ix,1]=f.max(1);shapes.append(aa)
        hit=[]
        for k in range(3):
            delta=f-seats[k];x,y,h=np.moveaxis(delta,-1,0)
            skip=(h>56)|(h<-24)
            rim=(np.abs(y)<=74)&(np.abs(x)<=74)&((np.abs(y)>=54)|(np.abs(x)>=54))
            if ((~skip)&rim).any():
                at=time[np.where(((~skip)&rim).any(1))]
                hit.append((k,float(at[0]),float(at[-1])))
        assert not hit and f[:,:,1].min()>700,(j,hit)
        report.append([int(round(f[-1,:,0].mean())),int(round(f[-1,:,1].mean()))])
    for a0,b0 in ((0,1),(1,2),(0,2)):
        a=shapes[a0];b=shapes[b0]
        overlap=np.minimum(a[:,1],b[:,1])-np.maximum(a[:,0],b[:,0])
        gap=float(-np.nanmax(np.min(overlap,1)).round(2))
        assert gap>0
        report.append(gap)
    return report

seats=[[7745+155*i,888+14*i,-146] for i in range(3)]
flight=check(seats,[[-288-90*i,-75,0] for i in range(3)])
# Check the pressurised canal jump against the net rim, moving gate and both concrete bridge cuts.
canal=read('Quay.cpp')
assert 'Open=.27f, Flight=1.72f' in canal and '124*FMath::Min(1.f,FlushTime*3)' in canal
def canal_fish():
    t=np.arange(0,1.72,.002)[:,None,None]
    fw=np.array([337/1.72,0.,0.])+[0,0,490]*(1.72-2*t)
    fw/=np.linalg.norm(fw,axis=-1,keepdims=True)
    rt=np.array([0.,1.,0.]);up=np.cross(fw,rt)
    points=t*[337/1.72,0.,0.]+[0,0,490]*t*(1.72-t)-[0,0,32.]
    pos=points+fw*v[None,:,0:1]+rt*v[None,:,1:2]+up*v[None,:,2:]
    x,y,z=np.moveaxis(pos,-1,0)
    rim=(np.abs(y)<=74)&(np.abs(x)<=74)&((np.abs(y)>=54)|(np.abs(x)>=54))
    lid=124*np.minimum(1.,(t[:,:,0]+.27)*3)
    assert not ((z<=56)&(z>=-24)&rim).any()
    assert not ((z>=43)&(z<=56)&(np.abs(y-lid)<=60)&(np.abs(x)<=59)).any()
    assert (x-5175).min()>-5890 and (x-5175).max()<-4700 and (y-583).min()>-752 and (y-583).max()<-52
    return dict(steps=len(t),step_ms=2,collisions=0,crest_cm=round(float(points[:,0,2].max()-149),2))
jump=canal_fish()
hashes=obj(val/'ShoreHashes.json')
assert len(hashes)==19 and all(sha(root/'Content/Dock07'/k)==h for k,h in hashes.items())
baked=obj(coast/'Baked.json')
for k,b in baked.items():
    tri=tris(coast/(k+'.fbx'))
    assert len(tri)==b['tris'] and np.isfinite(tri).all()
    assert np.allclose(tri.min((0,1)),np.array(b['min_m'])[[1,0,2]]*100,atol=.01)
ntris=sum(b['tris'] for b in baked.values())
rays=sum(b.get('rays',0) for b in baked.values())
assert len(baked)==13 and ntris==5615 and rays==63900
inks=obj(val/'ShorePress.json')
assert len(inks['seats'])==4 and len(inks['atlas_coverage'])==6 and min(inks['atlas_coverage'])>.998
assert sum(map(len,obj(coast/'Press.json').values()))==inks['total_tris']==290
with Image.open(coast/'T_E_Writ.png') as im:
    assert im.size==(4096,2048) and 'A' in im.getbands()
    im.verify()
pa=obj(coast/'PA.json')
assert [k['id'] for k in pa]==[158,159,160,161]
for k in pa:
    file=src/k['file']
    assert sha(file)==k['sha256'] and k['text'] in radio and str(k['duration'])+'f' in radio
    ue=obj(val/'UE_Shore_PA.json')[file.with_suffix('.uasset').as_posix().split('SourceArt/')[1]]
    with wave.open(str(file)) as w:
        assert w.getnchannels()==1 and w.getframerate()==48000 and w.getsampwidth()==2
        assert abs(w.getnframes()/48000-ue['duration'])<.001 and ue['source']==k['sha256']
marks=read('Marks.inl').split('TEXT("')[1].split('"')[0]
assert len(set(marks))==len(marks)==797
with Image.open(src/'Breakers/T_B_Type.png') as im:
    alpha=im.getchannel('A')
    assert im.size==(4096,4096)
    for i in range(661,len(marks)):
        x,y=i%32*128,i//32*128
        glyph=alpha.crop((x,y,x+128,y+128))
        l,b,r,h=glyph.getbbox()
        assert l>=2 and b>=2 and r<=126 and h<=126 and r-l>20 and h-b>20,marks[i]
out=dict(scope='Source audit, offline trajectories, asset integrity and isolated HUD. No game execution.',
    game_started=False,canal=jump,reference_cases=cases,rates_hz=rates,rim_hits=0,landing_xy_cm=flight[:3],separation_cm=flight[3:],
    meshes=len(baked),triangles=ntris,ao_rays=rays,assets=len(hashes),broadcasts=len(pa),glyphs=len(marks),
    source={k:sha(code/k) for k in ('Shore.cpp','Aftermath.cpp','Salvage.cpp','Readouts.cpp','DockMotion.cpp','BattleUI.inl','FirstShift.cpp')})
if options.draw_file:
    seq={}
    for row in options.draw_file.read_text().splitlines():
        if row.startswith('F '):key=row.split()[1];seq[key]=''
        if row.startswith('T '):seq[key]+=marks[int(row.split()[4])]
    assert len(seq)==132
    # Totals are drawn twice (shadow, face). Labels and subtotals are drawn once.
    for k,c,g,a in [('17_Done',5,2,3),('114_Zero',0,0,0),('115_Return',1,1,1),('116_Net',66,10,4)]:
        line=seq[k]
        assert line.startswith('行动完成')
        assert '回收电子垃圾'+f'{c+g:02d}'*2+f'件废电池{c}节/拆解武器{g}把' in line
        assert '解救动物'+f'{1+a:02d}'*2+f'只寄居蟹1只/海鱼{a}条' in line
    assert '回收电池/补弹并供电放生闸' in seq['110_Cell'] and '放生闸1/3充能+8' in seq['111_Credit']
    assert '游戏成就08/08' in seq['116_Net']
    assert '备弹+36' in seq['117_Ammo'] and '备弹+0' not in seq['111_Credit']
    assert 'D.FreedFish=FreedFish+(FlushTime>0?1:0)' in display
    for k,sound in zip(['110_Cell','111_Credit','113_First','112_Jump'],pa):assert sound['text'] in seq[k]
    out.update(draw_states=len(seq),settlement_examples=4)
if options.package:
    pkg=obj(val/'Package.json')
    assert pkg['revision']=='Harbor' and not pkg['game_started'] and pkg['total_sounds']==234
    assert pkg['added_PA']==11 and pkg['new_ue_assets']==120 and pkg['added_meshes']==24 and pkg['cook_errors']==0
    out.update(package=pkg['app_sha256'])
(val/'ShoreReview.json').write_text(json.dumps(out,indent=2)+'\n')
print('Shore PASS',cases,'release cases,',ntris,'triangles,',rays,'AO rays,',len(pa),'broadcasts,',out.get('settlement_examples',0),'receipt samples')
