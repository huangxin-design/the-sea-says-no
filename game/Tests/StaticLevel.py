# Editor commandlet only. Do not create a PIE world, controller or game instance.
from pathlib import Path
import unreal as u,math,json,sys,traceback,struct
T=Path(__file__).resolve().parents[1]/'Validation'
P=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert T.parent==P and P.name=='Dock07Run',P
A=u.EditorAssetLibrary
EL=u.get_editor_subsystem(u.LevelEditorSubsystem)
AS=u.get_editor_subsystem(u.EditorActorSubsystem)
UE=u.get_editor_subsystem(u.UnrealEditorSubsystem)
V=u.Vector; SL=u.SystemLibrary
def prop(o,k):return o.get_editor_property(k)
def arr(v):return [round(x,4) for x in v.to_tuple()]
def label(o):return o.get_name() if o else ''
def val(o,p):
    try:
        v=prop(o,p)
        if isinstance(v,(str,int,float,bool)) or v==None:return v
        if hasattr(v,'to_tuple'):return arr(v)
        if hasattr(v,'get_name'):return label(v)
        return str(v)
    except:return None
def log(msg):u.log('DOCKRUN '+str(msg))
def checked(ok,what):
    checks.append([what,bool(ok)])
    if not ok:log('CHECK '+what)
def norm(a):return math.sqrt(a.x*a.x+a.y*a.y+a.z*a.z)
def dist(a,b):return norm(a-b)
def trace(a,b,ex):
    return SL.line_trace_single(world,a,b,channel,False,ex,none,True)
def contact(v):
    if v==None:return None
    info=u.GameplayStatics.break_hit_result(v) if hasattr(u.GameplayStatics,'break_hit_result') else v.to_tuple()
    if not info[0]:return None
    return dict(z=round(info[5].z,3),at=arr(info[5]),actor=info[9].get_actor_label() if info[9] else '',part=label(info[10]))
def route(points,decks=()):
    sam=[];fail=[];sp=0.;length=0.;floor=0
    for a,b in zip(points,points[1:]):
        a=V(a[1]*100,a[0]*100,0.);b=V(b[1]*100,b[0]*100,0.)
        D=dist(a,b);length+=D;pieces=math.ceil(D/10.-1.e-6)
        for m in range(0 if not sam else 1,pieces+1):
            p=a+(b-a)*(m/pieces)
            ideal=max(0.,min(200.,(p.x-600)/4,(3700-p.x)/4)) if p.y < -620 else 0.
            for x0,y0,x1,y1,z0,z1,kind in decks:
                if x0<=p.x<=x1 and y0<=p.y<=y1:ideal=max(ideal,z0+(z1-z0)*(p.x-x0)/(x1-x0))
            hit=contact(trace(p+V(0,0,ideal+52),p+V(0,0,ideal-48),[]))
            if hit is None:
                fail.append(['floor',arr(p)]);z=ideal
            else:
                floor+=1;z=hit['z']
            sp=max(sp,abs(z-ideal))
            sam.append(p+V(0,0,z+99.6))
    for i,(a,b) in enumerate(zip(sam,sam[1:])):
        h=contact(SL.capsule_trace_single_by_profile(world,a,b,34.,96.,'Pawn',False,[],none,True))
        if h:fail.append([i,h])
    return dict(samples=len(sam),floor_points=floor,sweeps=len(sam)-1,planar_m=round(length/100,3),max_floor_error_cm=round(sp,4),failures=fail[:12],count=len(fail))
def routes():
    plans=dict(Street=[(-1.18,1.18),(.0,6),(.0,18),(1.0,24),(.14,33),(-1.25,37.54)],
               High=[(-1.18,1.18),(-9.15,4.37),(-9.15,6),(-9.15,14),(-9.15,29),(-9.15,37),(-9.11,39.51),(-3.16,39.51),(-1.25,37.54)],
               Finish=[(-1.25,37.54),(0,45.71),(.14,53.23),(.32,61.4),(1.65,64.6),(4.23,66.94),(0,66.94),(-1.21,65.70)],
               Locker1=[(0,14.2),(2.83,15.82),(3.05,16.38)],
               Locker2=[(0,39.50),(-2.95,39.50),(-2.93,41.92)],
               Locker3=[(.14,51.37),(2.16,51.21),(2.98,51.00)],
               Station1=[(-1.18,1.18),(-4.11,3.25)],Station2=[(0,19.2),(-2.45,19.2)],Station3=[(0,42.9),(2.12,43.0)])
    plans['Locker1Side']=[(.0,14.2),(1.83,15.56),(2.27,15.8)]
    plans['Cross']=[(-1.25,37.54),(0,39.5),(0,42.9),(0,45.71)]
    r={k:route(v) for k,v in plans.items()}
    for i,pos in enumerate([(118,-118,101),(3034,2,101),(4571,0,101),(6694,423,101)]):
        p=V(*pos)
        blocked=contact(SL.capsule_trace_single_by_profile(world,p,p+V(0,0,.5),34.,96.,'Pawn',False,[],none,True))
        checked(not blocked,'Clear player checkpoint '+str(i))
    checked(all(d['max_floor_error_cm']<.15 and not d['count'] for d in r.values()),'Sampled routes and Pawn sweeps')
    return r
def visible(a,b,ignore):
    return contact(trace(a,b,ignore)) is None
def features():
    # Static visibility and swept capsule queries on the authored map. No actor is spawned or driven.
    obs=[o for n,o in items.items() if n.startswith('D07_E')]
    report={'lift':[],'beach':[],'cut':[]}
    for x in (2260,2305,2350,2395,2440):
        for side in (-268,-220,-172):
            start=V(x,-220,98)
            end=V(2510,-1017,298)
            bridge=contact(SL.capsule_trace_single_by_profile(world,V(x,side,98),start,34.,96.,'Pawn',False,[],none,True))
            floor=contact(trace(end,end-V(0,0,115),obs))
            misses=[]
            prev=start
            for frame in range(1,84):
                a=frame/83
                p=start+(end-start)*a+V(0,0,490*1.355**2*a*(1-a))
                hit=contact(SL.capsule_trace_single_by_profile(world,prev,p,34.,96.,'Pawn',False,[],none,True))
                if hit:misses.append([frame,hit])
                prev=p
            z=floor.get('z') if floor else None
            report['lift'].append(dict(x=x,y=side,bridge=bridge,miss=misses[:2],floor=z))
            checked(not bridge and not misses and z!=None and 196<z<202,'Pressure lift and landing sweep '+str((x,side)))
    for player in [5410,6020,6370,6620,6900,7030]:
        for i,reach in enumerate([-309,342,470]):
            x=min(7005,max(5270,player+reach))
            y=[328,-322,-115][i];clear=[]
            for off in [0,-127,148,-242,283,6712-x]:
                p=V(x+off,y,112);floor=contact(trace(p,p-V(0,0,181),obs))
                if not floor or abs(floor['z'])>18:continue
                site=V(*floor['at'])+V(0,0,27)
                if i==1 and contact(SL.sphere_trace_single(world,site,V(6650,378,27),19.,channel,False,obs,none,True)):continue
                if not contact(SL.sphere_trace_single(world,site,site+V(0,0,20),24.,channel,False,obs,none,True)):
                    clear.append(arr(site))
            report['beach'].append(dict(player=player,role=i,sites=clear))
            checked(len(clear)>0,'Brood landing options at '+str((player,i)))
    # Inspect the walking surface and low barriers between a repair crab's spawn and its return socket.
    report['returnPath']=[]
    for row in report['beach']:
        if row['role']!=1 or not row['sites']:continue
        p=V(*row['sites'][0]);goal=V(6650,378,27)
        d=dist(p,goal)
        positions=[p+(goal-p)*i/42 for i in range(43)]
        hits=[contact(trace(pt+V(0,0,19),pt-V(0,0,53),obs)) for pt in positions]
        blocker=contact(SL.sphere_trace_single(world,p,goal,19.,channel,False,obs,none,True))
        report['returnPath'].append(dict(start=arr(p),cm=d,broken=sum(not f or abs(f['z'])>14 for f in hits),block=blocker))
    checked(all(not r['block'] and not r['broken'] for r in report['returnPath']) and len(report['returnPath'])==6,'Repair paths free of waist-high barriers')
    checked(all(any(abs(s[0]-6712)<1 for s in r['sites']) for r in report['beach'] if r['role']==1),'Return lane at 6712 cm available as last resort')
    # Sample shoot-through lanes against the map's collision, including foreground supply stations.
    for x in (5560,6080,6480,6790,7010):
        ray=contact(trace(V(x,402,146),V(x,-375,146),obs))
        report['cut'].append([x,ray])
    checked(sum(1 for _,h in report['cut'] if h==None)>=2,'At least two unobstructed cutter lanes')
    return report
