# Offline proofs from the authored FBXs. This is the same geometry used in the project.
import bpy,json,math,sys,os,time
from math import radians,tan,sin,pi
from mathutils import Vector as V, Matrix as M, Quaternion as Q
from pathlib import Path
t=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
project=t.parents[1]
art=project/'SourceArt';surge=art/'Surge';out=art/'Fireline';storm=art/'Storm'
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else ['check']
kind=args[0] if args else 'check'
assert kind in ('draft','pilot','hero','proof','check','contact','layout')
proof=Path(args[1]).resolve() if kind=='check' and len(args)>1 else project/'Saved/Views'
if kind=='contact':proof=Path(args[1]).resolve() if len(args)>1 else project/'Saved/Contact'
proof.mkdir(exist_ok=True,parents=True)
shots=args[1:] or ['Arrival']
def log(*args):print('STORM',*args,flush=True)
def state(phase,cap='',i=0):
 (proof/('dock-'+kind+'.json')).write_text(json.dumps(dict(status=phase,total=len(shots),done=i,shot=cap,time=int(time.time()))))
if kind!='layout':state('setup')
bpy.ops.wm.open_mainfile(filepath=str(art/'Dock07_FirstShift.blend'),load_ui=False,use_scripts=False)
S=bpy.data.scenes['00 | DOCK 07']
bpy.context.window.scene=S
cam=S.camera=S.objects['CAM_B_AtTheGate']
cam.data.clip_start=.0055
cam.data.sensor_width=36
cam.data.sensor_fit='HORIZONTAL'
names=['E1','E2','E3','E4','E5']
anchors=[S.objects[k].location.copy() for k in names]
for k in names+['Camera lens   |   70 deg']:
    ob=S.objects[k]
    for item in list(ob.children_recursive)[::-1]+[ob]:bpy.data.objects.remove(item,do_unlink=True)
for sc in list(bpy.data.scenes):
    if sc.name in ('01 | SNOW','02 | R7'):bpy.data.scenes.remove(sc)
def surf(key):
    m=bpy.data.materials.new('Fireline_'+key);m.use_nodes=True
    nt=m.node_tree;n=nt.nodes;connect=nt.links.new
    s=n.get('Principled BSDF');s.location=(100,80)
    n['Material Output'].location=(452,75)
    def texture(code,y):
        tex=n.new('ShaderNodeTexImage');tex.location=(-1050,y)
        p=(storm if key in ('StormArms','Ray','Mill','Spire') else out)/('T_'+key+'_'+code+'.png')
        tex.image=bpy.data.images.load(str(p))
        tex.name=code;tex.label=key+'   /   '+code
        tex.image.alpha_mode='CHANNEL_PACKED'
        tex.image.colorspace_settings.name='sRGB' if code=='BC' else 'Non-Color'
        tex.extension='EXTEND';return tex
    bc=texture('BC',500);nm=texture('NRM',120);orm=texture('ORM',-210)
    split=n.new('ShaderNodeSeparateColor');split.location=(-688,-244);connect(orm.outputs['Color'],split.inputs[0])
    connect(bc.outputs[0],s.inputs['Base Color'])
    connect(split.outputs[1],s.inputs['Roughness']);connect(split.outputs[2],s.inputs['Metallic'])
    sep=n.new('ShaderNodeSeparateColor');sep.location=(-705,99)
    inv=n.new('ShaderNodeMath');inv.operation='SUBTRACT';inv.inputs[0].default_value=1;inv.location=(-512,-15)
    mix=n.new('ShaderNodeCombineColor');mix.location=(-326,132)
    bump=n.new('ShaderNodeNormalMap');bump.location=(-119,83)
    bump.inputs['Strength'].default_value=.62 if key in ('Arms','Scout','Heavy') else .48
    connect(nm.outputs['Color'],sep.inputs[0]);connect(sep.outputs[1],inv.inputs[1])
    connect(sep.outputs[0],mix.inputs[0]);connect(inv.outputs[0],mix.inputs[1]);connect(sep.outputs[2],mix.inputs[2])
    connect(mix.outputs[0],bump.inputs['Color']);connect(bump.outputs[0],s.inputs['Normal'])
    connect(bc.outputs[0],s.inputs['Emission Color'])
    a=n.new('ShaderNodeMath');a.operation='MULTIPLY_ADD';a.location=(-243,-404)
    a.inputs[1].default_value=dict(Relay=4.8,StormArms=4.,Ray=5.,Mill=4.3,Spire=4.7,Arms=1.95,Scout=6.,Heavy=4.,Field=1.78,Site=0.)[key]
    a.inputs[2].default_value=dict(Relay=.25,StormArms=.5,Ray=.25,Mill=.25,Spire=.25,Arms=.52,Scout=.21,Heavy=.25,Field=.229,Site=.095)[key]
    connect(orm.outputs[1],a.inputs[0]);connect(a.outputs[0],s.inputs['Emission Strength'])
    if key=='Relay':
        a.name='Live'
    # The UE scene uses exponential fog. Match its half-distance in the Blender look preview.
    if key not in ('StormArms','Arms'):
        ray=n.new('ShaderNodeCameraData');ray.location=(110,-325)
        fade=n.new('ShaderNodeMapRange');fade.location=(361,-417)
        fade.inputs['From Min'].default_value=12.2;fade.inputs['From Max'].default_value=96.;fade.inputs['To Max'].default_value=.633;fade.interpolation_type='SMOOTHSTEP'
        mist=n.new('ShaderNodeEmission');mist.location=(412,-696)
        mist.inputs[0].default_value=(.694,.442,.422,1)
        mx=n.new('ShaderNodeMixShader');mx.location=(706,87)
        n['Material Output'].location=(938,75)
        connect(ray.outputs['View Distance'],fade.inputs['Value']);connect(fade.outputs[0],mx.inputs[0]);connect(s.outputs[0],mx.inputs[1]);connect(mist.outputs[0],mx.inputs[2])
        connect(mx.outputs[0],n['Material Output'].inputs[0])
    n.active=bc
    return m

mats={k:surf(k)for k in ('Arms','Scout','Heavy','Site','Field','StormArms','Ray','Spire','Mill')}
def collection(name):
    col=bpy.data.collections.new(name)
    S.collection.children.link(col)
    return col
colsite=collection('21  |  Ballast   +   capacitor banks')
coldrones=collection('22  |  Electronic patrol and medic')
colarms=collection('23  |  Optical centres')
colloss=collection('24  |  Ammunition   +   cases')
def add(key,group,data=None,parent=None):
    o=bpy.data.objects.new(key,data)
    group.objects.link(o)
    if parent:o.parent=parent
    return o
meshes={}
site=json.loads((out/'Site.json').read_text())
enemies=json.loads((out/'Enemy.json').read_text())
for key in ('Site','Hostile'):enemies.update(json.loads((storm/(key+'.json')).read_text(encoding='utf8')))
for file in sorted(list(out.glob('SM_F_*.fbx'))+list(storm.glob('SM_F_*.fbx'))):
    if file.stem.startswith(('SM_F_Rack_', 'SM_F_Eye_')) or file.stem in ('SM_F_Flow','SM_F_Casing','SM_F_Carbine','SM_F_Scatter','SM_F_Marksman'):continue
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.fbx(filepath=str(file),use_anim=False,use_image_search=False)
    selected=list(bpy.context.selected_objects)
    items=[o for o in selected if not o.name.startswith('UCX') and o.type=='MESH']
    assert len(items)==1
    ob=items[0]
    short=file.stem[5:];group=short.split('_')[0]
    data=ob.data;data.transform(ob.matrix_world)
    sheet='Site' if group in ('Cover','Cache','Cap','Server') else 'Arms' if group in ('Carbine','Scatter','Marksman') else 'StormArms' if group in ('Tesla','Kiln') else group if group in ('Heavy','Scout','Ray','Mill','Spire') else 'Field'
    data.materials.clear();data.materials.append(mats[sheet])
    meshes[short]=data
    for item in selected:bpy.data.objects.remove(item,do_unlink=True)
assert len(meshes)==39,len(meshes)
carrier=S.objects['End']
studio=bpy.data.scenes['03 | CARRIER']
if 'Before' not in shots:
    with bpy.data.libraries.load(str(out/'Relay.blend'),link=False) as (desc,parts):
        parts.meshes=[k for k in desc.meshes if k.startswith('SM_F_')]
    used={}
    for block in parts.meshes:
        key=block.name.replace('SM_F_','CARRIER_')
        legacy=bpy.data.objects[key].data
        original=[ob for ob in bpy.data.objects if ob.type=='MESH' and ob.data==legacy]
        for ob in original:ob.data=block
        used[key]=[ob.name for ob in original]
    assert len(used)==5 and all(len(o)>=2 for o in used.values()),used
    for im in bpy.data.images:
        if im.name.startswith('T_Relay_'):im.filepath=str(out/im.name)
    log('relay',list(used.keys()))
for i,f in enumerate(site,1):
    ob=add('Bay %02d   /   '%i+f['kind'],colsite,meshes[f['kind']])
    ob.location=(f['x'],f['y'],f['z']);ob.rotation_euler.z=radians(f['yaw'])
pts=[anchors[0],(2.25,18.1,2.92),(-.36,23.76,.77),(.32,34.1,2.29),(.81,38.1,.405),anchors[2],(.1,43.6,3.14),(-.75,51,.405),(-2.15,60.6,.77),(.24,57.25,2.34),(.38,63.1,2.84),(-2.63,65.5,3.22)]
drones=[]
for i,pos in enumerate(pts):
    group=['Scout','Ray','Mill','Heavy','Scout','Spire','Heavy','Scout','Mill','Heavy','Spire','Heavy'][i]
    emp=add('%02d   /   '%(i+1)+group,coldrones)
    body=add(emp.name+'   Control',coldrones,meshes[group],emp)
    emp.location=pos
    emp.rotation_mode='QUATERNION'
    for j,row in enumerate(enemies[group]['parts'][1:]):
        o=add(emp.name+('  L' if j==0 else '  R'),coldrones,meshes[group+('_L' if j==0 else '_R')],emp)
        o.location=V(row['offset_m'])
        o.rotation_mode='QUATERNION'
        o.rotation_quaternion=Q(V(row['axis_unit']),row['spin_sign_RH']*(i+.6))
    drones.append(emp)
def visible(o,flag):
    for p in [o]+list(o.children_recursive):
        p.hide_render=not flag
        p.hide_set(not flag)
arms=[]
projection=add('First person camera  |  70°   >   60.9°',colarms,parent=cam)
hands=[];mags=[]
for slot,key in enumerate(['Carbine','Scatter','Marksman','Tesla','Kiln','Pistol','Rocket']):
    proto=key if slot<5 else 'Carbine'
    gun=add('Slot 0%d   /   '%(slot+1)+key,colarms,meshes[proto+'_Frame'],projection)
    mag=add(key+'   /   Magazine',colarms,meshes[proto+'_Mag'],gun)
    hand=add(key+'   /   Sleeve',colarms,meshes[proto+'_Hand'],gun)
    mags.append(mag);hands.append(hand);hand.visible_shadow=False
    gun.rotation_mode='QUATERNION'
    gun.visible_shadow=mag.visible_shadow=False
    arms.append(gun)
