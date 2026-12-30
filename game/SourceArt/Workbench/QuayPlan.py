"""Build the connected approach to Berth 07. Coordinates are Unreal centimetres, +X toward the pier."""
from pathlib import Path
import json
here=Path(__file__).resolve().parent
out=here.parent/'Quay'
decks=[];walls=[];props=[];tools=[];signs=[]
def deck(x0,y0,x1,y1,z0=0,z1=0,paint='slab'):
    decks.append([x0,y0,x1,y1,z0,z1,paint])
def solid(k,x0,y0,x1,y1,z=145,floor=0):
    walls.append([k,x0,y0,floor,x1,y1,z])
def prop(k,x,y,z,yaw=0,s=1):
    props.append([k,x,y,z,yaw,s])
def bale(x,y,z=0,n=1,k=1.,yaw=0):
    r=round(85*k)
    solid('bale',x-r,y-r,x+r,y+r,z+round(n*160*k),z)
    for i in range(n):prop('Baler',x,y,z+round(i*159*k),yaw-i*90,k)
def aid(x,y,w=212,d=98,h=112,kind='screen',z=0):
    solid(kind,x-w//2,y-d//2,x+w//2,y+d//2,z+h,z)
def bell(x,y,z=0,yaw=0):
    prop('Bell',x,y,z,yaw)
    solid('bell',x-125,y-127,x+125,y+127,z+378,z)
def gantry(x,l,r,tag):
    for y in [l,r]:aid(x,y,116,130,890,'leg')
    signs.append([x,l,r,tag])
    if tag!='hook':solid('backing',x-98,l-218,x-51,l-14,683)
def console(x,y,yaw,z=0):
    aid(x,y,85,115,127,'panel',z)
    tools.append([x,y,z+97,yaw])

# Two banks, a sea cut, a crosswalk and the original gate. No playable sea boxes.
deck(-11900,-1900,-8250,1560)
deck(-8250,-2280,-7510,2110,paint='drain')
deck(-7510,-2280,-4700,-753,paint='drain')
deck(-7510,-51,-4700,2110,paint='drain')
deck(-4700,-2280,-3920,2110,paint='drain')
deck(-6300,-753,-5890,-51,paint='grid')
deck(-3920,-1920,0,1410)
# Longitudinal service routes with two access slopes each.
for x1,x2,x3,x4,y1,y2,h in [
    (-11340,-10590,-9340,-8570,-1770,-1190,213),
    (-8060,-7330,-5100,-4400,1350,1980,245),
    (-3760,-3020,-1510,-740,-1760,-1060,263)]:
    deck(x1,y1,x2,y2,0,h,'grid')
    deck(x2,y1,x3,y2,h,h,'grid')
    deck(x3,y1,x4,y2,h,0,'grid')
    solid('ledge',x2,y2-11,x3,y2+2 if y2<0 else y2,h+91,h)
    solid('ledge',x2,y1,x3,y1+11,h+91,h)
# Perimeter. The relocated shutter covers the remaining western edge.
for xlo,xhi,ylo,yhi in [(-11900,-8250,-1900,1560),(-8250,-3920,-2280,2110),(-3920,0,-1920,1410)]:
    solid('shed',xlo,ylo,xhi,ylo+43,691)
    solid('surf',xlo,yhi-36,xhi,yhi,146)
for x,l,r in [(-11900,-1900,-1180),(-11900,1180,1560),(-8270,-2280,-1880),(-8270,1530,2110),(-3950,-2280,-1890),(-3950,1370,2110)]:
    solid('return',x,l,x+50,r,145)
solid('door',-47,-1920,12,-392,518)
solid('door',-47,332,12,1410,518)
# Water cut rails with an inland crossover. No unmarked falls.
for l,r in [(-7536,-6300),(-5890,-4674)]:
    solid('cut',l,-785,r,-752,128)
    solid('cut',l,-52,r,-20,128)
for x in [-7536,-4700]:solid('cut',x,-760,x+26,-44,128)
for x in [-6300,-5916]:solid('cut',x,-753,x+26,-51,128)

# The compactor yard. Keep an unobstructed starting lane and readable two-step targets.
gantry(-10840,-873,830,'01')
bale(-11135,622,0,2,1.13);bale(-11276,850,0,1,1,90)
solid('backing',-10344,-1132,-10052,-747,611)
bale(-10800,-456,0,1,.86,0);bale(-10680,-609,0,1,.91,-89)
aid(-10352,356,115,290,98,'jersey')
aid(-10220,1125,464,262,202,'skip')
aid(-10286,-1540,133,234,90,'jersey',213)
prop('Shredder',-9756,-751,0,180)
solid('machine',-9894,-1020,-9439,-495,362)
console(-9957,-586,180)
bale(-9650,651,0,1,1.06);bale(-9462,603,0,2,1.01,-90)
aid(-9360,861,406,120,140,'screen')
aid(-9130,-306,108,304,108,'jersey')
aid(-8630,235,95,302,106,'jersey')
bale(-8200,-1160,0,2,1.12,90)
bale(-8494,1140,0,1,1,90)
gantry(-8194,-660,830,'02')
# Raised strip on the open side overlooks a shipwreck. The other bank controls a filter.
aid(-7860,-1724,403,174,231,'screen')
bell(-7373,-1723);bell(-7030,-1723,0,-25)
aid(-7167,718,171,542,149,'skip')
aid(-6940,1695,82,273,95,'jersey',245)
bale(-6558,-1099,0,1,.91,270)
aid(-6293,-2052,579,217,184,'screen')
prop('Skiff',-5910,2900,-166,19,1.08)
bell(-5620,-1490,0,-55);console(-5783,-1389,180)
aid(-5680,177,128,298,99,'jersey')
bale(-5250,907,0,2,.95,-90);bale(-5030,997,0,1,.98)
aid(-4970,-1159,112,365,104,'jersey')
aid(-4340,-1933,454,206,189,'screen')
bale(-4310,452,0,1,1.08)
# Drop line. Keep the center clear around the jaws and a safe bypass behind the gantry leg.
gantry(-3700,-760,763,'03')
prop('Fork',-3220,682,0,180)
solid('fork',-3445,567,-2980,793,245)
aid(-3050,-525,142,432,115,'skip')
aid(-2664,-1418,119,341,103,'jersey',263)
console(-2785,-673,180)
gantry(-2110,-831,749,'hook')
bale(-2290,982,0,2,1.15,-90);bale(-2004,1049,0,1,1.28,90)
bale(-1775,-824,0,2,1.04,180)
aid(-1370,206,117,346,111,'jersey')
aid(-1131,958,392,338,223,'skip')
aid(-774,-441,164,312,161,'screen')
bale(-467,722,0,2,1.2)
bale(-323,-1090,0,1,1.1)
for y in [-452,400]:solid('backing',-167,y-63,-78,y+63,493)
for y in [-529,529]:solid('backing',-657,y-19,-622,y+19,475)

# Crouch-height service carts along alternate sides of the lane and a raised
# filtration cabinet for the wide angle on the seaward flank. All dimensions in cm.
aid(-10980,308,78,182,145,'cart')
aid(-9650,-245,72,158,143,'cart')
aid(-7390,351,76,160,143,'filter')
aid(-6140,1050,96,162,233,'filter')
aid(-4775,456,74,162,144,'filter')
aid(-3290,257,88,164,145,'spool')
aid(-1543,-445,104,180,171,'spool')
aid(-977,277,72,156,142,'cart')
# View beyond the rail. The sea dressing remains non-walkable.
prop('Skiff',-1850,4240,-182,-107,.79)
spawn=[-11552,-118,100]
home=[spawn,[-8160,53,100],[-3880,-12,100],[118,-118,100]]

# Match the open steel between the two horizontal pipes. Gaps pass small shots,
# while their height stays below the 64 cm diameter of the smallest ground unit.
def rail_hulls(kind,x,y,z,x1,y1,z1):
    wide=x1-x>y1-y
    span=max(x1-x,y1-y)
    n=max(1,round(span/192))
    mid=(y+y1)/2 if wide else (x+x1)/2
    h=z1-z-5
    pieces=[]
    def bar(a,b,lo,hi,r):
        edges=(x+a,mid-r,x+b,mid+r) if wide else (mid-r,y+a,mid+r,y+b)
        pieces.append([round(edges[0],3),round(edges[1],3),z+lo,round(edges[2],3),round(edges[3],3),z+hi])
    bar(0,span,0,20,10)
    bar(0,span,h*.5-3.4,h*.5+3.4,3.4)
    bar(0,span,h-5,h+5,5)
    for j in range(n+1):
        d=span*j/n
        bar(d-5,d+5,8,h,5)
        if kind=='cut' and j<n and j%5==1:
            m=span*(j+.5)/n
            bar(m-42,m+42,h*.68-23,h*.68+23,6)
    return pieces
rails={str(i):rail_hulls(*w) for i,w in enumerate(walls) if w[0] in ('cut','ledge')}
plan=dict(rails=rails,decks=decks,walls=walls,props=props,tools=tools,signs=signs,spawn=spawn,home=home)
if __name__=='__main__':
    (out/'Plan.json').write_text(json.dumps(plan,ensure_ascii=False,separators=(',',':')),encoding='utf8')
    print(len(decks),'walkable patches,',len(walls),'hulls,',len(props),'set pieces')