def interaction():
    targets={};stations=[];n=0;obs=[];parts={}
    for name,o in items.items():
        if not name.startswith('D07_'):continue
        if name.startswith('D07_E') or name.startswith('D07_Refill_'):
            obs.append(o)
            met={}
            for c in o.get_components_by_class(u.StaticMeshComponent):
                met[label(c)]=[label(prop(c,'static_mesh')),label(c.get_material(0)),str(prop(c,'mobility'))]
            if met:parts[name]=met
        for c in o.get_components_by_class(u.BoxComponent):
            if c.component_has_tag('D07.Lock'):
                if c.component_has_tag('Tab'):key=name[-2:]
                else:key=label(c).replace('HIT_','')
                targets[key]=c
            if c.component_has_tag('D07.Refill'):stations.append(c)
    checked(len(targets)==8 and len(stations)==4,'5 tabs, 3 rack boxes and 4 refill boxes')
    checked(sum(len(x) for x in parts.values())==44 and all('MOVABLE' in z[2] for v in parts.values() for z in v.values()),'44 movable actor mesh components')
    old=parts['D07_End']
    checked(len([p for p in old.values() if p[0].startswith('SM_F_') and p[1]=='M_Relay'])==5,'Five parasite and optical meshes on the carrier')
    checked(sum(v[0].startswith('SM_F_Scout') and v[1]=='M_Scout' for v in parts['D07_E1'].values())==3,'Scout hull and two rotors in the editor preview')
    for k in range(1,6):
        n='D07_E'+str(k);cs=items[n].get_components_by_class(u.StaticMeshComponent)
        checked(sum(1 for c in cs if val(c,'visible'))==(3 if k==1 else 0),'Only the v4 vanguard appears in the editor '+n)
    def verify_view(a,b,whitelist=obs):
        h=contact(trace(a,b,whitelist))
        return h if h is not None else 'clear'
    boss=V(6694,423,165)
    carrier=items['D07_End']
    rig={'root':[arr(carrier.get_actor_location()),arr(carrier.get_actor_rotation()),arr(carrier.get_actor_scale3d())]}
    for c in carrier.get_components_by_class(u.SceneComponent):
        rig[label(c)]=dict(loc=arr(c.get_world_location()),rot=arr(c.get_world_rotation()),rel=arr(prop(c,'relative_location')),orientation=arr(prop(c,'relative_rotation')),scale=arr(prop(c,'relative_scale3d')),parent=label(c.get_attach_parent()))
    points=[items['D07_E'+str(i)].get_actor_location() for i in range(1,6)]
    patrol=[points[0],V(1810,225,292),V(2376,-36,77),V(3410,32,229),V(3810,81,41),points[2],V(4360,10,314),V(4078,299,289),V(5100,-75,41),V(6060,-215,77),V(5725,24,234),V(6310,38,284),V(6550,-263,322)]
    starts=[V(118,-118,165),V(940,0,165),V(1540,50,165),V(2759,1,165),V(3100,0,165),V(3100,0,165),V(3682,48,165),V(3500,90,165),V(4165,2,165),V(5710,0,165),V(4683,3,165),V(5252,6,165),V(5750,-66,165)]
    sight={}
    for i,(p,a) in enumerate(zip(patrol,starts)):
        sight['patrol'+str(i+1)]=dict(centre=arr(p),standing_eye=arr(a),line=verify_view(a,p))
        checked(visible(a,p,obs),'Ground firing lane '+str(i+1))
    for i in [2,4,8,9]:
        floors=[]
        for dx in (-73,0,73):
            for dy in (-35,0,35):
                top=patrol[i]+V(dx,dy,0)
                floor=contact(trace(top,top-V(0,0,130),obs))
                floors.append(floor['at'][2] if floor else None)
        sight['patrol'+str(i+1)]['track_floor_cm']=floors
        checked(all(h is not None and abs(h)<3 for h in floors),'Floor clearance across tracked patrol '+str(i+1))
    for i in [3,4,5,6]:
        a=V(2850,-827,365)
        sight['high'+str(i+1)]=dict(standing_eye=arr(a),line=verify_view(a,patrol[i]))
        checked(visible(a,patrol[i],obs),'Catwalk sight '+str(i+1))
    for key,a in [('high',V(2850,-827,365)),('street',V(2935,-76,165))]:
        p=V(3790,280,458)
        sight['magnet_'+key]=dict(centre=arr(p),standing_eye=arr(a),line=verify_view(a,p))
        checked(visible(a,p,obs),'Shoot magnet from '+key)
    for k,box in sorted(targets.items()):
        if k.startswith('E'):continue
        point=box.get_world_location()
        checked(abs(prop(box,'relative_location').y-{'Rack_1':270.7,'Rack_2':256.7,'Rack_3':231.7}[k])<.2,'Receiver depth '+k)
        sight[k]=dict(centre=arr(point),eye=arr(boss),line=verify_view(boss,point),attachment=label(box.get_attach_parent()))
        checked(visible(boss,point,obs),'Sea wall to parasitic relay '+k)
    sta=[]
    for c,p in zip(sorted(stations,key=lambda c:c.get_world_location().x),[V(325,-411,165),V(1920,-245,165),V(4300,212,165),V(6570,-121,165)]):
        b=c.get_world_location()
        sta.append(dict(point=arr(b),eye=arr(p),m=round(dist(p,b)*.01,2),line=verify_view(p,b)))
        checked(visible(p,b,obs) and dist(p,b)<283,'E interaction supply '+str(len(sta)))
    site=json.loads((P/'SourceArt/Fireline/Site.json').read_text())
    rows=[];n=0
    for i,r in enumerate(site,1):
        kind=r['kind']
        name='D07_Fire_%02d_'%i+kind
        actor=items[name];c=actor.get_component_by_class(u.StaticMeshComponent)
        tag='F4.'+kind
        p=V(100*r['y'],100*r['x'],100*r['z'])
        checked( tag in [str(v) for v in prop(actor,'tags')] and dist(actor.get_actor_location(),p)<.05 and label(prop(c,'static_mesh'))=='SM_F_'+kind,'Mesh, tag and position '+name)
        origin,extent=actor.get_actor_bounds(False)
        h=contact(trace(p+V(0,0,400),p-V(0,0,100),obs))
        profile=str(c.get_collision_profile_name())
        checked(h and h['actor']==name and profile=='BlockAll' and abs(h['z']-2*extent.z)<.2,'Static collision '+name)
        row=dict(key=name,origin=arr(origin),extent=arr(extent),profile=profile,impact=h)
        if kind=='Cache':
            a=[V(1638,305,165),V(4192,-293,165),V(5100,298,165)][n]
            row.update(open=verify_view(a,origin,obs+[actor]),eye=arr(a),range=round(dist(a,origin)*.01,3));n+=1
            checked(visible(a,origin,obs+[actor]) and dist(a,origin)<328,'Open weapon cache '+str(n))
        if kind=='Cover':
            rel=V(167,0,0)
            a=p-rel+V(0,0,116)
            row.update(crouch=verify_view(a,a+rel*2.0),stand=verify_view(a+V(0,0,49),a+V(0,0,49)+rel*2.0))
            checked(row['crouch']!='clear' and row['crouch'].get('actor')==name and row['stand']=='clear','Crouch blocks and stand clears '+name)
        rows.append(row)
    checked(len(rows)==14 and n==3,'All new fixtures')
    # Static drop samples mirror the attachment offsets used in GiveLoot.
    drops={}
    for key,at in [('patrol'+str(i+1),p) for i,p in enumerate(patrol)]+[(r['key'],V(*r['origin'])+V(0,0,75)) for r in rows if '_Cache' in r['key']]:
        floor=contact(trace(at+V(0,0,15),at-V(0,0,900),obs))
        if not floor:
            checked(False,'Missing floor at '+key);continue
        point=V(*floor['at'])+V(0,0,34)
        approaches=[]
        for angle in range(0,360,30):
            edge=point+V(160*math.cos(math.radians(angle)),160*math.sin(math.radians(angle)),0)
            origin=V(edge.x,edge.y,101)
            if abs(edge.y)>484:continue
            surface=contact(trace(origin,origin-V(0,0,113),obs))
            if not surface or abs(surface['z'])>1:continue
            obstacle=contact(SL.capsule_trace_single_by_profile(world,origin,origin+V(0,0,.5),34.,96.,'Pawn',False,obs,none,True))
            eye=V(edge.x,edge.y,165)
            if not obstacle and dist(eye,point)<328 and visible(eye,point,obs):approaches.append(arr(eye))
        drops[key]=dict(landing=arr(point),surface=floor['actor'],options=len(approaches),example=approaches[:1])
        checked(len(approaches)>0,'Approach a drop at '+key)
    def toss(fps,rack=0):
        # Frozen sight line and geometry only. Check the clearance of a grenade over the cover.
        a=V(1616,43,165);b=V(2288,-36,96);heavy=patrol[2]
        if rack:
            a=boss
            heavy=V(*sight['Rack_'+str(rack)]['centre'])
            b=heavy+V(0,0,170)
        origin=a-V(0,0,6)
        vel=(b-a)*(1570./norm(b-a))+V(0,0,335)
        poses=[arr(origin)]
        for i in range(1,fps+1):
            vel-=V(0,0,1130./fps)
            end=origin+vel*(1./fps)
            h=contact(SL.sphere_trace_single(world,origin,end,5.4,channel,False,obs,none,True))
            if h:return dict(obstruction=h)
            poses.append(arr(end))
            if dist(end,heavy)<(65 if rack else 95):return dict(frame=i,seconds=round(i/fps,5),distance=round(dist(end,heavy),3),poses=poses)
            origin=end
        return {}
    grenades={str(fps):toss(fps) for fps in (30,60,120)}
    checked(all(.32<d.get('seconds',0)<.52 for d in grenades.values()),'Unobstructed throw samples to first tracked mill')
    emp={str(k):{str(fps):toss(fps,k) for fps in (30,60,120)} for k in [1,3,2]}
    for rack,data in emp.items():
        checked(all(.73<d.get('seconds',0)<.96 for d in data.values()),'EMP static trajectory over sea wall to Rack_'+rack)
    # Read the actual wing sockets. Sweep every fly-in and validate firing lanes against authored collision.
    import re
    table=(P/'Source/Dock07Run/Threat.h').read_text(encoding='utf-8-sig').split('DockWings[]={',1)[1].split('};',1)[0]
    slots=re.findall(r'\{EBot::(\w+),(-?\d+),(-?\d+),(\d+)\}',table)
    checked(len(slots)==44,'Two wing sockets for each of 22 leaders')
    eyes=starts+[V(x,y,165) for x,y in [(-11552,-118),(-10610,0),(-9830,95),(-8130,260),(-6830,232),(-7350,40),(-4050,-83),(-3730,-17),(-3490,52)]]
    wings=[]
    for j,(kind,x,y,z) in enumerate(slots):
        i=j+22
        p=V(int(x),int(y),int(z))
        a=eyes[j%22]
        radius=34. if kind=='Spider' else 72. if kind=='Heavy' else 49.
        def solid(dest):
            return contact(SL.sphere_trace_single(world,p,dest,radius,channel,False,obs,none,True))
        entry=p
        if kind!='Spider':
            flank=1 if bool(j%2)!=(j>=22) else -1
            for side in (flank,-flank,0):
                candidate=p+V(126 if side else 0,side*(353 if p.x<0 else 202),138 if side else 249)
                if candidate.x>=0 and candidate.y>490:continue
                if solid(candidate) is None:
                    entry=candidate
                    break
            checked(dist(entry,p)>100,'Clear airborne arrival '+str(i))
        cell=solid(p+V(0,0,.5))
        aim=verify_view(a,p)
        checked(cell is None,'Wing body clearance '+str(i))
        checked(aim=='clear','Wing ground firing lane '+str(i))
        wings.append(dict(slot=i,kind=kind,leader=j%22,home=arr(p),eye=arr(a),entry=arr(entry),body=cell,aim=aim))
    return dict(emp=emp,lanes=sight,wings=wings,stations=sta,carrier=rig,fixtures=rows,meshes=parts,drops=drops,grenades=grenades)
