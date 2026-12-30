"""Bake urban quay geometry, packed UVs, contact occlusion and custom collision for UE 5.8."""
from pathlib import Path
import bpy,sys,math,itertools,random,json,numpy as np
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from math import sin,cos,pi,tau,sqrt,ceil,radians
here=Path(__file__).resolve().parent
out=here.parent/'Quay'
plan=json.loads((out/'Plan.json').read_text(encoding='utf8'))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
rng=random.Random(716060)
u=rng.uniform;pick=rng.choice
X=V((1,0,0));Y=V((0,1,0));Z=V((0,0,1))
dark=14;iron=11;orange=17;oxide=8;yellow=9;blue=15;stripe=13;teal=10;bone=12
painted=['Trim','Ink','Water']
materials={k:bpy.data.materials.new('M_Q_'+k) for k in painted}
faces=[];collision=[];inventory={}
def xyz(p):return (p[1]*.01,p[0]*.01,p[2]*.01)
def uv_tile(i,x,y):
    a=(i%4)*1024;b=i//4*1024 if i<8 else 2048+((i-8)//4)*512
    return ((a+10+x*1004)/4096,1.-(b+10+y*(1004 if i<8 else 492))/4096)
def poly(p,t,col=1.,uv=None,mat='Trim'):
    if len(p)<3:return
    q=[V(r) for r in p]
    if uv is None:
        if len(p)==3:uv=((0,0),(0,1),(1,.5))
        elif len(p)==4:uv=((0,0),(1,0),(1,1),(0,1))
        else:uv=[(.5+.49*cos(tau*i/len(p)),.5+.49*sin(tau*i/len(p)))for i in range(len(p))]
    if mat=='Trim':uv=[uv_tile(t,*xy) for xy in uv]
    shade=(col,)*3 if isinstance(col,(float,int)) else col
    for j in range(1,len(q)-1):
        ids=(0,j+1,j)
        a,b,c=[q[k]for k in ids]
        if (b-a).cross(c-a).length<.1:continue
        faces.append((tuple(xyz(q[k]) for k in ids),tuple(uv[k]for k in ids),mat,shade))
def rect(o,r,d,t,col=1.,a=1.,b=1.):
    p=V(o)-(V(r)+V(d))*.5
    poly((p,p+r,p+r+d,p+d),t,col,[(0,0),(a,0),(a,b),(0,b)])
def stamp(i,o,r,d):
    x=i%4;y=i//4
    uv=[((x+u0)/4,1-(y+v)/8) for u0,v in [(0,0),(1,0),(1,1),(0,1)]]
    p=V(o)-(V(r)+V(d))*.5
    poly((p,p+r,p+r+d,p+d),0,1,uv,'Ink')
def wallprint(i,x,y,z,w,h):
    stamp(i,(x,y,z),X*w,-Z*h)
def flagprint(i,x,y,z,w,h):
    stamp(i,(x,y,z),Y*w,-Z*h)
def arrow(i,x,y,deg=0,l=192,w=100,z=1.3):
    r=X*cos(radians(deg))+Y*sin(radians(deg))
    stamp(i,(x,y,z),r*l,Z.cross(r)*w)
def box(o,dim,t,c=1.,rot=0,lip=0):
    o=V(o);a,b,h=[v*.5 for v in dim]
    dx=X*cos(rot)+Y*sin(rot);dy=-X*sin(rot)+Y*cos(rot)
    if not lip:
        rect(o+Z*h,dx*2*a,dy*2*b,t,c)
        rect(o-Z*h,dy*2*b,dx*2*a,t,c*.59)
        for side in [-1,1]:
            rect(o+dx*a*side,dy*(-side*2*b),-Z*2*h,t,c*.78)
            rect(o+dy*b*side,dx*(side*2*a),-Z*2*h,t,c*.93)
        return
    e=min(a*.56,b*.56,h*.52,lip)
    P=[(a-e,b),(-a+e,b),(-a,b-e),(-a,-b+e),(-a+e,-b),(a-e,-b),(a,-b+e),(a,b-e)]
    ring=lambda z,p:[o+dx*(x*(1-p/a))+dy*(y*(1-p/b))+Z*z for x,y in P]
    lo=ring(-h,0);mid=ring(h-e*.55,0);top=ring(h,.6*e)
    for i in range(8):
        r=i-1
        poly((lo[r],lo[i],mid[i],mid[r]),t,c*u(.7,.97))
        poly((mid[r],mid[i],top[i],top[r]),t,c*u(1.03,1.51))
    poly(lo[::-1],t,c*.51);poly(top,t,c)
def frame(axis):
    d=V(axis).normalized()
    a=d.orthogonal().normalized()
    return a,d.cross(a)
def beam(a,b,w,d,t,c=1.):
    a,b=V(a),V(b)
    U,L=frame(b-a)
    U*=w*.5;L*=d*.5
    p=[a+U+L,a-U+L,a-U-L,a+U-L];q=[r-a+b for r in p]
    for i in range(4):poly((p[i-1],p[i],q[i],q[i-1]),t,c*(.74+.09*i))
    poly(p[::-1],t,c*.71);poly(q,t,c)
def pipe(a,b,r,t,n=7,c=1.,cap=True,r2=None):
    a,b=V(a),V(b)
    U,L=frame(b-a)
    ring=[U*cos(tau*i/n)+L*sin(tau*i/n) for i in range(n)]
    p=[a+v*r for v in ring];q=[b+v*(r if r2==None else r2) for v in ring]
    for i in range(n):
        poly((p[i-1],p[i],q[i],q[i-1]),t,c*(.6+.44*(ring[i].z+.51)))
    if cap:
        poly(p[::-1],t,c*.64);poly(q,t,c)
def wire(a,b,sag,r,t=dark,n=10):
    a,b=V(a),V(b);p=a
    for i in range(1,n+1):
        w=i/n;q=a.lerp(b,w)-Z*(sag*4*w*(1-w))
        pipe(p,q,r,t,4,.69,False)
        p=q
def bolt(a,axis,r=5):
    o=V(a);d=V(axis).normalized()
    pipe(o-d,o+d*1.75,r*1.36,dark,7,.97)
    pipe(o+d*1.76,o+d*3,r,22,6,1.43)
def collider(p,q):
    collision.append([xyz(v) for v in p+q])
def wall_hull(xa,ya,za,xb,yb,zb):
    ring=lambda z:[V((x,y,z)) for x,y in ((xa,ya),(xb,ya),(xb,yb),(xa,yb))]
    collider(ring(za),ring(zb))
def each(a,b,step):
    count=max(1,round((b-a)/step))
    for i in range(count):yield a+(b-a)*i/count,a+(b-a)*(i+1)/count