case=add('Roll   /   early drop',colloss,meshes['Case'])
case.location=(-2.59,7.47,.32);case.rotation_euler.z=.43
bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=.0105,depth=1.42,location=(0,0,0))
beam=bpy.context.object;beam.name='Loot  |  Grade'
beam.visible_shadow=False
mat=bpy.data.materials.new('Loot  |  Tint');mat.use_nodes=True
nts=mat.node_tree;lit=nts.nodes.new('ShaderNodeEmission')
lit.inputs[1].default_value=2.6
nts.links.new(lit.outputs[0],nts.nodes['Material Output'].inputs['Surface'])
beam.data.materials.append(mat);beam.hide_render=True;beam.hide_set(True)
cradle=next(o for o in colsite.objects if o.name.startswith('Bay 01'))
cradle.material_slots[0].link='OBJECT'
spent=mats['Site'].copy()
nt=spent.node_tree
bc=nt.nodes.get('BC');fade=nt.nodes.new('ShaderNodeMixRGB')
fade.blend_type='MULTIPLY';fade.inputs[0].default_value=1
fade.inputs[2].default_value=(.42,.42,.42,1)
nt.links.new(bc.outputs[0],fade.inputs[1])
for slot in ['Base Color','Emission Color']:nt.links.new(fade.outputs[0],nt.nodes['Principled BSDF'].inputs[slot])
bpy.context.view_layer.update()
log('scene',len(drones),'targets',len(site),'fixtures')
live=surf('Relay')
off=live.copy();off.name='Relay  |  Dormant'
off.node_tree.nodes['Live'].inputs[1].default_value=0
hot=live.copy();hot.name='Relay  |  Overpressure'
tree=hot.node_tree;red=tree.nodes.new('ShaderNodeMixRGB')
red.blend_type='ADD';red.inputs[2].default_value=(1.32,.069,.014,1.)
tree.links.new(tree.nodes['ORM'].outputs[1],red.inputs[0])
tree.links.new(tree.nodes['BC'].outputs[0],red.inputs[1])
tree.links.new(red.outputs[0],tree.nodes['Principled BSDF'].inputs['Emission Color'])
effects=collection("25  |  Stormbreak • offline FX layout")
sys.path.insert(0,str(t))
import metals
import LineStudy as rig
lenses=metals.install(S,arms,mags,hands)
for o in lenses:
    effects.objects.link(o);S.collection.objects.unlink(o)
colenv=collection('26  |  Crane and chutes')
lib={}
for libname in ('Foundry','Magnet'):
    with bpy.data.libraries.load(str(surge/(libname+'.blend')),link=False)as (src,dst):
        dst.meshes=[k for k in src.meshes if libname=='Foundry' and k in ('Spider','Case','Drum','Ward','Femur','Tibia','Peel') or libname=='Magnet' and k.startswith('SM_S_')]
    lib.update({d.name.removeprefix('SM_S_'):d for d in dst.meshes})
assert len(lib)==13,list(lib)
def newpart(k,pos=(0,0,0),root=None,paint=None,col=colenv):
    o=add(k,col,lib[k],root);o.location=pos
    if paint:
        m=o.data.materials[0].copy()
        m.node_tree.nodes['Coat'].outputs[0].default_value=(*paint,1)
        o.material_slots[0].link='OBJECT';o.material_slots[0].material=m
    return o
# Compiled low-poly parts in the same game units as the other baked families.
for libname in ('Reactor','Reclaimed'):
    with bpy.data.libraries.load(str(surge/(libname+'.blend')),link=False) as (src,dst):
        dst.meshes=[k for k in src.meshes if k.startswith(('SM_S_','SM_T_'))]
    for d in dst.meshes:
        k=d.name.split('.')[0].removeprefix('SM_').removeprefix('S_')
        assert k not in lib,k
        lib[k]=d
assert len(lib)==35,list(lib)
for im in bpy.data.images:
    if im.source=='FILE' and (surge/bpy.path.basename(im.filepath)).is_file():
        im.filepath=str(surge/bpy.path.basename(im.filepath))
def tint(o,col,k=1.9):
    m=o.data.materials[0].copy()
    m.node_tree.nodes['Accent'].inputs[2].default_value=tuple(k*x for x in col)+(1.,)
    o.material_slots[0].link='OBJECT';o.material_slots[0].material=m
def rot(r):
    return Q((0,0,1),radians(-r[1]))@Q((1,0,0),radians(r[0]))@Q((0,1,0),radians(r[2]))
def place(o,xyz,angle=(0,0,0),sc=1.):
    o.location=(xyz[1]*.01,xyz[0]*.01,xyz[2]*.01)
    o.rotation_mode='QUATERNION'
    o.rotation_quaternion=rot(angle)
    o.scale=(sc,sc,sc) if type(sc)!=tuple else (sc[1],sc[0],sc[2])
    return o
pump=newpart('T_Pump',(-3.62,24.79,0));pump.rotation_euler.z=radians(37)
lift=newpart('Lift',(-2.20,23.5,.01))
mounts=[]
for i,(key,point) in enumerate(zip(('K7','Choke','Survey','Inductor','Radiator'),[[10.2,-7.44,-7.3],[33.1,-6.62,-9],[21.2,-6.92,-4.25],[28.7,-7.16,-8.27],[23.1,-8.51,-8.52]])):
    mod=place(newpart('T_'+key,root=arms[i],col=colarms),point)
    mod.visible_shadow=False;mounts.append(mod)
    tint(mod,metals.acc[i],2.26)
for idx,k in [(0,'Scout'),(1,'Ray'),(2,'Mill'),(3,'Guard'),(5,'Spire'),(8,'Mill'),(9,'Guard'),(10,'Spire')]:
    body=next(ob for ob in drones[idx].children if ob.name.endswith('Control'))
    body.data=lib['T_'+k]
colboss=collection('27  |  Breakwater  •  hermit rig')
log('Root',tuple(carrier.location),tuple(carrier.rotation_euler),tuple(carrier.scale))
for o in carrier.children_recursive:
    if o.name in ('End_Body','End_Conch','End_Claw_L','End_Claw_R'):
        o.hide_render=True;o.hide_set(True)
    if o.name.startswith('End_Eye_'):
        o.location=(-.76 if o.name.endswith('L') else .76,-2.82,3.03)
def unit(key,c=(1.,.34,.022),root=carrier):
    o=newpart(key,root=root,col=colboss);tint(o,c)
    return o
body=unit('T_Leviathan');crown=unit('T_Carapace')
claws=[unit('T_Crusher') for j in range(2)]
cuff=place(unit('Cuff',root=claws[0]),(-118,-70,131),(0,9,-21),1.20)
flanks=[unit('Carapace') for j in range(2)]
dishes=[unit('Dish',(.009,.61,1.)) for j in range(2)]
furnaces=[unit('Furnace',(1.,.061,.003)) for j in range(2)]
def linkbar(root,start,end,radius,group):
    el=newpart('Femur',start,root,col=group)
    axis=V(end)-V(start)
    el.rotation_mode='QUATERNION';el.rotation_quaternion=axis.to_track_quat('Z','Y')
    el.scale=(radius,radius,axis.length/.47)
    return el
links={}
for idx in (0,1,3,5,9,10):
    d=drones[idx];h=next(c for c in d.children if c.name.endswith('Control'))
    for r in [o for o in d.children if o!=h]:
        root=V((0,0,0));hub=r.location
        links[r]=[linkbar(h,root,hub,1. if idx in (3,9)else .76,coldrones)]
stays=[linkbar(body,(s*1.22,.61,3.79),(s*3.99,.55,5.51),3.89,colboss) for s in [-1,1]]
stages={'Counter':3,'Escaped':3,'Decree':3,'Harbor':1,'BossBody':1,'BossWeak':1,'CrabCable':1,'CrabFrost':3,'ColdSight':3,'CrabSlush':3,'P1':1,'P2':3,'P3':2,'Nest':1,'Siphon':1,'Shock':1,'Mine':3,'Cutter':2,'Hull1':1,'Hull2':3,'Hull3':2,'Docked':1,'RageWide':2}
def articulate(name,age=0.):
    focus=stages.get(name)
    flame=int(focus==2)
    opening=1. if flame else .61 if focus==3 else 0.
    anger=1. if flame else .35 if focus else 0.
    up=globals().get('upOverride',1. if name=='Hull1' else 0.)
    place(crown,(50*opening,0,48*opening),(0,0,8*opening))
    for i,s in enumerate((-1,1)):
        ang=(3 if i else 32)*up+anger*6*sin(3.88*age+2*i)
        place(claws[i],(-149,s*310,259+33*up),(-ang,s*(-27-8*anger-7*up),s*(16+anger*15)),.75 if i else 1.06)
        place(flanks[i],(-70,372*s,344),(0,-s*8,s*(4+78*opening)),(1.,s,1.))
        visible(stays[i],bool(opening))
        visible(dishes[i],bool(opening))
        if opening:place(dishes[i],(55,s*399,551),(0,-s*21+14*sin(1.94*age),s*(11+43*flame)))
        visible(furnaces[i],bool(flame))
        if flame:place(furnaces[i],(94,s*184,610),(0,-s*14,s*11),(1.22,s*1.22,1.22))
for k in carrier.children_recursive:
    if k.type=='MESH' and not k.hide_render:log('Carrier child',k.name,tuple(round(v,2)for v in k.location))

hooks=[]
for tag,z in [('Magnet',4.1),('Reel',5.03),('Hoist',0)]:
    hooks.append(newpart(tag,(2.8,37.9,z)))
newpart('Chevron',(-2.57,4.5,.025)).rotation_euler.z=radians(86)
newpart('Chevron',(-9.15,4.37,.025))
drums=[]
cols=[(.105,.66,1.),(1,.125,.012),(.44,1,.08)]
for i,j in enumerate([3,6,7,13,14]):
    old=next(ob for ob in colsite.objects if ob.name.startswith('Bay %02d'%j))
    visible(old,False)
    o=newpart('Drum',old.location+V((0,0,.60)),paint=cols[i%3])
    o.rotation_euler.z=-radians(7*(i+1));drums.append(o)
def spider(key,pose):
    # Authored mechanical pivots mirrored in Formation.cpp.
    root=add('Scavenger '+key,coldrones)
    root.rotation_mode='QUATERNION'
    newpart('T_Spider',(0,0,0),root)
    newpart('Cowl',(0,0,0),root)
    for side in [-1,1]:
        j=newpart('Ripper',(.29*side,-.37,-.09),root);j.scale.x=side;j.rotation_euler.z=radians(side*pose)
        for i in range(4):
            hip=V((.348*side,-.243+.17*i,-.06))
            toe=V((side*(.744 if i in (0,3) else .951),[-.718,-.286,.249,.76][i],-.395))
            a=toe-hip;b=a.normalized()
            along=(.47**2-.59**2+a.length**2)/2/a.length
            up=(V((0,0,1))-b*b.z).normalized()
            knee=hip+b*along+up*max(0,.47**2-along**2)**.5
            for kind,first,last,rest in [('Femur',hip,knee,.47),('Tibia',knee,toe,.59)]:
                leg=newpart(kind,first,root)
                leg.scale.z=(last-first).length/rest
                leg.rotation_mode='QUATERNION';leg.rotation_quaternion=(last-first).to_track_quat('Z','Y')
    return root
for i in (4,7):
    visible(drones[i],False);target=drones[i]
    drones[i]=spider(str(i),11)
    drones[i].location=target.location
ward={i:newpart('Ward',paint=(.045,.68,1))for i in (3,9)}
drops=[]
for i,c in enumerate([(.014,.247,.98),(.427,.026,.92)]):
    box=newpart('Case',paint=c);box.rotation_euler.z=radians(16-34*i)
    vert=add('Light pillar',colloss,beam.data.copy(),box);vert.visible_shadow=False;vert.location.z=.71
    vert.scale=(1.54,1.54,1)
    ti=mat.copy();vert.data.materials[0]=ti
    light=next(n for n in ti.node_tree.nodes if n.type=='EMISSION')
    light.inputs[0].default_value=(*c,1);light.inputs[1].default_value=3.22
    drops.append(box)
visible(case,False);visible(beam,False)
tagdata={}
# Rescue parts use the exact baked meshes, layouts and material masks from the new FBXs.
rescue=art/'Rescue'
with bpy.data.libraries.load(str(rescue/'Medic.blend'),link=False) as (desc,parts):
    parts.meshes=['SM_T_Medic']