def fireline(folder='Fireline'):
    base='/Game/Dock07/'+folder+'/'
    storm=folder=='Storm';surge=folder=='Surge';rescue=folder=='Rescue'
    catalog={}
    specs=json.loads((T/'UE_Meshes_Foundry.json').read_text()) if folder=='Foundry' else json.loads((T/'UE_Meshes_Rigging.json').read_text()) if folder=='Rigging' else json.loads((T/'UE_Meshes_Aftermath.json').read_text()) if folder=='Aftermath' else {} if folder=='Acoustic' else json.loads((T/('UE_Meshes_Breakers.json' if folder=='Breakers' else 'UE_Meshes_Rescue.json' if rescue else 'UE_Meshes_Surge.json' if surge else 'UE_Meshes_Storm.json' if storm else 'UE_Meshes_Fireline.json')).read_text())
    for path in sorted(A.list_assets(base,True,False)):
        ob=A.load_asset(path);k=label(ob);q=dict(type=label(ob.get_class()))
        if isinstance(ob,(u.StaticMesh,u.Texture2D,u.SoundWave)):
            imp=prop(ob,'asset_import_data')
            f=Path(imp.get_first_filename()).resolve()
            sub='Discharge' if folder=='Foundry' and k.startswith('SM_V_') and k not in ('SM_V_Grip','SM_V_P8Base','SM_V_P8Top') else folder
            q['source']=f.name;q['present']=f.is_file() and f.parent.name==sub and 'SourceArt' in f.parts
        if isinstance(ob,u.StaticMesh):
            q['triangles']=ob.get_num_triangles(0)
            if k.startswith('SM_T_') or k in ('SM_B_Pistol_Frame','SM_B_Rocket_Frame','SM_V_P8Base','SM_V_P8Top'):
                settings=u.get_default_object(u.StaticMeshEditorSubsystem).get_lod_build_settings(ob,0)
                q['precision']=[prop(settings,p) for p in ('use_full_precision_u_vs','use_high_precision_tangent_basis','recompute_normals','recompute_tangents')]
                checked(q['precision']==[True,True,False,False],'Full UV and authored tangent frame '+k)
            q['materials']=[label(ob.get_material(i)) for i in range(len(prop(ob,'static_materials')))]
            q['collision']=len(prop(prop(prop(ob,'body_setup'),'agg_geom'),'convex_elems'))
            slots=list(prop(ob,'static_materials'))
            q['slots']=[str(prop(s,'imported_material_slot_name')) for s in slots]
            q['slot_names']=[str(prop(s,'material_slot_name')) for s in slots]
            q['sections']=ob.get_num_sections(0)
            ref=specs[k]
            bb=ob.get_bounding_box()
            valid=all(abs(a-b)<.05 for side,pt in [('minimum',bb.min),('maximum',bb.max)] for a,b in zip(ref[side],arr(pt)))
            checked(q['sections']==1 and q['materials']==[ref['material']] and q['collision']==ref['hulls'] and q['triangles']==ref['tris'] and valid,'FBX slot, hull and six limits '+k)
        if isinstance(ob,u.Texture2D):
            if surge or rescue or folder in ('Breakers','Aftermath','Rigging','Foundry'):
                with f.open('rb') as image:
                    header=image.read(24)
                assert header[:8]==b'\x89PNG\r\n\x1a\n',f
                expected=struct.unpack('>II',header[16:24])
                if k.startswith(('T_S_Crew_','T_S_Cable_','T_S_Wreck_','T_S_Mods_')):
                    checked(expected==(4096,4096),'4K atlas '+k)
                q['extent']=(ob.blueprint_get_size_x(),ob.blueprint_get_size_y())
                checked(q['extent']==expected,'Source dimensions '+k)
            q['srgb']=prop(ob,'srgb');q['compression']=str(prop(ob,'compression_settings'))
            q['lod']=str(prop(ob,'lod_group'));q['flip_green']=val(ob,'flip_green_channel')
            if k.endswith('_NRM'):checked(q['flip_green']==False,'DirectX orientation '+k)
        if isinstance(ob,u.Material):
            q['nodes']=u.MaterialEditingLibrary.get_num_material_expressions(ob)
        if isinstance(ob,u.SoundWave):q.update(loop=prop(ob,'looping'),duration=prop(ob,'duration'))
        catalog[k]=q
    if folder=='Foundry':
        checked(len(catalog)==18 and len(specs)==14 and sum(bool(q.get('present')) for q in catalog.values())==17,'Fourteen meshes and three local baked textures')
        for k,d in specs.items():
            ob=A.load_asset(base+k)
            vc=str(prop(prop(ob,'asset_import_data'),'vertex_color_import_option'))
            checked('REPLACE' in vc and not catalog[k]['collision'] and d['tris']==d['expected'],'Imported paint and exact face count '+k)
        for suffix,kind in [('BC','BC7'),('NRM','NORMALMAP'),('ORM','MASKS')]:
            q=catalog['T_V_Forge_'+suffix]
            checked(q['extent']==(4096,2048) and 'WEAPON' in q['lod'] and kind in q['compression'] and q['srgb']==(suffix=='BC'),'Weapon atlas '+suffix)
            for name in ('T_V_Forge','T_B_Pistol','T_B_Rocket'):
                tex=A.load_asset('/Game/Dock07/'+('Foundry/' if name=='T_V_Forge' else 'Breakers/')+name+'_'+suffix)
                checked(prop(tex,'never_stream') and (suffix!='ORM' or name=='T_V_Forge' or not prop(tex,'compression_no_alpha')),'Resident texture and signal mask '+name+' '+suffix)
        fg=A.load_asset(base+'M_V_Forge')
        checked({'Accent','ForgeOffset','ForgeDetail'}<=set(map(str,u.MaterialEditingLibrary.get_vector_parameter_names(fg))) and {'Pulse','CellGain'}<=set(map(str,u.MaterialEditingLibrary.get_scalar_parameter_names(fg))),'Receiver, feed and optic masks and light controls')
        return catalog
    if folder=='Rigging':
        checked(len(specs)==31 and len(catalog)==35 and sum(bool(q.get('present')) for q in catalog.values())==33,'31 physical details, packed maps and shared pair of materials')
        for name,ref in specs.items():
            m=A.load_asset(base+name)
            colors=prop(prop(m,'asset_import_data'),'vertex_color_import_option')
            checked('REPLACE' in str(colors) and catalog[name]['collision']==0 and ref['tris']==ref['expected'],'Physical detail uses baked paint, no collision, stable triangle count '+name)
        checked('NORMAL' in catalog['T_H_Dents_N']['compression'] and not catalog['T_H_Dents_N']['srgb'] and not catalog['T_H_Dents_N']['flip_green'],'DirectX detail normal')
        checked('MASK' in catalog['T_H_Forging']['compression'] and not catalog['T_H_Forging']['srgb'],'Detail packed channels')
        checked(all(abs(specs[name]['size_cm'][2]-100)<.04 for name in ('SM_H_Wire','SM_H_Lead')),'Meter-long segments have exact end-to-end extension')
        return catalog
    if folder=='Aftermath':
        checked(len(catalog)==33 and sum(bool(q.get('present')) for q in catalog.values())==31,'29 FX meshes, 2 masks and 2 materials')
        for name,ref in specs.items():
            m=A.load_asset(base+name)
            colors=prop(prop(m,'asset_import_data'),'vertex_color_import_option')
            checked('REPLACE' in str(colors) and catalog[name]['collision']==0 and ref['tris']==ref['expected'],'Vertex colour, topology and zero collision '+name)
        checked(len([m for m in specs if m.startswith('SM_X_Waste')])==9,'Independent wreck silhouettes')
        checked('NORMAL' in catalog['T_X_Chips_N']['compression'] and not catalog['T_X_Chips_N']['srgb'],'Tangent normal sampling')
        checked('MASK' in catalog['T_X_Patina']['compression'] and not catalog['T_X_Patina']['srgb'],'Debris packed masks')
        return catalog
    if folder=='Acoustic':
        cues=json.loads((P/'SourceArt/Acoustic/Bank.json').read_text(encoding='utf8'))['cues']
        checked(len(catalog)==56 and sum(bool(q['loop']) for q in catalog.values())==2,'56 distinct cues with two persistent beds')
        for row in cues.values():
            key=Path(row['file']).stem
            cue=catalog[key]
            asset=A.load_asset(base+key)
            checked(cue['present'] and cue['source']==row['file'] and prop(asset,'num_channels')==1 and abs(row['duration']-cue['duration'])<.002 and row['loop']==cue['loop'] and abs(prop(asset,'volume')-1.)<.001 and abs(prop(asset,'pitch')-1.)<.001,'SoundWave source, length, mono and loop '+row['key'])
        return catalog
    if folder=='Breakers':
        checked(len(catalog)==25 and sum(1 for q in catalog.values() if q.get('present'))==22,'14 meshes and 8 textures have portable source paths')
        for fam in ('Pistol','Rocket'):
            key='SM_B_'+fam+'_Frame';rec=json.loads((P/'SourceArt/Breakers'/(fam+'Bake.json')).read_text())
            checked(rec['reduced']==catalog[key]['triangles'] and catalog[key]['materials']==['M_B_'+fam],'Tripo chassis mesh and material '+fam)
            for ext,kind,gamma in [('BC','TC_BC7',True),('ORM','MASKS',False),('NRM','NORMALMAP',False)]:
                tx=catalog['T_B_'+fam+'_'+ext]
                checked(tx['extent']==(2048,2048) and tx['srgb']==gamma and kind in tx['compression'],'2k maps '+fam+' '+ext)
        for t in ('T_B_Kits','T_B_Type'):
            q=catalog[t]
            checked(q['extent']==(4096,4096) and q['srgb'] and 'UI' in q['lod'] and 'BC7' in q['compression'] and not prop(A.load_asset(base+t),'compression_no_alpha'),'4K alpha HUD '+t)
        for s in ('K7','12','M42','T9','F6','P8','R4'):
            key='SM_B_Aim'+s
            q=catalog[key]
            checked(q['materials']==['M_S_Tool'] and q['triangles']>1800 and 'REPLACE' in str(prop(prop(A.load_asset(base+key),'asset_import_data'),'vertex_color_import_option')),'Cavity and edge wear under sight '+s)
        for k in ('M_B_Pistol','M_B_Rocket','M_B_Fuse'):
            obs=A.load_asset(base+k)
            params=set(str(n) for n in u.MaterialEditingLibrary.get_scalar_parameter_names(obs))
            checked('Accent' in set(str(n) for n in u.MaterialEditingLibrary.get_vector_parameter_names(obs)) and {'CellGain','Pulse'}<=params and (k!='M_B_Fuse' or {'Hit','Fuse'}<=params),'Surface signal, wear and hit inputs '+k)
        return catalog
    if rescue:
        checked(len(catalog)==11 and sum(1 for q in catalog.values() if q.get('present'))==9,'All rescue meshes and maps have a local reimport source')
        for ext,kind,gamma in [('ORM','MASKS',False),('BC','TC_BC7',True),('NRM','NORMALMAP',False)]:
            entry=catalog['T_S_Medic_'+ext]
            checked(kind in entry['compression'] and entry['srgb']==gamma and entry['extent']==(2048,2048),'Medic surface sampling '+ext)
        baked=json.loads((P/'SourceArt/Rescue/MedicBake.json').read_text())
        checked(catalog['SM_T_Medic']['triangles']==baked['reduced'] and baked['boundary_after']==baked['boundary_before'],'Medic FBX reduction retains seams')
        checked(catalog['M_S_Medic']['nodes']>=15 and catalog['M_R_Alloy']['nodes']>=6,'Medical enamel and projectile alloy')
        for stem in ('Slug','Buck','Dart','SawDisc','Slag'):
            checked(catalog['SM_R_'+stem]['materials']==['M_R_Alloy'],'Metal projectile '+stem)
        return catalog
    if surge:
        checked(sum(1 for q in catalog.values() if q.get('present'))==98,'Portable import data for 98 sources in Surge')
        for k in ('Rig','Foundry','Crew','Cable','Wreck','Mods'):
            for ext,kind,srgb in [('ORM','MASKS',False),('BC','TC_BC7' if k!='Foundry' else 'TC_DEFAULT',True),('NRM','NORMALMAP',False)]:
                entry=catalog['T_S_'+k+'_'+ext]
                checked(kind in entry['compression'] and entry['srgb']==srgb,'Surge texture settings '+k+' '+ext)
        for key in ('Kits','Type','Visor'):
            z=catalog['T_S_'+key];checked(z['srgb'] and 'UI' in z['lod'] and 'BC7' in z['compression'],'HUD '+key)
        for key in ('Burst','Spokes','Splash','Billow','Scorch','Lens','Field'):
            z=catalog['T_FX_'+key];checked(z['srgb'] and not prop(A.load_asset(base+'T_FX_'+key),'compression_no_alpha'),'Ink + alpha '+key)
        for name,vec,sc in [('M_S_Foundry','Coat',['Hit']),('M_S_Tool','Accent',['CellGain','Pulse'])]:
            mat=A.load_asset(base+name)
            ml=u.MaterialEditingLibrary
            vectors=[str(n) for n in ml.get_vector_parameter_names(mat)]
            scalars=[str(n) for n in ml.get_scalar_parameter_names(mat)]
            checked(vec in vectors and all(k in scalars for k in sc),name+' '+vec+' '+str(sc))
        for name in ('M_S_Tool','M_S_Machine','M_S_Prism','M_S_Crew','M_S_Cable','M_S_Wreck','M_S_Mods'):
            mat=A.load_asset(base+name)
            # Reimported graphs can retain unused expressions. Check the shader interface and texture dependencies.
            vectors=set(str(n) for n in ml.get_vector_parameter_names(mat))
            scalars=set(str(n) for n in ml.get_scalar_parameter_names(mat))
            checked('Accent' in vectors and {'CellGain','Pulse'}<=scalars and catalog[name]['nodes']>=42,'Full metal surface controls for '+name)
            raw=(P/'Content/Dock07/Surge'/(name+'.uasset')).read_bytes()
            checked(all(b'MaterialExpression'+t in raw for t in (b'Fresnel',b'VertexColor',b'ReflectionVectorWS',b'Power',b'DotProduct')),'Baked vertex attributes and reflection nodes '+name)
        for key in specs:
            q=catalog[key]
            if q['materials']!=['M_S_Foundry']:
                opt=prop(prop(A.load_asset(base+key),'asset_import_data'),'vertex_color_import_option')
                checked('REPLACE' in str(opt),'FBX baked corner data imported '+key)
        bake=json.loads((P/'SourceArt/Surge/TripoBake.json').read_text())['parts']
        for key,entry in bake.items():
            current=catalog[key]
            checked(current['materials']==['M_S_'+entry['group']] and abs(current['triangles']-entry['reduced'])<max(6,.008*entry['reduced']),'Tripo atlas slot and triangle count '+key)
            axes=[entry['dimensions'][n]*100 for n in (1,0,2)]
            checked(all(abs(a-b)<.15 for a,b in zip(axes,specs[key]['size_cm'])),'Tripo game scale axes '+key)
        for i in range(39,59):
            cue=catalog['S_F%02d'%i]
            checked(not cue['loop'] and .075<cue['duration']<=6.2,'Surge single trigger sound '+str(i))
        for line in json.loads((P/'SourceArt/Surge/Radio.json').read_text(encoding='utf-8-sig')):
            checked(abs(catalog[Path(line['cue']).stem]['duration']-line['duration'])<.02,'PA line duration '+line['cue'])
        return catalog
    count=60 if storm else 69
    checked(sum(1 for q in catalog.values() if q.get('present'))==count,f'Portable import data for {count} sources in {folder}')
    for k in (('Ray','Spire','Mill','StormArms') if storm else ('Arms','Heavy','Scout','Site','Field','Relay')):
        for tag,ty,srgb in [('ORM','MASKS',False),('BC','TC_DEFAULT',True),('NRM','NORMALMAP',False)]:
            f='T_'+k+'_'+tag
            z=catalog[f]
            checked(ty in z['compression'] and z['srgb']==srgb,'PBR color space '+f)
    for name in (('T_F_Text','T_S_Deck','T_F_Catalog') if storm else ('T_F_Text',)):
        entry=catalog[name]
        checked('UI' in entry['lod'] and 'EDITOR_ICON' in entry['compression'] and entry['srgb'],'HUD texture '+folder+'/'+name)
    if storm:
        ink=A.load_asset(base+'M_StormInk')
        flags=str(prop(ink,'blend_mode'))
        checked('TRANSLUCENT' in flags and prop(ink,'two_sided'),'Two-sided translucent particle surfaces')
        ml=u.MaterialEditingLibrary
        for package,asset,required in [
            ('Storm','M_StormInk',{'texture':['Stamp'],'vector':['Tint'],'scalar':['Opacity']}),
            ('Fireline','M_Relay',{'scalar':['Fury','Hit','Live'],'vector':['RageTint']}),
            ('Storm','M_Mill',{'scalar':['Hit']}),
            ('Storm','M_Spire',{'scalar':['Hit']}),
            ('Storm','M_Ray',{'scalar':['Hit']})
        ]:
            mat=A.load_asset('/Game/Dock07/'+package+'/'+asset)
            for kind,params in required.items():
                names=sorted(str(x) for x in getattr(ml,'get_'+kind+'_parameter_names')(mat))
                checked(all(x in names for x in params),asset+' '+kind+' parameters '+str(names))
        for name in ['T_FX_Plume','T_FX_Star','T_FX_Acid','T_FX_Flame','T_FX_Hex']:
            checked(name in catalog and catalog[name]['srgb'],'Hit effect '+name)
    count=14 if storm else 24
    checked(len([x for x in catalog if x.startswith('S_F') and catalog[x]['duration']>0 and not catalog[x]['loop']])==count,f'{count} one-shot sound effects in {folder}')
    return catalog