def deck(x0,y0,x1,y1,h,k,mode):
    v0=[V((x0,y0,h)),V((x1,y0,k)),V((x1,y1,k)),V((x0,y1,h))]
    collider([V((p.x,p.y,-55)) for p in v0],v0)
    def f(x,y):return V((x,y,h+(k-h)*(x-x0)/(x1-x0)))
    for xa,xb in each(x0,x1,251 if mode!='grid' else 168):
        for ya,yb in each(y0,y1,234 if mode!='grid' else 155):
            p0,p1,p2,p3=[f(x,y)for x,y in [(xa,ya),(xb,ya),(xb,yb),(xa,yb)]]
            t=pick([0,1,2,3,2,3,0]) if mode=='slab' else pick([4,5,5,4]) if mode=='drain' else pick([6,7,18,7])
            uv=[(0,0),(1,0),(1,1),(0,1)]
            j=rng.randrange(4);uv=uv[j:]+uv[:j]
            poly((p0,p1,p2,p3),t,u(.87,1.074),uv)
            if mode=='grid' and (int(xa)%2==0 or h!=k):
                for yp in [ya+8,yb-8]:
                    o=f(xa+9,yp)
                    rect(o+Z*.32,X*6,Y*6,iron,.6)
    for i in range(4):
        p,q=v0[i-1],v0[i]
        btm=-273 if mode!='grid' else -8
        for a,b in each(0,(p-q).length,237):
            u0=p.lerp(q,a/(p-q).length);u1=p.lerp(q,b/(p-q).length)
            l0=u0.copy();l1=u1.copy();l0.z=l1.z=btm
            poly((l0,l1,u1,u0),15 if mode=='grid' else 19,.81)
            if mode=='grid':
                beam(u0-Z*7,u1-Z*7,13,12,9,.98)
                if u0.z>72:beam(l0,u0,12,14,8,.9)
    if mode=='grid':
        for y in (y0+16,y1-16):
            a=f(x0,y)+Z*.81;b=f(x1,y)+Z*.81
            rect((a+b)*.5,b-a,Y*17,9,1.05)
            for lo,hi in each(0,(b-a).length,48):
                p=a.lerp(b,(lo+hi)*.5/(b-a).length)
                r=(b-a).normalized()
                rect(p+Z*.14,r*11+Y*6,Y*16,14,.78)
    else:
        for y in [y1-29,y1-114] if y1>1050 else []:
            for l,r in each(x0,x1,340):
                rect(((l+r)*.5,y,.49),X*(r-l-3),Y*11,9)

def railing(a,b,base,h,kind):
    a,b=V(a),V(b);axis=(b-a).normalized();side=axis.cross(Z)
    n=max(1,round((b-a).length/192))
    for j in range(n):
        p=a.lerp(b,j/n);q=a.lerp(b,(j+1)/n)
        if kind=='surf' and j%5 in (1,2,4) or kind=='return':
            axis0=axis*((q-p).length-4)
            B=(p+q)*.5
            for side0 in (-1,1):
                rect(B+side*(side0*15)+Z*56,axis0*side0,-Z*112,16 if j%3==1 else pick([0,1,3,2]),.9)
                if j%4==1:rect(B+side*(side0*15.7)+Z*52,axis0*.57*side0,-Z*71,16)
                rect(B+axis0*.5*side0+Z*56,-side*30*side0,-Z*112,19)
            rect(B+Z*112,axis0,-side*31,pick([0,1,3,2]))
            wire(B-axis*25+Z*111,B+axis*21+Z*111,-27,2.4,11,4)
        else:
            beam(p+Z*10,q+Z*10,20,21,8)
            for v in [p,q]:
                pipe(v+Z*4,v+Z*h,5,11,6)
                pipe(v+Z*(h*.72),v+Z*(h*.91),5.6,9,6)
                box(v+Z*14,(16,16,14),22)
            for f in (.5,1.):
                pipe(p+Z*(h*f),q+Z*(h*f),5 if f==1 else 3.4,9 if f==1 else iron,6)
            if j%5==1 and kind=='cut':
                rect((p+q)*.5+Z*h*.68+side*5.9,-axis*84,-Z*46,13)