lib['T_Medic']=parts.meshes[0]
metals.d=rescue
m=metals.make('M_S_Medic',0,'Medic')
metals.d=surge
nt=m.node_tree
n=nt.nodes
sep=n.new('ShaderNodeSeparateColor');nt.links.new(n['BC'].outputs[0],sep.inputs[0])
hue=n.new('ShaderNodeMath');hue.operation='MULTIPLY_ADD';hue.use_clamp=True
hue.inputs[1].default_value=-2.7;hue.inputs[2].default_value=1.13
nt.links.new(sep.outputs[2],hue.inputs[0])
mix=n.new('ShaderNodeMixRGB')
mix.inputs[1].default_value=(.0567,1.89,.699,1)
mix.inputs[2].default_value=(1.89,.68,.0435,1)
nt.links.new(hue.outputs[0],mix.inputs[0]);nt.links.new(mix.outputs[0],n['Accent'].inputs[2])
n['Edge polishing'].inputs[1].default_value=.17
lib['T_Medic'].materials.clear();lib['T_Medic'].materials.append(m)
m=bpy.data.materials.new("M_R_Alloy");m.use_nodes=True
nt=m.node_tree;bs=nt.nodes['Principled BSDF']
node=nt.nodes.new("ShaderNodeVertexColor");node.layer_name="Alloy"
nt.links.new(node.outputs[0],bs.inputs["Base Color"]);nt.links.new(node.outputs[0],bs.inputs["Emission Color"])
bs.inputs['Metallic'].default_value=.66;bs.inputs['Roughness'].default_value=.385
gain=nt.nodes.new("ShaderNodeMath");gain.operation="MULTIPLY_ADD";gain.inputs[1].default_value=3.28;gain.inputs[2].default_value=.227
nt.links.new(node.outputs[1],gain.inputs[0]);nt.links.new(gain.outputs[0],bs.inputs["Emission Strength"])
with bpy.data.libraries.load(str(rescue/'Rounds.blend'),link=False) as (desc,parts):
    parts.meshes=[k for k in desc.meshes if k.startswith('SM_R_')]
for me in parts.meshes:
    lib[me.name.removeprefix("SM_R_")]=me
    me.materials.clear();me.materials.append(m)
with bpy.data.libraries.load(str(art/'Breakers/Warhead.blend'),link=False) as (desc,parts):
    parts.meshes=['SM_B_Rocket']
lib['Warhead']=parts.meshes[0];lib['Warhead'].materials.clear();lib['Warhead'].materials.append(m)
support=add('08   /   Field service',coldrones)
med=newpart('T_Medic',root=support,col=coldrones)
for j,k in enumerate((-1,1)):
    row=enemies['Scout']['parts'][j+1]
    hub=(k*.87,.05,.39)
    blade=add('Medic rotor',coldrones,meshes['Scout_'+('L' if j==0 else 'R')],support)
    blade.location=hub;blade.rotation_mode='QUATERNION'
    blade.rotation_quaternion=Q(V(row['axis_unit']),row['spin_sign_RH']*2.67)
    linkbar(med,V((0,0,0)),hub,.76,coldrones)
barriers=collection('28  |  Detachable plating')
specs=json.loads((art/'Workbench/Panels.json').read_text())
walls=[]
for anchor in specs['anchors']:
    root=add('Gate   /   '+anchor['name'],barriers)
    root.location=anchor['location']
    root.scale=anchor.get('scale',(1,1,1))
    root.rotation_euler=tuple(map(radians,anchor['rotation']))
    tiles=[]
    for row in specs['pieces']:
        part=newpart(row['mesh'].removeprefix('SM_S_'),row['location'],root,row.get('Coat'),col=barriers)
        if 'Accent' in row:tint(part,row['Accent'],1.8)
        part.scale=row['scale']
        part.rotation_euler=tuple(map(radians,row['rotation']))
        tiles.append(part)
    walls.append((root,tiles))
def positions(name,at):
    support.location=(2.99,40.78,2.89)
    if name in ['Medic','Rescue','Aid']:support.location=(2.76,40.15,2.92)
    if name=='ArrivalCrew':support.location=(3.21,39.47,2.82)
    support.rotation_mode='QUATERNION'
    support.rotation_quaternion=(V(at)-support.location).to_track_quat('-Y','Z')@Q((0,1,0),.057)
    visible(support,name in ('Aid','MedicClose','ShieldSkill','Guard','High','Upper','UpperZoom','CleanZoom','UpperOpen','Medic','Rescue','ArrivalCrew','MedicParts','Disc','Wall','Array'))
    for i,(root,tiles) in enumerate(walls):
        gone=(i==0 and name in ('UpperOpen','CleanZoom','High')) or (i==1 and name in ('Passage','Fuel','Burst','Furnace'))
        if i==2 and name=='EntryGone':gone=True
        visible(root,not gone)
        for row,o in zip(specs['pieces'],tiles):
            o.location=row['location']
            o.rotation_euler=tuple(map(radians,row['rotation']))
        if i==1 and name=='Shatter':
            r=random.Random(64)
            for j,k in enumerate((3,4,2)):
                o=tiles[k+2];age=.127+j*.051
                o.location+=V((r.uniform(-1,1),r.uniform(-2.3,-1.2),1.46-4.9*age))*age
                o.rotation_euler=tuple(radians(c*age) for c in [407,196,-283])

def sync(name,at,on):
    positions(name,at)
    # Baked assets come from the same relative file paths as the import sources.
    onhook=name=='Release'
    for i,key in enumerate(hooks[:2]):key.location.z=(1.3 if onhook else 4.1)+.93*i
    hooks[1].scale.z=(6.81-hooks[1].location.z)
    for key,o in ward.items():
        visible(o,key in on and not onhook)
        e=drones[key];o.location=e.location+(V(at)-e.location).normalized()*1.19
        o.rotation_mode='QUATERNION'
        diff=V(at)-e.location;o.rotation_quaternion=(diff).to_track_quat('-Y','Z')
    for i,k in enumerate(drums):visible(k,i in (0,2,4) and name!=['Volt','_','Acid','_','Burst'][i])
    for i,k in enumerate(drops):visible(k,name=='Tags' or (i==1 and name=='Trade'))
    if name=='RocketCase':
        visible(drops[1],True);drops[1].location=(-.31,31.56,.341)
    if name=='Trade':drops[1].location=(3.05,17.65,1.042)
    if name=='Tags':
        for idx,(xx,yy,distance) in enumerate([(427,662,6),(1330,586,9)]):
            # Locate the pickup on the floor under its projected screen pin.
            dr=cam.rotation_euler.to_quaternion()@V(((xx-960)/911.006,-(yy-540)/911.006,-1))
            pos=V(at)+dr*((.71-at[2])/dr.z)
            pos.z=.34;drops[idx].location=pos
            tagdata[idx]=dict(pos=tuple(pos),distance=(V(at)-pos).length)
        (proof/'case-projections.json').write_text(json.dumps(tagdata))

alarm=lib['T_Spider'].materials[0].copy()
alarm.name='Scavenger / hot shell'
def alarm_shader():
    nt=alarm.node_tree;n=nt.nodes;bs=n['Principled BSDF'];link=nt.links.new
    src=bs.inputs['Base Color'].links[0].from_socket
    overlay=n.new('ShaderNodeMixRGB');overlay.blend_type='MULTIPLY';overlay.inputs[0].default_value=.91
    overlay.inputs[2].default_value=(2.35,.13,.075,1)
    link(src,overlay.inputs[1]);link(overlay.outputs[0],bs.inputs['Base Color'])
    split=n.new('ShaderNodeSeparateColor');link(src,split.inputs[0])
    q=n.new('ShaderNodeMath');q.operation='MULTIPLY_ADD';q.inputs[1].default_value=1.64;q.inputs[2].default_value=.16
    link(split.outputs[0],q.inputs[0])
    heat=n.new('ShaderNodeVectorMath');heat.operation='SCALE'
    heat.inputs[0].default_value=(.98,.006,.003)
    link(q.outputs[0],heat.inputs['Scale'])
    add=n.new('ShaderNodeMixRGB');add.blend_type='ADD';add.inputs[0].default_value=.86
    if bs.inputs['Emission Color'].is_linked:link(bs.inputs['Emission Color'].links[0].from_socket,add.inputs[1])
    link(heat.outputs[0],add.inputs[2]);link(add.outputs[0],bs.inputs['Emission Color'])
    bs.inputs['Emission Strength'].default_value=1