def shore():
    import hashlib
    base='/Game/Dock07/Shore/'
    source=P/'SourceArt/Shore'
    expect=json.loads((source/'Baked.json').read_text())
    checked(len(expect)==13 and len(A.list_assets(base,True,False))==19,'Thirteen Shore meshes, four calls, paint atlas and material')
    meshes={}
    for key,spec in expect.items():
        m=A.load_asset(base+key)
        tri=m.get_num_triangles(0)
        mat=m.get_material(0).get_name()
        hulls=len(prop(prop(prop(m,'body_setup'),'agg_geom'),'convex_elems'))
        assert Path(prop(m,'asset_import_data').get_first_filename()).resolve()==source/(key+'.fbx')
        checked(tri==spec['tris'] and mat==spec['paint'] and hulls==0,'Source triangle, material and non-blocking '+key)
        if mat=='M_E_Print':
            settings=u.get_default_object(u.StaticMeshEditorSubsystem).get_lod_build_settings(m,0)
            checked(prop(settings,'use_full_precision_u_vs'),'Protect projected lettering coordinates '+key)
        elif mat=='M_H_Forged':
            checked(spec['rays']==12*tri and 'REPLACE' in str(prop(prop(m,'asset_import_data'),'vertex_color_import_option')),'Twelve ambient-occlusion samples and vertex paint '+key)
        meshes[key]=dict(tris=tri,material=mat,hulls=hulls)
    p=A.load_asset(base+'T_E_Writ')
    checked((p.blueprint_get_size_x(),p.blueprint_get_size_y())==(4096,2048) and prop(p,'srgb') and 'BC7' in str(prop(p,'compression_settings')) and not prop(p,'compression_no_alpha'),'Masked ink size and BC7')
    mat=A.load_asset(base+'M_E_Print')
    checked('MASKED' in str(prop(mat,'blend_mode')) and abs(prop(mat,'opacity_mask_clip_value')-.43)<.01,'Metal surface remains visible through worn lettering')
    for sub in ['Shore/T_E_Writ','Breakers/T_B_Type']:
        srcfile=P/'SourceArt'/(sub+'.png')
        data=A.load_asset('/Game/Dock07/'+sub)
        f=Path(prop(data,'asset_import_data').get_first_filename()).resolve()
        checked(f==srcfile,'Source art can be found at '+sub)
    return meshes
