"""Sight kits for Dock 07. Coordinates in centimetres, +Y downrange, X right, Z vertical."""
import bpy,bmesh,math,sys,json
import numpy as np
from math import pi,tau,cos,sin,radians
from mathutils import Vector as V, Matrix as M
from mathutils.bvhtree import BVHTree
from pathlib import Path
t=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(t))
import coat
from coat import export,S,log
import shutil
rig=S.parent/'Surge'
rig.mkdir(exist_ok=True)
original=t.parent/'Surge'
for sheet in original.glob('T_S_Rig_*.png'):
    shutil.copyfile(sheet,rig/sheet.name)
names=['Carbine','Scatter','Marksman','Tesla','Kiln','Pistol','Rocket']
keys=['AimK7','Aim12','AimM42','AimT9','AimF6','AimP8','AimR4']
# The receivers and new optics share the same 4k trim sheet. The final two rows are stamps.
black,graphite,silver,white,orange,red,teal,yellow,rubber,leather,cloth,brass=range(12)
lamp=128
record={}
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
def obj(mesh,key):
    o=bpy.data.objects.new(key,mesh)
    bpy.context.scene.collection.objects.link(o)
    return o
def read(lib,keys):
    with bpy.data.libraries.load(str(lib),link=False) as (src,dst):
        dst.meshes=[k for k in keys if k in src.meshes]
    assert len(dst.meshes)==len(keys),keys
    return dict(zip(keys,dst.meshes))
def finish(o,mat,kind='Rig',ao=0):
    m=o.data;m.calc_loop_triangles()
    m.materials.clear();m.materials.append(mat)
    key=o.name
    v=np.array([p.co[:] for p in m.vertices])
    record[key]=dict(tris=len(m.loop_triangles),min_m=v.min(0).round(6).tolist(),max_m=v.max(0).round(6).tolist(),surface=kind,rays=ao)
    if key.startswith('SM_S_'):coat.S=rig
    export(o)
    coat.S=S
    log(key,record[key]['tris'],ao)
def point(p):
    verts.append(tuple(.01*x for x in p));return len(verts)-1
def face(ids,col):
    faces.append(tuple(ids));palette.append(col)
def strip(r1,r2,col):
    for i in range(len(r1)):
        face((r1[i-1],r1[i],r2[i],r2[i-1]),col)
def loop2(points,y,p=(0,0,0),rot=None,shrink=0):
    # Bevel distance is bounded to avoid inverting narrow parts.
    c=np.asarray(points,dtype='d')
    if shrink:
        cen=c.mean(0);a=np.ptp(c,axis=0)
        c=cen+(c-cen)*np.maximum(.4,1-2*shrink/a)
    out=[]
    for x,z in c:
        v=V((x,y,z))
        if rot is not None:v=rot@v
        out.append(point(V(p)+v))
    return out
def extrude(points,p,w,col,bevel=.056,rot=None,front=None,edge=None):
    # Rear face points towards -Y. Front stamps are isolated from bevels.
    b=min(w*.35,bevel)
    rear=loop2(points,-w*.5,p,rot,b)
    end=loop2(points,w*.5,p,rot,b)
    face(rear,front if front is not None else col);face(end[::-1],col)
    if b>.0001:
        a=loop2(points,-w*.5+b,p,rot)
        z=loop2(points,w*.5-b,p,rot)
        strip(a,rear,col if edge==None else edge);strip(end,z,col)
        strip(z,a,col)
    else:strip(end,rear,col)
def rect(w,h,c=0):
    w=w*.5;h=h*.5;c=min(c,w*.92,h*.92)
    if c==0:return [(-w,-h),(w,-h),(w,h),(-w,h)]
    return [(-w+c,-h),(w-c,-h),(w,-h+c),(w,h-c),(w-c,h),(-w+c,h),(-w,h-c),(-w,-h+c)]
def disc(r,n=16,a=0):return [(r*cos(tau*i/n+a),r*sin(tau*i/n+a)) for i in range(n)]
def box(x,y,z,w,d,h,c=black,b=.044,cut=0,tilt=0,front=None,edge=None):
    extrude(rect(w,h,cut),(x,y,z),d,c,b,M.Rotation(radians(tilt),3,'Y') if tilt else None,front,edge)