alarm_shader()
def setup(name):
    poses={
      'Screen':((-2.28,5.73,1.65),(-2.42,7.66,.36),5,0,[]),
      'Waste':((.95,29.53,1.65),(.48,31.81,.31),5,0,[]),
      'ScrapDrop':((-.56,29.61,1.65),(-.31,31.56,.79),5,0,[]),
      'Counter':((3.33,59.49,1.655),(3.32,58.17,.10),1,0,[]),
      'Escaped':((3.33,61.91,1.655),(3.32,58.46,.19),1,0,[]),
      'Harbor':((4.23,66.94,1.65),(15.8,75.62,3.34),5,0,[]),
      'Corner':((3.17,5.39,1.65),(-2.585,7.47,1.48),0,0,[0]),
      'Wakes':((-.55,27.01,1.65),(-.15,31.58,.42),5,0,[]),
      'Decree':((.73,60.53,1.65),(1.43,65.35,.79),1,0,[]),
      'Found':((1.57,39.17,1.65),(1.15,41.39,.32),0,0,[]),
      'Charge':((.34,12.82,1.65),(1.34,17.7,1.6),0,0,[1,2]),
      'PickGone':((-.56,29.61,1.65),(-.31,31.56,.79),5,0,[]),
      'Unlock':((-.56,29.61,1.65),(-.31,31.56,.79),5,0,[]),

      'StaticStrike':((3.33,61.91,1.655),(3.32,58.46,.19),1,0,[]),
      'Early':((-2.28,5.73,1.65),(-2.42,7.66,.36),5,0,[]),
      'HipP8':((-1.18,1.18,1.65),(-1.4755,11.18,1.13),5,0,[0]),
      'HipR4':((-1.18,1.18,1.65),(-1.4755,11.18,1.13),6,0,[0]),
      'Rivet':((-1.18,1.18,1.65),(-2.585,7.47,2.04),5,0,[0]),
      'Launch':((-.37,26.47,1.65),(.32,34.1,2.17),6,0,[3,5]),
      'ChangeP8':((-1.18,1.18,1.65),(-1.4755,11.18,1.13),5,0,[0]),
      'ChangeR4':((-.37,26.47,1.65),(.32,34.1,2.17),6,0,[3,5]),
      'RocketCase':((-.56,29.61,1.65),(-.31,31.56,.79),5,0,[]),
      'Lunge':((-.56,27.22,1.65),(-.31,31.56,.43),5,0,[4]),
      'FuseCold':((-.56,29.76,1.65),(-.31,31.56,.46),5,0,[4]),
      'Fuse':((-.56,29.76,1.65),(-.31,31.56,.46),5,0,[4]),
      'Core':((-.56,29.08,1.65),(-.325,31.43,.717),5,0,[4]),
      'Safe':((-.56,29.08,1.65),(-.325,31.43,.717),5,0,[4]),
      'Detonate':((-.42,30.5,1.65),(-.31,31.56,.475),5,0,[]),
      'AfterBlast':((-.56,28.93,1.65),(-.31,31.56,.475),5,0,[]),
      'GateR4':((-1.44,1.76,1.65),(-2.21,6.05,1.74),6,0,[0]),
      'GlassADS':((-1.18,1.18,1.65),(-2.585,7.47,2.04),0,1,[0]),
      'ClearADS':((-1.18,1.18,1.65),(-2.585,7.47,2.04),0,1,[0]),
      'ArrivalCrew':((-.56,27.54,1.65),(.32,34.1,2.29),0,0,[3,4,5,6]),
      'Medic':((-.09,35.91,1.65),(2.76,40.15,2.87),0,0,[5,6]),
      'MedicParts':((.21,38.59,2.55),(2.99,40.78,2.89),-1,0,[]),
      'Rescue':((-.09,35.91,1.65),(2.76,40.15,2.87),0,0,[5,6]),
      'Fireball':((-1.18,1.18,1.65),(-2.585,7.47,1.94),0,0,[0]),
      'Disc':((-.64,36.02,1.65),(.1,43.6,2.78),0,0,[6]),
      'Upper':((-9.15,25.40,3.65),(1.47,41.4,3.06),2,0,[3,4,5,6]),
      'UpperOpen':((-9.15,25.40,3.65),(1.47,41.4,3.06),2,0,[3,4,5,6]),
      'Grate':((-1.35,44.38,1.65),(-2.44,48.16,1.07),1,0,[7,9,10]),
      'Shatter':((-1.35,44.38,1.65),(-2.44,48.16,1.07),1,0,[7,9,10]),
      'Passage':((-1.35,44.38,1.65),(-2.44,48.16,1.07),1,0,[7,9,10]),
      'Rifle':((-1.18,1.18,1.65),(-2.585,7.47,2.04),0,0,[0]),
      'Scatter':((-.42,29.14,1.65),(-.32,32.06,.60),1,0,[4]),
      'Dart':((-1.94,35.24,1.65),(1.47,41.4,3.16),2,0,[5]),
      'MedicClose':((1.78,36.65,1.65),(2.99,40.78,2.89),0,0,[6]),
      'ShieldSkill':((2.16,31.37,1.65),(.47,34.1,2.29),1,0,[3,5,6]),
      'UpperZoom':((-9.15,25.40,3.65),(1.47,41.4,3.06),2,1,[3,4,5,6]),
      'CleanZoom':((-9.15,25.40,3.65),(1.47,41.4,3.06),2,1,[3,4,5,6]),
      'EntryPlate':((-.15,2.90,1.65),(1.6,6.05,.95),0,0,[0]),
      'EntryGone':((-.15,2.90,1.65),(1.6,6.05,.95),0,0,[0]),
      'Cover':((3.17,5.39,1.65),(-2.585,7.47,1.48),0,0,[0]),
      'FireRain':((-.59,1.74,1.65),(-2.585,7.47,1.94),0,0,[0]),
      'Aid':((1.48,36.44,1.65),(2.76,40.15,2.75),0,0,[6]),
      'GuardSide':((-2.84,29.25,1.65),(.32,34.1,2.29),0,0,[3,5]),
      'Burn':((-.38,55.66,1.65),(-2.15,60.6,.97),4,0,[8,10]),
      'Arrival':((-1.18,1.18,1.65),(-1.4755,11.18,1.13),0,0,[0]),
      'Load':((-1.18,1.18,1.65),(-1.4755,11.18,1.13),0,0,[]),
      'Trade':((2.27,15.80,1.65),(3.05,17.65,1.04),1,0,[2]),
      'P1':((4.23,66.94,1.65),(13.061,77.168,3.268),3,0,[]),
      'P2':((4.23,66.94,1.65),(16.997,73.134,2.934),1,0,[]),
      'P3':((4.23,66.94,1.65),(14.97,75.12,3.897),2,1,[]),
      'Arc':((.93,13.43,1.65),(2.25,18.1,2.92),3,0,[1,2]),
      'Furnace':((-.38,55.66,1.65),(-2.15,60.6,.97),4,0,[8,9,10]),
      'Spire':((-1.94,35.24,1.65),(1.47,41.4,3.16),2,0,[5]),
      'Guard':((-.56,27.54,1.65),(.32,34.1,2.29),0,0,[3,4,5,6]),
      'Spider':((-.42,29.14,1.65),(-.32,32.06,.60),1,0,[4]),
      'Hoist':((-.76,29.35,1.65),(2.8,37.9,4.58),0,0,[3,4,5,6]),
      'Release':((-.76,29.35,1.65),(2.8,37.9,2.55),0,0,[3,4,5,6]),
      'High':((-8.27,28.5,3.65),(1.47,41.4,3.06),2,0,[3,4,5,6]),
      'Tags':((-.22,6.6,1.65),(-.22,16.6,1.03),0,0,[]),
      'Fuel':((.45,50.12,1.65),(1.89,56.98,.65),0,0,[8,9,10]),
      'Burst':((.45,50.12,1.65),(1.89,56.98,.65),0,0,[8,9,10]),
      'Acid':((.73,34.85,1.65),(3.30,39.90,1.04),0,0,[5,6]),
      'Volt':((1.17,16.68,1.65),(2.45,23.35,1.01),0,0,[2]),
      'SpireADS':((-1.94,28.44,1.65),(-3.28,34.1,3.37),2,1,[3,4]),
      'Start':((-.34,13.81,1.65),(.37,21.,1.96),-1,0,[1,2]),
      'Trio':((.68,53.44,1.46),(1.16,61.04,1.8),-1,0,[8,9,10]),
      'Gang':((-.19,55.68,1.65),(-.09,63.4,1.67),-1,0,[8,9,10,11]),
      'Port':((4.23,66.94,1.65),(14.97,75.12,3.47),-1,0,[]),
      'Suppress':((2.45,16.63,1.65),(-.36,23.76,.91),4,1,[2]),
      'Wall':((-.56,27.54,1.65),(.32,34.1,2.29),0,0,[3,4,5,6]),
      'Rain':((.34,12.82,1.65),(1.34,17.7,1.60),0,0,[1,2]),
      'Brake':((-.53,21.28,1.31),(-.36,22.895,.84),-1,0,[2]),
      'HookADS':((-.13,19.17,1.65),(-.36,23.76,.91),0,1,[2]),
      'HookCut':((-.13,19.17,1.65),(-.36,23.76,.91),0,0,[2]),
      'HookDetail':((-1.12,19.36,1.48),(-.48,19.89,1.29),-1,0,[2]),
      'HookEarly':((-.13,19.17,1.65),(-.36,23.76,.91),0,0,[2]),
      'HookOpen':((-.13,19.17,1.65),(-.36,23.76,.91),0,0,[2]),
      'Snare':((-.13,19.17,1.65),(-.36,23.76,.91),0,0,[2]),
      'Lift':((-2.02,21.35,1.65),(-2.71,23.76,.53),0,0,[2]),
      'BossBody':((4.23,66.94,1.65),(14.97,75.12,1.46),5,1,[]),
      'BossWeak':((4.23,66.94,1.65),(13.061,77.168,3.268),5,1,[]),
      'CrabCable':((-.22,61.66,1.65),(-.923,64.43,.58),3,0,[]),
      'ColdSight':((.73,63.69,1.65),(.79,65.35,.58),1,1,[]),
      'CrabFrost':((.73,63.69,1.65),(.79,65.35,.58),1,0,[]),
      'CrabSlush':((.73,63.69,1.65),(.79,65.35,.58),1,0,[]),
      'Nest':((-.70,61.42,1.65),(-1.59,64.86,.58),3,0,[]),
      'Siphon':((.62,63.3,1.65),(1.18,64.73,.27),3,0,[]),
      'Shock':((.32,61.23,1.65),(4.47,67.67,1.15),3,0,[]),
      'Mine':((-.28,62.53,1.65),(1.718,64.723,1.86),1,0,[]),
      'Cutter':((.12,61.22,1.65),(14.4,74.1,3.27),2,0,[]),
      'Hull1':((1.3,62.54,1.65),(15.8,75.62,3.34),-1,0,[]),
      'Hull2':((1.3,62.54,1.65),(15.8,75.62,3.34),-1,0,[]),
      'Hull3':((1.3,62.54,1.65),(15.8,75.62,3.34),-1,0,[]),
      'Array':((.91,28.88,1.65),(.46,34.1,2.18),-1,0,[3,4,5,6]),
      'ScoutEye':((-2.27,5.08,1.65),(-2.585,7.47,2.04),-1,0,[0]),
      'Lookout':((.95,38.55,2.71),(1.47,41.4,3.15),-1,0,[5]),
      'RageWide':((-.06,68.56,1.65),(14.39,74.33,3.08),2,0,[]),
      'Fairlead':((-.83,21.55,1.25),(-.31,22.49,.84),-1,0,[2]),
      'CableKit':((3.23,3.38,1.27),(4.89,5.38,.81),-1,0,[]),
      'GridBox':((-2.3,14.24,1.44),(-4.16,16.46,1.73),-1,0,[]),
      'BurnScars':((1.06,28.12,1.61),(.74,28.94,.01),-1,0,[]),
      'Docked':((3.85,67.61,2.41),(17.3,76.9,3.37),-1,0,[]),
    }
    if name.startswith('ADS'):
        idx=int(name[3:])-1
        poses[name]=((-1.18,1.18,1.65),(-2.585,7.47,2.04),idx,1,[0])
    at,point,gun,ads,on=poses[name]
    fov=([64.,74.,43.,61.,72.,68.,54.][gun] if ads else 93.)
    if name in ('MedicParts','Fairlead','BurnScars','HookDetail','Brake'):fov=45.
    if name in ('CableKit','GridBox'):fov=62.
    if name=='Trio':fov=78.
    if name=='Array':fov=64.
    if name in ('Lookout','ScoutEye'):fov=68.
    if name.startswith('Hull'):fov=62.
    if name=='Docked':fov=67.
    cam.data.lens=18/tan(radians(fov*.5));cam.location=at
    cam.rotation_euler=(V(point)-V(at)).to_track_quat('-Z','Y').to_euler()
    for i,drone in enumerate(drones):
        visible(drone,i in on)
        drone.location=pts[i]
        if i==5:drone.location.z=3.06
        if i==4:
            if name in ('Guard','Wall','Array','ArrivalCrew'):drone.location=(-1.24,32.09,.405)
            if name=='Spider':drone.location=(-.32,32.06,.555)
            if name in ('FuseCold','Fuse','Core','Safe'):drone.location=(-.31,31.56,.405)
            if name=='Lunge':drone.location=(-.31,31.56,1.185)
            carapace=next(k for k in drone.children if k.data==lib['Cowl'])
            opened=name in ('Fuse','Safe','Core')
            carapace.location=(0,.28 if opened else 0,0)
            carapace.rotation_euler=(radians(26) if opened else 0,0,0)
            livebody=next(k for k in drone.children if k.data==lib['T_Spider'])
            livebody.material_slots[0].link='OBJECT'
            livebody.material_slots[0].material=alarm if name in ('Fuse','Core') else livebody.data.materials[0]
        if i==3 and name=='High':drone.location=(-.8,34.1,3.34)
        if i==3 and name in ('Hoist','Release'):drone.location=(1.89,37.09,1.27)
        d=(drone.location-V(at)).normalized()
        yaw=math.atan2(-d.x,d.y)
        pitch=0 if i in [2,4,7,8] else max(-.54,min(.54,math.asin(d.z)))
        roll=0 if i in [2,4,7,8] else radians(12 if i in (1,9) else 3*sin(i*1.96)+(7 if i==0 else 0))
        drone.rotation_quaternion=Q((0,0,1),yaw)@Q((1,0,0),pitch)@Q((0,1,0),roll)
    articulate(name)
    for part in carrier.children_recursive:
        if part.type!='MESH' or not part.data.name.startswith('SM_F_Rack_'):continue
        k=part.data.name[:11]
        part.material_slots[0].link='OBJECT'
        phase=stages.get(name)
        part.material_slots[0].material=(hot if phase==2 else live) if (not phase or k[-1]==str(phase)) else off
        visible(part,name!='Port' and not ((phase in (3,2) and k=='SM_F_Rack_1') or (phase==2 and k=='SM_F_Rack_3')))
    cradle.material_slots[0].material=spent if name=='Trade' else mats['Site']
    sync(name,at,on)
    for i,ob in enumerate(arms):
        visible(ob,i==gun)
        xy=tan(radians(fov*.5))/tan(radians(30.45 if ads else 35.))
        projection.scale=(.19*xy,.19*xy,.19)
        x,y,z,p,q=[(.178,.42,-.083,5,7),(.183,.426,-.088,6,9),(.176,.43,-.081,4,6),(.171,.414,-.083,5.3,7.6),(.177,.429,-.081,5.3,8.4),(.129,.42,-.038,2.25,7.5),(.116,.415,-.061,4.5,6.8)][i]
        if ads:x,y,z,p,q=0,(.26 if i<5 else .297 if i==5 else .295),0,0,0
        hand=hands[i];mag=mags[i]
        hand.rotation_mode=mag.rotation_mode='QUATERNION'
        hand.rotation_quaternion=mag.rotation_quaternion=Q()
        mag.location=hand.location=(0,0,0)
        roll=0
        if name in ('Load','ChangeP8','ChangeR4') and i==gun:
            x-=.048;y+=.037;z+=.084;p+=11;q-=8;roll=42
            seq=feedpose(i,.47 if i==5 else .44 if i==6 else .49)
            mag.location=(seq[1],seq[0],seq[2]);mag.rotation_quaternion=rotation(seq[3:6])
            hand.location=(seq[7],seq[6],seq[8]);hand.rotation_quaternion=rotation(seq[9:12])
        ob.location=(x,z,-y)
        ob.rotation_quaternion=Q((1,0,0),-pi*.5)@Q((0,0,1),radians(q))@Q((1,0,0),radians(p))@Q((0,1,0),radians(roll))
    for i,k in enumerate(lenses):visible(k,name=='GlassADS' and i==gun)
    rig.collection=clutter
    for k in list(clutter.objects):bpy.data.objects.remove(k,do_unlink=True)
    for k in list(effects.objects):
        if k not in lenses:bpy.data.objects.remove(k,do_unlink=True)
    bpy.context.view_layer.update()
    if kind not in ('check','contact'):battle(name,at,point,gun)
    bpy.context.view_layer.update()
