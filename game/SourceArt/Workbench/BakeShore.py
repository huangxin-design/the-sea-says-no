"""Blender background art bake. Run PressInk.py first, then pass this script the Shore directory after --."""
from pathlib import Path
shared=Path(__file__).with_name('BakeRigging.py').read_text(encoding='utf8')
# Share the existing bevel, colour, triangulation, twelve-ray contact bake and FBX export path.
common=shared[:shared.index('# Wire, fairlead, spear')].replace("code='SM_H_'+key","code='SM_E_'+key")
exec(compile(common,'BakeRigging.py','exec'))
X=V((1,0,0));Y=V((0,1,0))
turq='29978d';fin='0b4349';white='fceac0';mint=rgb('86f9cd',1);orange=rgb('f48d26',.48)
iron=rgb('382d30',.73);bronze=rgb('934b2d',.64);ink='18151d'
# A salvaged battery with two pressed steel terminals, polarity and copper spot-welds.
for r,a,b,col in ((6.9,-15,14,ink),(7.05,-13.8,-9,cold),(7,-8.8,5.2,turq),(7.12,5.4,14,yellow),
    (7.34,-14.2,-11.7,mint),(7.38,5.9,8.4,mint),(7.45,13.5,15,gun),(5.9,15,15.5,bone),
    (3.6,15.4,17.3,steel),(6.32,-15.8,-14.9,gun),(5.36,-16.1,-15.8,rubber)):
    tube(X*a,X*b,r,r,col,10)
for side in (-1,1):
    block((-2,side*6.99,0),(11,.48,2.22),mint)
    block((-2,side*7.08,0),(2.55,.49,9.17),mint)
    block((10.7,side*6.96,0),(3.25,.74,1.49),ink)
block((-2,0,6.91),(8.5,2,.58),mint)
block((-2,0,6.98),(2,7.7,.6),mint)
cord([(-14,0,-5),(-18,-1,-9),(-13,-3,-13),(-7,-3,-12)],.72,iron,5)
tube((-8,-3,-12),(-3,-2.8,-10),.66,.27,orange,5)
finish('DryCell',True,origin='rotating magnet pickup')
# One silver-blue mackerel. Nose is Blender +Y = UE +X. Closed, angular flank with lateral line.
sil='d2cfac';sea='297c80';navy='102c3d'
spans=[(-31,1.6,3.6,-.1),(-18,4.2,7,0),(-5,8,10.5,.2),(12,7.9,10.1,0),(23,6.2,7.7,0),(32,4.4,4,0),(38,.75,1,-.4)]
rings=[]
for y,w,h,z in spans:
    rings.append([V((w*cos(j*tau/10),y,z+h*sin(j*tau/10))) for j in range(10)])
for k,(r,t0) in enumerate(zip(rings,rings[1:])):
    for j in range(10):
        l=(j+1)%10;z=sin((j+.5)*tau/10)
        c=navy if z>.69 else sea if z>.14 else sil if z>-.35 else white if z>-.84 else 'b48e60'
        polygon([r[j],t0[j],t0[l],r[l]],shade(c,.94+.18*U(-1,1)))
polygon(rings[0],iron);polygon(rings[-1][::-1],sil)
for side in (-1,1):
    for y,r in [(-15,4.65),(-11,5.93),(-7,7.25),(-1,8.05),(4,8.05),(9,8.05),(14,7.65)]:
        polygon([(r*side,y,1.1),(r*side,y+1.25,1.4),((r-1.25)*side,y+4.6,5.3),((r-1.7)*side,y+3.8,6.43)],fin)
    tube((5.15*side,24,1.5),(6.74*side,24,1.5),2.63,2.3,yellow,9)
    tube((6.7*side,24,1.5),(6.88*side,24,1.5),1.89,1.54,ink,8)
    tube((6.86*side,24.68,2.22),(7.03*side,24.68,2.22),.61,.56,white,5)
    polygon([(side*7.62,12,1),(side*15,-2,-7),(side*10.9,8,-5)],'214d4e')
    polygon([(side*6.75,17,1.5),(side*7.48,16,-3),(side*6.7,19,-4)],navy)
    polygon([(side*.6,-26,0),(0,-46,14*side),(0,-41,.96*side),(side*.5,-29,-2.4*side)],'276168')
    polygon([(side*.35,-37,6.6*side),(0,-46,14*side),(.19,-43,6.1*side)],'e39248')
