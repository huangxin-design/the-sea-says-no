"""Measure the animated silhouette in the saved Blender file. No rasterization, gameplay or UI."""
import json
from pathlib import Path

import bpy
import numpy as np

project = Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=str(project/'SourceArt/Dock07_Tide.blend'), load_ui=False, use_scripts=False)
scene = bpy.context.scene
assert scene.render.fps == 24 and (scene.frame_start, scene.frame_end) == (1, 432)
assert (scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage) == (3840, 2160, 100)
markers = {p.name: p.frame for p in scene.timeline_markers}
assert markers == {'Claw':1, 'Drive':63, 'Array':97, 'Radar lock':141, 'Rage':193, 'Heat':221, 'Brood':289}
subjects = [o for o in scene.objects if o.type=='MESH' and o.name not in bpy.data.collections['02  |  Yard • platform'].objects]
vertices = {}
for ob in subjects:
    if ob.data.name in vertices:
        continue
    v = np.empty((len(ob.data.vertices),3), dtype='f')
    ob.data.vertices.foreach_get('co', v.ravel())
    vertices[ob.data.name] = np.vstack((v.T, np.ones(len(v),dtype='f')))

data = dict(fps=24, markers=markers, frames=432, shots=[])
deps = bpy.context.evaluated_depsgraph_get()
for begin, end in [(1,96), (97,192), (193,288), (289,432)]:
    margin = np.ones(4)
    max_foot = 0
    for f in range(begin,end+1):
        scene.frame_set(f)
        deps.update()
        cam = scene.camera
        vp = np.array(cam.calc_matrix_camera(deps, x=3840, y=2160) @ cam.matrix_world.inverted(), dtype='f')
        feet = []
        shown = [o for o in subjects if not o.hide_render]
        assert sum(o.name.startswith('End_Rack') for o in shown) == 3-len(data['shots'])
        for ob in shown:
            points = vertices[ob.data.name]
            world = np.array(ob.matrix_world, dtype='f')
            clip = (vp @ world) @ points
            assert np.all(clip[3] > 0)
            x, y = clip[:2]/clip[3] * .5 + .5
            margin = np.minimum(margin, (x.min(), y.min(), 1-x.max(), 1-y.max()))
            # Keep text outside the subject at the two top corners.
            assert not ((x < .189) & (y > .828)).any(), (f, ob.name)
            assert not ((x > .808) & (y > .916)).any(), (f, ob.name)
            z = (world[2] @ points).min()
            assert z >= 0, (f,ob.name,z)
            if ob.name.startswith('Foot'):
                feet.append(z)
        if f>=289:
            assert len(feet) == 12 and sorted(feet)[5] < .006
            max_foot = max(max_foot, sorted(feet)[5])
    assert min(margin) > .038
    shot = dict(first=begin, last=end, min_margins_left_bottom_right_top=margin.round(5).tolist())
    if max_foot:
        shot['max_height_m_of_sixth_lowest_toe'] = round(float(max_foot),5)
    data['shots'].append(shot)
(project/'Validation/Studio.json').write_text(json.dumps(data,indent=2),encoding='utf-8')
print('STORM checked 432 poses, frustum, upper title clearance, 144 brood gait poses.',flush=True)
