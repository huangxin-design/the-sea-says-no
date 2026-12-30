"""Keep each Tripo source intact. Fit in object axes, collapse, protect UV seams and project contact shading from the full shell."""
from pathlib import Path
import sys, math, json
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy,bmesh,numpy as np
from mathutils import Matrix as M
from mathutils.bvhtree import BVHTree
from coat import export,rays,log
import struct
from coat import S
probe=S
raw=Path(__file__).resolve().parents[1]/'Tripo/tripo-out'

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

params={"specs":{"Pistol":[180,[0.064,0.296,0.202],[0,0.104,-0.132],13200],"Rocket":[180,[0.187,0.665,0.317],[0.048,0.198,-0.2235],15200]},"groups":{"Pistol":["Pistol"],"Rocket":["Rocket"]}}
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
    m.materials.clear();m.materials.append(bpy.data.materials.new('M_B_'+group))
    o.name=m.name='SM_B_'+k+'_Frame'
    m.update();m.calc_loop_triangles()
    assert m.validate(verbose=True,clean_customdata=False)==False
    basis=harden(m)
    export(o)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(S/(k+'.blend')),compress=True)
    a=points(m)
    info=dict(basis=basis,name=o.name,group=group,cell=cell,source=glb.parent.name,original=hi,reduced=low,
        triangles_saved_pct=round((1-low/hi)*100,2),rays=len(m.vertices)*len(rays),radius=round(radius*.079,5),
        boundary_before=len(seams),boundary_after=len(boundary(m)),uv_min=uv.min(axis=0).tolist(),uv_max=uv.max(axis=0).tolist(),
        dimensions=np.ptp(a,axis=0).tolist(),center=((a.min(axis=0)+a.max(axis=0))*.5).tolist(),
        ao=[round(float(z),4) for z in np.percentile(values[:,0],[0,20,50,85,100])],
        dist_percent=[round(float(z)*100/radius,5) for z in np.percentile(dist,[50,95,99,100])])
    (probe/(k+'-low.json')).write_text(json.dumps(info,indent=2),encoding='utf-8')
    log(k,hi,'->',low,info['rays'],info['ao'][:3],info['dist_percent'][-2:],len(seams),info['boundary_after'])
if __name__=='__main__':
    for k in ['Pistol','Rocket']:bake(k)