def rotation(r):
    return Q((0,0,1),radians(-r[1]))@Q((1,0,0),radians(r[0]))@Q((0,1,0),radians(r[2]))
def feedpose(i,t):
    def ease(a,b):
        u=max(0,min(1,(t-a)/(b-a)));return u*u*(3-2*u)
    seat=[.56,.68,.59,.52,.67,.53,.65][i]
    reach=ease(.014,.155)-ease(seat+.063,.916)
    pull=ease(.15,.289)-ease(.335,seat)
    thump=ease(seat-.05,seat)-ease(seat,seat+.066)
    rack=ease(seat+.022,seat+.096)-ease(seat+.096,seat+.165)
    swing=-ease(.15,.289) if t<.335 else 1-ease(.335,seat)
    turn=pull*swing
    a=(11*turn,14*turn,-68*pull if i==4 else -24*pull if i==6 else 7*turn)
    x=[35,30.9,37.7,34.7,30.7,6.2,31.4][i]
    m=[13.1,11.4,11.7,12.1,12.2,0,18.7][i];z=[-23,-22.3,-21.6,-22.4,-24,-23.37,-21.84][i]
    socket=V((-7.16 if i==6 else 0,m,z));palm=V((.34 if i==5 else -2.3 if i==6 else 0,x,-13.1 if i==5 else -18.5 if i==6 else -12.6))
    delta=V((-8.2*pull+5.1*turn,-3.7*pull,-44*pull+.54*thump))
    mag=socket-rotation(a)@socket+delta
    arch=4*reach*(1-reach)
    b=(a[0]-9*reach,a[1]-15*reach,a[2]+11*arch-29*(ease(seat-.01,seat+.072)-ease(.77,.97)))
    hand=palm.lerp(socket,reach)+delta+V((-8*arch-5*rack,-4.5*rack,-5*arch+5.7*rack))-rotation(b)@palm
    return (mag.y*.01,mag.x*.01,mag.z*.01,*a,hand.y*.01,hand.x*.01,hand.z*.01,*b)

import random
# The four cut timings are exported by Tests/AftermathChecks.cpp.
import csv
cuts=list(csv.DictReader((project/'Validation/AftermathChecks.csv').open(encoding='ascii')))
with bpy.data.libraries.load(str(art/'Aftermath/Aftermath.blend'),link=False) as (source,parts):
    parts.meshes=[key for key in source.meshes if key.startswith('SM_X_')]
wrecks={mesh.name.split('.')[0][3:]:mesh for mesh in parts.meshes}
assert len(wrecks)==29,list(wrecks)
hardware=collection("29  |  Dock power and moorings")
rig.load(art,hardware)
clutter=collection('28  |  Sorted scrap  •  contact proof')

def gesture(key,xyz,scale=1.,pitch=(0,0,1),spin=0.):
    k=key if key.startswith('X_') else 'X_'+key
    debris=k.startswith('X_Waste') or k=='X_Chip'
    o=add(k,clutter if debris else effects,wrecks[k])
    o.location=xyz
    o.scale=(scale,)*3 if isinstance(scale,(int,float)) else scale
    o.rotation_mode='QUATERNION';o.rotation_quaternion=V(pitch).normalized().to_track_quat('Z','Y')@Q((0,0,1),spin)
    o.visible_shadow=debris
    return o
def printcut(style,p,size,ms=114,axis=(0,0,1),spin=0.):
    p=V(p);axis=V(axis).normalized()
    size*=max(.36,min(1.,(p-cam.location).length/2.45))
    pool=[row for row in cuts if row['blast']==style and int(row['age'])==ms]
    assert pool,(ms,style)
    seed=random.Random(7024)
    for row in pool:
        key=row['key']
        d=axis if key!='X_Soot' else (axis+V((0,0,1.8))).normalized()
        w=float(row['wide'])*size;h=float(row['tall'])*size
        gesture(key,p+axis*.03+d*float(row['travel'])*size*.01,(w,w,h),d,spin+float(row['spin'])+2.4*(int(row['slot'])-1))
    if style in ('Ice','Acid'):return
    count=9 if style=='Shred' else 3 if style=='Arc' else 6
    for j in range(count):
        angle=spin+2*pi*j/count
        radial=axis.to_track_quat('Z','Y')@V((math.cos(angle),sin(angle),0))
        direction=(radial*seed.uniform(1.67,3.84)+axis*seed.uniform(1.27,3.84)+V((0,0,1.27)))*size
        age=ms*.001-.009*j
        if age<0 or age>.51:continue
        pos=p+axis*.04+direction*age-V((0,0,5.16*age*age))
        gesture('Chip',pos,size*seed.uniform(.55,1.13),direction,angle+age*13)