polygon([(0,-13,6.4),(0,-8,18),(0,5,9)],navy)
polygon([(0,-8,18),(0,0,13),(0,5,9)],'26868b')
polygon([(0,-18,-6),(0,-21,-10),(0,-7,-8)],'cca059')
finish('Mackerel',True,origin='release from the three coastal pens')
# Quay flange, standpipe, two bolted elbows and an amber inspection wheel. Outlet seat = (300,-72,117).
pipe=[(-10,0,0),(65,0,0),(98,0,20),(108,0,51),(108,0,145),(130,-7,183),
      (170,-22,194),(248,-50,194),(285,-66,175),(300,-72,151),(300,-72,117)]
for i,(a,b) in enumerate(zip(pipe,pipe[1:])):
    v=N(V(b)-V(a))
    tube(V(a)-v*2,V(b)+1.8*v,28,28,bronze if i%3 else '9e5931',13)
    if i in (0,3,6,9):
        pos=(V(a)+V(b))*.5
        tube(pos-9*v,pos+9*v,31,31,iron,14)
        tube(pos-6.5*v,pos+6.5*v,32,32,yellow,14)
        for j in (-1,1):
            tube(pos+v*(j*5-1),pos+v*(j*5+1),32.6,32.6,iron,14)
    else:pluck(b,(31,31,31),iron,bronze,'ad6946',2)
tube((-8,0,0),(18,0,0),51,51,iron,16)
tube((0,0,0),(17,0,0),54,54,steel,16)
for j in range(10):
    pos=V((18,43*cos(tau*j/10),43*sin(tau*j/10)))
    tube(pos,pos+X*6,5,4.6,gun,6)
tube((300,-72,135),(300,-72,115),33,35,iron,16)
hoop((300,-72,112),35,25,9,edge,16)
tube((300,-72,116),(300,-72,114),25,25,ink,13)
tube((300,-72,124),(300,-72,130),33.65,34,bronze,14)
block((108,-31,84),(34,27,57),iron,bevel=3)
tube((108,-42,85),(108,-66,85),8,8,steel,8)
for j in range(12):
    a=tau*j/12;b=tau*(j+1)/12;c=V((108,-64,85))
    p0=c+V((30*cos(a),0,30*sin(a)));p1=c+V((30*cos(b),0,30*sin(b)))
    tube(p0,p1,4,4,'db4420',6)
    if j%3==0:tube(c,p0,3,3,red,5)
for i in range(4):
    block((156+24*i,-49-8.7*i,199),(5,5,24),yellow,(0,29,-19))
finish('Outfall',True,origin='flange at east retaining wall, no player collision')
# A stream of industrial wash and free-falling spatters. The base stays in the sea until shutoff.
tube((0,0,0),(0,0,-262),23,14,'2e2724',11)
for j in range(12):
    axis=radial(j*tau/12)
    r0=22*axis;r1=axis*U(16,23)-Z*U(101,155);r2=axis*U(11,22)-Z*255
    c=[ink,'666337','b8902a','373028','403227','545333','385552','76632c'][j%8]
    tube(r0,r1,U(2,6),U(3,6),c,5)
    tube(r1,r2,U(2,6),U(2,6),c,5)
    z=U(96,225)
    pluck(axis*U(27,51)-Z*z,(U(2,4),3,8),ink,c,'947c39')
