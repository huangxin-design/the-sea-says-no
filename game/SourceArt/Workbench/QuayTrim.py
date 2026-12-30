"""Procedural trim sheet for the quay. Generate albedo, tangent normals and packed AO/roughness/metal in one pass."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from math import pi
out=Path(__file__).resolve().parents[1]/'Quay'
rng=np.random.default_rng(70627)
U=rng.uniform
def noise(freq):
    # Coherent value noise. Match spatial frequency per axis in the narrow trim strips.
    ix=x/freq;iy=y/freq
    a,b=np.int32(ix),np.int32(iy)
    u=ix-a;v=iy-b;u=u*u*(3-2*u);v=v*v*(3-2*v)
    f=rng.normal(size=(int(b.max())+2,int(a.max())+2)).astype('f')
    return ((f[b,a]*(1-u)+f[b,a+1]*u)*(1-v)+(f[b+1,a]*(1-u)+f[b+1,a+1]*u)*v).astype('f')
def clamp(x):return np.clip(x,0.,1.)
def mix(a,b,w):
    q=w[:,:,None] if a.ndim==3 else w
    return a*(1-q)+b*q
def col(s):return np.array([int(s[i:i+2],16) for i in (0,2,4)],'f')
def u8(a):return np.clip(a,0.,255.).astype('uint8')
def scars(hi):
    line=Image.new('L',(W,H))
    pen=ImageDraw.Draw(line)
    for i in range(32 if hi else 97):
        a,b=U(0,W),U(0,H)
        n=U(-pi,pi)
        length=U(5,130 if hi else 48)
        dx,dy=np.cos(n)*length,np.sin(n)*length
        w=int(U(1,4)) if i>17 else 1
        pen.line((a,b,a+dx,b+dy),int(U(58,186)),w)
    if hi:
        for _ in range(2):
            a,b=(U(46,W-46),0) if rng.random()<.6 else (0,U(46,H-46))
            n=U(.13,1.53)
            for j in range(rng.integers(7,24)):
                n+=U(-.48,.48);length=U(10,52)
                dx,dy=np.cos(n)*length,np.sin(n)*length
                pen.line((a,b,a+dx,b+dy),int(U(153,230)),int(U(1,4)))
                if rng.random()<.32:
                    pen.line((a,b,a+dy*.65,b-dx*.7),125,1)
                a+=dx;b+=dy
    return np.asarray(line,dtype='f')/255.
def tile(i,base):
    global W,H,x,y
    W=1024;H=1024 if i<8 else 512
    y,x=np.indices((H,W),dtype='f')
    large,body,patch,flake,speck,grain=[noise(s) for s in (272,94,24,7.6,2.4,1)]
    fb=large*.65+body*.36+patch*.32+flake*.22+speck*.14+grain*.09
    edge=np.minimum.reduce([x,y,W-1-x,H-1-y])-9
    scratch=scars(i<6)
    normal=grain*.22+speck*.49+flake*.43+patch*.29+body*.56
    border=edge+1.8*flake+speck*.67+grain*.4
    # An asymmetrical ink seam with a fine sunlit lip, dirt towards the joint.
    lip=clamp(1-abs(border-8)*.44)
    seam=clamp((4-border)*.88)
    stain=clamp((36-edge+fb*10)/34)
    color=np.broadcast_to(col(base),(H,W,3)).copy()
    if i<6 or i==19:
        mineral=clamp((patch+flake*.72+grain*.5+speck*.19-1.18)*1.32)
        sand=clamp((grain+.39*speck-1.57)*1.5)
        holes=clamp((-.66*flake-.81*speck-.73*grain-1.71)*1.8)
        scars0=clamp(scratch*1.5+.11*grain-.11)
        color=mix(color,col('8a5339' if i<4 else '316569'),clamp((fb+.5*body-1.15)*.41))
        color+=((fb*17+normal*7+grain*4+sand*22+mineral*13-holes*51-scars0*86)+lip*25-stain*19)[:,:,None]
        if i in (4,5):
            wet=clamp((fb-.37*body+.274)*1.38)
            color=mix(color,col('263d3f'),wet*.34)
        else:wet=clamp((fb-1.5)*1.26)
        height=normal*.41+grain*.18+mineral*.3-holes*1.37+lip*.8-scars0*2.16-stain*.29-seam*2.12
        rough=clamp(.808+normal*.047+grain*.023-wet*.47+scratch*.044)
        metal=np.zeros_like(x)
        ao=clamp(.986-stain*.21+normal*.029-scars0*.48-holes*.24)
    else:
        checker=i in (6,7,18)
        if i in (13,16):
            color=mix(color,col('292029' if i==13 else 'a33825'),clamp(((x+.58*y+speck*.74+grain*.56)%218-106)*1.5))
        ribs=0.
        if i in (15,21):
            q=np.abs((x if i==15 else y)%71-35.5)
            ribs=clamp((q-18)/7.5)
            color-=(ribs*27)[:,:,None]
        if checker:
            a,b=x+y,x-y
            lo=np.abs(a%57-28.5);hi=np.abs((b+28.5)%57-28.5)
            ribs=clamp(2.9-np.sqrt((lo/3.2)**2+(hi/8.7)**2))
            color+=(ribs*39-np.roll(ribs,4,axis=0)*22)[:,:,None]
        # Salt squeeze-out at the seam, exposed steel on the highest ridges, vertical streaks from fasteners.
        drift=clamp(.9-y/H)*(clamp((np.sin(x*.054)+np.sin(x*.347)+body*.73)*.53-.52))
        skin=fb*.29+patch*.36+flake*.39+speck*.26+grain*.15+stain*1.42+scratch*1.46+drift*.24
        chip=clamp((skin-1.16)*3.3)
        bare=clamp((skin-1.51)*6.1)
        rust=clamp((skin-1.81)*6.7)
        color+=((fb*15+normal*5+grain*2+lip*31-stain*18)+scratch*12-drift*22)[:,:,None]
        color=mix(color,col('e9b981'),chip*.44)
        color=mix(color,col('302832'),bare)
        color=mix(color,col('924329')+(grain*8+fb*11)[:,:,None],rust*.87)
        height=normal*.19+grain*.06-bare*.68+chip*.3-rust*.55+lip*.74-seam*2.7+ribs*2.54+scratch*.46
        rough=clamp((.55 if not checker else .68)+.063*fb+.026*grain-bare*.13+rust*.31)
        if i==20:rough=rough*.38
        metal=clamp((.11 if i in (8,9,10,12,13,15,16,17,20) else .47)+bare*.72-rust*.74+normal*.042)
        ao=clamp(.991-stain*.24+.023*normal-.12*bare)
    color=mix(color,col('241d22'),seam*.94)
    ao=clamp(ao-seam*.38)
    hy,hx=np.gradient(height)
    v=np.stack([-hx*.61,hy*.61,np.ones_like(x)],axis=-1)
    v/=np.sqrt((v*v).sum(2,keepdims=True))
    # G is flipped for tangent-space DirectX in UE. Other textures are linear except albedo.
    return u8(color),u8(np.stack((ao,rough,metal),axis=-1)*255),u8(127.5+v*127.5)
if __name__=='__main__':
    inks='c3987b c8a287 c29779 c99f7d 9c9682 a7a58d 65616a 955b3e b34328 e9951b 20827e 4d4549 e7c394 ec9d25 342836 395065 edd2ae d0602c 423b43 6c5350 246271 4c403a 80685d 9b6250'.split()
    sheets=[np.zeros((4096,4096,3),np.uint8) for i in range(3)]
    for i,col0 in enumerate(inks):
        x0=(i%4)*1024;y0=i//4*1024 if i<8 else 2048+(i-8)//4*512
        a=tile(i,col0)
        for dst,region in zip(sheets,a):
            dst[y0:y0+region.shape[0],x0:x0+1024]=region
        if i%4==3:print('tiles',i+1,flush=True)
    for sheet,suf in zip(sheets,['BC','ORM','NRM']):
        Image.fromarray(sheet).save(out/('T_Q_Trim_'+suf+'.png'),compress_level=5)