def remastered():
    import hashlib
    bank=json.loads((P/'SourceArt/Mooring/Cues.json').read_text(encoding='utf8'))['items']
    folder=P/'Content/Dock07'
    checked([a['id'] for a in bank]==list(range(158)) and len(A.list_assets('/Game/Dock07/Mooring',True,False))==43,'Unbroken index layout with 43 additional effects')
    extra=json.loads((P/'SourceArt/Shore/PA.json').read_text(encoding='utf8'))
    checked([e['id'] for e in extra]==list(range(158,162)),'Shore calls have their own four caption keys')
    hammer=json.loads((P/'SourceArt/Hammer/Cues.json').read_text(encoding='utf8'))['items']
    checked({r['id'] for r in hammer}==set(range(61,75))|set(range(158,197)) and len(hammer)==53,'All seven firing and feed sets')
    checked(bank[61:75]==hammer[:14] and len(A.list_assets('/Game/Dock07/Hammer',True,False))==39,'14 updated sources and 39 additional SoundWaves')
    contact=json.loads((P/'SourceArt/Contact/Cues.json').read_text(encoding='utf8'))['items']
    checked([r['id'] for r in contact]==list(range(197,219)) and len(A.list_assets('/Game/Dock07/Contact',True,False))==22,'Seven A/B impact pairs and eight response clips')
    # Shore IDs 158..161 are subtitling keys for a separate array.
    bank+=extra+hammer[14:]+contact
    resident={r['file'] for r in hammer+contact}
    rows={}
    for entry in bank:
        filename=entry['file']
        key=filename[:-4]
        source=P/'SourceArt'/filename
        asset=A.load_asset('/Game/Dock07/'+key)
        f=Path(prop(asset,'asset_import_data').get_first_filename()).resolve()
        binary=(folder/(key+'.uasset')).read_bytes()
        wav=source.read_bytes()
        ok=f==source and hashlib.sha256(wav).hexdigest()==entry['sha256'] and hashlib.md5(wav).hexdigest().encode() in binary
        ok=ok and prop(asset,'num_channels')==(1 if entry['mono'] else 2) and prop(asset,'looping')==entry['loop']
        ok=ok and abs(prop(asset,'duration')-entry['duration'])<.002 and abs(prop(asset,'volume')-1.)<.001 and abs(prop(asset,'pitch')-1.)<.001
        if filename in resident:
            checked(prop(asset,'loading_behavior')==u.SoundWaveLoadingBehavior.FORCE_INLINE and prop(asset,'sound_asset_compression_type')==u.SoundAssetCompressionType.PCM,'Resident PCM '+key)
        checked(ok,'Independent SoundWave fingerprint, pitch, channels, duration and loop '+key)
        rows[key]=[entry['id'],entry['duration'],entry['loop'],entry['peak']]
    checked(len(set(r['sha256'] for r in bank))==223 and sum(r['loop'] for r in bank)==3,'Every imported sound is distinct and three environmental beds loop')
    return rows
