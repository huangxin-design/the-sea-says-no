"""Read-only Blender source and linked-file review. No UI, no game process."""
from pathlib import Path
import bpy,json,math
from collections import Counter
t=Path(__file__).resolve().parent
proj=t.parent
root=(proj/'SourceArt').resolve()
items={}
issues=[]
def check(src,thing,category):
    if not thing.filepath or getattr(thing,'packed_file',None):return None
    path=Path(bpy.path.abspath(thing.filepath,library=getattr(thing,'library',None))).resolve()
    if not path.is_file() or not path.is_relative_to(root) or not thing.filepath.startswith('//'):
        issues.append(dict(filename=src,category=category,linked=thing.filepath,exists=path.is_file(),under_root=path.is_relative_to(root)))
        return None
    return path.relative_to(root).as_posix()
def look(what,groups):
    return sorted({v for things,kind in groups for obj in things if (v:=check(what,obj,kind))})
proof={}
for file in sorted(root.rglob('*.blend')):
    what=file.relative_to(root).as_posix()
    bpy.ops.wm.open_mainfile(filepath=str(file),load_ui=False,use_scripts=False)
    missing=sum(i.type=='MESH' and not i.data for i in bpy.data.objects)
    assert not missing
    links=look(what,[([im for im in bpy.data.images if im.source=='FILE'],'image'),(bpy.data.libraries,'library'),(bpy.data.sounds,'sound')])
    items[what]=dict(meshes=len(bpy.data.meshes),objects=len(bpy.data.objects),file_images=sum(im.source=='FILE' and bool(im.filepath) for im in bpy.data.images),linked=links)
    if file.stem in ('Discharge','Breech','Grip'):
        spec=file.with_name('Baked.json') if file.stem=='Discharge' else file.with_suffix('.json')
        baked=json.loads(spec.read_text(encoding='utf-8-sig'))
        counts={}
        for key,record in baked.items():
            mesh=bpy.data.objects[key].data
            mesh.calc_loop_triangles()
            counts[key]=len(mesh.loop_triangles)
            assert counts[key]==record['tris'] and mesh.uv_layers and mesh.color_attributes, key
        items[what]['triangles']=counts
    if file.stem=='Dock07_Surge':
        raw=[im for im in bpy.data.images if im.filepath and im.name.startswith('T_') and not im.packed_file]
        items[what]['unpacked_textures']=len(raw)
        print('STORM master',len(links),len(raw),set(Path(k).parts[0] for k in links),flush=True)
        assert len(raw)==128,len(raw)
    if file.stem=='Dock07_Tide':
        S=bpy.context.scene
        assert S.frame_end==432 and S.render.fps==24 and len(S.objects)==69
        for j,frame in enumerate((56,143,240,381)):
            S.frame_set(frame)
            assert sum(o.name.startswith('End_Rack') and not o.hide_render for o in S.objects)==3-j
            assert sum(o.name.startswith('Foot') and not o.hide_render for o in S.objects)==(12 if j==3 else 0)
        proof['Tide']=dict(frames=S.frame_end,sequence_fps=S.render.fps,markers=[m.name for m in S.timeline_markers])
    if file.stem=='Dock07_Handling':
        scene=bpy.context.scene
        weapons=['Carbine','Scatter','Marksman','Tesla','Kiln']
        timeline=json.loads((proj/'Validation/HandlingTimeline.json').read_text())
        assert scene.render.fps==30 and len(scene.timeline_markers)==25
        assert scene.frame_end==sum(k['count'] for k in timeline)
        parts=[(scene.objects['Slot 0%d   /   '%(i+1)+tag],scene.objects[tag+'   /   Magazine'],scene.objects[tag+'   /   Sleeve']) for i,tag in enumerate(weapons)]
        counts=Counter()
        for i,k in enumerate(timeline):
            for j in range(k['count']):
                frame=1+round(k['start']*30)+j
                scene.frame_set(frame)
                for slot,row in enumerate(parts):
                    assert all(not o.hide_render and not o.hide_viewport for o in row) if slot==i else all(o.hide_render and o.hide_viewport for o in row),(frame,slot,i)
                    if slot==i:
                        for o in row:
                            assert all(math.isfinite(v) for line in o.matrix_world for v in line)
                counts[weapons[i]]+=1
        proof['Handling']=dict(frames=scene.frame_end,markers=len(scene.timeline_markers),frame_check=dict(counts))
    if file.stem=='Mill_Contact':
        mesh=bpy.context.scene.objects['SM_F_Mill'].data
        assert mesh.uv_layers.active.name=='Atlas'
        assert mesh.uv_layers['LocalAO'] and mesh.materials[0].node_tree.nodes['Contact weight']
        assert bpy.data.materials.get('LAB | short-range occlusion')
        proof['Mill_Contact']=dict(uv=[l.name for l in mesh.uv_layers],ao_weight=round(mesh.materials[0].node_tree.nodes['Contact weight'].inputs[0].default_value,2))
    print('STORM',what,len(links),'relative references',flush=True)
if issues:
    (proj/'Validation/badlinks.json').write_text(json.dumps(issues,indent=1))
    raise ValueError(str(len(issues))+' nonportable references, first '+str(issues[0]))
assert len(items)>=27 and len(proof)==3,(len(items),list(proof))
data=dict(status='verified',blender=bpy.app.version_string,count=len(items),references=sum(len(i['linked']) for i in items.values()),proof=proof,files=items)
(proj/'Validation/BlenderLinks.json').write_text(json.dumps(data,indent=2))
print('STORM','ALL VERIFIED',len(items),data['references'],proof,flush=True)