def battle(name,at,target,gun):
    rng=random.Random(124)
    def flat(c):
        m=bpy.data.materials.new('Electric ink');m.use_nodes=True
        nt=m.node_tree;n=nt.nodes;lit=n.new('ShaderNodeEmission')
        lit.inputs[0].default_value=(*c,1)
        nt.links.new(lit.outputs[0],n['Material Output'].inputs[0])
        return m
    def line(pts,c,w,taper=False):
        cr=bpy.data.curves.new('Discharge','CURVE');cr.dimensions='3D';cr.bevel_depth=w;cr.bevel_resolution=1
        sp=cr.splines.new('POLY');sp.points.add(len(pts)-1)
        for j,(v,p) in enumerate(zip(sp.points,pts)):
            v.co=(*p,1)
            progress=j/(len(pts)-1)
            v.radius=min(1.4,.43+progress)*min(1,max(.16,2*progress)) if taper else 1.
        cr.materials.append(flat(c));o=add('spark',effects,cr);o.visible_shadow=False
    def arc(a,b,scale=1):
        d=b-a;length=d.length
        u=d.normalized().orthogonal().normalized();v=d.normalized().cross(u).normalized()
        count=int(max(9,min(19,8+length/1.07)));jitter=min(.81,length*.078);near=(a-V(at)).length<1
        pts=[a]
        for i in range(1,count+1):
            t=i/count
            off=u*rng.uniform(-1,1)+v*rng.uniform(-1,1)
            p=b if i==count else a+d*t+jitter*off*sin(t*pi)*(min(1,.056+t*t*2.6) if near else 1.)
            pts.append(p)
            if i%3==2 and i<count and (not near or t>.29):
                m=p+off*jitter*1.15+d*(.33/count)
                line([p,m,m+v*jitter*.65],(.07,1.15,5),.0036*scale)
        line(pts,(.24,2.45,6.4),.0079*scale,near)
    def paint(n,kind,c):
        m=flat(c);nt=m.node_tree;nodes=nt.nodes
        im=nodes.new('ShaderNodeTexImage');im.image=bpy.data.images.load(str((surge if kind in ('Field','Burst','Billow','Splash','Scorch','Spokes') else storm)/('T_FX_'+kind+'.png')),check_existing=True)
        lit=next(a for a in nodes if a.type=='EMISSION')
        a=nodes.new('ShaderNodeMixRGB');a.blend_type='MULTIPLY';a.inputs[0].default_value=1;a.inputs[2].default_value=(*c,1)
        nt.links.new(im.outputs[0],a.inputs[1]);nt.links.new(a.outputs[0],lit.inputs[0])
        tr=nodes.new('ShaderNodeBsdfTransparent')
        blend=nodes.new('ShaderNodeMixShader');nt.links.new(im.outputs[1],blend.inputs[0]);nt.links.new(tr.outputs[0],blend.inputs[1])
        nt.links.new(lit.outputs[0],blend.inputs[2]);nt.links.new(blend.outputs[0],nodes['Material Output'].inputs[0])
        n.materials.clear();n.materials.append(m)
    def stamp(p,kind,size,c,r=0):
        n=bpy.data.meshes.new(kind)
        x=size/2
        n.from_pydata([(-x,-x,0),(x,-x,0),(x,x,0),(-x,x,0)],[],[(0,1,2,3)]);n.update()
        u=n.uv_layers.new();u.data.foreach_set('uv',[0,0,1,0,1,1,0,1])
        paint(n,kind,c)
        o=add(kind,effects,n);o.location=p;o.rotation_mode='QUATERNION';o.rotation_quaternion=cam.rotation_euler.to_quaternion()@Q((0,0,1),r)
        o.visible_shadow=False
        return o
    def weak(i,local):return drones[i].matrix_world@V(local)
    a,b=V(at),V(target)
    p=arms[gun].matrix_world@V([(0,.612,-.087),(0,.494,-.091),(0,.786,-.083),(0,.683,-.069),(0,.589,-.098),(0,.252,-.0535),(.048,.531,-.179)][gun])
    def rim(c,r,color):
        gesture('Chill' if color[2]>color[0] else 'Teeth',c,2*r,spin=-.17)
    for idx in (2,8):
        machine=drones[idx]
        if not machine.hide_render:
            socket=machine.matrix_world@V((0,-.86,.14))
            face=machine.rotation_quaternion.copy()
            rig.make('Fairlead',machine.matrix_world@V((0,-1.01,-.09)),.83,face@Q(rig.X,pi*.5))
            rig.make('Brake',socket,1.,face)
            rig.make('Spool',socket,1.,face@Q(rig.X,-.53))
    def baby(pos,medic,turn,beat=0,frost=False):
        group=add('Return' if medic else 'Fuse',effects)
        group.location=pos;group.rotation_euler.z=radians(turn)
        orb=(.04,1.,.47)if medic else (.03,.68,1.6) if frost else (1.,.07,.016)
        shell=newpart('T_Brood',root=group,col=effects);shell.location.z=.03*beat
        pack=newpart('Mine',(0,0,.31),group,col=effects)
        tint(pack,orb,4.86)
        scale=.61 if medic else .51 if frost else .456
        pack.rotation_euler.y=0 if frost else pi*.5;pack.scale=(scale,scale,scale)
        if not medic:
            q=Q(rig.Z,radians(turn))
            packpos=V(pos)+rig.Z*(.31+beat*.07)
            rig.make('Cryo' if frost else 'Primer',packpos,1.,q)
            if frost and beat:
                for side in (-1,1):
                    vent=packpos+q@V((.2382*side,0,.234))
                    stamp(vent,'Billow',.59,(.38,.74,.87))
        for l in range(6):
            i=l%3;s=1 if l>=3 else -1
            d=.267+pi*(l%2)
            hip=V((s*.18,-.08+i*.14,0))
            knee=V((s*.35,-.15+i*.25,.13+.04*sin(d)))
            toe=V((s*.51,-.2+i*.31+.10*math.cos(d),-.26+.1*max(0,sin(d))))
            for key,start,finish,nom in [('Femur',hip,knee,.47),('Tibia',knee,toe,.59)]:
                part=newpart(key,start,group,col=effects)
                part.scale=(.56,.56,(finish-start).length/nom)
                part.rotation_mode='QUATERNION';part.rotation_quaternion=(finish-start).to_track_quat('Z','Y')
        if beat:rim(V(pos)+V((0,0,-.226)),2.54 if frost else 2.16,(.09,2.04,4.8) if frost else (3.,.21,.048))
    if name=='Screen':
        visible(drops[0],True);drops[0].location=(-2.585,7.47,.341)
        gesture('WasteScout',(-1.72,7.92,.008),spin=1.19)
    if name in ('Waste','ScrapDrop','Unlock','PickGone'):
        if name!='PickGone':gesture('WasteSpider',(-1.285,31.38,.009),spin=1.18)
        if name=='Waste':
            gesture('WasteGuard',(.48,31.61,.011),spin=1.93)
            gesture('WasteMedic',(1.28,32.55,.009),spin=.72)
        if name=='ScrapDrop':
            visible(drops[1],True);drops[1].location=(-.31,31.56,.341)
    if name=='Found':
        for key,xy,spin in [('WasteSpire',(.48,41.36),1.58),('WasteHeavy',(1.35,42.74),-.48),('WasteMill',(1.92,41.52),.54)]:
            gesture(key,(*xy,.009),spin=spin)
    if name in ('Counter','Escaped'):
        rig.make('Stake',(3.33,58.6,.011),2.685,Q(rig.Z,-1.56))
        gesture('Lock',(3.33,58.6,.061),3.58,spin=.41 if name=="Counter" else .08)
    if name=='Corner':
        o=V((.591,5.814,1.16))
        printcut('Fire',o,.93,114,(-.06,-1,.17))
        gesture('Exhaust',o,(1.2,1.2,1.83),(.89,-.84,.14))
        stamp(o+V((-.34,.04,.49)),'Billow',.88,(.55,.243,.104))
    if name=='Wakes':printcut('Shred',(-.31,31.56,.061),1.58,114)
    if name=='Decree':
        printcut('Ice',(1.43,65.35,.055),1.36,215)
        gesture('WasteBrood',(-.33,64.98,.011),.63,spin=1.65)
    if name=='Charge':
        for x0 in [-1.61,.96]:
            gesture('Caustic',(x0,15.32,.055),2.72)
            pathStart=weak(1,(0,-.69,-.10));path=V((x0,15.32,.055))-pathStart
            u=.925
            z0=pathStart+path*u+V((0,0,10.92*u*(1.-u)))
            q=(path+V((0,0,10.92*(1.-2*u)))).to_track_quat('Z','Y')@Q(rig.Z,-8*u)
            rig.make('Pod',z0,.94,q)
            rig.make('Drip',z0,.92,q)

    if name=='StaticStrike':
        printcut('Arc',(3.33,58.6,.061),1.46,114)
    if name=='Early':
        visible(drops[0],True);drops[0].location=(-2.585,7.47,.341)
    if name=='CrabCable':
        baby((-.923,64.43,.27),True,117)
        baby((-2.91,64.47,.27),False,33)
        rig.tether(V((-.923,64.43,.65)),a,True,age=.38)
    if name in ('CrabFrost','ColdSight'):
        baby((.79,65.35,.27),False,6,.76,True)
    if name=='CrabSlush':
        printcut('Ice',(.79,65.35,.051),1.36,145)
        stamp(b,'Fracture',1.72,(.07,.71,1.65))
        stamp(V((.79,65.35,.267)),'Billow',1.94,(.30,.716,.814))
        for i in range(8):
            pos=b+V((rng.uniform(-1.,1.),rng.uniform(-.35,.4),rng.uniform(-.28,.73)))
            line([pos,pos+V((.018,.004,.05))],(.07,.91,2.25),.012)
    if name in ('BossBody','BossWeak'):
        strong=name=='BossWeak'
        stamp(b+(a-b).normalized()*.44,'Star' if strong else 'Hex',1.18 if strong else .86,(4.15,1.76,.14) if strong else (.073,.72,1.87))
    if name in ('Aid','ArrivalCrew','Medic','MedicClose','ShieldSkill','Array','Guard'):
        source=support.matrix_world@V((0,-.39,.06))
        idx=3 if name in ('ArrivalCrew','Guard','Array','ShieldSkill') else 6
        tip=drones[idx].location.copy()
        mint=(.063,3.02,1.32)
        span=tip-source;n=max(3,min(int(span.length/1.42),7))
        z0=source+span*.53+V((0,0,.29))
        rig.make('Injector',z0,1.05,span.to_track_quat('Z','Y'))
        for j in range(n):
            u=(.27+j)/n
            line([source+span*u,source+span*(u+.41/n)],mint,.00725)
            if j in (1,n-2) and u<.91:
                pos=source+span*(u+.205/n)
                for axis in (cam.rotation_euler.to_quaternion()@V((1,0,0)),V((0,0,1))):
                    line([pos-axis*.11,pos+axis*.11],mint,.0285)
        stamp(source,'Star',.42,mint)
        center=tip+V((0,0,1.08))
        for axis in (cam.rotation_euler.to_quaternion()@V((1,0,0)),V((0,0,1))):
            line([center-axis*.21,center+axis*.21],mint,.04)
    if name=='Rescue':
        source=support.matrix_world@V((0,-.36,-.22))
        stamp(source,'Star',.44,(4.14,2.,.24))
        for i in range(12):
            u=V(tuple(rng.uniform(-1,1) for _ in range(3))).normalized()
            line([source+u*.27,source+u*rng.uniform(.29,.55)],(3.9,1.27,.125),.006)
    if name=='Disc':
        org=weak(6,(-.577,-.89,-.338))
        endpoint=a+V((-1.04,-.71,-.56))
        axis=(endpoint-org).normalized()
        aim=axis*.76+(V((0,0,1))-axis*axis.z).normalized()*.65
        pos=org.lerp(endpoint,.665)
        o=newpart('SawDisc',pos,col=effects)
        o.rotation_mode='QUATERNION';o.rotation_quaternion=aim.to_track_quat('Z','Y')@Q((0,0,1),(pos-org).length*1.1)
        o.scale=(.84,)*3
        rig.make('Hub',pos,1.,o.rotation_quaternion.copy())
        gesture('SawWake',pos-axis*.14,1.05,aim,.79)
        gesture('SawWake',pos-axis*.97,.81,aim,-1.17)
        for j in range(4):
            start=pos+o.rotation_quaternion@V((.413*math.cos(j*1.2),.413*sin(j*1.2),0))-axis*j*.109
            line([start,start-axis*.066],(4.1,1.91,.06),.011)
    if name in ('Fireball','FireRain','Cover'):
        org=weak(0,(0,-.53,.08))
        aim=a+V((-.97,-.25,-.56)) if name=='Fireball' else a+V((-1.09,.13,-.56)) if name=='FireRain' else a+V((0,0,-.604))
        pos=org.lerp(aim,.607 if name=='Fireball' else .685 if name=='FireRain' else .512)
        axis=(aim-org).normalized()
        orb=newpart('Slag',pos,col=effects);orb.scale=(.34,)*3
        orb.rotation_mode='QUATERNION';orb.rotation_quaternion=axis.to_track_quat('Z','Y')@Q((0,0,1),.75*(pos-org).length)
        rig.make('Clinker',pos,1.,orb.rotation_quaternion.copy())
        gesture('Exhaust',pos-axis*.07,(1.71,1.71,1.43),-axis,.49)
        gesture('Exhaust',pos-axis*.58,(1.23,1.23,1.4),-axis,-.61)
        for j in range(7):
            v=V(tuple(rng.uniform(-.265,.265) for _ in range(3)))
            line([pos+v,pos+v-axis*.074],(4.17,.77,.08),.006)
    if name=='Rivet':
        axis=(b-a).normalized();distance=1.93
        offset=p-a-axis*(p-a).dot(axis)
        pos=a+axis*distance+offset*(1.-distance/3.)
        line([pos-axis*.42+offset*.14,pos],(2.5,1.22,.26),.0043)
        bullet=newpart('Slug',pos,col=effects);bullet.scale=(distance/4,)*3
        bullet.rotation_mode='QUATERNION';bullet.rotation_quaternion=axis.to_track_quat('Z','Y')
        stamp(p,'Star',.060,(3.6,1.91,.61))
    if name=='Launch':
        axis=(b-a).normalized();distance=1.96
        offset=p-a-axis*(p-a).dot(axis)
        pos=a+axis*distance+offset*(1.-distance/3.)
        rocket=newpart('Warhead',pos,col=effects)
        rocket.rotation_mode='QUATERNION';rocket.rotation_quaternion=axis.to_track_quat('Z','Y')@Q((0,0,1),.31)
        # First exhaust tooth at 1.96 m. The first smoke event is at 2.13 m.
        gesture('Exhaust',pos-axis*.14,(.59,.59,1.23),-axis,.82)
        stamp(p,'Star',.024,(3.1,.23,.043))
    if name in ('Fuse','Core','Safe'):
        tip=weak(4,(0,-.13,.31));body=drones[4].location
        cell=newpart('Mine',tip,col=effects)
        tint(cell,(1.,.516,.022),5.64)
        cell.rotation_mode='QUATERNION'
        cell.scale=(.46,.566,.288)
        cell.rotation_quaternion=drones[4].rotation_quaternion
        if name!='Safe':
            rig.make('Vent',tip,.98,Q(rig.Z,-.76))
            rim(body+V((0,0,-.36)),3.15,(4.128,.043,.002))
            for j in range(4):
                inward=Q((0,0,1),j*pi/2+.34)@V((1,0,0))
                gesture('Sparks',tip+inward*.59,(.32,.32,.68),-inward,.36)
        else:
            stamp(tip,'Hex',1.048,(.19,2.64,1.14))
    if name=='Lunge':rim(V((-.51,28.546,.039)),1.09,(3.,.075,.018))
    if name in ('Detonate','AfterBlast'):
        org=V((-.31,31.56,.405))
        close=name=='Detonate'
        printcut('Shred',org-V((0,0,.35)),1.58,114 if close else 176)
        stamp(org+V((0,.435,.927)),'Billow',2.498,(.455,.26,.16))
        for j in range(8):
            end=org+V((rng.uniform(-1.15,1.15),rng.uniform(-.43,1.37),rng.uniform(-.23,1.315)))
            line([org.lerp(end,.796),end],(3.6,.93,.014),.014)
    if name in ('Rifle','Scatter','Dart'):
        model={'Rifle':'Slug','Scatter':'Buck','Dart':'Dart'}[name]
        count=8 if gun==1 else 1
        for j in range(count):
            distance=[2.41,1.82,3.37][gun]
            axis=(b-a).normalized()
            angle=radians(rng.uniform(0,4.60 if gun==1 else .6))
            axis=(Q(axis.orthogonal(),angle)@axis)
            axis=Q((b-a).normalized(),j*2.413)@axis
            pos=a+axis*distance
            pos+=(p-a-axis*(p-a).dot(axis))*max(0.,1.-distance/3.)
            tail=[.42,.18,.71][gun]
            off=(p-a-axis*(p-a).dot(axis))*max(0.,min(tail/3.,(3.+tail-distance)/3.))
            line([pos-axis*tail+off,pos],[(2.5,1.22,.26),(2.5,1.22,.26),(.9,2.1,2.5)][gun],[.0043,.00255,.0055][gun])
            fly=newpart(model,pos,col=effects);fly.scale=(min(1.,distance/4),)*3
            fly.rotation_mode='QUATERNION';fly.rotation_quaternion=axis.to_track_quat('Z','Y')@Q((0,0,1),1.9*distance)
        stamp(p,'Star',.11 if gun==1 else .059,(3.6,1.91,.61))
    if name=='Shatter':
        stamp(b+V((.20,-.21,.057)),'Star',.36,(3.4,1.82,.41))
        for j in range(5):
            pos=b+V((rng.uniform(-.55,.64),-.39,rng.uniform(-.13,.44)))
            line([pos,pos+V((.04,-.059,-.04))],(3.,1.,.1),.012)
    if name=='Nest':
        baby((-1.59,64.86,.27),True,117)
        baby((-2.95,64.26,.27),False,27)
    if name=='Siphon':
        baby((1.18,64.73,.27),False,-24,.8)
    if name in ('Cutter','Shock'):
        cut=name=='Cutter'
        y=3.91 if cut else 3.42;z=1.46 if cut else .23
        u=V((y,47.8,z));v=V((y,82.2,z))
        for j in range(8):
            gesture('Shear' if cut else 'Surf',(y+.12,49.95+4.3*j,z if cut else .01),
                     (1.09 if cut else 1.34,4.31,1.49 if cut else 1.01))
        phase=1.04+(5.85-y)*1.48/11.70
        for j in range(16 if cut else 8):
            if cut:
                q=Q(rig.Y,-radians(17.))@Q(rig.Z,-j-phase*(-21. if j%2 else 21.))
                rig.make('Shears',(y,48.875+2.15*j,z+.08),(1.87,1.87,1.48),q)
            else:
                beat=sin(phase*13.+2.4*j)
                rig.make('Foam',(y,49.95+4.3*j+.69*beat,.06+.04*beat),(3.67,1.37,1.18),Q(rig.Z,pi*.5))
        for j in range(6):
            q0=u.lerp(v,(j+rng.random())/6)
            stamp(q0,'Flame' if cut else 'Splash',.57 if cut else 1.17,(4.5,.23,.035) if cut else (.23,3.,6.4))
    if name in ('Cutter','Hull3','RageWide'):
        for ob in furnaces:
            vent=ob.matrix_world@V((0,0,4.2))
            stamp(vent,'Flame',2.39,(5.,.97,.062))
    if name=='Mine':
        mine=newpart('Mine',b,col=effects);mine.rotation_euler.z=2.1
        tint(mine,(.016,.86,1.),4.1)
        rig.make('Fin',b,1.05,Q(rig.Z,2.6))
        q0=V((-.28,62.53,.06))
        line([b,q0],(.14,1.73,3.9),.019);rim(q0,3.1,(.14,2.79,5.41))
    if name=='Wall':
        mid=V((.046,31.88,1.06));f=stamp(mid,'Field',3.24,(.071,1.82,4.5))
        f.scale.y=1.89/3.24
        for j in [-1,1]:
            line([mid+V((-1.62,0,.9*j)),mid+V((1.62,0,.9*j))],(.18,1.7,5.),.024)
    if name in ('Snare','HookEarly','HookOpen','Fairlead','HookDetail','HookCut','HookADS'):
        org=weak(2,(0,-1.01,-.09))
        u={'HookEarly':.07,'HookOpen':.82,'Fairlead':.38}.get(name,1.)
        if name=='HookCut':
            t=.90;k=4.*t*(1.-t)
            tip=rig.hand(org,a)
            end=org.lerp(tip,t)+rig.Z*.43*k
            for part in rig.pose(org,end,a,False,t,.2+.8*k,.86):rig.make(*part)
            gesture('Sparks',tip,(.34,.34,.5),org-tip)
        else:
            eye=V((-.13,19.17,1.65)) if name=='HookDetail' else a
            rig.tether(org,eye,False,u,name in ('Snare','HookDetail','HookADS'),.17+u*.42)
    if name=='BurnScars':
        rig.make('Gouge',b+V((.21,.095,.0037)),1.27,Q(rig.Z,.33))
        rig.make('Burn',b+V((-.17,.13,.0037)),1.74)
        for i in range(4):
            rig.make('Spall',b+V((-.204+i*.085,-.18+(i%3)*.043,.0037)),.91,Q(rig.Z,.91*i))
            rig.make('Case',b+V((.22-i*.053,-.126+.023*i,.0102)),1.,Q(rig.Z,i*1.72)@Q(rig.X,pi*.5))
    if name=='Rain':
        for x0 in [-1.61,.96]:
            pos=V((x0,15.32,.054))
            gesture('Slick',pos,2.72,spin=.2)
            gesture('AcidJet',pos,(2.57,2.57,2.9),spin=.55)
            stamp(pos+V((0,0,.21)),'Splash',1.78,(.56,1.32,.081))
            for j in range(6):
                stamp(pos+V((rng.uniform(-.86,.86),rng.uniform(-.48,.66),rng.uniform(.18,.96))),'Acid',.52,(1.02,3.3,.097),rng.random())

    if name=='Arc':
        end=weak(1,(0,-.715,.019));arc(p,end,1.18)
        arc(end,weak(2,(0,-.92,.188)),1.4)
        stamp(end,'Hex',1.35,(.23,2.11,6.25))
    if name in ('Furnace','Burn'):
        end=weak(8,(0,-.901,.188))
        with bpy.data.libraries.load(str(storm/'Plume.blend'),link=False) as (src,dst):
            dst.meshes=['SM_F_Flow']
        delta=end-p;length=delta.length
        width=min(1.64,.68+.1*length)
        for z,sz,tw,col in ((.37,.71*width,.17,(4.88,2.99,1.29)),):
            n=dst.meshes[0].copy()
            paint(n,'Plume',col)
            o=add('plume',effects,n);o.location=p;o.rotation_mode='QUATERNION'
            o.rotation_quaternion=delta.to_track_quat('Z','Y')@Q((0,0,1),tw)
            o.scale=(sz,sz,length*z);o.visible_shadow=False
        for i in range(15):
            t=rng.uniform(.18,1)
            s=p.lerp(end,t)+V((rng.uniform(-1,1)*.22,0,rng.uniform(-.13,.36)))*t
            line([s,s+delta*.021+V((.03,0,.043))],(5.,1.22,.05),.0035)
        for k in range(1,7):
            g=k/6
            size=min(1.45,.09+length*(.036+g*.085))
            stamp(p.lerp(end,g)+V((rng.uniform(-1,1)*.21*size,0,rng.uniform(-.04,.11))),'Flame',size,(3.66,2.42-g*1.68,.255),rng.uniform(-.5,.5))
        stamp(end,'Sear',.73,(4.63,.88,.14))
    if name in ('Spire','Lookout'):
        org=weak(5,(-.01,-.46,.09))
        end=a+V((1.01,.33,-.21))
        gesture('Lance',org,(1.12,1.12,(end-org).length),end-org)
        line([org,end],(3.1,.099,.033),.01)
        stamp(org,'Star',.32,(.14,1.4,4.8))
    if name=='P3':
        src=b+V((-.24,-.28,1.81))
        arc(src,b,1.04);stamp(src,'Flame',.93,(3.88,.36,.035))
        stamp(b+V((-.14,-.14,.05)),'Star',.62,(3.55,.68,.13))
    if name=='P1':arc(p,b,1.19)
    if name=='P2':stamp(b+V((-.25,-.04,0)),'Acid',1.1,(1.82,3,.04))
    for j,o in ward.items():
        if o.hide_render:continue
        for side in [-1,1]:rig.make('Post',o.location+o.rotation_quaternion@V((side*1.44,0,0)),1.,o.rotation_quaternion.copy())
        f=stamp(o.location,'Field',3.07,(.09,1.,1.9))
        f.scale.y=1.99/3.07
        f.rotation_quaternion=o.rotation_quaternion@Q((1,0,0),pi*.5)
    if name in ('Guard','High','CleanZoom','Spire'):
        org=weak(5,(-.01,-.46,.09))
        axis=(a-org).normalized()
        rig.make('Iris',org-axis*.04,1.06,axis.to_track_quat('Z','Y')@Q(rig.Z,1.2))
        line([org,a+V((-.62,.53,-.29))],(.11,.77,3.18),.009)
        stamp(org,'Star',.29,(.34,1.4,4.8))
    if name=='Release':
        p=V((2.8,37.9,1.31))
        printcut('Arc',p,2.31,114)
        stamp(p,'Burst',3.05,(.32,1.93,3.3))
        for j in (3,4,5):arc(p,drones[j].location,2.47)
    if name in ('Burst','Volt','Acid'):
        i={'Volt':0,'Burst':4,'Acid':2}[name]
        col=V(cols[i%3]);p=drums[i].location.copy()
        for j in range(6):
            u=Q((0,0,1),j*1.047)@V((1,0,0))
            o=newpart('Peel',p+u*rng.uniform(.85,1.69)+V((0,0,rng.uniform(.21,1.31))),paint=tuple(col),col=effects)
            o.rotation_euler=(rng.uniform(0,pi),rng.uniform(-1,1),rng.uniform(0,pi))
            end=p+u*rng.uniform(2.13,4.36)+V((0,0,.89 if j%2 else -.37))
            if name=='Volt':
                arc(p,end,2.37);stamp(end,'Hex',1.09,tuple(col*2.5))
            if name=='Burst':
                org=p+u*.91+V((0,0,rng.uniform(.3,1.89)))
                stamp(org,'Flame',2.32,(4.02,.89 if j%2 else .28,.035),rng.uniform(-.5,.5))
                stamp(org+V((0,.06,.57)),'Billow',2.04,(.95,.127,.036),rng.uniform(-1,1))
            if name=='Acid':
                org=p+u*1.47+V((0,0,rng.uniform(.51,1.81)))
                stamp(org,'Splash',1.7,tuple(col*2.1),rng.uniform(-pi,pi));stamp(p+u*.88,'Acid',1.19,tuple(col*1.3))
        printcut({'Volt':'Arc','Burst':'Fire','Acid':'Acid'}[name],(p.x,p.y,.085),2.34,114 if name!='Acid' else 176)
        for j in range(19):
            v=V(tuple(rng.uniform(-2.2,2.2) for q in range(3)));v.z=abs(v.z)+.2
            line([p+v,p+v*1.125],tuple(col*2.3),rng.uniform(.007,.025))
        data=bpy.data.lights.new('capacitor','POINT');data.energy=159;data.color=tuple(col)
        o=add('light',effects,data);o.location=p+V((0,0,.62))