def inventory():
    base='/Game/Dock07/Print/'
    catalog={}
    for path in sorted(A.list_assets(base,True,False)):
        ob=A.load_asset(path);k=label(ob);q=dict(type=label(ob.get_class()))
        if isinstance(ob,(u.StaticMesh,u.Texture2D,u.SoundWave)):
            imp=prop(ob,'asset_import_data')
            f=Path(imp.get_first_filename()).resolve()
            q['source']=f.name;q['present']=f.is_file() and f.parent.name=='Print' and 'SourceArt' in f.parts
        if isinstance(ob,u.StaticMesh):
            q['triangles']=ob.get_num_triangles(0)
            q['materials']=[label(ob.get_material(i)) for i in range(len(prop(ob,'static_materials')))]
            q['collision']=len(prop(prop(prop(ob,'body_setup'),'agg_geom'),'convex_elems'))
            slots=list(prop(ob,'static_materials'))
            q['slots']=[str(prop(s,'imported_material_slot_name')) for s in slots]
            q['slot_names']=[str(prop(s,'material_slot_name')) for s in slots]
            q['sections']=ob.get_num_sections(0)
            checked(q['sections']==len(slots) and all(m=='M_'+n.removeprefix('Paper_') for m,n in zip(q['materials'],q['slots'])),'FBX section and material slot '+k)
        if isinstance(ob,u.Texture2D):
            q['srgb']=prop(ob,'srgb');q['compression']=str(prop(ob,'compression_settings'))
            q['lod']=str(prop(ob,'lod_group'));q['flip_green']=val(ob,'flip_green_channel')
            if k.endswith('_NRM'):checked(q['flip_green']==False,'DirectX orientation '+k)
        if isinstance(ob,u.Material):
            q['nodes']=u.MaterialEditingLibrary.get_num_material_expressions(ob)
        if isinstance(ob,u.SoundWave):q.update(loop=prop(ob,'looping'),duration=prop(ob,'duration'))
        catalog[k]=q
    checked(sum(1 for o in catalog.values() if o.get('present'))==43,'43 linked sources in Print')
    checked(catalog['SM_Run_Pier']['collision']==50,'50 authored convex hulls')
    meta=json.loads((P/'SourceArt/Print/geometry.json').read_text(encoding='utf8'))
    checked(len(meta)==17 and all(catalog[k]['triangles']==m['triangles'] and sorted(catalog[k]['slots'])==sorted(m['sheets']) for k,m in meta.items()),'Exported and imported triangles plus slot sets match')
    for k in ['Tool','Gate','Deck','Bits','Reuse','Life','CRT','Yard']:
        i=catalog['T_'+k+'_BC'];m=catalog['T_'+k+'_ORM'];n=catalog['T_'+k+'_NRM']
        checked(i['srgb'] and not m['srgb'] and not n['srgb'] and 'MASKS' in m['compression'] and 'NORMAL' in n['compression'] and catalog['M_'+k]['nodes']>=6,'Packed texture settings '+k)
    checked(catalog['S_Sea']['loop'] and abs(catalog['S_Sea']['duration']-32)<.1,'Seamless ambient length and looping')
    return catalog
def code():
    mode=u.load_class(None,'/Script/Dock07Run.FirstShift')
    game=u.get_default_object(mode)
    pawn=prop(game,'default_pawn_class');hud=prop(game,'hud_class')
    checked(pawn.get_name()=='DockRunner' and hud.get_name()=='ShiftHUD','Native pawn and HUD classes')
    # Look only at the class default object. Never spawn it.
    base=u.get_default_object(pawn)
    cam=base.get_component_by_class(u.CameraComponent)
    vms=base.get_components_by_class(u.StaticMeshComponent)
    stats={label(m):[label(prop(m,'static_mesh')),arr(prop(m,'relative_location')),str(prop(m,'first_person_primitive_type'))] for m in vms}
    checked(set(stats.keys())=={'Receiver','Magazine','Support','PortUnit','IronSight','RightGlove','Slide','Powder'} and all('FIRST_PERSON' in v[2] for v in stats.values()),'First-person receiver, magazine, sight, both gloves, attachment, slide and flash')
    lens={k:val(cam,k) for k in ['field_of_view','first_person_field_of_view','first_person_scale','enable_first_person_field_of_view','enable_first_person_scale']}
    checked(lens['field_of_view']==93 and lens['first_person_field_of_view']==70 and abs(lens['first_person_scale']-.19)<.0001,'Camera default projection')
    controls=u.InputSettings.get_input_settings()
    axes={}
    if hasattr(controls,'get_axis_mapping_by_name'):
        for k in ['Traverse','Cross']:
            bindings=controls.get_axis_mapping_by_name(k)
            axes[k]=[[str(prop(item,'key').export_text()),prop(item,'scale')] for item in bindings]
        checked(all(len(x)==4 for x in axes.values()),'Keyboard movement axis entries')
    return dict(pawn=label(pawn),hud=label(hud),components=stats,lens=lens,axes=axes)
def refcheck():
    reg=u.AssetRegistryHelpers.get_asset_registry();reg.scan_paths_synchronous(['/Game'],False)
    opts=u.AssetRegistryDependencyOptions()
    for k in ('include_hard_package_references','include_game_package_references','include_editor_only_package_references','include_soft_package_references'):opts.set_editor_property(k,True)
    missing=set();names=set(A.list_assets('/Game/Dock07/',True,False))
    for path in names:
        for s in reg.get_dependencies(path.split('.')[0],opts) or []:
            root=str(s)
            if root.startswith('/Game/') and not A.does_asset_exist(root):missing.add(root)
    checked(not missing,'All /Game package references')
    mapping={}
    for key in ('Tool','CRT','Gate','Deck','Reuse','Life','Yard','Bits'):
        deps=reg.get_dependencies('/Game/Dock07/Print/M_'+key,opts) or []
        textures=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/Print/T_'))
        checked(textures==sorted('T_'+key+'_'+s for s in ('BC','NRM','ORM')),'Three art textures bound to '+key)
        mapping[key]=textures
    for key in ('Arms','Heavy','Scout','Site','Field','Relay'):
        deps=reg.get_dependencies('/Game/Dock07/Fireline/M_'+key,opts) or []
        textures=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/Fireline/T_'))
        checked(textures==sorted('T_'+key+'_'+s for s in ('BC','NRM','ORM')),'Three art textures bound to '+key)
        mapping[key]=textures
    for key in ('Ray','Spire','Mill','StormArms'):
        deps=reg.get_dependencies('/Game/Dock07/Storm/M_'+key,opts) or []
        textures=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/Storm/T_'))
        checked(textures==sorted('T_'+key+'_'+s for s in ('BC','NRM','ORM')),'Three art textures bound to '+key)
        mapping[key]=textures
    for m,k in [('M_S_Tool','Rig'),('M_S_Machine','Rig'),('M_S_Prism','Rig'),('M_S_Foundry','Foundry')]+[('M_S_'+k,k) for k in ('Crew','Cable','Wreck','Mods')]:
        deps=reg.get_dependencies('/Game/Dock07/Surge/'+m,opts) or []
        textures=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/Surge/T_'))
        checked(textures==sorted('T_S_'+k+'_'+s for s in ('BC','NRM','ORM')),'Three art textures bound to '+m)
        mapping[m]=textures
    for m,k in (('M_B_Pistol','T_B_Pistol'),('M_B_Rocket','T_B_Rocket'),('M_B_Fuse','T_S_Crew')):
        deps=reg.get_dependencies('/Game/Dock07/Breakers/'+m,opts) or []
        tex=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/') and '/T_' in str(d))
        checked(tex==sorted(k+'_'+s for s in ('BC','NRM','ORM')),'BC ORM DirectX normal graph '+m)
        mapping[m]=tex
    manifest=set()
    # The CDO loads these paths by key, as well as assets reached from the map.
    import re
    source='\n'.join((P/'Source/Dock07Run'/q).read_text(encoding='utf-8-sig') for q in ('FirstShift.cpp','HarborHUD.cpp'))
    manifest.add('/Game/Dock07/Maps/L_Dock07')
    for block,prefix in re.findall(r'for\(const TCHAR\* Key : \{([^}]+)\}\)\s*\{\s*const FString Path=FString\(TEXT\("(/Game/Dock07/[^"]+)"',source):
        for k in re.findall(r'TEXT\("([^"]+)"\)',block):
            manifest.add(prefix+k)
    for f in re.findall(r'TEXT\("(/Game/Dock07/[^"]+)"\)',source):
        if not f.endswith('_') and '%' not in f:manifest.add(f)
    for i in range(1,59):
        manifest.add('/Game/Dock07/'+('Fireline' if i<=24 else 'Storm' if i<39 else 'Surge')+'/S_F%02d'%i)
    for i in range(59,115):manifest.add('/Game/Dock07/Acoustic/S_A%02d'%i)
    for key in ['Boundary','Deposit','Return','Listen']:manifest.add('/Game/Dock07/Shore/S_E_'+key)
    for cue in json.loads((P/'SourceArt/Dispatch/PortCalls.json').read_text(encoding='utf8')):
        manifest.add('/Game/Dock07/Dispatch/'+Path(cue['file']).stem)
    for key in ['Dump','Host','Agent']:manifest.add('/Game/Dock07/Dispatch/S_D_'+key)
    for key in ['Title','Page0','Page1','Page2','Chart']:manifest.add('/Game/Dock07/Dispatch/T_D_'+key)
    checked(len([n for n in manifest if '/Shore/SM_E_' in n])==13,'Native pickup, salvage pens, outlet and hinged ink lookups')
    for i in range(115,158):manifest.add('/Game/Dock07/Mooring/S_H%d'%i)
    for i in range(197,219):manifest.add('/Game/Dock07/Contact/S_C%d'%i)
    for i in range(158,197):manifest.add('/Game/Dock07/Hammer/S_M%d'%i)
    source=(P/'Source/Dock07Run/FirstShift.cpp').read_text(encoding='utf-8-sig')
    checked('i=DockSFX::DentA;i<=DockSFX::LastCue' in source and 'TEXT("/Game/Dock07/Contact/S_C%d")' in source,'Native contact audio range')
    checked('i=DockSFX::CycleA;i<=DockSFX::SeatedP8' in source and 'TEXT("/Game/Dock07/Hammer/S_M%d")' in source,'Native hammer audio range')
    checked(len([n for n in manifest if '/Rigging/SM_H_' in n])==31 and len([n for n in manifest if '/Mooring/S_H' in n])==43,'Native hardware and Foley lookups')
    checked(len([n for n in manifest if '/Breakers/SM_B_' in n])==14 and len([n for n in manifest if '/Acoustic/S_A' in n])==56,'New viewmodel, projectile and audio paths')
    checked(len([n for n in manifest if '/Surge/SM_S_' in n])==34,'All native operation components are accounted for')
    checked(len([n for n in manifest if '/SM_T_' in n or n.endswith(('SM_B_Pistol_Frame','SM_B_Rocket_Frame'))])==19,'19 Tripo meshes referenced by C++')
    checked(not any('/T_FX_Lens' in n for n in manifest),'Circular sight stamp retired')
    checked(len([n for n in manifest if '/Rescue/' in n])==6,'Six new native mesh lookups')
    checked(len([n for n in manifest if '/Aftermath/SM_X_' in n])==29,'All authored FX models in native lookup')
    checked(all(A.does_asset_exist(n) for n in manifest),'All native lookup paths exist')
    for name in ('Haul','Sea','Trim','Ink','Water'):
        deps=reg.get_dependencies('/Game/Dock07/Quay/M_Q_'+name,opts) or []
        bound=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/Quay/T_'))
        wanted=['T_Q_Trim_NRM'] if name=='Water' else ['T_Q_Ink'] if name=='Ink' else ['T_Q_'+name+'_'+s for s in ('BC','NRM','ORM')]
        checked(bound==wanted,'Quay material dependencies '+name)
        mapping['Quay_'+name]=bound
    deps=reg.get_dependencies('/Game/Dock07/Foundry/M_V_Forge',opts) or []
    maps=sorted(str(d).split('/')[-1] for d in deps if str(d).startswith('/Game/Dock07/'))
    checked(maps==sorted(k+'_'+c for k in ('T_S_Rig','T_V_Forge') for c in ('BC','NRM','ORM')),'Shared signal and label maps, distinct weapon finish')
    mapping['M_V_Forge']=maps
    checked(sum('/Foundry/SM_V_' in n for n in manifest)==14,'Native weapon and impact mesh paths')
    hard=u.AssetRegistryDependencyOptions()
    for k in ('include_hard_package_references','include_game_package_references'):hard.set_editor_property(k,True)
    hard.set_editor_property('include_editor_only_package_references',False)
    queue=list(manifest);closure=set()
    while queue:
        path=queue.pop()
        if path in closure:continue
        closure.add(path)
        queue.extend(str(d) for d in reg.get_dependencies(path,hard) or [] if str(d).startswith('/Game/'))
    checked(len([n for n in closure if '/Aftermath/' in n])==33,'FX materials and both texture dependencies reachable')
    checked(len([n for n in closure if '/Rigging/' in n])==35,'All mechanisms, materials and packed texture dependencies reachable')
    checked(len([n for n in closure if '/Shore/' in n])==19,'All environmental art referenced through the pawn')
    checked(len([n for n in closure if '/Quay/' in n])==25,'Four quay sections, six prop types and matching materials')
    checked(len([n for n in closure if '/Dispatch/' in n])==16,'Menu plates, chart, three opening reads and eight environmental calls')
    checked(sum('/Foundry/' in n for n in closure)==18,'All new weapon files reachable')
    return dict(packages=len(names),missing=sorted(missing),textures=mapping,required=sorted(manifest),runtime=sorted(closure))
