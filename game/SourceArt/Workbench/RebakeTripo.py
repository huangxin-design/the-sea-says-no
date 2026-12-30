"""Replay the fitted FBX geometry and vertex bake, without modifying the game project."""
from pathlib import Path
import sys, math, struct, json
import bpy, bmesh, numpy as np
from mathutils import Matrix as M
from mathutils.bvhtree import BVHTree

here=Path(__file__).resolve().parent
art=here.parent
raw=art/'Tripo'/'tripo-out'
params=json.loads((here/'Fit.json').read_text(encoding='utf-8'))
records=json.loads((art/'Surge'/'TripoBake.json').read_text(encoding='utf-8'))['parts']
records['SM_T_Medic']=json.loads((art/'Rescue/MedicBake.json').read_text())
guns=('Pistol','Rocket')
for k in guns:records['SM_B_'+k+'_Frame']=json.loads((art/'Breakers'/(k+'Bake.json')).read_text())
S=Path.cwd()/'BakeReview'
S.mkdir(exist_ok=True)
def ingest(k):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    b=next(raw.glob('dock07-'+k.lower()+'-*/model.glb'))
    with b.open('rb') as f:
        assert f.read(4)==b'glTF'
        f.seek(12);n,typ=struct.unpack('<II',f.read(8));assert n<800000
        g=json.loads(f.read(n));assert len(g['materials'])==1 and len(g['meshes'])==1
        for block in g['images']+g['buffers']:assert 'uri' not in block
    bpy.ops.import_scene.gltf(filepath=str(b),merge_vertices=True,import_shading='NORMALS')
    objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
    assert len(objs)==1
    o=objs[0];bpy.context.view_layer.objects.active=o;o.select_set(True)
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    return o,b
def export(o,basis=True):
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
    v=bpy.ops.export_scene.fbx(filepath=str(S/(o.name+'.fbx')),check_existing=False,use_selection=True,
        object_types={'MESH'},global_scale=1.,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        bake_space_transform=False,axis_forward='-Y',axis_up='Z',use_triangles=True,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=basis,colors_type='LINEAR',path_mode='STRIP',embed_textures=False,bake_anim=False,add_leaf_bones=False)
    assert 'FINISHED' in v

def log(*a): print('STORM',*a,flush=True)
def read(prop,name,n=3):
    a=np.zeros((len(prop),n),'f')
    prop.foreach_get(name,a.ravel())
    return a