def tube(x,y,z,r,d,c=graphite,n=12,b=.04,axis='Y',start=0,front=None):
    rot=None if axis=='Y' else M.Rotation(pi/2,3,'X' if axis=='Z' else 'Z')
    extrude(disc(r,n,start),(x,y,z),d,c,b,rot,front)
def rim(outer,inner,y,depth,c,l=black,b=.05,edge=None):
    assert len(outer)==len(inner)
    b=min(b,depth*.4);back=y-depth*.5;end=y+depth*.5
    outline=[loop2(outer,back,shrink=b),loop2(outer,back+b),loop2(outer,end-b),loop2(outer,end,shrink=b)]
    hole=[loop2(inner,end,shrink=-b),loop2(inner,end-b),loop2(inner,back+b),loop2(inner,back,shrink=-b)]
    bands=outline+hole;side=[c if edge==None else edge,c,c,c,l,l,l,c]
    for i,color in enumerate(side):
        strip(bands[(i+1)%len(bands)],bands[i],color)
def bolt(x,y,z,r=.235,slant=28,socket=False):
    tube(x,y,z,r*1.24,.105,rubber,12,.018)
    tube(x,y-.075,z,r,.121,silver,8,.025,start=.19)
    if socket:tube(x,y-.138,z,r*.51,.025,black,6,.005,start=.1)
    else:box(x,y-.139,z,1.43*r,.023,r*.31,black,0,tilt=slant)
def inset(x,y,z,w,h,c=lamp,tilt=0):
    box(x,y,z,w+.19,.14,h+.18,rubber,.035,.08,tilt)
    box(x,y-.076,z,w,.063,h,c,.015,.047,tilt)
def wheel(x,y,z,r=.8,col=graphite,n=14,angle=.36):
    tube(x,y,z,r,.93,black,n*2,.065)
    tube(x,y-.435,z,r*.91,.185,col,n*2,.046)
    tube(x,y-.524,z,r*.676,.13,rubber,18,.029)
    tube(x,y-.585,z,r*.521,.13,col,12,.03)
    for j in range(n):
        a=tau*j/n
        box(x+r*.962*sin(a),y,z+r*.962*cos(a),.126,.74,.148,col if j%2 else black,.024,0,math.degrees(a))
        if j%2==0:
            box(x+r*.799*sin(a),y-.548,z+r*.799*cos(a),.064,.053,r*.153,yellow if not j else silver,.006,0,math.degrees(a))
    bolt(x,y-.658,z,r*.3,math.degrees(angle))
def turret(x,y,z,r,h):
    tube(x,y,z,r,h,black,24,.081,'Z')
    tube(x,y,z+h*.45,r*.963,.19,graphite,24,.04,'Z')
    tube(x,y,z-h*.21,r*1.016,.16,brass,24,.028,'Z')
    for i in range(24):
        v=tau*i/24
        extrude(rect(.154,h*.446),(x+sin(v)*r,y-cos(v)*r,z+.135*h),.15,graphite if i%2 else black,.02,M.Rotation(v,3,'Z'))
def rail(w=6.64,d=7.,z=-4.47,y=.4):
    box(0,y,z,w,d,1.26,black,.1,.32)
    box(0,y,z+.54,w-.78,d-.18,.51,graphite,.06,.12)
    box(0,y-d*.5-.065,z,w-.28,.24,.91,rubber,.048,.21)
    for side in (-1,1):
        bolt(side*(w/2-.72),y-d*.5-.19,z,.224,side*21,True)
    for j in range(-2,3):
        box(j*.43,y-d*.5-.21,z,.196,.13,.42,silver if j==0 else graphite,.026,tilt=-18)
def yoke(side,p,c=black):
    # Mirror the outline, retaining winding.
    src=p if side==1 else [(-x,z) for x,z in p[::-1]]
    return src
def mark(x,y,z,w,h,index,trim=black):
    box(x,y,z,w+.20,.162,h+.18,trim,.037,.08)
    box(x,y-.085,z,w,.066,h,graphite,.013,0,0,100+index)
