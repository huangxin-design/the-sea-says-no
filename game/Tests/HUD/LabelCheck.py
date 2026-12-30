"""Static 4K interface checks. Read glyph alpha from the project atlas, ignoring duplicate outline layers."""
from pathlib import Path
from PIL import Image
from collections import defaultdict
from functools import lru_cache
import numpy as np, json,sys,re
g=Path(__file__).resolve().parents[2]
def inspect(source):
    glyphs=(g/'Source/Dock07Run/Marks.inl').read_text(encoding='utf-8-sig').split('TEXT("')[1].split('")')[0]
    sheet=np.asarray(Image.open(g/'SourceArt/Breakers/T_B_Type.png').getchannel('A'))
    layout=[list(map(int,row)) for row in re.findall(r"\{(\d+),(\d+),(\d+),(\d+)\}",(g/'Source/Dock07Run/Sheets.h').read_text())]
    plates=np.asarray(Image.open(g/'SourceArt/Storm/T_S_Deck.png').getchannel('A'))
    @lru_cache(maxsize=1500)
    def dot(i,b):
        x=2+128*(i%32);y=2+128*(i//32)
        u=np.minimum(((np.arange(b)+.5)*124/b).astype(int),123)
        return sheet[y+u[:,None],x+u]>=160
    @lru_cache(maxsize=50)
    def box(i,w,h):
        x,y,a,b=layout[i];u=x+np.floor((np.arange(w)+.5)*a/w).astype(int)
        v=y+np.floor((np.arange(h)+.5)*b/h).astype(int)
        return plates[v[:,None],u]>=205
    batch={}
    for line in source.read_text(encoding='utf-8-sig').splitlines():
        if line.startswith('F '):
            k=line.split()[1];batch[k]=[]
        elif line:batch[k].append(line.split())
    scenes=[];flags=[]
    for name,items in batch.items():
        width=int(name.rsplit('_',1)[-1])*2 if '--pace' in sys.argv else 3840
        char=np.zeros((2160,width),np.int32);panel=np.zeros_like(char,dtype=np.bool_)
        used=defaultdict(list);chars={};outside=0;count=0;occ=[];over=[]
        for idx,row in reversed(list(enumerate(items,1))):
            if int(row[-1][-2:],16)<170 or row[0] not in 'TRS':continue
            typ=row[0];p=list(map(float,row[1:-1]))
            if typ=='T':
                x,y,s,i=p;i=int(i);w=h=round(s*2)
                px=round(x*2);py=round(y*2)
                if any(abs(a-x)<=4 and abs(b-y)<=4 and abs(c-s)<1 for a,b,c in used[i]):continue
                used[i].append((x,y,s))
                if px<0 or py<0 or px+w>width or py+w>2160:
                    outside+=1;continue
                bits=dot(i,w)
                size=int(bits.sum())
                if not size:continue
                count+=1
                chars[idx]=glyphs[i]
                view=char[py:py+h,px:px+w]
                shared=view[bits];z=shared[shared>0]
                overlay=int(np.count_nonzero(panel[py:py+h,px:px+w]&bits))
                if len(z)>0:
                    over.append([idx,glyphs[i],round(x),round(y),float(round(len(z)/size,3)),chars[int(z[0])]])
                if overlay>0:
                    occ.append([idx,glyphs[i],round(x),round(y),float(round(overlay/size,3))])
                view[bits]=idx
            else:
                if typ=='R':x,y,w,h=p
                else:i,x,y,w,h=p
                px=round(x*2);py=round(y*2);w=round(w*2);h=round(h*2)
                if w<=0 or h<=0:continue
                l,r=max(0,px),min(width,px+w);u,v=max(0,py),min(2160,py+h)
                if r<=l or v<=u:continue
                if typ=='S':panel[u:v,l:r]|=box(int(i),w,h)[u-py:v-py,l-px:r-px]
                else:panel[u:v,l:r]=True
        raw=len(over);blocked=len(occ)
        over=[x for x in over if x[4]>=.05]
        occ=[x for x in occ if x[4]>=.05]
        if outside or over or occ:flags.append((name,outside,len(over),len(occ),(over+occ)[:2]))
        scenes.append(dict(name=name,n=count,outside=outside,any_text=raw,any_panel=blocked,blocked=occ,overlap=over))
    return scenes,flags
states,flags=inspect(Path(sys.argv[1]))
assert len(states)==(90 if '--pace' in sys.argv else 28 if '--stress' in sys.argv else 132)
summary=dict(states=len(states),glyphs=sum(v['n'] for v in states),
    outside=sum(v['outside'] for v in states),text_overlap=sum(v['any_text'] for v in states),
    panel_overlap=sum(v['any_panel'] for v in states),flags=len(flags))
print(summary)
record=dict(scope='2160 px height, static atlas, nearest-neighbour estimation. Colour alpha at least 170, atlas glyph alpha at least 160, plate alpha at least 205. Repeated stamp with x and y offsets at most 4 logical units counted once. Reject clipping or 5% coverage by another glyph, solid rectangle or plate. Does not include lines, visor, item images, contrast or runtime scaling.',summary=summary,states=states)
Path(sys.argv[2]).write_text(json.dumps(record,indent=1,ensure_ascii=False)+'\n',encoding='utf-8')
assert not flags,flags[:2]