def harden(m):
    keep=[]
    uv=read(m.uv_layers.active.data,'uv',2)
    for attempt in range(5):
        m.calc_tangents()
        axes=[read(m.loops,k) for k in ('tangent','bitangent','normal')]
        m.free_tangents()
        lengths=np.linalg.norm(axes,axis=-1)
        unit=np.min(lengths,axis=0)
        bad=np.unique(np.where((~np.isfinite(unit))|(unit<.985))[0]//3)
        if not len(bad):break
        final=axes[2].copy()
        for i in bad:
            p=m.polygons[int(i)]
            final[p.loop_start:p.loop_start+3,:]=tuple(p.normal)
            p.use_smooth=False
            if attempt>=1:
                # Mikk weights by corner angle. Float32 can round cos(angle) to 1 in near-collinear slivers.
                pts=[m.vertices[j] for j in p.vertices]
                j=max(range(3),key=lambda i:(pts[i-2].co-pts[i-1].co).length)
                a,b,x=pts[j-2].co,pts[j-1].co,pts[j].co
                axis=(b-a).normalized()
                delta=x-a-(x-a).dot(axis)*axis
                pad=(b-a).length*.0012*(attempt**1.3)
                if delta.length<pad:pts[j].co=x+delta.normalized()*(pad-delta.length)
            keep.append(int(i))
        if m.has_custom_normals:
            m.normals_split_custom_set(final)
        m.update()
    assert not len(bad),(m.name,bad,axes[0][3*bad[0]:3*bad[0]+3],axes[2][3*bad[0]:3*bad[0]+3])
    def collapse(dtype):
        q=uv.astype(dtype).astype('float32').reshape(-1,3,2)
        u=q[:,1]-q[:,0];v=q[:,2]-q[:,0]
        return int((np.abs(u[:,0]*v[:,1]-u[:,1]*v[:,0])<1e-14).sum())
    assert collapse('f')==0
    return dict(hardened=sorted(set(keep)),uv16=collapse('float16'),uv32=0,min_axis=float(unit.min()),corners=len(m.loops))
def corners(m):
    uv=np.zeros((len(m.loops),2),'f')
    m.uv_layers.active.data.foreach_get('uv',uv.ravel())
    return uv
def points(m):
    a=np.zeros((len(m.vertices),3),'f')
    m.vertices.foreach_get('co',a.ravel())
    return a
def boundary(m):
    idx=np.zeros(len(m.loops),'i');m.loops.foreach_get('vertex_index',idx)
    uv=corners(m)
    b=np.empty((len(m.vertices),2),'f');b[idx]=uv
    return list(map(int,np.unique(idx[np.linalg.norm(b[idx]-uv,axis=1)>.00001])))
def bake(k):
    N=48 if k in (*guns,'Medic') else 20
    rays=[]
    for i in range(N):
        a=i*math.pi*(3-math.sqrt(5))
        r=math.sqrt((i+.5)/N)
        rays.append((r*math.cos(a),r*math.sin(a),math.sqrt(1-r*r)))
    yaw,dims,mid,target=params['specs'][k]
    group,cell=next((g,z.index(k)) for g,z in params['groups'].items() if k in z)
    o,glb=ingest(k)
    m=o.data
    m.transform(M.Rotation(math.radians(yaw),4,'Z'))
    pos=points(m);origin=(pos.max(axis=0)+pos.min(axis=0))*.5;radius=max(dims)
    coords=((pos-origin)*np.array(dims)/np.ptp(pos,axis=0)+np.array(mid)).astype('f')
    m.vertices.foreach_set('co',coords.ravel());m.update()
    hi=len(m.polygons)
    orig=[v.co.copy() for v in m.vertices]
    tree=BVHTree.FromPolygons(orig,[tuple(f.vertices) for f in m.polygons],all_triangles=True)
    seams=boundary(m)
    group0=o.vertex_groups.new(name='KeepBorders')
    group0.add(seams,1.,'REPLACE')
    mod=o.modifiers.new('Game resolution','DECIMATE')
    mod.ratio=min(1.,target/hi);mod.use_collapse_triangulate=True
    mod.vertex_group=group0.name;mod.invert_vertex_group=True;mod.vertex_group_factor=8.
    bpy.ops.object.modifier_apply(modifier=mod.name)
    o.vertex_groups.clear()
    if m.has_custom_normals:bpy.ops.mesh.customdata_custom_splitnormals_clear()
    mesh=bmesh.new();mesh.from_mesh(m)
    for f in mesh.faces:f.smooth=True
    for e in mesh.edges:e.smooth=e.is_manifold and e.calc_face_angle(3.14)<1.28
    mesh.to_mesh(m);mesh.free();m.update()
    uv=corners(m)
    low=len(m.polygons)
    assert all(len(f.vertices)==3 for f in m.polygons)
    assert uv.min()>-.08 and uv.max()<1.08,(k,'uv',uv.min(),uv.max())
    uv=np.clip(uv,0,1)
    # 8 pixels of edge extension per cell keep neighboring assets out of medium mips.
    if k not in (*guns,'Medic'):
        uv=(uv*(2032/4096)+np.array([(cell%2*2048+8)/4096,((1-cell//2)*2048+8)/4096])).astype('f')
    m.uv_layers.active.data.foreach_set('uv',uv.ravel())
    m.uv_layers.active.name='UVMap'
    values=np.zeros((len(m.vertices),4),'f')
    dist=[]
    for i,v in enumerate(m.vertices):
        p,n,face,h=tree.find_nearest(v.co);dist.append(h)
        if v.normal.dot(n)>.42:n=(n*.55+v.normal*.45).normalized()
        a=n.orthogonal().normalized();b=n.cross(a)
        shade=0.;s=p+n*(.00053*radius)
        for x,y,z in rays:
            d=tree.ray_cast(s,a*x+b*y+n*z,radius*.079)[3]
            if d!=None:shade+=(1-d/(radius*.079))**1.3
        ao=max(.13,1-1.14*shade/len(rays))
        values[i]=(ao,0.,0.,1.)
    idx=np.zeros(len(m.loops),'i');m.loops.foreach_get('vertex_index',idx)
    color=values[idx]
    # Exposed ridges catch warm edge highlights, enclosed recesses stay dark.
    for p in m.polygons:
        n=p.normal
        for li in p.loop_indices:
            v=m.vertices[idx[li]]
            color[li,1]=max(0.,min(.84,(1-n.dot(v.normal))*2.3))*max(0.,color[li,0]-.36)
    layer=m.color_attributes.new(name='Wear',type='FLOAT_COLOR',domain='CORNER')
    layer.data.foreach_set('color',color.ravel());m.color_attributes.active_color=layer
    m.materials.clear();m.materials.append(bpy.data.materials.new(('M_B_' if k in guns else 'M_S_')+group))
    o.name=m.name='SM_B_'+k+'_Frame' if k in guns else 'SM_T_'+k
    m.update();m.calc_loop_triangles()
    assert m.validate(verbose=True,clean_customdata=False)==False
    # Match the original Blender FBX round trip before the final MikkTSpace pass.
    if k not in (*guns,'Medic'):export(o,False)
    a=points(m)
    info=dict(name=o.name,group=group,cell=cell,source=glb.parent.name,original=hi,reduced=low,
        triangles_saved_pct=round((1-low/hi)*100,2),rays=len(m.vertices)*len(rays),radius=round(radius*.079,5),
        boundary_before=len(seams),boundary_after=len(boundary(m)),uv_min=uv.min(axis=0).tolist(),uv_max=uv.max(axis=0).tolist(),
        dimensions=np.ptp(a,axis=0).tolist(),center=((a.min(axis=0)+a.max(axis=0))*.5).tolist(),
        ao=[round(float(z),4) for z in np.percentile(values[:,0],[0,20,50,85,100])],
        dist_percent=[round(float(z)*100/radius,5) for z in np.percentile(dist,[50,95,99,100])])
    if k not in (*guns,'Medic'):
        key=o.name
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(S/(key+'.fbx')),colors_type='LINEAR',use_image_search=False)
        o=next(obj for obj in bpy.context.selected_objects if obj.type=='MESH')
        bpy.context.view_layer.objects.active=o
        bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
        o.name=o.data.name=key
    assert o.data.color_attributes.active_color.name=='Wear'
    info['basis']=harden(o.data)
    export(o)
    for prop in ('group','cell','original','reduced','rays','source'):
        assert info[prop]==records[o.name][prop],(k,prop)
    (S/(k+'-low.json')).write_text(json.dumps(info,indent=2),encoding='utf-8')
    log(k,hi,'->',low,info['rays'],info['ao'][:3],info['dist_percent'][-2:],len(seams),info['boundary_after'])
if __name__=='__main__':
    keys=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    assert keys and all(k in params['specs'] for k in keys),list(params['specs'])
    for k in keys:bake(k)
    log('Verified',len(keys),'parts in',str(S))