def exposure(name):
    from mathutils.bvhtree import BVHTree
    from collections import Counter
    deps=bpy.context.evaluated_depsgraph_get()
    dep={}
    turn=stages[name]
    for ob in carrier.children_recursive:
        if ob.type!='MESH' or ob.hide_render:continue
        dep[ob]=(BVHTree.FromObject(ob,deps),ob.matrix_world.inverted())
    centre=V({'P1':(13.061,77.168,3.268),'P2':(16.997,73.134,2.934),'P3':(14.97,75.12,3.897)}[name])
    rack=S.objects['End_Rack_'+str(turn)]
    aim=rack.matrix_world@V((0.,-{1:2.707,2:2.567,3:2.317}[turn],-1.31))
    assert (centre-aim).length<.01,(centre,aim)
    right=rack.matrix_world.to_quaternion()@V((1,0,0))
    up=rack.matrix_world.to_quaternion()@V((0,0,1))
    front=rack.matrix_world.to_quaternion()@V((0,-1,0))
    samples=[]
    for x,y in [(4.23,66.94),(-3.32,53.85),(-1.74,58.72),(-3.24,63.62),(.2,63.92),(3.8,63.92),(3.68,57.66),(-1.26,69.62),(2.23,70.87)]:
        origin=V((x,y,1.65))
        offset=right
        block=[]
        for a in range(-2,3):
            for b in range(-2,3):
                to=aim+offset*(a*.155)+up*(b*.155)+front*.149
                hits=[]
                for ob,(tree,mat) in dep.items():
                    o=mat@origin;d=mat@(to+(to-origin).normalized()*.33)-o
                    hit=tree.ray_cast(o,d.normalized(),d.length)
                    if hit[0] is not None:
                        w=(ob.matrix_world@hit[0]-origin).length
                        hits.append((w,ob.name))
                block.append(min(hits)[1] if len(hits) else 'ok')
        samples.append(dict(eye=[x,y],centre=block[12],result=dict(Counter(block))))
    assert len(samples)==9 and all(r['result']=={'End_Rack_'+str(turn):25} for r in samples),samples
    return samples