def scale(x,y,z,wide,n):
    box(x,y,z,wide,.14,.66,black,.04,.055)
    for i in range(n):
        h=.46 if i%4==0 else .21
        box(x+(.86*wide)*(i/(n-1)-.5),y-.077,z+.206-h*.5,.067,.04,h,white if i!=n//2 else orange,.006)
def carbine():
    rail()
    # Rolled yellow sight bridge with a flared, open field.
    outer=[(-3.87,-4.04),(3.87,-4.04),(5.17,-2.44),(4.91,2.52),(3.18,4.22),(-3.18,4.22),(-4.91,2.52),(-5.17,-2.44)]
    inside=[(-3.45,-3.12),(3.45,-3.12),(4.27,-2.06),(4.08,2.13),(2.83,3.36),(-2.83,3.36),(-4.08,2.13),(-4.27,-2.06)]
    middle=[(x*.5+u*.5,z*.5+v*.5) for (x,z),(u,v) in zip(outer,inside)]
    rim(outer,inside,-.63,5.34,black,rubber,.077)
    rim(outer,middle,-3.32,.43,yellow,graphite,.052,silver)
    rim(middle,inside,-3.405,.145,graphite,rubber,.026)
    rim(outer,middle,1.96,.5,orange,black,.061)
    for s in (-1,1):
        box(s*4.63,-.56,-1.91,1.12,6.,3.44,yellow,.084,.43)
        box(s*4.65,-3.6,-2.22,1.03,.51,2.04,black,.056,.202)
        inset(s*4.61,-3.648,-.1,.347,.244)
        bolt(s*4.63,-3.92,-2.02,.26,s*34,True)
        bolt(s*3.18,-3.568,3.59,.142,s*29)
        for k in range(3):
            box(s*4.61,-3.61,.79+.45*k,.389,.2,.13,black,.028,tilt=s*11)
    box(-5.72,-.85,-2.13,2.25,4.05,2.44,black,.092,.47)
    wheel(-5.75,-2.98,-2.09,.98,graphite)
    box(0,-3.26,-3.64,6.71,.74,1.17,yellow,.08,.21)
    mark(-1.67,-3.684,-3.65,1.81,.847,3)
    inset(0,-3.705,-3.58,.33,.173)
    scale(1.75,-3.69,-3.62,2.32,9)
    for y in [-2.9,1.5]:box(0,y,4.24,3.8,.62,.22,graphite,.057,.094)
    # Sight latch is visible from the hip.
    box(-3.18,-1.12,3.685,1.218,4.682,.474,black,.066,.094)
    for j in range(6):
        box(-3.261,-2.873+j*.633,3.949,.991,.329,.237,graphite,.037,.043)
    box(0,-.566,4.206,4.763,2.99,.216,yellow,.044,.053)
    for i in range(3):
        box(-1.439+i*1.211,-.576,4.331,.719,2.676,.099,black,.018)
    for j in range(3):box(-4.958,-2.28+j*1.39,.981,.312,.652,2.381,black,.082,.113)
def scatter():
    rail(7.42,6.28)
    # High visibility open fork. Sight posts bracket the spread, open at the crown.
    for s in (-1,1):
        p=[(2.48,-4.36),(5.61,-4.36),(6.72,-3.19),(7.05,1.93),(6.32,2.83),(5.07,2.51),(4.39,-1.71),(3.03,-2.64)]
        extrude(yoke(s,p),(0,-.75,0),5.6,black,.136)
        p=[(3.48,-3.69),(5.46,-3.69),(6.08,-3.09),(6.63,1.94),(6.12,2.32),(5.46,2.03),(4.84,-2.22)]
        extrude(yoke(s,p),(0,-3.42,0),.78,red,.064,edge=orange)
        box(s*5.54,-3.863,-.22,.73,.28,2.9,white,.06,.198,s*7)
        inset(s*5.5,-4.018,-.05,.438,.29,lamp,s*7)
        bolt(s*5.73,-4.031,.91,.14,41)
        box(s*5.34,-2.56,-2.83,2.03,3.15,1.63,rubber,.114,.48)
        bolt(s*5.34,-4.17,-2.81,.49,s*27,True)
        for i in range(3):box(s*(6.4-.06*i),-3.695,-.64-i*.44,.49,.24,.21,graphite,.036,tilt=s*33)
        # Sight bead remains below the exact point of aim.
        box(s*3.07,12,-3.86,1.16,1.37,2.18,black,.092,.19)
        box(s*3.07,11.84,-2.52,.56,1.23,1.15,orange,.044,.13)
    box(0,-3.09,-3.665,8.66,1.68,1.7,black,.106,.44)
    box(0,-3.91,-3.62,7.62,.32,1.08,white,.064,.11)
    mark(0,-4.11,-3.61,2.22,.928,4)
    for s in (-1,1):
        for i in range(3):box(s*(1.82+.497*i),-4.135,-3.62,.18,.21,.764,rubber,.021,tilt=s*23)
def precision():
    rail(7.6,13,-4.66,2.9)
    rim(disc(5.42,40),disc(4.94,40),4.2,13.1,black,black,.12)
    rim(disc(5.89,40),disc(5.21,40),-2.41,4.76,graphite,rubber,.081)
    rim(disc(5.78,40),disc(4.87,40),-4.81,.36,rubber,brass,.05)
    rim(disc(4.92,40),disc(4.78,40),-4.75,.26,brass,rubber,.02)
    rim(disc(4.85,40),disc(4.55,40),-4.254,.88,black,rubber,.044)
    for i in range(3):
        rim(disc(4.99,40),disc(4.707+.066*i,40),-2.17+3.62*i,.228,black,graphite,.035)
    rim(disc(5.77,40),disc(4.858,40),10.3,1.94,teal,black,.06)
    for i in range(48):
        ang=tau*i/48
        x=sin(ang);z=cos(ang)
        if i%2==0:box(5.84*x,-2.55,5.84*z,.52,3.81,.256,black,.041,.06,math.degrees(ang))
        if i%12!=0:
            box(5.32*x,-4.998,5.32*z,.119,.067,.49 if i%3==0 else .216,white if i%3==0 else graphite,.009,0,math.degrees(ang))
    for s in (-1,1):
        box(s*6.16,-1.39,-.1,2.95,4.26,3.07,black,.108,.43)
        wheel(s*6.449,-3.48,-.1,1.269,teal if s==1 else graphite,18)
        inset(s*5.26,-5.059,0,.176,.49)
        for sign in (-1,1):bolt(s*4.58,-5.033,sign*2.84,.166,24,True)
    turret(0,.4,6.3,2.29,2.09)
    box(0,-3.3,5.67,2.89,3.87,1.57,black,.064,.297)
    mark(0,-5.284,5.7,2.37,1.11,5)
    box(0,-4.58,-5.69,6.84,1.2,1.47,graphite,.074,.242)
    scale(0,-5.28,-5.71,4.22,17)
    for s in (-1,1):bolt(s*2.761,-5.269,-5.7,.269,s*14)
def tesla():
    rail(7.09,6.4)
    # Two insulated copper windings and a low, cyan ceramic bridge.
    box(0,-3.44,-3.585,9.42,1.04,1.356,teal,.075,.392)
    mark(0,-4.,-3.59,2.12,.983,16)
    for s in (-1,1):
        box(s*4.612,-.84,-2.04,2.44,5.37,4.68,black,.086,.56,s*17)
        box(s*5.62,-.25,1.049,2.32,4.74,4.95,graphite,.092,.478,s*8)
        tube(s*5.36,-3.33,1.18,.858,4.773,black,16,.082,'Z')
        for i in range(7):
            tube(s*5.36,-3.33,-.83+i*.574,1.128,.389,brass if i!=3 else lamp,14,.054,'Z')
        for z in (-1.26,3.083):tube(s*5.36,-3.33,z,1.243,.462,white,12,.075,'Z')
        box(s*5.36,-3.1,-2.754,2.36,2.68,2.191,teal,.131,.58)
        wheel(s*5.36,-4.47,-2.726,.92,silver,12)
        box(s*3.924,-2.89,.16,.63,2.5,3.11,black,.058,.174,s*9)
        box(s*3.914,-4.156,.24,.318,.22,2.38,white,.035,.117,s*9)
        inset(s*3.78,-4.288,-.027,.246,.54)
        for j in range(3):inset(s*(1.697+j*.567),-4.062,-3.608,.236,.54,brass if j==1 else lamp,s*27)
        bolt(s*5.36,-4.09,3.14,.227,25,True)
def kiln():
    rail(7.17,6.07)
    # Vented heat shield, angled inward. The top is clear for the flame plume.
    for s in (-1,1):
        p=[(2.04,-4.037),(5.81,-4.13),(6.83,-2.78),(6.79,1.97),(5.3,3.44),(2.93,2.97),(2.66,2.31),(3.968,1.084),(4.02,-1.66)]
        extrude(yoke(s,p),(0,-.35,0),5.715,black,.092)
        p=[(3.01,-3.798),(5.59,-3.74),(6.42,-2.71),(6.37,1.856),(5.17,2.94),(3.13,2.57),(4.365,1.16),(4.513,-1.513)]
        extrude(yoke(s,p),(0,-3.29,0),.89,orange,.087,edge=brass)
        box(s*5.482,-3.456,-.45,1.819,1.04,3.772,red,.127,.31)
        for j in range(4):
            box(s*5.49,-4.028,.781-j*.747,1.48,.348,.454,rubber,.043,.102,-s*12)
            box(s*5.406,-4.153,.912-j*.747,1.33,.23,.144,brass,.019,tilt=-s*12)
        inset(s*3.989,-3.738,2.28,.728,.21,lamp,s*12)
        bolt(s*5.529,-3.734,1.921,.22,s*29,True)
        bolt(s*5.102,-3.761,-2.94,.358,34)
        box(s*3.71,-3.75,-1.46,.77,1.37,2.24,graphite,.066,.22,-s*27)
        inset(s*3.591,-4.483,-1.42,.289,1.56,lamp,-s*27)
    box(0,-3.51,-3.614,7.938,1.136,1.541,black,.127,.296)
    mark(0,-4.121,-3.578,2.24,1.114,17)
    for s in (-1,1):
        mark(s*2.54,-4.124,-3.575,2.033,.758,6)
def pistol():
    # Low over-slide notch, twin tritium posts and a single blade.
    box(0,.34,-3.725,4.8,4.8,1.761,black,.093,.29)
    box(0,-1.92,-2.87,5.4,2.75,.92,graphite,.073,.27)
    box(0,-2.42,-2.422,5.92,2.283,.659,rubber,.069,.217)
    for s in (-1,1):
        p=[(.96,-2.368),(2.967,-2.368),(2.85,.14),(2.48,.807),(1.113,.672)]
        extrude(yoke(s,p),(0,-2.11,0),2.96,black,.095)
        box(1.96*s,-3.52,-.772,1.416,.383,2.125,white,.057,.21,s*4)
        tube(1.93*s,-3.78,-.118,.451,.181,rubber,12,.045)
        tube(1.93*s,-3.873,-.118,.276,.146,lamp,12,.04)
        bolt(2.08*s,-3.745,-1.333,.232,s*31,True)
        box(3.035*s,-2.42,-2.45,.65,2.35,1.14,orange,.059,.19)
        for j in range(5):box(3.095*s,-.72-j*.65,-4.01,.308,.37,1.686,rubber,.042,.073)
    scale(0,-3.6,-2.46,3.77,13)
    box(0,22.24,-3.325,2.13,3.64,2.683,black,.06,.254)
    box(0,21.724,-3.769,3.312,4.368,.735,graphite,.056,.212)
    box(0,22.21,-1.63,.89,2.44,2.15,graphite,.055,.121)
    box(0,20.972,-1.266,.55,.11,1.283,orange,.021,.08)
    # Thumb latch, visible during a one-handed change.
    box(-3.012,3.8,-9.13,.99,5.31,1.45,black,.118,.31)
    for i in range(4):box(-3.515,1.911+i*.764,-9.091,.254,.372,1.318,graphite,.052,.124)
    bolt(-2.37,-3.41,-6.74,.39,-22,True)
    # Hooded rear striker with brass index pin. Keep clear of the sight line.
    box(0,-3.805,-5.997,2.161,1.035,3.111,rubber,.082,.212)
    for j in range(4):box(0,-4.328,-6.99+.453*j,1.788,.19,.226,graphite,.043,.064)
    inset(0,-4.412,-4.962,.775,.242)
    for s in (-1,1):
        bolt(s*1.577,-3.72,-4.717,.263,s*16,True)
        for j in range(3):
            box(s*2.86,5.774+j*.751,-5.039,.638,.404,3.337,black,.049,.161)
    box(-2.762,9.872,-8.514,1.118,5.159,1.484,graphite,.151,.302)
    box(-2.357,13.286,-8.404,1.382,4.11,1.769,graphite,.113,.273)
    box(-3.033,13.229,-8.351,.249,3.317,.614,lamp,.057,.118)
def pod():
    # A hinged, offset range finder with stepped milled brackets.
    box(1.84,1.54,-6.66,12.19,12.76,2.873,black,.191,.846)
    box(0,1.24,-5.07,8.22,12.42,1.484,graphite,.114,.466)
    outer=rect(11.19,9.327,1.122);inner=rect(9.136,7.511,.678)
    rim(outer,inner,-1.53,6.94,black,rubber,.112,silver)
    rim(outer,rect(9.835,8.141,.73),-5.044,.586,yellow,graphite,.071)
    rim(rect(9.877,8.21,.747),inner,-5.052,.36,graphite,rubber,.042)
    for s in (-1,1):
        box(5.33*s,-2.23,-.29,1.49,6.81,7.699,black,.112,.482)
        box(5.33*s,-5.651,-.226,1.172,.46,7.27,graphite,.071,.31)
        for sign in (-1,1):bolt(5.33*s,-5.908,-.226+sign*3,.315,sign*22,True)
        inset(5.33*s,-5.932,.0,.511,.211)
        for i in range(1,5):
            box(5.12*s,-5.933,-.51*i,.714 if i%2==0 else .41,.132,.126,white if i!=4 else orange,.018)
        box(5.282*s,-5.991,1.601,.615,.219,1.362,yellow,.055,.223)
        box(5.282*s,-6.082,1.695,.324,.213,.524,black,.023,.056)
    box(0,-4.67,4.782,8.94,2.899,1.54,rubber,.096,.35)
    mark(-2.33,-6.148,4.777,3.14,1.151,10)
    for i in range(5):
        box(.26+i*.78,-6.149,4.748,.462,.141,1.002,yellow,.037,tilt=27)
    box(-6.42,-1.23,-2.73,3.508,6.578,4.981,black,.144,.891)
    wheel(-6.769,-4.82,-2.348,1.426,yellow,18,.883)
    box(0,-5.386,-4.816,9.008,1.383,1.953,orange,.109,.396)
    scale(0,-6.221,-4.629,4.94,21)
    for s in (-1,1):
        bolt(3.753*s,-6.153,-4.849,.343,21,True)
        inset(s*2.838,-6.195,-4.699,.264,.72)
    first=len(verts)
    # Strapped external igniter behind the blast shroud.
    box(-4.35,11.5,-14.274,1.863,8.327,6.681,graphite,.145,.52)
    for y in (6.01,27.45):
        box(-4.816,y,-16.7,3.722,2.41,8.48,black,.164,.718)
        box(-4.819,y-1.316,-16.655,2.57,.591,7.011,yellow,.092,.71)
        bolt(-5.014,y-1.707,-14.877,.512,26,True)
    verts[first:]=[(x,y,z-.032) for x,y,z in verts[first:]]
    for j in range(3):
        rim(rect(10.192,8.342,.76),rect(8.945+j*.063,7.295+j*.064,.611),-3.889+j*1.981,.376,graphite,black,.059)
    for j in range(6):box(-6.09,-4.261+j*.912,.152,.441,.541,4.185,graphite,.098,.136)
    # Elevate the armoured mount to keep the carry handle out of the range ladder.
    box(1.722,.115,-8.752,12.828,12.417,4.276,black,.246,.781)
    box(.841,-6.006,-7.939,11.873,1.733,3.217,yellow,.153,.481)
    box(-1.291,-6.941,-7.917,6.783,.712,2.136,black,.124,.344)
    for j in range(3):inset(-3.361+j*1.582,-7.338,-7.895,.857,1.228,lamp,-12)
    bolt(.995,-7.417,-7.83,.365,22,True)
    tube(4.825,-6.654,-7.642,2.135,2.936,black,20,.177)
    tube(4.825,-8.081,-7.642,2.072,.403,brass,20,.062)
    tube(4.825,-8.285,-7.642,1.877,.156,graphite,24,.051,front=130)
    box(5.253,-8.393,-7.287,.152,.134,1.655,red,.024,tilt=48)
    bolt(4.825,-8.467,-7.642,.247,42,True)
    for j in range(3):box(-5.041,-3.897+j*2.185,-8.837,1.098,1.092,3.524,graphite,.117,.31)
def magp():
    box(0,.24,-19.07,3.24,5.289,10.368,graphite,.121,.426)
    for i in range(5):
        box(-1.671,.22,-21.76+1.63*i,.21,4.77,.471,rubber,.066)
        tube(0,-2.394,-21.601+i*1.683,.394,.22,black,10,.032)
        tube(0,-2.525,-21.601+i*1.683,.24,.15,brass,10,.032)
    box(0,-.024,-23.375,4.595,7.487,1.679,black,.141,.612)
    box(0,-.038,-24.167,4.205,7.197,.489,orange,.057,.194)
    inset(0,-3.863,-23.381,1.714,.364)
def magr():
    tube(-7.16,18.697,-18.644,3.222,25.584,graphite,16,.131)
    tube(-7.16,19.442,-18.644,3.303,19.727,orange,16,.162)
    for y in (7.21,10.48,26.84,30.21):
        tube(-7.16,y,-18.644,3.622,1.702,black,16,.114)
        tube(-7.16,y,-18.644,3.675,.634,silver,16,.092)
    tube(-7.16,5.73,-18.644,2.947,1.826,rubber,16,.144)
    tube(-7.16,4.847,-18.644,2.498,.66,yellow,16,.113)
    tube(-7.16,4.442,-18.644,1.85,.648,black,12,.137)
    tube(-7.16,4.084,-18.644,1.221,.453,lamp,12,.08)
    for j in range(4):
        v=pi*j/2+pi/4
        bolt(-7.16+2.187*cos(v),4.444,-18.644+2.187*sin(v),.236,27,True)
    for i in range(3):
        box(-10.299,18.97,-20.207+i*1.436,.569,11.291,.681,rubber,.124,.118)
    box(-10.689,18.88,-18.736,.738,7.96,1.961,graphite,.164,.287)
    box(-11.092,18.9,-18.738,.23,6.181,.622,lamp,.071,.194)
    box(-7.14,18.76,-22.47,3.12,8.137,2.033,black,.136,.679)
def wrap(m):
    uv=m.uv_layers.new(name='UVMap')
    rng=np.random.default_rng(196107)
    for f,c in zip(m.polygons,palette):
        n=f.normal
        plane=int(np.argmax(np.abs(n)))
        x,y=((1,2),(0,2),(0,1))[plane]
        co=np.array([(verts[j][x],verts[j][y]) for j in f.vertices])
        if (plane==1 and n.y>0) or (plane==0 and n.x<0):co[:,0]*=-1
        size=np.ptp(co,axis=0)
        assert size.min()>.000001,(m.name,f.index,n,co)
        if c>=100:
            k=c-100
            pad=39 if c==lamp else 8
            loc=np.array([(k%8)*512,3072+(k//8)*256])+pad
            boxsize=np.array([512-2*pad,(512 if c==130 else 256)-2*pad])
        else:
            loc=np.array([(c%4)*1024,(c//4)*1024])
            if size[0]>2.58*size[1] or size[1]>2.58*size[0]:
                if size[1]>size[0]:
                    co=co[:,::-1].copy();co[:,0]*=-1;size=size[::-1]
                if max(size)>.016:
                    loc[1]+=640
                    boxsize=np.array([1024,256])
                else:
                    loc[1]+=896
                    boxsize=np.array([1024,128])
            else:boxsize=np.array([640,640])
            # Vary trim position across adjacent bolts. Reserve a bleed margin.
            px=np.maximum(54,np.minimum(boxsize-26,size*14600))
            if max(size)>.021 and min(size)>.009 and rng.random()>.38:
                px=boxsize-24
            loc=loc+12+rng.random(2)*np.maximum(0.,boxsize-px-24)
            boxsize=px
        st=(co-co.min(0))/size
        st[:,1]=1-st[:,1]
        st=(loc+st*boxsize)/4096
        for j,(u,v) in zip(f.loop_indices,st):
            uv.data[j].uv=(float(u),float(1-v))
def patina(m):
    pts=[v.co.copy() for v in m.vertices]
    tree=BVHTree.FromPolygons(pts,[tuple(f.vertices) for f in m.polygons])
    links=[[] for v in pts]
    for f in m.polygons:
        for i in f.vertices:links[i].append(f.normal.copy())
    values=np.empty((len(m.loops),4),'f')
    cache={}
    for f,c in zip(m.polygons,palette):
        n=f.normal.copy();tan=n.orthogonal().normalized();bi=n.cross(tan)
        rays=[x*tan+y*bi+z*n for x,y,z in coat.rays]
        for j in f.loop_indices:
            i=m.loops[j].vertex_index
            k=(i,round(n.x,2),round(n.y,2),round(n.z,2))
            if k not in cache:
                delta=f.center-pts[i];origin=pts[i]+delta.normalized()*min(.00019,delta.length*.22)+n*.000073
                occ=0.
                for r in rays:
                    s=tree.ray_cast(origin,r,.022)[3]
                    if s!=None:occ+=(1.-s/.022)**1.63
                ao=max(.128,1.-1.061*occ/len(rays))
                edge=min(1.,max([1-n.dot(v) for v in links[i]] or [0.])*1.89)
                cache[k]=(ao,edge)
            ao,edge=cache[k]
            gain=.83 if 3<=c<=7 else .08 if c>=100 or c==rubber else .4
            values[j]=(ao,max(0.,ao-.21)*gain*edge,0.,1.)
    layer=m.color_attributes.new(name='Wear',type='FLOAT_COLOR',domain='CORNER')
    layer.data.foreach_set('color',values.ravel());m.color_attributes.active_color=layer
    m.update()
    return len(cache)*len(coat.rays)
def remove_old(m,key):
    # Each authored sight consists of disconnected, watertight parts. Never cut through a receiver.
    span=dict(Carbine=(5344,6948),Scatter=(5344,7280),Marksman=(5344,10396),Tesla=(4080,5912),Kiln=(3868,6644))
    low,high=span[key];region=set(range(low,high))
    assert all((e.vertices[0] in region)==(e.vertices[1] in region) for e in m.edges)
    bm=bmesh.new();bm.from_mesh(m)
    old=[v for v in bm.verts if v.index in region]
    assert all(-.054<v.co.z<.059 and -.04<v.co.y<.12 for v in old)
    bmesh.ops.delete(bm,geom=old,context='VERTS');bm.to_mesh(m);bm.free()
    m.update();assert m.color_attributes.get('Wear') and m.uv_layers.active
def grip(key,mat):
    name='SM_B_'+key+'_Hand';m=parts['SM_S_Carbine_Hand'].copy();m.name=name
    if key=='Pistol':
        new=V((.0034,.062,-.131));scale=V((.785,.825,.94))
    else:
        new=V((-.023,.314,-.185));scale=V((1.018,1.074,1.0))
    anchor=V((0,.35,-.126))
    for v in m.vertices:
        d=v.co-anchor;v.co=new+V(tuple(x*y for x,y in zip(d,scale)))
    m.update();finish(obj(m,name),mat)
def shape(name,fn,mat):
    global verts,faces,palette
    verts=[];faces=[];palette=[]
    fn()
    if name=='SM_B_Rocket_Mag':
        verts=[(x,y,z-.032) for x,y,z in verts]
    if name=='SM_B_AimM42':
        verts=[(x,y+.013,z) for x,y,z in verts]
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
    assert not m.validate(verbose=True)
    wrap(m)
    bm=bmesh.new();bm.from_mesh(m)
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges),name
    assert bm.calc_volume(signed=True)>0
    bm.free()
    rays=patina(m);finish(obj(m,name),mat,ao=rays)
parts=read(original/'Tools.blend',['SM_S_'+k+'_Frame' for k in names[:5]]+['SM_S_Carbine_Hand'])
import metals
metals.d=rig
for i,(key,mesh,fn) in enumerate(zip(names,keys,[carbine,scatter,precision,tesla,kiln,pistol,pod])):
    mat=metals.make('B / '+mesh,i)
    if i<5:
        m=parts['SM_S_'+key+'_Frame']
        remove_old(m,key)
        finish(obj(m,m.name),mat)
    else:
        grip(key,mat)
        shape('SM_B_'+key+'_Mag',magp if key=='Pistol' else magr,mat)
    shape('SM_B_'+mesh,fn,mat)
    col=bpy.data.collections.new('%02d  %s'%(i+1,key));bpy.context.scene.collection.children.link(col)
    for o in list(bpy.context.scene.collection.objects):
        col.objects.link(o);bpy.context.scene.collection.objects.unlink(o)
        o.location=(.275*(i%4),-.98*(i//4),0)
bpy.ops.outliner.orphans_purge(do_recursive=True)
for im in bpy.data.images:
    if im.source=='FILE' and im.filepath:im.filepath='//../Surge/'+bpy.path.basename(im.filepath)
bpy.ops.wm.save_as_mainfile(filepath=str(S/'Iron.blend'),compress=True,relative_remap=False)
(S/'Iron.json').write_text(json.dumps(record,indent=2))
log('complete',len(record),sum(x['tris'] for x in record.values()),sum(x['rays'] for x in record.values()))