def shed(x0,y,x1,z):
    # Dented corrugated bays, open half-lit roller doors behind structural columns and service lines.
    for j,(l,r) in enumerate(each(x0,x1,629)):
        x=(l+r)/2;w=r-l-12
        col=pick([15,15,8,22,11])
        top=z+u(-77,175)
        box((x,y-413,top/2),(w+9,754,top),col)
        for side in [-1,1]:
            pos=(x+side*w/2,y-13,top/2)
            box(pos,(21,36,top+15),11)
            box((pos[0],y+6,top/2),(14,5,top+15),8)
        rect((x,y-29,top/2),X*w,-Z*top,col,.86)
        for lo,hi in each(l+11,r-11,124):
            rect(((lo+hi)*.5,y-24,top*.56),X*(hi-lo-2),-Z*top*.82,15 if col!=8 else 8,u(.8,1.03))
        if j%3!=2:
            box((x,y-17,199),(w-61,18,399),14)
            rect((x,y-6,203),X*(w-97),-Z*409,21,.76)
            rect((x,y-4,30),X*(w-97),-Z*39,13,.74)
            box((x,y-7,431),(w-43,75,45),22)
            if j%2==0:
                wallprint([12,13,14,15][int(abs(x)//713)%4],x,y,226,w-136,197)
        else:
            for k in range(12):
                ox=x+((k%4)-1.5)*115.;oz=111+k//4*140
                box((ox,y-14,oz),(109,39,126),pick([11,8,10,15]))
                rect((ox,y+7,oz),X*85,-Z*94,21,.89)
                box((ox+17,y+11,oz+31),(42,8,13),9)
        box((x,y+48,487),(w+32,185,24),8)
        for s in [-1,1]:
            a=x+s*(w/2-23)
            beam((a,y,350),(a,y+114,477),15,12,11)
        box((x,y+140,483),(w+4,9,29),yellow)
        for k in range(7):
            p=x+(k-3)*(w/7)
            box((p,y-7,572),(w/7-4,16,99),14)
            rect((p,y+2,573),X*(w/7-14),-Z*82,pick([20,11,20,14]),.78)
            if rng.random()<.26:beam((p-28,y+6,553),(p+27,y+10,590),14,7,22)
        for j2 in range(2):
            pipe((l,y+31,642+41*j2),(r,y+31,642+41*j2),11+j2*4,8 if j2 else 10,7)
            pipe((l+14,y+31,642+41*j2),(l+22,y+31,642+41*j2),18+j2*4,11,8)
        for lo,hi in each(l,r,141):
            box(((lo+hi)*.5,y-393,top+14),(hi-lo-1,903,18),pick([8,15,11,22]))
        if j%2:
            pipe((x,y-240,top),(x,y-240,top+312),47,8,9)
            for h in (117,210,286):pipe((x,y-240,top+h),(x,y-240,top+h+17),53,11,9)
            box((x+125,y-246,top+69),(133,259,161),12)
        else:
            pipe((x,y-69,top),(x,y-69,top+332),6,iron)
            for h in (147,225,267):beam((x-111,y-70,top+h),(x+111,y-70,top+h),6,6,iron)
def scrapbin(mid,w,d,h,t):
    x,y,z=mid
    box((x,y,z+h*.5),(w,d,h),t,.86,0,9)
    for s in [-1,1]:
        for o in (-.4,-.15,.15,.4):
            box((x+w*o,y+s*d*.5,z+h*.5),(11,12,h),22)
        for v in (-.34,.34):
            box((x+s*w*.5,y+v*d,z+h*.5),(10,11,h),11)
        box((x,y+s*d*.5,z+h-6),(w+10,18,14),8)
        box((x+s*w*.5,y,z+h-6),(16,d,14),8)
    for i in range(max(4,int(w*d/4100))):
        ox=x+u(-.33,.33)*w;oy=y+u(-.32,.32)*d
        box((ox,oy,z+h-8),(u(36,74),u(25,64),u(24,43)),pick([11,22,15,12,8,14]),u(.61,1.),u(-.7,.7))
def machines(mid,w,d,h):
    x,y,z=mid;front=w<d
    R=Y if front else X;D=-X if front else Y;W=max(w,d);L=min(w,d)
    n=max(1,round(W/88));height=h/(max(1,round(h/81)))
    for j in range(round(h/height)):
        for i in range(n):
            p=V((x,y,z+height*(j+.5)))+R*W*((i+.5)/n-.5)
            body=pick([12,12,12,22,15,11])
            box(p,((L-3) if front else (W/n-2),W/n-2 if front else L-3,height-2),body,u(.79,1.07),0,4)
            q=p+D*L*.5
            if (j+i)%3:
                rect(q,R*(W/n*.81),-Z*height*.72,14,.83)
                rect(q+D*1.1+Z*3,R*(W/n*.67),-Z*height*.46,20 if i%4==1 else 11,.61)
                for k in (-1,0,1):rect(q+D*1.1-Z*height*.30+R*(8*k),R*5,-Z*3,9,.87)
            else:
                rect(q,R*(W/n*.69),-Z*(height*.66),21,.91)
                rect(q+D*.71+Z*height*.17,R*(W/n*.5),-Z*(height*.18),12,1.13)
        box((x,y,z+height*(j+1)),(w,d,4),iron,.65)
    for s in [-1,1]:
        a=V((x,y,z))+R*(s*.345*W)+D*(L*.5+2.4)
        beam(a,a+Z*h,5,6,dark)
        beam(a+Z*h,a+Z*h-D*L,7,5,dark)
def crt(o,w,h,d,paint,turn=0):
    # Mid-distance CRTs. The case, rounded glass, channel grille and rotary knob use one atlas.
    o=V(o);r=Y*cos(turn)-X*sin(turn);f=r.cross(-Z)
    box(o,(d,w,h),paint,.95,turn)
    a=o+f*(d*.5+.7)-r*w*.056+Z*.9
    rect(a,r*w*.774,-Z*h*.82,dark,.98)
    glass=[(-.31,.33),(.31,.33),(.337,.269),(.337,-.268),(.31,-.31),(-.31,-.31),(-.337,-.268),(-.337,.27)]
    poly([a+f*.54+r*(w*x)+Z*(h*z) for x,z in glass],20,pick([.5,.8,.87,1.05]))
    rect(a+f*.83-Z*h*.24,r*w*.52,-Z*h*.012,15,.53)
    for i in range(3):
        rect(a+r*w*.46+Z*h*(.28-i*.077),r*w*.086,-Z*h*.04,11)
    rect(a+r*w*.46-Z*h*.2,r*w*.076,-Z*h*.086,9)
def flanged(a,b,r,t):
    a,b=V(a),V(b);axis=(b-a).normalized()
    pipe(a,b,r,t,10)
    for k in (.088,.912):
        q=a.lerp(b,k)
        pipe(q-axis*r*.12,q+axis*r*.12,r*1.23,iron,10)
        pipe(q,q+axis*3,r*1.26,yellow,10)
def drum(o,r,d):
    o=V(o)
    pipe(o-X*d*.49,o+X*d*.49,r*.796,dark,14)
    for i in range(6):
        at=o+X*(d*((i+.5)/6-.5))
        pipe(at-X*d*.046,at+X*d*.046,r*.803,22 if i%3==0 else iron,14,.86,False)
    for side in [-1,1]:
        f=X*side;a=o+f*(d/2)
        pipe(a-f*6,a,r,8,16)
        pipe(a,a+f*.8,r*.91,yellow,16)
        pipe(a+f*.9,a+f*1.5,r*.72,iron,12)
        for i in range(6):
            angle=i*pi/3
            ray=Y*cos(angle)+Z*sin(angle)
            rect(a+f*1.94+ray*r*.55,ray*r*.63,f.cross(ray)*r*.09,22,1.1)
        pipe(a,a+f*4,r*.34,22,9)
        pipe(a+f*4,a+f*5,r*.21,dark,9)
def recover_cart(kind,x,y,z,w,d,h):
    # Backboards close the reel corners; low wheels and trim never replace a physical screen.
    tint={'cart':8,'filter':10,'spool':9}[kind]
    box((x+w*.23,y,z+h*.5),(w*.54-8,d-7,h-6),iron,.79)
    for side in (-1,1):
        edge=y+side*(d*.5-5)
        box((x,edge,z+h*.5),(w-1,9,h),tint)
        beam((x-w*.39,edge+side*5,z+12),(x+w*.39,edge+side*5,z+h-10),6,6,11)
    box((x,y,z+h-3),(w,d,6),22)
    box((x,y,z+7),(w,d,14),tint)
    rect((x-w/2-.4,y,z+8),Y*(d-6),-Z*9,13)
    if kind=='cart':
        for i in (-1,0,1):
            for j in range(2):
                crt((x-3,y+i*(d-19)/3,z+46+57*j),(d-23)/3,54,w-6,pick([12,12,22,15]))
        for side in (-1,1):
            band=y+side*(d*.21)
            beam((x-w/2-2,band,z+14),(x-w/2-2,band,z+h+2),5,3,8)
            box((x,band,z+h+1),(w+6,6,3),8)
        wire((x-w/2-3,y-d*.32,z+h-2),(x-w/2-4,y+d*.36,z+h-7),h*.52,1.9)
    elif kind=='filter':
        for i in (-1,0,1):
            c=V((x-w*.27,y+i*45,z+11))
            flanged(c,c+Z*(h-22),14,10 if i else 12)
        box((x-w*.45,y,z+h*.62),(8,d-25,46),10)
        stamp(22,(x-w*.5-.3,y,z+h*.62),Y*84,-Z*38)
        if h>190:flagprint(14,x-w/2-1,y,z+65,d-32,57)
    else:drum((x,y,z+h*.526),min(h*.439,d*.42),w-5)
    for i in (-1,1):
        rect((x+w/2-3,y,z+h*(.5+i*.18)),-Y*(d-15),-Z*(h*.27),21,.79)
    # Steel straps across the back, so cover reads in reverse as well.
    for j in (-1,1):box((x+w*.5-2,y+j*d*.36,z+h*.5),(5,9,h),tint,.93)
def cablemat(x,y,width,turn):
    a=X*cos(turn)+Y*sin(turn);b=Z.cross(a)
    for l,r in each(-width/2,width/2,150):
        c=V((x,y,.82))+a*((l+r)*.5)
        rect(c,a*(r-l-1),b*53,dark)
        rect(c+Z*.09,a*(r-l-3),b*30,21)
        for s in (-1,1):
            rect(c+Z*.11+b*20*s,a*(r-l-3),b*5,yellow,.84)
            rect(c+Z*.19+a*((r-l)/2-6)*s,a*7,b*50,22)
def scrap(x,y,turn):
    # Clusters of cracked circuit boards and batteries lie flat, away from the marked line.
    d=X*cos(turn)+Y*sin(turn);r=Z.cross(d)
    for i in range(11):
        p=V((x,y,1))+d*u(-80,80)+r*u(-18,18)
        if i%3==0:
            pipe(p+Z*2,p+Z*2+r*14,3,9 if i<6 else 22,6)
            pipe(p+Z*2+r*2,p+Z*2+r*11,3.12,dark,6,.96,False)
        else:
            box(p,(u(17,31),u(10,18),1.4),10 if i%2 else 15,.8,u(-1,1))
            box(p+Z*1.3,(8,7,1.8),dark)
            box(p+Z+Y*5,(13,1,1),12)

def wall(index,kind,x0,y0,z0,x1,y1,z1):
    for block in plan['rails'].get(str(index),[(x0,y0,z0,x1,y1,z1)]):
        wall_hull(*block)
    w=x1-x0;d=y1-y0;h=z1-z0
    x=(x0+x1)/2;y=(y0+y1)/2;z=(z0+z1)/2
    if kind in ('surf','cut','return','ledge'):
        a=V((x0,y,z0)) if w>d else V((x,y0,z0))
        b=V((x1,y,z0)) if w>d else V((x,y1,z0))
        railing(a,b,z0,146 if kind=='surf' else 198 if kind=='return' else h-5,kind)
    elif kind=='shed':shed(x0,y1,x1,z1)
    elif kind=='leg':
        box((x,y,z),(w-3,d-6,h),11,.91)
        for s in [-1,1]:
            box((x,y+s*(d/2-8),z),(w+3,14,h),8)
        for i,(l,r) in enumerate(each(z0,z1,175)):
            rect((x0-2,y,(l+r)/2),Y*(d+3),-Z*(r-l-2),13 if i==1 else pick([8,17,8,22]),1.15)
            for dy in (-1,1):bolt((x0-3,y+dy*d*.34,l+20),-X,6)
        box((x,y,36),(w+23,d+16,72),2,.92,0,8)
    elif kind=='panel':
        box((x,y,11),(w,d,22),11,.96,0,6)
        box((x+8,y,70),(w-21,d-15,106),10,1.04,0,12)
        box((x,y,96),(w,d,65),9,1.,0,9)
        rect((x0-1,y,94),Y*103,-Z*54,14,1.)
        for j in (-1,1):
            pipe((x-3,y+j*31,30),(x-3,y+j*31,63),8,11,6)
            bolt((x0-2,y+j*46,77),-X,3.5)
        k=0 if x<-8000 else 1 if x<-4000 else 2
        flagprint(24+k,x0-2,y,95,85,43)
        box((x,y,127),(w+3,d+9,8),11)
    elif kind=='door':
        for a,b in each(y0,y1,212):
            box((x,(a+b)*.5,z),(w,b-a-3,h),pick([8,15,22]))
            for s in (-1,1):
                for t in (80,398):rect((x+s*(w*.5+.7),(a+b)*.5,t),Y*(-s*(b-a)),-Z*16,9)
        if y>0:flagprint(11,x0-2,y,225,d-121,265)
        else:flagprint(15,x0-2,-773,311,541,234)
    elif kind=='jersey':
        box((x,y,z),(w*.88,d*.88,h-3),pick([2,3,1]),1.,0,12)
        box((x,y,z0+11),(w,d,23),19,.98,0,6)
        for s in (-1,1):
            rect((x+s*(w*.442+1),y,z),Y*(-s*d*.8),-Z*(h*.61),16)
            rect((x,y+s*(d*.442+1),z),X*(s*w*.8),-Z*(h*.61),16)
        for k in (-1,1):
            a=V((x,y+d*k*.245,z1-.5))
            wire(a-Y*22,a+Y*22,-16,2.6,11,5)
    elif kind=='screen':machines((x,y,z0),w,d,h)
    elif kind=='skip':scrapbin((x,y,z0),w,d,h,8 if x<-8100 else 10)
    elif kind=='machine':
        box((x+125,y,103),(195,d*.96,204),22,.74)
        for s in (-1,1):
            pipe((x+182,y+s*120,103),(x+182,y+s*120,577),35,11,9)
            for i in range(3):
                q=198+i*123
                pipe((x+182,y+s*120,q),(x+182,y+s*120,q+21),41,8,9)
            box((x+169,y+s*241,274),(42,39,549),8)
        beam((x+167,y-247,510),(x+167,y+247,510),36,42,11)
        box((x-21,y,497),(16,439,181),14)
        flagprint(8,x-30,y,497,427,169)
        for sy in [-1,1]:beam((x+159,y+179*sy,511),(x-13,y+179*sy,511),12,16,11)
        for j in range(5):
            box((x+u(-49,38),y+u(-149,149),328+u(-33,3)),(57,64,42),pick([22,12,8,11]),1.,u(-1,1))

def gantry(x,l,r,tag):
    mid=(l+r)*.5;w=r-l
    loading=tag=='hook'
    text={'01':0,'02':1,'03':2,'hook':10}[tag]
    accent=teal if tag=='02' else 8
    for z in [681,864]:
        box((x,mid,z),(131,w+208,36),iron)
        box((x-59,mid,z),(31,w+209,54),accent)
    for i,(a,b) in enumerate(each(l,r,193)):
        beam((x,a,696 if i%2 else 854),(x,b,854 if i%2 else 696),26,21,accent)
        if i%2==1:
            box((x-48,.5*(a+b),776),(53,b-a-3,156),pick([accent,17,22]))
            for h in [724,821]:bolt((x-77,a+22,h),-X)
    for s,y in [(1,l),(-1,r)]:
        beam((x+7,y,459),(x+8,y+s*255,679),31,36,11)
        if loading:
            box((x,y,941),(284,255,105),yellow)
            for j in (-1,1):beam((x+93*j,y,627),(x+j*294,y,915),24,23,11)
        else:
            pipe((x+47,y,706),(x+47,y,1116),8,11)
            for j in (920,1030):pipe((x+47,y,j),(x+47,y,j+32),12,9)
            wire((x,y,934),(x,y-s*395,737),142,4.5)
    if not loading:
        for i in (0,1,2):
            wire((x-9+i*5,l,713),(x+25*i,r-235*i,711),114+41*i,3.6 if i==1 else 2.6)
        # Torn pennant, a physical wayfinding cue in the skyline.
        for j in range(8):
            y=r-389+31*j
            z=835-(247+u(-19,38))
            v0=V((x-75+21*cos(j*1.6),y,z))
            v1=V((x-75+21*cos((j+1)*1.6),y+30,z+u(-55,40)))
            poly([V((x-83,y,859)),V((x-83,y+30,859)),v1,v0],9,u(.91,1.15))
        for j in range(2):
            z=771-j*65
            for s in (-1,1):
                beam((x-111,r-265+s*89,z+42),(x-112,r-265,z-12),22,16,dark,.66)
        # Bolted angled section identification, facing traffic.
        y=l+306
        box((x-95,y,684),(46,610,278),11)
        rect((x-121,y,683),Y*591,-Z*261,accent,.88)
        flagprint(text,x-122.6,y,684,575,257)
        for s in (-1,1):
            for dy in [-1,1]:bolt((x-122,y+dy*281,684+s*115),-X,5)
        signY=l-116
        for z0 in (186,392,596):
            box((x-77,signY,z0),(21,202,210),accent)
        flagprint(16+text,x-90,signY,439,190,254)
        box((x-62,signY,96),(65,211,187),13)
    else:
        for y in [mid-673,mid+650]:
            pipe((x-75,y,775),(x+72,y,775),86,13,12)
            pipe((x-96,y,775),(x+99,y,775),41,11,9)
        box((x,0,820),(235,345,168),8)
        box((x,0,754),(253,356,27),13)
        box((x-95,l+219,692),(20,367,208),11)
        flagprint(10,x-107,l+219,692,348,178)
        for angle in range(0,360,30):
            aa=radians(angle);v=X*cos(aa)+Y*sin(aa)
            rect(V((x,0,1.3))+v*448,Z.cross(v)*209,-v*42,13,.95)
        for j in (-1,1):rect((x,464*j,1.5),X*231,Y*42,9,.97)
def coastwire(p0,p1):
    p0,p1=V(p0),V(p1)
    for z,sag in ((0,97),(47,121),(122,206)):
        wire(p0+Z*z,p1+Z*z,sag,4,11,17)
def crane(x,y,h,g):
    o=V((x,y,-211))
    for j in (-1,1):
        for k in (-1,1):
            a=o+X*(470*j)+Y*(358*k)
            b=o+X*(169*j)+Y*(147*k)+Z*(h*.48)
            beam(a,b,93,113,11)
            pipe(a,a+Z*174,104,15,6)
    box(o+Z*(.515*h),(562,496,171),11)
    box(o+Z*(.579*h),(498,469,99),9)
    pipe(o+Z*(h*.59),o+Z*(h*.792),165,8,8)
    box(o+Z*(.854*h),(632,458,263),8)
    box(o+Z*(.944*h),(319,325,222),12)
    rect(o+Z*(.961*h)-X*163,Y*293,-Z*113,20,.62)
    a=o+Z*h+X*211*g;b=o+Z*(1.5*h)-X*1191*g-Y*352
    for s in [-1,1]:beam(a+Y*62*s,b+Y*62*s,37,36,8)
    beam(a+Z*155,b+Z*95,34,27,11)
    for j in range(13):beam(a.lerp(b,j/13),a.lerp(b,(j+1)/13)+Z*111,18,19,11)
    beam(a+X*140*g,a+Z*(h*.48),54,61,8)
    wire(a+Z*(h*.48),b+Z*115,74,7)
    pipe(b,b-Z*840,6,11)
    box(b-Z*886,(121,112,76),13)
def horizon():
    # Island silhouettes and dry lead-in canal. Keep the middle-distance horizon above the water.
    for i in range(20):
        x=-21700+i*1190;y=u(13230,16500);h=u(823,2020);size=u(1900,3200)
        pipe((x,y,-735),(x+u(-250,250),y,h),size,19,7,.62,True,size*.6)
    for i in range(25):
        x=-17400+i*761;z=u(390,1020)
        box((x,-5200,z*.38),(u(712,1278),u(930,1840),z),pick([11,8,15,19]),.91)
        if i%3==1:
            for p in (-200,135):
                h=u(1210,2190)
                pipe((x+p,-4630,12),(x+p,-4640,h),91,8,7,.93,True,69)
                for n in range(2):pipe((x+p,-4640,h-216*n-93),(x+p,-4640,h-216*n),83,12,7)
    for x,y,h,g in [(-10775,5137,1962,-1),(-6810,7360,1782,1),(-5300,9162,1680,1),(-2245,6810,2106,1),(-8460,-4280,1772,1),(-16270,525,1956,-1)]:
        crane(x,y,h,g)
    for i in range(13):
        x=-16040+u(-499,389);y=-4722+i*651
        box((x,y,210),(1932,1349,u(890,2112)),pick([8,15,11,21]),.79)
    for i in range(3):
        x=-11435+i*4036
        for j in range(6):
            y=3325+i*546+j*232
            pipe((x,y,-425),(x,y,106),43,22,8)
            pipe((x,y,45),(x,y,76),46,12,8)
            if j>0:wire((x,y-232,63),(x,y,63),109,4,11)
    for l,r in each(-20980,120,3900):
        for a,b in each(-3650,17610,3500):
            y=(a+b)*.5
            quad=[V((l,a,-174)),V((r,a,-174)),V((r,b,-174)),V((l,b,-174))]
            poly(quad,0,u(.93,1.03),[(p.x*.0011,p.y*.002)for p in quad],'Water')
    for i in range(576):
        x=u(-14000,0);y=u(2300,8100)
        if i<94:x=u(-7500,-4710);y=u(-751,-51)
        w=u(18,317);q=V((x,y,-173+u(1,5)))
        poly((q-X*w*.4,q+X*w*.5-Y*u(3,16),q+X*w*.38+Y*1.4,q-X*w*.1+Y*u(2,9)),pick([12,0,10,20,10]),u(.71,1.14))
    wreck()

def wreck():
    # The zero-landfill barge, aground behind the filtration works. Bay has no player collision.
    from mathutils import Euler
    base=len(faces)
    o=V((-3680,8760,-174))
    def p(x,y,z):return o+V((x,y,z))
    outline=[(-2140,-302),(-1900,-487),(1320,-487),(1840,-362),(2280,0),(1840,362),(1320,487),(-1900,487),(-2140,302)]
    ring=lambda k,z:[p(x*k,y*k,z+max(0,(x-1180)*.169))for x,y in outline]
    foot=ring(.89,-460)
    for scale,h,t,c in [(.97,-58,17,1.),(.99,88,8,1.12),(1.,369,11,.74),(1.01,408,17,.92),(1.018,453,11,1.04),(1.02,478,12,.94)]:
        top=ring(scale,h)
        for j in range(len(top)):poly((foot[j-1],foot[j],top[j],top[j-1]),t,c)
        foot=top
    poly(top,19,.69)
    for x in range(-1800,1301,220):
        pipe(p(x,-493,285),p(x,-516,285),31,19,8)
        pipe(p(x,-516,285),p(x,-523,285),21,14,8)
        beam(p(x-80,-495,88),p(x-80,-495,404),13,17,22,.54)
    for x in [-1630,-1320,-1010,860,1170]:
        wire(p(x-55,-490,489),p(x,-544,227),24,6,14)
        pipe(p(x,-507,197),p(x,-583,197),89,14,10,.78)
        pipe(p(x,-583,197),p(x,-587,197),46,11,10)
    # A missing row of doors exposes the cargo.
    for x in [-529,96,722,1347]:
        for j in range(1+(x<1250)):
            for k in range(2+(j==1 and x==96)):
                t=pick([8,10,15,17,19])
                z=605+k*251
                y=-298+446*j
                if x==1347 and k==1:continue
                box(p(x,y,z),(599,307,243),t,.84)
                for s in range(-263,272,58):box(p(x+s,y-153,z),(10,12,228),11,.68)
                for s in (-290,290):box(p(x+s,y-155,z),(15,19,248),22)
    for i in range(42):
        x=1304+(i%7)*72;y=-318+(i//7%2)*111;z=764+63*(i//14)
        q=p(x,y,z)
        box(q,(70,91,61),pick([12,22,11,8]))
        rect(q-Y*46,-X*54,-Z*44,20,.87)
    for x in [-743,-90,569]:
        pipe(p(x,-503,420),p(x,-503,1055),20,19)
    box(p(-94,-535,796),(1443,60,617),11,.69)
    stamp(13,p(-94,-568,796),-X*1356,-Z*594)
    # Aged bridge with a projecting observation deck, louvres, funnel and aerials.
    for z,w,d,h,t in [(723,806,759,498,12),(983,981,991,50,19),(1107,877,895,213,12),(1239,946,973,65,8)]:
        box(p(-1410,0,z),(w,d,h),t,.92,lip=28)
    for s in (-1,1):
        for j in range(-3,4):
            box(p(-1410+j*109,448*s,1126),(88,17,102),20,.76)
            box(p(-1410+439*s,j*109,1126),(15,87,102),20,.76)
        for j in [-1,0,1]:box(p(-1410+j*219,s*381,776),(139,12,175),21)
    for z,z2,t in [(1240,1476,11),(1476,1578,8),(1578,1630,12),(1630,1674,14)]:
        pipe(p(-1620,46,z),p(-1620,46,z2),118,t,10)
    for x,h in [(-1114,1858),(1836,1339)]:
        pipe(p(x,0,475),p(x,0,h),21,19,8,1,True,9)
        for j in (0,1):
            z=h-128-j*202
            beam(p(x,-182,z),p(x,182,z),17,26,22)
            wire(p(x,-163,z),p(x,0,z+79),14,6)
        wire(p(x,0,h-50),p(x-266,208,999 if x<0 else 623),61,5,11)
    wire(p(-1114,0,1714),p(1836,0,1255),215,7)
    wire(p(-1114,50,1610),p(1836,66,1255),310,5,11)
    tilt=Euler((-.052,-.231,.077)).to_matrix()
    pivot=V(xyz(o))
    for i in range(base,len(faces)):
        tri,uv,m,c=faces[i]
        faces[i]=(tuple(tuple(pivot+tilt@(V(v)-pivot)) for v in tri),uv,m,c)
    # Displaced water and an open containment boom.
    for j in range(43):
        a=3.28+j*.067
        q=p(2645*cos(a),1540*sin(a),0)
        d=V((-169*sin(a),99*cos(a),0))
        pipe(q,q+d,18,9 if j%4 else 11,6)
        q.y-=u(8,137)
        rect(q+Z*4,X*u(33,245),Y*u(5,16),12,.84)

def leaning_number(x,y,t,i):
    # Bolted steel panel canted toward the first sight line, with the numeral stencilled over the joints.
    r=V((.51,.86,0)).normalized()
    n=V((-.86,.51,0)).normalized()
    up=(Z+r*.118-n*.09).normalized()
    o=V((x,y,-8))
    back=V((x+31,y-14,-8))
    for d in [-113,113]:
        a=o+r*d
        beam(a,a+up*646,24,34,11)
        beam(back+r*d,back+r*d+up*583,28,37,8)
        beam(a+up*424,a-n*128+Z*18,19,22,8)
    for col in range(3):
        for j in range(4):
            p=o+r*((col-1)*103)+up*(j*155+80)+n*(20.+u(-.18,.18))
            rect(p,r*102,-up*153,t,u(.78,1.13))
            for sx in (-1,1):
                for sz in (-1,1):bolt(p+r*(sx*40)+up*(sz*66),n,3.4)
    stamp(16+i,o+up*402+n*21,r*274,-up*329)
    stamp(i,o+up*145+n*21,r*278,-up*110)
    for h in (17,219,633):beam(o+up*h-r*169+n*21,o+up*h+r*169+n*21,13,11,11)
    for p in (-1,1):rect(o+up*316+r*(p*162)+n*21,r*17,-up*625,13)
def tarp(x,y,span,width,h,t):
    # A pair of sailcloth awnings above the salvage line, visibly patched and frayed.
    def anchor(a,b):
        lift=31*sin(a*5*pi+b*2)+23*cos(a*11*pi+7*b)
        return V((x+(a-.5)*span,y+b*width,h+lift-126*sin(a*pi)*(.43+.57*b)-b*69))
    for j in range(24):
        a=j/24;b=(j+1)/24
        for m in range(5):
            v=m/5;w=(m+1)/5
            quad=[anchor(a,v),anchor(b,v),anchor(b,w),anchor(a,w)]
            poly(quad,t,u(.84,1.07),[(a,v),(b,v),(b,w),(a,w)])
        p=anchor(a,1);q=anchor(b,1)
        if j%5!=1:
            poly((p,q,q-Z*u(15,80),p-Z*u(25,55)),t,u(.72,.86))
        pipe(p,q,3.4,11,5,1.,False)
    for sign in [0,1]:
        p=anchor(sign,1)
        q=anchor(sign,0)
        wire(p-Z*22,q+Z*106,21,3.4,11,7)
        beam(q-Z*63,p,11,16,iron)
def stains(i,lo,hi):
    # Broken tyre ink passes across joints. Place only on the base surface, never over bridge water.
    for k in range(56):
        x=u(lo+96,hi-91);y=u(-1121,1018)
        if -7700<x<-4500 and -1010<y<188:continue
        if k<13:
            n=pick([28,29,20])
            l=u(63,169)
        elif k<28:
            n=pick([7,23]);l=u(116,260)
        else:
            n=30+k%2;l=u(112,274)
        arrow(n,x,y,u(-19,19) if n in (7,23) else u(-180,180),l,l*u(.36,.72),.28+.006*k)
    for j in range(55):
        x=u(lo+204,hi-139);y=u(-1048,946)
        if -7640<x<-4510 and -977<y<137:continue
        for k in range(rng.randint(3,9)):
            p=V((x+u(-39,39),y+u(-29,29),u(.5,1.5)))
            if abs(y)<211 and j%3:continue
            if k<2:
                box(p,(u(5,16),u(8,13),u(2,4)),pick([10,11,14,22,8]),u(.67,1.02),u(-1,2))
            else:
                r=u(1.8,5.4)
                pipe(p-Z*1.2,p+Z*u(1,4),r,pick([1,3,11,15]),4,u(.8,1.16),True,r*.63)
def detail(sector):
    if sector==0:
        arrow(5,-8440,-1115,90,158,88)
        leaning_number(-10221,-955,8,0)
        tarp(-10105,-1842,1721,1348,881,9)
        wire((-11240,-1695,817),(-10928,-784,724),104,3)
        # A stacked CRT intake funnel sits above the hopper.
        for i in range(8):
            q=V((-9721+u(-67,74),-940+i*51,342+u(0,14)))
            box(q,(61,46,43),pick([12,22,11]),1.,0.,3)
            rect(q-X*30.81,Y*39,-Z*29,20,.76)
    if sector==1:
        tarp(-5515,-2181,1369,829,752,10)
        for j in range(3):
            x=-7133+j*491
            pipe((x,-2150,162),(x,-2150,892),36,11,7)
            pipe((x,-2150,859),(x,-2150,1044+j*35),46,12,7)
            pipe((x,-2150,939),(x,-2150,984),47,8,7)
    if sector==2:
        arrow(5,-539,-799,90,150,77)
        # Towing line suspended above the loading bay.
        for d in [-1,1]:
            beam((-2110,95*d,758),(-2110,29*d,744),13,11,11)
            pipe((-2110,27*d,702),(-2110,102*d,903),5,11)
        tarp(-1871,-1846,1780,599,827,8)
    routes=[
      [(4,-11241,-50,0),(4,-10549,0,4),(4,-9801,87,1),(4,-8870,-10,8),(5,-10908,-1011,-20)],
      [(4,-7716,191,13),(4,-6846,234,3),(4,-6196,504,0),(4,-5418,484,-15),(4,-4613,110,-8),(6,-7759,-989,-22),(6,-6260,-460,-90),(6,-6202,-1134,-32)],
      [(4,-3974,-20,0),(4,-3251,-59,-2),(4,-1519,-198,-18),(4,-883,-75,8),(4,-248,-68,0)]
    ][sector]
    for i,x,y,a in routes:arrow(i,x,y,a,234 if i==4 else 163,106)
    x0,x1=[(-11900,-8250),(-8250,-3920),(-3920,0)][sector]
    stains(sector,x0,x1)
    end=[1524,2074,1374][sector]
    for a,b in each(x0+39,x1-36,1050):
        # Mooring capstans and chains outside the collision rail.
        x=a+103
        box((x,end+86,-253),(178,301,256),19)
        for j in (-31,31):
            pipe((x+j,end+72,-119),(x+j,end+72,32),24,11,7)
            pipe((x+j,end+72,23),(x+j,end+72,39),31,9,8)
        wire((x-24,end+81,3),(x+61,end+276,-163),87,6.5,22,7)
    for x,y in [(-10840,830),(-8194,830),(-3700,763),(-2110,749)]:
        if x<x0 or x>=x1:continue
        end0={-10840:(-8194,830),-8194:(-3700,763),-3700:(-2110,749),-2110:(-167,433)}[x]
        coastwire((x,y,927),(*end0,892))
    # The high route remains readable from the ground.
    for x0h,y0h,x1h,y1h,h0,h1,mode in plan['decks']:
        if h1==0 or h0!=0 or not (x0<=x0h<x1):continue
        for k in (1,2,3):
            j=k*.22
            o=V((x0h+(x1h-x0h)*j,(y0h+y1h)*.5,h1*j+1.6))
            stamp(21,o,V((113,0,113*h1/(x1h-x0h))),Y*179)
    if sector==1:
        for i in range(2):
            y=-2137+i*71
            pipe((-7440,y,332),(-5560,y,332),23,10 if i else 8,9)
            pipe((-5560,y,16),(-5560,y,332),23,10 if i else 8,9)
            for k in range(7):
                x=-7260+k*269
                pipe((x,y,332),(x+18,y,332),29,22,9)
        for x in [-7373,-7030,-5620]:
            pipe((x,-1638,321),(x,-2140,321),17,11,9)
        box((-6150,-2199,266),(548,46,251),10)
        wallprint(9,-6150,-2173,266,521,226)
        arrow(22,-6350,-1378,0,216,116)
        for x in (-7140,-5260):
            for i in (0,1):
                y=-675+228*i
                pipe((x,y,-259),(x+108,y,-135),23,8,9)
                pipe((x+101,y,-138),(x+128,y,-97),28,11,9)
    if sector==2:
        # An airlock framing the reveal of the original 07 sign and the boss on the horizon.
        for y in [-452,400]:
            box((-121,y,247),(82,119,499),8)
            box((-134,y,114),(86,127,169),13)
            for z in [218,336,424]:bolt((-166,y,z),-X,8)
            beam((-119,y,353),(-117,y*.67,482),31,22,11)
        box((-116,-22,478),(116,1006,64),11)
        box((-167,-22,439),(28,705,155),8)
        flagprint(3,-183,-22,444,575,148)
        for j in [-1,1]:
            wire((-107,374*j,450),(-691,519*j,490),56,4,11)
            pipe((-639,529*j,10),(-639,529*j,492),13,11,7)
    for row in plan['walls']:
        kind,l,a,z,r,b,h=row
        if l<x0 or l>=x1 or kind not in ('jersey','screen','skip','bale','machine','bell'):continue
        for i in range(8):
            o=V((u(l-54,r+54),u(a-54,b+54),u(1,3)))
            f=u(1.7,7.6)
            pipe(o-Z*4,o+Z*u(1,5),f,pick([2,3,11,22,8]),4,u(.71,.93),True,f*.56)

def truss(a,b,h,w,paint):
    # Lattice sides and diagonals support the belt or the outboard pipe.
    a,b=V(a),V(b);step=b-a
    side=Z.cross(step).normalized()
    for s in (-1,1):
        p=a+side*w*.5*s;q=b+side*w*.5*s
        beam(p,q,12,12,paint)
        beam(p-Z*h,q-Z*h,13,13,11)
        n=max(3,round(step.length/138))
        for i in range(n):
            beam(p.lerp(q,i/n)-Z*(h*(i%2)),p.lerp(q,(i+1)/n)-Z*(h*(1-i%2)),10,12,paint)
def discard_line():
    # The last conveyor rolls boxed sets off a stranded barge straight into the yard.
    a=V((-10270,1132,329));b=V((-9280,2305,876));t=b-a
    side=Z.cross(t).normalized()
    truss(a,b,110,203,orange)
    rect((a+b)/2,t,side*194,dark)
    theta=math.atan2(t.y,t.x)
    for j in range(15):
        p=a+t*((j+.5)/15)
        pipe(p-side*95,p+side*95,11,22,6,.94,False)
        if j%4!=2:
            crt(p+Z*48+side*(39*(-1 if j%2 else 1)),87,70,68,pick([12,12,15,22]),theta+u(-.26,.24))
    for j in (-1,1):
        beam(a+side*105*j+Z*43,b+side*105*j+Z*43,12,19,yellow)
        for k in (0,.25,.5,.75,1):
            p=a+t*k+side*105*j
            beam(p-Z*55,p+Z*47,8,8,11)
    for s in (-1,1):
        x,y=-9280+192*s,2310
        box((x,y,289),(62,184,1058),oxide)
        beam((x,y-77,377),(x,1750,924),25,43,11)
    box((-9270,2161,943),(651,987,167),11)
    box((-9270,2137,1072),(641,978,111),8)
    rect((-9270,1646,1008),-X*608,-Z*44,13)
    for j in (-1,1):
        box((-9601,2223+j*371,931),(30,28,528),22)
    box((-9628,2223,960),(28,825,362),8)
    flagprint(12,-9644,2223,958,790,339)
    for i in range(4):
        p=V((-9591+i*48,1754,943))
        wire((-10840,830,834-i*42),p,145+31*i,3.5)
    # The shore-facing retaining wall is stacked irregularly with returned monitors.
    for i in range(5):
        for j in range(1+int(i<3)):
            crt((-10366+i*72,1147,234+j*62),69,60,64,pick([12,11,22]),u(1.3,1.9))
    for i in range(7):
        p=V((-9298+i*89,1723+u(0,113),112))
        box(p,(186,275,609),pick([8,15,17,11]))
        rect(p-Y*139,-X*146,-Z*419,21,.88)
    wire((-10350,-919,563),(-10810,830,794),147,4)
    cablemat(-10570,183,1523,pi/2)
    cablemat(-9160,482,818,.01)
    for x,y in [(-10840,830),(-8194,830)]:
        for z in (927,974,1049):beam((x-5,y,z),(x+53,y,z),14,19,11)
    for x,y,t in [(-10700,-402,-.45),(-9520,472,0),(-10908,424,1.3),(-9049,-320,1.42),(-10206,774,-.4)]:
        scrap(x,y,t)
def outfall():
    # Two outboard bellows, a bridged feed to the filter dock and a spill behind the barrier.
    for i in (-1,1):
        x=-7147+126*i
        flanged((x,-1851,248),(x,-1851,879),48,10)
        box((x,-1851,899),(135,141,135),11,.93,lip=23)
        flanged((x,-1825,899),(x,2583,899),47,10 if i<0 else 8)
        for y in range(-1540,2570,429):
            pipe((x,y,899),(x,y+32,899),57,22,9)
        flanged((x,2583,-242),(x,2583,899),85,10)
        box((x,2583,899),(179,178,174),11,.91,lip=21)
    truss((-7147,-1851,831),(-7147,2580,831),99,370,teal)
    pipe((-7147,2659,-272),(-7147,2659,1072),192,8,13)
    for z in [-44,256,577,1028]:pipe((-7147,2659,z),(-7147,2659,z+43),211,11,13)
    for y in (-1320,1202):
        for s in (-1,1):
            pipe((-7319,y+s*223,829),(-7319,y+s*223,478),5,11,6)
        box((-7319,y,581),(39,548,243),10)
        flagprint(14 if y>0 else 9,-7340,y,594,515,205)
        rect((-7340,y,480),Y*532,-Z*24,13)
    wire((-7346,2644,971),(-6642,-2150,787),174,6,14,18)
    wire((-7310,2304,870),(-8138,834,821),264,4)
    # Sediment separators stand on the outer quay pilings, beyond the skiff.
    # Keep their high-level feed above the wreck and the midline free for combat.
    for x,r,h in [(-4800,226,1073),(-4331,138,738)]:
        def at(z):return V((x,2570,z))
        for dx in (-1,1):
            for dy in (-1,1):
                foot=X*(dx*r*.69)+Y*(dy*r*.69)
                beam(at(-262)+foot,at(597)+foot,33,39,11)
                beam(at(88)+foot,at(374)+foot-X*(dx*r*1.38),17,18,oxide)
        pipe(at(-95),at(186),r*.27,teal,11)
        pipe(at(167),at(459),r*.27,teal,13,r2=r)
        pipe(at(458),at(h),r,teal,13)
        pipe(at(h),at(h+99),r,11,13,r2=r*.31)
        for z in (450,h-141,h-16):
            pipe(at(z),at(z+32),r+16,11 if z==450 else bone,13)
        for i in (-1,1):
            p=X*(i*58)-Y*(r+26)
            pipe(at(54)+p,at(h+73)+p,7,9,6)
        for z in range(72,h+73,59):
            p=at(z)-Y*(r+26)
            pipe(p-X*58,p+X*58,5,11,5)
    box((-5032,2574,735),(24,396,168),8)
    flagprint(13,-5046,2574,735,389,165)
    truss((-7147,2679,943),(-4801,2679,1144),87,217,11)
    for y in [2631,2727]:
        flanged((-7147,y,991),(-4800,y,1192),43,10 if y==2631 else 8)
    pipe((-4800,2679,1125),(-4800,2679,1241),95,11,9)
    flanged((-4800,2679,1194),(-4331,2570,835),37,10)
    wire((-7075,2580,1011),(-4869,2594,1118),170,5)
    # Rescue pool: old displays, battered cells and pieces of cable insulation
    # caught in the first compartment. The second one is clear for the release.
    for i in range(9):
        p=V((-6722+27*sin(i*.8),-690+i*68,-167))
        pipe(p,p+Y*61,17,yellow if i%3 else 11,8)
    for i in range(13):
        p=V((-6920+u(-142,118),-414+u(-238,231),-166+u(-1,23)))
        if i in (2,4,7,9):
            crt(p,55,51,48,12,u(-.44,.68))
        else:
            box(p,(67,38,19),pick([11,8,22,9]),.91,u(-1,2))
        rect(p+X*37-Z*4,X*u(52,136),Y*u(13,54),20,.62)
    for x,y in [(-7427,517),(-6270,952),(-4668,431),(-4940,-1386)]:scrap(x,y,.83)
    cablemat(-7680,537,938,pi/2)
    cablemat(-5897,1121,1888,.014)
    cablemat(-6443,-1302,810,pi/2)
    cablemat(-4397,303,590,pi/2)
def lifting():
    # Reel recovery line sits in the existing cargo skip. The drums face the approach.
    drum((-1130,959,398),161,338)
    for y in [814,1068]:
        beam((-1295,y,203),(-1304,954,397),18,22,11)
    for z in (927,974,1049):beam((-3710,763,z),(-3648,763,z),14,19,11)
    # Outboard welding deck. Keep the yellow landing circle clear of static dressing.
    for x in (-3040,-1814):
        box((x,1772,310),(99,236,1051),8)
        box((x,1772,385),(114,252,116),13)
        beam((x,1790,407),(x,1099,852),31,31,11)
    truss((-3040,1793,862),(-1814,1793,862),255,283,8)
    for x,z in [(-2890,32),(-2604,113),(-2281,-5)]:
        box((x,1711,z),(302,407,584),pick([8,10,22]))
        for j in range(3):box((x+95*(j-1),1506,z),(12,11,564),11)
        drum((x,1714,z+455),156,275)
    for j in range(3):
        z=766+j*61
        wire((-3016,1744,z),(-2090,828,855),153+42*j,5.2)
    # Carry the last overhead cable down to the 07 bulkhead, away from the reticle.
    pipe((-167,433,459),(-167,433,1048),18,11,8)
    beam((-168,433,745),(-134,196,500),27,31,11)
    for x,y in [(-167,433),(-2110,749)]:
        if x==-2110:pipe((x,y,948),(x,y,1091),16,11,8)
        for z in (892,939,1014):
            pipe((x,y,z-9),(x,y,z+11),26,12,7)
    box((-167,428,659),(51,130,210),8,lip=15)
    rect((-194,428,659),Y*112,-Z*183,13)
    for y in (-526,526):
        pipe((-639,y,456),(-639,y,577),14,11,7)
        beam((-639,y,373),(-639,y*.74,482),17,21,11)
    # Slide the old gate into shadow without masking the first sight of the 07 plate.
    truss((-635,-523,568),(-635,522,568),88,102,orange)
    for j in range(5):
        p=V((-657+j*14,-524,551+j*8));q=V((-657+j*14,516,547+j*4))
        wire(p,q,65+17*j,3.9,11 if j%2 else 14,13)
    wire((-635,522,548),(-1814,1680,790),163,6)
    cablemat(-3511,-42,1361,pi/2)
    cablemat(-1182,-193,742,pi/2)
    for x,y in [(-3066,484),(-2798,-383),(-1417,-440),(-2240,837),(-916,427)]:scrap(x,y,.32)

def make_object(code,vertices,indices):
    m=bpy.data.meshes.new(code);m.from_pydata(vertices,[],indices);m.update()
    o=bpy.data.objects.new(code,m)
    bpy.context.collection.objects.link(o)
    return o
def finish(key,lit=True):
    code='SM_Q_'+key
    lookup={};seen=set();tris=[];atts=[]
    for row,uv,mat,col in faces:
        tri=tuple(lookup.setdefault(tuple(round(x,5) for x in v),len(lookup)) for v in row)
        canon=tuple(sorted(tri))
        if len(set(tri))<3 or canon in seen:continue
        seen.add(canon);tris.append(tri);atts.append((uv,mat,col))
    faces.clear()
    v=list(lookup)
    ob=make_object(code,v,tris);me=ob.data
    assert not me.validate(verbose=False)
    group=sorted(set(a[1] for a in atts))
    for g in group:me.materials.append(materials[g])
    uv=me.uv_layers.new(name='Quay')
    shade=me.color_attributes.new(name='Patina',domain='CORNER',type='FLOAT_COLOR')
    me.color_attributes.active_color=shade
    tex=np.zeros((len(tris)*3,2),dtype='f')
    color=np.zeros((len(tris)*3,4),dtype='f')
    indices=np.array([group.index(a[1]) for a in atts],'i')
    me.polygons.foreach_set('material_index',indices)
    tree=BVHTree.FromPolygons(v,[face for face,attr in zip(tris,atts) if attr[1]=='Trim'],all_triangles=True) if lit else None
    probes=9 if lit else 0
    directions=[]
    for i in range(probes):
        angle=i*2.399963;z=sqrt((i+.5)/probes);r=sqrt(1-z*z)
        directions.append((cos(angle)*r,sin(angle)*r,z))
    n=0
    for p,(coord,material,s) in zip(me.polygons,atts):
        ao=1.
        if tree and material=='Trim' and p.normal.length>.7:
            w=p.normal;u0,v0=frame(w)
            a=p.center+w*.003
            occlusion=0.
            for dx,dy,dz in directions:
                d=tree.ray_cast(a,u0*dx+v0*dy+w*dz,1.68)[3]
                if d!=None:occlusion+=(1-d/1.68)**1.6
                n+=1
            ao=max(.34,1.-occlusion/probes)
            # Large quads must not pick up a different shadow on each diagonal half.
            if p.area>.71:ao=1.-(1.-ao)*.09
        i=p.loop_start
        tex[i:i+3]=coord
        color[i:i+3]=[min(1.,x*ao)for x in s]+[ao]
    uv.data.foreach_set('uv',tex.ravel())
    shade.data.foreach_set('color',color.ravel())
    me.update()
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True);bpy.context.view_layer.objects.active=ob
    for i,block in enumerate(collision):
        # Conversion between left/right hand coordinates makes the lower perimeter face downward.
        o=make_object('UCX_'+code+'_%02d'%i,block,[(0,1,2,3),(7,6,5,4),(1,0,4,5),(2,1,5,6),(3,2,6,7),(0,3,7,4)])
        o.select_set(True)
    assert 'FINISHED' in bpy.ops.export_scene.fbx(filepath=str(out/(code+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=True,colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    inventory[code]=dict(tris=len(tris),maps=group,probes=n,hulls=len(collision),lo=np.min(v,axis=0).tolist(),hi=np.max(v,axis=0).tolist())
    collision.clear()
    print('STORM',code,len(tris),'triangles',n,'rays',flush=True)

for i,(name,x0,x1) in enumerate([('Breakers',-11900,-8250),('Intake',-8250,-3920),('Gantry',-3920,0)]):
    for row in plan['decks']:
        if x0<=row[0]<x1:deck(*row)
    for index,row in enumerate(plan['walls']):
        if x0<=row[1]<x1:wall(index,*row)
    for row in plan['signs']:
        if x0<=row[0]<x1:gantry(*row)
    detail(i)
    # Preserve the seed stream of the existing bays, including their scuffs and plate colours.
    prev=rng.getstate();rng.seed(71031+i)
    for kind,x,y,z,xx,yy,zz in plan['walls']:
        if x0<=x<x1 and kind in ('cart','filter','spool'):
            recover_cart(kind,(x+xx)/2,(y+yy)/2,z,xx-x,yy-y,zz-z)
    (discard_line,outfall,lifting)[i]()
    rng.setstate(prev)
    finish(name)
horizon()
finish('Bay',False)
assert sum(e['hulls'] for e in inventory.values())==len(plan['decks'])+len(plan['walls'])+sum(len(v)-1 for v in plan['rails'].values())
(out/'Blocks.json').write_text(json.dumps(inventory,indent=2))