finish('Runoff',True,origin='below outlet, retracting flow')
# Joined floating fish traps: fixed upstands, struts, hand rope and a separate sliding gate.
for side in (-1,1):
    for k in (-1,1):
        block((side*64,k*64,10),(15,15,66),iron,bevel=2)
        block((side*64,k*64,42),(16,16,9),orange)
        block((side*64,k*64,49),(14,14,5),white)
    tube((-64,64*side,39),(64,64*side,39),5,5,bronze,8)
    tube((64*side,-64,39),(64*side,64,39),5,5,bronze,8)
    tube((-66,64*side,18),(66,64*side,18),5,5,iron,7)
    block((side*63,0,3),(17,105,22),yellow,bevel=4)
    for k in range(-2,3):
        block((k*23,side*64,14),(3.1,4,46),iron)
        block((side*64,k*23,14),(4,3,46),iron)
    for k in (-1,1):
        block((side*64,34*k,8),(19,9,26),rubber)
finish('Net',True,origin='salvage pen, rim 51 cm above water')
for side in (-1,1):
    block((0,side*54,47),(118,7,6),turq)
for k in range(-3,4):
    block((k*17,0,48),(5.8,111,4.4),iron if k%2 else steel)
block((-2,0,51),(33,50,5),turq)
for j in (-1,1):block((-2,0,54),(6 if j>0 else 22,22 if j>0 else 6,2),mint)
finish('Hatch',True,origin='retracts 131 cm away from the mouth')
# Paint is supported by actual clipped panels. Map from UE centimetres to right-handed Blender metres.
writ=bpy.data.materials.new('M_E_Print');writ.use_nodes=True
nt=writ.node_tree;tex=nt.nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(dest/'T_E_Writ.png'));tex.image.filepath='//T_E_Writ.png'
s=nt.nodes.get('Principled BSDF')
nt.links.new(tex.outputs['Color'],s.inputs['Base Color'])
nt.links.new(tex.outputs['Alpha'],s.inputs['Alpha'])
nt.links.new(tex.outputs['Color'],s.inputs['Emission Color'])
s.inputs['Emission Strength'].default_value=.13;s.inputs['Roughness'].default_value=.84
for name,rows in json.loads((dest/'Press.json').read_text()).items():
    code='SM_E_'+name;v=[];tr=[];uvs=[]
    for row in rows:
        p0=[(y*.01,x*.01,z*.01) for x,y,z in row['xyz']]
        n=(V(p0[1])-V(p0[0])).cross(V(p0[2])-V(p0[0]))
        axis=0 if row.get('tag') in ['Rampart','Pier'] else 1
        ids=[0,2,1] if n[axis]>0 else [0,1,2]
        tr.append(tuple(len(v)+k for k in ids));v+=p0
        uvs.extend([(row['uv'][j][0]/4096,1-row['uv'][j][1]/2048) for j in ids])
    m=bpy.data.meshes.new(code);m.from_pydata(v,[],tr);m.update()
    uv=m.uv_layers.new(name='Stencil')
    for k,pt in enumerate(uvs):uv.data[k].uv=pt
    m.materials.append(writ)
    obj=bpy.data.objects.new(code,m);bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
    assert 'FINISHED' in bpy.ops.export_scene.fbx(filepath=str(dest/(code+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',bake_space_transform=False,
        axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,
        colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    inventory[code]=dict(tris=len(tr),min_m=np.min(v,0).tolist(),max_m=np.max(v,0).tolist(),paint=writ.name,rays=0,fragment='in-situ spray')
# Reuse Rigging material maps in both renderers. No embedded textures or fonts.
coat=shared[shared.index('for src,mode in'):shared.index('bpy.ops.outliner.orphans_purge')]
coat=coat.replace("dest/(src+'.png')","art/'Rigging'/(src+'.png')").replace("tex.filepath='//'+src","tex.filepath='//../Rigging/'+src")
exec(compile(coat,'shared materials','exec'))
bpy.ops.outliner.orphans_purge(do_recursive=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Shore.blend'),compress=True,relative_remap=False)
(dest/'Baked.json').write_text(json.dumps(inventory,indent=2))
print('STORM shore',len(inventory),'models',sum(a['tris'] for a in inventory.values()),'triangles',sum(a['rays'] for a in inventory.values()),'baked occlusion rays')