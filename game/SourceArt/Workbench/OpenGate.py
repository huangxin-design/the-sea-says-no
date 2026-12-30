"""Reposition the complete quay shutter and its hull. Preserve all unrelated FBX property data."""
from pathlib import Path
import numpy as np,struct,sys,zlib
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tests'))
from QuayWalk import fbx

def select(v,idx):
    v=v[:,[1,0,2]]*100
    ind=np.where(idx<0,-1-idx,idx).reshape(-1,3)
    p=v[ind];b=p.min(1);c=p.max(1)
    target=((b[:,0]>-100)&(b[:,0]<-2.0)&(c[:,0]<45)&(b[:,1]<600)&(c[:,1]>-1205)&(b[:,2]<482)&(c[:,2]>-12))
    mask=np.zeros(len(v),bool)
    mask[ind[target]]=True
    for step in range(200):
        b0=mask.sum()
        mask[ind[mask[ind].any(1)]]=True
        if b0==mask.sum():break
    reject=mask&((v[:,0]<-65)|(v[:,0]>47))
    for step in range(200):
        b0=reject.sum()
        reject[ind[reject[ind].any(1)]]=True
        if b0==reject.sum():break
    mask &= ~reject
    assert mask.sum()==1538 and not (mask[ind].any(1)^mask[ind].all(1)).any()
    return mask

def imprint(source,dest,delta):
    inp=source.read_bytes()
    header=struct.Struct('<QQQB' if struct.unpack_from('<I',inp,23)[0]>=7500 else '<IIIB')
    order=fbx(source,True)
    out=bytearray(inp[:27])
    changes={}
    for (name,_),rec in order:
        if name not in ('SM_Run_Pier','UCX_SM_Run_Pier_02'):continue
        vv=rec['Vertices'].reshape(-1,3).copy()
        if name.startswith('UCX'):selects=np.full(len(vv),True)
        else:selects=select(vv,rec['PolygonVertexIndex'])
        vv[selects,1]+=delta
        changes[rec['Vertices'].tobytes()]=vv.tobytes()
    assert len(changes)==2
    def visit(a,b):
        while a+header.size<=b:
            e,n,size,ln=header.unpack_from(inp,a)
            if not e:
                out.extend(inp[a:a+header.size])
                return a+header.size
            p=a+header.size+ln
            key=inp[a+header.size:p]
            raw=inp[p:p+size]
            start=len(out)
            out.extend(inp[a:p])
            if key==b'Vertices':
                num,enc,dl=struct.unpack_from('<III',raw,1)
                data=zlib.decompress(raw[13:]) if enc else raw[13:]
                changed=changes.pop(data,None)
                if changed:
                    payload=zlib.compress(changed,6)
                    raw=raw[:5]+struct.pack('<II',1,len(payload))+payload
            out.extend(raw)
            end=visit(p+size,e)
            assert end==e
            header.pack_into(out,start,len(out),n,len(raw),ln)
            a=e
        return a
    pos=visit(27,len(inp))
    assert not changes
    # Binary FBX footer magic, 16-byte alignment and version.
    ver=inp[23:27]
    assert inp[-140:-136]==ver
    out.extend(inp[pos:pos+16])
    out.extend(bytes(16-len(out)%16))
    out.extend(inp[-144:])
    dest.write_bytes(out)
    deltaCheck=fbx(dest,True)
    assert len(deltaCheck)==len(order)==51
    for ((na,_),a),((nb,_),b) in zip(order,deltaCheck):
        assert na==nb and np.array_equal(a['PolygonVertexIndex'],b['PolygonVertexIndex'])
        dv=b['Vertices']-a['Vertices']
        assert (np.isclose(dv,0)|np.isclose(dv,delta)).all()
        assert np.count_nonzero(dv)==(1538 if na=='SM_Run_Pier' else 8 if na.endswith('_02') else 0)
    print('Moved shutter only',len(out),'bytes',len(order),'objects')
if __name__=='__main__':
    original,opened=map(Path,sys.argv[1:3])
    assert opened.resolve()!=original.resolve()
    imprint(original,opened,-119.)
