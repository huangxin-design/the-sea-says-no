"""Extract only embedded images from the approved Tripo GLBs, with no third-party links or code."""
from pathlib import Path
import json,struct,io
from PIL import Image
import numpy as np
a=Path(__file__).resolve().parents[1]
raw=a/'Tripo/tripo-out'
out=Path.cwd()/'BakeReview'
out.mkdir(exist_ok=True)
def textures(k):
    f=next(raw.glob('dock07-'+k.lower()+'-*/model.glb'))
    with f.open('rb') as stream:
        assert stream.read(4)==b'glTF';stream.seek(12)
        b,h=struct.unpack('<II',stream.read(8));g=json.loads(stream.read(b))
        start=stream.tell()+8
        assert len(g['images'])==3 and len(g['buffers'])==1
        for entry in g['images']:
            assert 'uri' not in entry
            v=g['bufferViews'][entry['bufferView']]
            stream.seek(start+v.get('byteOffset',0))
            im=Image.open(io.BytesIO(stream.read(v['byteLength'])))
            assert max(im.size)<=8192
            yield entry['name'].split('_')[0],im.convert('RGB')
from PIL import ImageFilter
clamp=lambda x:np.clip(x,0.,1.)
def pack(x):return np.uint8(np.rint(clamp(x)*255))
def luma(b):return b[:,:,0]*.27+b[:,:,1]*.63+b[:,:,2]*.10
def ink(d):
    av=np.asarray(d['Color'],np.float32)/255
    r,g,b=av.transpose((2,0,1))
    L=luma(av)
    sharp=np.asarray(d['Color'].filter(ImageFilter.GaussianBlur(radius=2.75)).convert('L'),np.float32)/255
    edge=clamp((sharp-L-.012)*4.45)
    hue=av-L[:,:,None]
    fine=(L-np.asarray(d['Color'].filter(ImageFilter.GaussianBlur(radius=1.05)).convert('L'),np.float32)/255)
    # Uneven pigment and graphic shadow break, without drawing a line through a UV seam.
    burn=.065*clamp((.30-L)*6.4)
    grade=L*1.04+.018-burn*.74-edge*.128+np.clip(fine,-.09,.09)*.54
    grade+=np.sin((L*9-.16)*np.pi*2)*.006
    v=clamp(grade[:,:,None]+hue*1.095)
    v=v*np.array([1.,.965,.921],'f')+np.array([.013,.014,.029],'f')
    # Preserve the chartreuse plus and amber ceramic lamp as independent hot surfaces.
    mint=clamp((g-r-.13)*9)*clamp((g-.76)*9)*clamp((b-.66)*7)
    lamp=clamp((r-g-.09)*7)*clamp((g-b-.23)*5)*clamp((r-.73)*7)
    emission=np.maximum(.56*mint,lamp)
    neutral=clamp((.142-(av.max(axis=2)-av.min(axis=2)))*11)
    orm=np.asarray(d['ORM'],np.float32)/255
    occ=orm[:,:,0]*(1-.225*edge);metal=clamp(orm[:,:,2]*.83+.27*neutral)
    rough=np.clip(orm[:,:,1]*.74+.195+edge*.124-.077*metal,.205,.94)
    nrm=np.asarray(d['NormalGL'],np.float32)/127.5-1
    nrm[:,:,1]*=-1
    nrm[:,:,:2]*=1.13
    nrm/=np.maximum(.01,np.sqrt(np.sum(nrm*nrm,axis=2)))[:,:,None]
    return dict(BC=pack(v),ORM=pack(np.dstack([occ,rough,metal,emission])),NRM=pack(nrm*.5+.5))

if __name__=='__main__':
    source={m:p.resize((2048,2048),Image.Resampling.LANCZOS) for m,p in textures("Medic")}
    ch=ink(source)
    for channel,data in ch.items():
        Image.fromarray(data).save(out/('T_S_Medic_'+channel+'.png'),compress_level=7)
    mask=ch['ORM'][:,:,3]
    ref=json.loads((a/'Rescue/MedicBake.json').read_text())
    assert int((mask>100).sum())==ref['emissivePixels']
    for suffix,data in ch.items():
        file='T_S_Medic_'+suffix+'.png'
        pixels=np.asarray(Image.open(a/'Rescue'/file))
        assert np.array_equal(data,pixels),suffix
    print('Verified all three Medic maps including alpha',ref['emissivePixels'])
