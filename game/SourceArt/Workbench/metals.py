"""Seven first-person kits. Shared trim, optical axes and baked cavity."""
import sys,bpy,json,math
from pathlib import Path
from mathutils import Vector
t=Path(__file__).resolve().parent
d=t.parent/'Surge'
def log(*a):print('STORM',*a,flush=True)
keys=['Carbine','Scatter','Marksman','Tesla','Kiln']
parts=['Frame','Hand','Mag']
acc=[(.105,.66,1),(.44,1,.08),(1,.682,.34),(.105,.66,1),(1,.125,.012),(1,.68,.34),(1,.125,.012)]
def make(name,key,family='Rig'):
    m=bpy.data.materials.new(name);m.use_nodes=True
    n=m.node_tree.nodes;link=m.node_tree.links.new
    bs=n.get('Principled BSDF');bs.location=(802,266);n['Material Output'].location=(1151,182)
    def node(ty,x,y,label):
        z=n.new('ShaderNode'+ty);z.location=(x,y);z.name=label;z.label=label;return z
    def tex(suffix,y):
        z=node('TexImage',-1163,y,suffix)
        z.image=bpy.data.images.load(str((d.parent/'Breakers'/('T_B_'+family+'_'+suffix+'.png')) if family in ('Pistol','Rocket') else (d/('T_S_'+family+'_'+suffix+'.png'))),check_existing=True)
        z.image.colorspace_settings.name='sRGB' if suffix=='BC' else 'Non-Color'
        z.image.alpha_mode='CHANNEL_PACKED';z.extension='EXTEND'
        return z
    bc=tex('BC',635);orm=tex('ORM',-51);nm=tex('NRM',-513)
    pbr=node('SeparateColor',-772,-72,'Surface');link(orm.outputs[0],pbr.inputs[0])
    for i,param in [(1,'Roughness'),(2,'Metallic')]:link(pbr.outputs[i],bs.inputs[param])
    sep=node('SeparateColor',-767,-496,'DirectX')
    flip=node('Math',-535,-509,'Flip Y');flip.operation='SUBTRACT';flip.inputs[0].default_value=1
    pack=node('CombineColor',-288,-492,'XYZ')
    normal=node('NormalMap',-72,-472,'Tangent');normal.inputs[0].default_value=.8
    link(nm.outputs[0],sep.inputs[0]);link(sep.outputs[1],flip.inputs[1])
    for k in range(3):link(sep.outputs[k] if k!=1 else flip.outputs[0],pack.inputs[k])
    link(pack.outputs[0],normal.inputs['Color']);link(normal.outputs[0],bs.inputs['Normal'])
    vertex=node('VertexColor',-1172,239,'Wear');vertex.layer_name='Wear'
    r=node('SeparateColor',-787,248,'Contact, Edge, Cold enamel');link(vertex.outputs[0],r.inputs[0])
    shade=node('Math',-460,352,'Baked contact');shade.operation='MULTIPLY_ADD';shade.inputs[1].default_value=.64;shade.inputs[2].default_value=.36
    link(r.outputs[0],shade.inputs[0])
    cold=node('MixRGB',-464,677,'Cold blue');cold.blend_type='MULTIPLY'
    link(bc.outputs[0],cold.inputs[1]);link(r.outputs[2],cold.inputs[0]);cold.inputs[2].default_value=(.71,.583,1.91,1)
    lit=node('MixRGB',-172,567,'Finish');lit.blend_type='MULTIPLY';lit.inputs[0].default_value=1
    link(cold.outputs[0],lit.inputs[1]);link(shade.outputs[0],lit.inputs[2])
    amt=node('Math',-161,232,'Edge polishing');amt.operation='MULTIPLY';amt.inputs[1].default_value=.123
    link(r.outputs[1],amt.inputs[0])
    edge=node('MixRGB',124,492,'Edge');edge.inputs[2].default_value=(.91,.72,.51,1)
    link(amt.outputs[0],edge.inputs[0]);link(lit.outputs[0],edge.inputs[1]);link(edge.outputs[0],bs.inputs['Base Color'])
    # The neutral surface receives a restrained fill equivalent to real-time emissive.
    fill=node('MixRGB',355,214,'Sky fill');fill.blend_type='MULTIPLY';fill.inputs[0].default_value=1
    link(edge.outputs[0],fill.inputs[1]);fill.inputs[2].default_value=(.32,.34,.39,1)
    glow=node('MixRGB',549,-152,'Accent');glow.blend_type='ADD'
    link(orm.outputs[1],glow.inputs[0]);link(fill.outputs[0],glow.inputs[1])
    glow.inputs[2].default_value=tuple(v*(2.71 if key>2 else 2.28) for v in acc[key])+(1,)
    link(glow.outputs[0],bs.inputs['Emission Color']);bs.inputs['Emission Strength'].default_value=1
    n.active=bc
    return m
keys+=['Pistol','Rocket']
sights=['AimK7','Aim12','AimM42','AimT9','AimF6','AimP8','AimR4']
def install(scene,arms,mags,hands):
    data={};lenses=[]
    for file in [d/'Tools.blend']+[d.parent/'Breakers'/(k+'.blend') for k in ('Iron','Pistol','Rocket')]:
        with bpy.data.libraries.load(str(file),link=False) as (src,dst):
            dst.meshes=[k for k in src.meshes if k.startswith(('SM_S_','SM_B_')) and not(file.stem=='Tools' and k.endswith('_Frame'))]
        data.update({m.name:m for m in dst.meshes})
    for i,key in enumerate(keys):
        for o,slot in zip((arms[i],hands[i],mags[i]),parts):
            o.data=data[('SM_S_' if i<5 else 'SM_B_')+key+'_'+slot]
            if i>=5 and slot=='Frame':
                o.data.materials.clear();o.data.materials.append(make('B / '+key,i,key))
        m=data['SM_B_'+sights[i]]
        o=bpy.data.objects.new('Sight  /  '+sights[i],m)
        arms[i].users_collection[0].objects.link(o)
        o.parent=arms[i];o.visible_shadow=False
    for im in bpy.data.images:
        if im.filepath and im.source=='FILE':
            p=d/bpy.path.basename(im.filepath)
            if p.is_file():im.filepath=str(p)
    return lenses