def outer_harbor():
    root='/Game/Dock07/Quay/'
    src=P/'SourceArt/Quay'
    plan=json.loads((src/'Plan.json').read_text(encoding='utf8'))
    checked(len(A.list_assets(root,True,False))==25,'Complete quay asset set')
    counts={}
    srv=u.get_default_object(u.StaticMeshEditorSubsystem)
    defs=json.loads((src/'Blocks.json').read_text())|json.loads((src/'Baked.json').read_text())
    surfaces={}
    for name,rec in defs.items():
        mesh=A.load_asset(root+name)
        settings=srv.get_lod_build_settings(mesh,0)
        high=prop(settings,'use_full_precision_u_vs') and prop(settings,'use_high_precision_tangent_basis')
        mats=[label(mesh.get_material(i)) for i in range(len(prop(mesh,'static_materials')))]
        expected=['M_Q_'+k for k in (rec['maps'] if 'maps' in rec else [rec['group']])]
        checked(high and sorted(mats)==sorted(expected) and mesh.get_num_triangles(0)==rec.get('tris',rec.get('reduced')),'UV precision, tangent basis, material set and face count '+name)
        surfaces[name]=dict(full_precision=high,materials=mats)
    for zone,expected in [('Breakers',57),('Intake',142),('Gantry',56),('Bay',0)]:
        name='SM_Q_'+zone
        a=items['D07_A_'+zone]
        mesh=prop(a.get_component_by_class(u.StaticMeshComponent),'static_mesh')
        n=len(prop(prop(prop(mesh,'body_setup'),'agg_geom'),'convex_elems'))
        checked(label(mesh)==name and n==expected and norm(a.get_actor_location())<.05,'Quay sector, hull count and alignment '+zone)
        profile=str(a.get_component_by_class(u.StaticMeshComponent).get_collision_profile_name())
        checked(profile==('NoCollision' if zone=='Bay' else 'BlockAll'),'Explicit collision profile '+zone)
        counts[zone]=n
    painted={}
    for part in ['Baler','Bell','Claw','Shredder','Fork','Skiff']:
        m=A.load_asset(root+'SM_Q_'+part)
        triangles=[m.get_num_triangles(i) for i in range(srv.get_lod_count(m))]
        checked(len(triangles)==4 and triangles[3]<triangles[2]<triangles[1]<triangles[0]<=26000,'Reduced Tripo LODs '+part)
        checked(label(m.get_material(0)) in ('M_Q_Haul','M_Q_Sea'),'Atlas material '+part)
        painted[part]=triangles
    for i,(name,x,y,z,yaw,scale) in enumerate(plan['props']):
        a=items['D07_Q_%02d_%s'%(i,name)]
        c=a.get_component_by_class(u.StaticMeshComponent)
        good=dist(a.get_actor_location(),V(x,y,z))<.05 and abs(a.get_actor_scale3d().x-scale)<.001
        good&=abs((a.get_actor_rotation().yaw-yaw+180)%360-180)<.01
        checked(good and label(prop(c,'static_mesh'))=='SM_Q_'+name and 'NO_COLLISION' in str(c.get_collision_enabled()),'Physical proxy and art transform '+str(i))
    for k in ['Trim','Haul','Sea']:
        for ch in ['BC','ORM','NRM']:
            img=A.load_asset(root+'T_Q_'+k+'_'+ch)
            checked(prop(img,'srgb')==(ch=='BC') and img.blueprint_get_size_x()==4096 and img.blueprint_get_size_y()==(2048 if k=='Sea' else 4096),'Quay 4K surface read '+k+' '+ch)
            compression={'BC':'BC7','ORM':'MASKS','NRM':'NORMALMAP'}[ch]
            checked(compression in str(prop(img,'compression_settings')) and (ch!='NRM' or not prop(img,'flip_green_channel')),'Quay surface encoding '+k+' '+ch)
    for k in ['Title','Page0','Page1','Page2','Chart']:
        img=A.load_asset('/Game/Dock07/Dispatch/T_D_'+k)
        checked(prop(img,'srgb') and img.blueprint_get_size_x()==3840 and img.blueprint_get_size_y()==2160 and
            'BC7' in str(prop(img,'compression_settings')) and 'UI' in str(prop(img,'lod_group')),'4K front end '+k)
    reads=json.loads((P/'SourceArt/Dispatch/Reads.json').read_text(encoding='utf8'))
    calls=json.loads((P/'SourceArt/Dispatch/PortCalls.json').read_text(encoding='utf8'))
    for take in reads+calls:
        sound=A.load_asset('/Game/Dock07/Dispatch/'+Path(take['file']).stem)
        checked(abs(prop(sound,'duration')-take['duration'])<.003 and not prop(sound,'looping') and
            prop(sound,'num_channels')==1 and (take in calls or 1<take['switch']<take['duration']-1),'Voice track '+take['file'])
    for i,pos in enumerate(plan['home']):
        p=V(pos[0],pos[1],101)
        blocked=contact(SL.capsule_trace_single_by_profile(world,p,p+V(0,0,.5),34.,96.,'Pawn',False,[],none,True))
        checked(not blocked and contact(trace(p,p-V(0,0,110),[]))!=None,'Outpost checkpoint '+str(i))
    main=[(-11552,-118),(-10850,20),(-9740,15),(-8931,-43),(-8160,53),(-6900,180),(-6100,124),(-5930,399),
          (-5480,403),(-4580,128),(-3880,-12),(-2220,0),(-1655,-64),(-800,-97),(118,-118)]
    paths={
      'PierLink':main,
      'UpperPress':[main[0],(-11553,-1440),(-11360,-1347),(-10590,-1347),(-9340,-1347),(-8455,-1347),(-8440,-908),(-8440,-526),(-8380,0)],
      'EastBank':[main[4],(-7998,464),(-7998,1211),(-8121,1293),(-8121,1452),(-7330,1452),(-5100,1452),
                  (-4395,1452),(-4090,1184),(-4090,312),main[10]],
      'HighCrane':[main[10],(-3860,-1168),(-3020,-1168),(-1510,-1168),(-735,-1168),(-585,-822),(-515,-605),(-515,-144)],
      'FilterBridge':[(-7710,124),(-7710,-934),(-7000,-913),(-6100,-903),(-6100,-1389),(-5960,-1389),(-6100,-918),(-6100,124)],
      'Shredder':[(-10170,30),(-10170,-586)],
      'Claw':[(-2903,0),(-2903,-673)],
      'GateApproach':[(-516,-950),(-516,-30),(118,-30)],
      'GateReturn':[(-274,1080),(-274,-30),(118,-30)],
      'FilterWest':[(-6100,-916),(-4650,-881),(-4520,-720),(-4490,122)]}
    reports={}
    for name,data in paths.items():
        report=route([(y*.01,x*.01) for x,y in data],plan['decks'])
        reports[name]=report
        checked(report['max_floor_error_cm']<.2 and not report['count'],'Player-sized quay path '+name)
    line_checks=[]
    for i,(x,y,z,yaw) in enumerate(plan['tools']):
        start=V([-10170,-5960,-2903][i],y,165)
        end=V(x-49,y+(33 if i else 0),z+(27 if i else 0))
        hit=contact(trace(start,end,[]))
        line_checks.append([arr(start),arr(end),hit])
        checked(dist(start,end)<=328 and hit is None,'Direct use from walkable deck to panel '+str(i))
    # Static positions, including drone bodies above the filter rail and the narrow passage at the hoist.
    air=[]
    for i,xyz in enumerate([(-10470,16,215),(-9555,201,267),(-8980,131,41),(-6450,464,256),(-5080,392,338),
                           (-5720,-328,304),(-1958,-164,77),(-2510,-28,41),(-2190,321,279)]):
        p=V(*xyz)
        radius=[42,65,34,65,42,42,65,34,65][i]
        h=contact(SL.sphere_trace_single(world,p,p+V(0,0,.5),float(radius),channel,False,[],none,True))
        air.append([arr(p),radius,h])
        checked(h is None,'Drone start volume '+str(i))
    # Shoot between pipes, through steel, then sweep the crawler and player across the same opening.
    rails={'spans':0,'open':0,'steel':0,'projectiles':0,'player':0,'spider':0}
    for kind,x,y,z,x1,y1,z1 in plan['walls']:
        if kind not in ('cut','ledge'):continue
        wide=x1-x>y1-y
        span=max(x1-x,y1-y)
        n=max(1,round(span/192))
        h=z1-z-5
        side=V(0,1,0) if wide else V(1,0,0)
        for j in range(n):
            t=(j+.23)/n
            b=V(x+(x1-x)*(t if wide else .5),y+(y1-y)*(.5 if wide else t),z)
            rails['spans']+=1
            for f in (.34,.76):
                a=b+V(0,0,h*f)
                rails['open']+=contact(trace(a-side*27,a+side*27,[])) is None
                rails['projectiles']+=contact(SL.sphere_trace_single(world,a-side*27,a+side*27,3.,channel,False,[],none,True)) is None
            for level in (11.,h*.5,h):
                a=b+V(0,0,level)
                rails['steel']+=contact(trace(a-side*27,a+side*27,[])) is not None
            a=b+V(0,0,40.5)
            rails['spider']+=contact(SL.sphere_trace_single(world,a-side*64,a+side*64,32.,channel,False,[],none,True)) is not None
            a=b+V(0,0,98)
            rails['player']+=contact(SL.capsule_trace_single_by_profile(world,a-side*64,a+side*64,34.,96.,'Pawn',False,[],none,True)) is not None
    for key,target in (('spans',94),('open',188),('steel',282),('projectiles',188),('player',94),('spider',94)):
        checked(rails[key]==target,'Rail profile '+key+' '+str(rails[key])+'/'+str(target))
    return dict(hulls=counts,surfaces=surfaces,lods=painted,placements=len(plan['props']),paths=reports,panels=line_checks,drone_bodies=air,rails=rails)