def device(scene):
    # Isolated Blender configuration only. No persistent change to the artist's machine.
    cp=bpy.context.preferences.addons['cycles'].preferences
    cp.compute_device_type='OPTIX'
    cp.refresh_devices()
    use=[d for d in cp.devices if d.type=='OPTIX']
    if use:
        for d in cp.devices:d.use=(d.type=='OPTIX')
        scene.cycles.device='GPU'
        log('OptiX',use[0].name)
    else:
        scene.cycles.device='CPU'
        log('CPU')

def proofshot(name):
    w,h,count={'bench':(864,486,4),'pilot':(960,540,3),'draft':(1440,810,7),'proof':(3840,2160,36),'hero':(3840,2160,46)}[kind]
    S.render.engine='CYCLES';S.cycles.device='CPU'
    S.render.threads_mode='FIXED';S.render.threads=2

    S.render.resolution_x=w;S.render.resolution_y=h;S.render.resolution_percentage=100
    S.cycles.use_denoising=True;S.cycles.samples=count;S.cycles.max_bounces=3
    if kind in ('pilot','draft','proof','hero'):
        if not globals().get('prepared',False):
            device(S)
            globals()['prepared']=S.cycles.device
        S.cycles.device=globals()['prepared']
        S.render.use_persistent_data=True
        S.render.threads=5
        S.cycles.use_adaptive_sampling=True
        S.cycles.adaptive_threshold=.014
        S.cycles.adaptive_min_samples=min(10,count)
        S.cycles.max_bounces=4
    S.render.use_freestyle=kind not in ('pilot','bench')
    S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGB'
    layer=S.view_layers[0]
    for linegroup in layer.freestyle_settings.linesets:
        linegroup.select_by_collection=True
        linegroup.collection=effects
        linegroup.collection_negation='EXCLUSIVE'
    ls=layer.freestyle_settings.linesets[0].linestyle
    ls.thickness=w*.00091
    if not len(ls.alpha_modifiers):
        # Attenuate contours for distant port buildings.
        fade=ls.alpha_modifiers.new('Distance haze','DISTANCE_FROM_CAMERA')
        fade.range_min=7.3;fade.range_max=49.;fade.invert=True
    output=proof/(kind+'_'+name+'.png')
    if output.is_file():
        import shutil
        first=proof/'A'/output.name
        first.parent.mkdir(exist_ok=True)
        if not first.exists():shutil.copy2(output,first)
    for im in bpy.data.images:
        if im.name.startswith('T_') and im.filepath and not im.packed_file and not Path(bpy.path.abspath(im.filepath)).is_file():
            name0=bpy.path.basename(im.filepath)
            found=next((art/d/name0 for d in ('Print','Fireline','Storm','Surge','Rescue','Breakers','Aftermath','Rigging') if (art/d/name0).is_file()),None)
            if found:im.filepath=str(found)
    unresolved=[im.name for im in bpy.data.images if im.name.startswith('T_') and im.source=='FILE' and not im.packed_file and not Path(bpy.path.abspath(im.filepath)).is_file()]
    assert not unresolved,unresolved[:6]
    S.render.filepath=str(output)
    bpy.ops.render.render(write_still=True)
    log(kind,name,w,h)
if kind=='layout':
    pass
elif kind=='contact':
    from mathutils.bvhtree import BVHTree
    import numpy as np
    out=proof
    def sample(code):
        units={body:'T_Leviathan',crown:'T_Carapace',cuff:'S_Cuff'}
        for items,key in [(claws,'T_Crusher'),(flanks,'S_Carapace'),(dishes,'S_Dish'),(furnaces,'S_Furnace')]:
            for ob in items:units[ob]=key
        for k in (1,2,3):units[S.objects['End_Rack_'+str(k)]]='F_Rack_'+str(k)
        for side in ('L','R'):units[S.objects['End_Eye_'+side]]='F_Eye_'+side
        root=stages[code]
        rack=S.objects['End_Rack_'+str(root)]
        at=rack.matrix_world@V((0.,-{1:2.707,2:2.567,3:2.317}[root],-1.31))
        locs=[(4.23,66.94),(-3.32,53.85),(-1.74,58.72),(-3.24,63.62),(.2,63.92),(3.8,63.92),(3.68,57.66),(-1.26,69.62),(2.23,70.87)]
        for n,age in enumerate([0.,1.22,2.75]):
            articulate(code,age);bpy.context.view_layer.update()
            verts=[];faces=[];parts=[];owners=[]
            for ob,key in units.items():
                if ob.hide_render:continue
                mat=ob.matrix_world
                begin=len(verts)
                verts.extend([mat@v.co for v in ob.data.vertices])
                b=len(faces)
                faces.extend([tuple(begin+i for i in f.vertices) for f in ob.data.loop_triangles])
                owners.extend([len(parts)]*(len(faces)-b))
                swap=M.Diagonal((100,-100,100,1)) if key.startswith(('F_Rack_','F_Eye_')) else M(((0,100,0,0),(100,0,0,0),(0,0,100,0),(0,0,0,1)))
                pts=np.array([(swap@v.co)[:] for v in ob.data.vertices])
                box=np.load(out/(key+'-fit.npy'))[0]
                assert np.max(np.abs(np.stack([pts.min(0),pts.max(0)])-box))<1.2,(ob.name,key,[pts.min(0),pts.max(0)],box)
                parts.append([key,ob.name,[list(q) for q in (swap@mat.inverted())]])
            tri=BVHTree.FromPolygons(verts,faces,all_triangles=True)
            for idx,(x,y) in enumerate(locs):
                orig=V((x,y,1.65))
                aim=(at-orig).normalized()
                d=(V((17.44,77.08,2.53))-orig).normalized()
                right=d.cross(V((0,0,1))).normalized();up=right.cross(d).normalized()
                w,h=161,99
                spacing=22.75/(w*(V((17.44,77.08,2.53))-orig).length)
                def issue(axis):
                    ray=axis.normalized();p,nrm,i,z=tri.ray_cast(orig,ray)
                    return [*ray,owners[i] if i!=None else -1,z if i!=None else 135.]
                jets=[issue(aim)]
                for j in range(h):
                    v=d+up*(((h-1)/2-j)*spacing)
                    jets.extend(issue(v+right*((k-(w-1)/2)*spacing)) for k in range(w))
                path=out/(code+'-'+str(n)+'-'+str(idx))
                np.array(jets,dtype='float32').tofile(path.with_suffix('.bin'))
                path.with_suffix('.json').write_text(json.dumps(dict(parts=parts,orig=list(orig),w=w,h=h)))
            log('RAY',code,n,len(faces))
    for code in ['P1','P2','P3']:
        setup(code);sample(code)
    
    import struct
    s=proof
    keys=list(json.loads((s/'alloc.json').read_text()))
    with (s/'rays.raw').open('wb') as file:
     for f in sorted(s.glob('P*.bin')):
        view=json.loads(f.with_suffix('.json').read_text()); parts=view['parts']
        file.write(struct.pack('<ii3d',int(f.name[1]),len(parts),*view['orig']))
        for k,name,m in parts:file.write(struct.pack('<i12d',keys.index(k),*sum(m[:3],[])))
        file.write(f.read_bytes())
    print('Rays',len(list(s.glob('P*.bin'))))
elif kind=='check':
    poses=[]
    for name in ('P1','P2','P3'):
        setup(name)
        for pose in ([('Rest',0,0),('Swing',.25,.32),('Raised',1.08,1),('Drive',.4,.63)] if name=='P1' else [('Rest',0,0),('Recoil',2.153,0)]):
            upOverride=pose[2];articulate(name,pose[1])
            bpy.context.view_layer.update()
            poses.append((name+pose[0],exposure(name)))
    upOverride=0
    from mathutils.bvhtree import BVHTree
    def joint(a,b,base):
        if not isinstance(a,list):a=[a]
        if not isinstance(b,list):b=[b]
        origin=base.matrix_world.inverted()
        def triangles(parts):
            v=[];f=[]
            for o in parts:
                mat=origin@o.matrix_world
                start=len(v)
                v.extend([mat@pt.co for pt in o.data.vertices])
                f.extend([tuple(start+j for j in p.vertices) for p in o.data.polygons])
            return v,BVHTree.FromPolygons(v,f)
        p,t=triangles(a);q,u=triangles(b)
        if len(t.overlap(u))>0:return 0
        def gap(p,u):return min(((v-u.find_nearest(v)[0]).length for v in p))
        return round(min(gap(p,u),gap(q,t))*100,2)
    rows={}
    for s in ['P1','P2','P3']:
        setup(s)
        hull=[body,crown]
        for el in stays:
            if not el.hide_render:rows[s+' '+el.name]=joint(el,hull,carrier)
        for o in [*dishes,*furnaces,*claws,*flanks,*[c for c in carrier.children_recursive if c.name.startswith(('End_Rack_','End_Eye'))]]:
            if o.hide_render:continue
            rows[s+' '+o.name]=joint(o,hull+([stays[dishes.index(o)]]if o in dishes else []),carrier)
        rows[s+' '+cuff.name]=joint(cuff,claws[0],carrier)
    for i in [0,1,2,3,5,6]:
        drone=drones[i]
        hull=next(c for c in drone.children if c.name.endswith('Control'))
        for item in drone.children:
            if item!=hull:
                rows[str(i)+' '+item.name]=joint(item,[hull]+links.get(item,[]),drone)
                for el in links.get(item,[]):rows[str(i)+' '+el.name]=joint(el,hull,drone)
    for i,(m,gun) in enumerate(zip(mounts,arms)):
        rows['gun '+m.name]=joint(m,gun,gun)

    log('joints',len(rows))
    assert not any(rows.values()),[(k,v) for k,v in rows.items() if v]
    (proof/'FitAndSight.json').write_text(json.dumps(dict(spacing_cm=rows,aim=dict(poses)),indent=1))
    log('verified',len(rows),'joints,',len(poses)*225,'sight lines')
else:
    for i,p in enumerate(shots):
        bpy.context.window.scene=S
        state('rendering',p,i);setup(p)
        proofshot(p)
if kind not in ('contact','check','layout'):state('done',shots[-1],len(shots))