def config():
    start=items['D07_Spawn']
    m=items['D07_Drydock'].get_component_by_class(u.StaticMeshComponent)
    name=label(prop(m,'static_mesh'));ms=[label(z) for z in m.get_materials()]
    checked(name=='SM_Run_Pier' and set(ms)=={'M_Reuse','M_Bits','M_Gate','M_Deck','M_Yard'},'Pier and all five sections')
    checked(len([a for a in items.values() if isinstance(a,u.PlayerStart)])==1,'One player start')
    checked(prop(world.get_world_settings(),'default_game_mode')==None,'Level defers to project game mode')
    anchors={}
    for name,coord,scale in [('D07_E1',V(747,-258.5,203.4),1.178),('D07_Refill_1',V(454.8,-557.6,0),.73)]:
        ob=items[name];loc=ob.get_actor_location();size=ob.get_actor_scale3d()
        checked(dist(loc,coord)<.2 and dist(size,V(scale,scale,scale))<.002,'Placement and scale '+name)
        anchors[name]=dict(p=arr(loc),s=arr(size),rotation=arr(ob.get_actor_rotation()))
    lights={}
    for label0 in ('Sun','Sea','Ground'):
        a=items['D07_'+label0]
        src=a.get_component_by_class(u.DirectionalLightComponent)
        lights[label0]=dict(power=val(src,'intensity'),angle=val(src,'light_source_angle'),pose=arr(a.get_actor_rotation()),tint=val(src,'light_color'))
        if label0=='Sun':
            r=a.get_actor_rotation()
            checked(abs(r.pitch+42.84713)<.1 and abs(r.yaw+43.27112)<.1 and abs(lights[label0]['power']-5.78)<.001,'Daylight direction and strength')
    settings=prop(items['D07_Ink'],'settings')
    blends=prop(prop(settings,'weighted_blendables'),'array')
    styles=[prop(layer,'object') for layer in blends if prop(layer,'weight')>0]
    names=[label(style) for style in styles]
    parent={label(style):label(prop(style,'parent')) if isinstance(style,u.MaterialInstance) else label(style) for style in styles}
    checked('M_PP_DockInk' in parent.values() and prop(items['D07_Ink'],'enabled') and prop(items['D07_Ink'],'blend_weight')>0,'Active outline material and parent on ink volume')
    checked(abs(start.get_actor_location().x+11552)<1 and abs(start.get_actor_location().y+118)<1,'Entry point')
    return dict(anchors=anchors,lights=lights,postprocess=names,postprocess_root=parent,level=world.get_name(),spawn=arr(start.get_actor_location()),mesh=label(prop(m,'static_mesh')),materials=ms,
        fog=val(items['D07_WarmHaze'].get_component_by_class(u.ExponentialHeightFogComponent),'fog_density'))
R={'engine':SL.get_engine_version(),'scope':'Offline editor data and static collision queries only. No game, PIE, display capture or input playback.','checks':[]}
checks=R['checks']
try:
    # UE may defer creation of physics bodies until asynchronous mesh compilation finishes.
    SL.execute_console_command(UE.get_editor_world(),'Editor.AsyncStaticMeshCompilation 0')
    assert EL.load_level('/Game/Dock07/Maps/L_Dock07')
    SL.execute_console_command(UE.get_editor_world(),'Editor.AsyncStaticMeshCompilationFinishAll')
    world=UE.get_editor_world();items={o.get_actor_label():o for o in AS.get_all_level_actors()}
    none=u.DrawDebugTrace.NONE;channel=u.TraceTypeQuery.ECC_VISIBILITY
    for name,fn in [('config',config),('quay',outer_harbor),('foundry',lambda:fireline('Foundry')),('inventory',inventory),('fireline',fireline),('storm',lambda:fireline('Storm')),('surge',lambda:fireline('Surge')),('rescue',lambda:fireline('Rescue')),('breakers',lambda:fireline('Breakers')),('acoustic',lambda:fireline('Acoustic')),('aftermath',lambda:fireline('Aftermath')),('rigging',lambda:fireline('Rigging')),('shore',shore),('sounds',remastered),('code',code),('paths',routes),('features',features),('interaction',interaction),('references',refcheck)]:
        try:
            R[name]=fn()
        except Exception as e:
            R[name]={'error':str(e)[:200],'detail':traceback.format_exc()[-720:]};checked(False,name)
    R['passed']=all(x[1] for x in checks)
    log('Offline scene '+str(R['passed'])+' checks='+str(len(checks)))
finally:
    (T/'UE_Static.json').write_text(json.dumps(R,indent=2,ensure_ascii=False),encoding='utf8')
