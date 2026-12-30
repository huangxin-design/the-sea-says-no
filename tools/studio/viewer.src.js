import * as THREE from 'three'
import { GLTFLoader } from 'three/examples/jsm/loaders/GLTFLoader.js'
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js'
import { RoomEnvironment } from 'three/examples/jsm/environments/RoomEnvironment.js'

// One canvas for the whole dock. It is idle until a model or its camera moves.
export function openStudio(canvas, failed) {
 const renderer=new THREE.WebGLRenderer({canvas,alpha:true,antialias:true,powerPreference:'low-power'})
 renderer.outputColorSpace=THREE.SRGBColorSpace
 renderer.toneMapping=THREE.ACESFilmicToneMapping
 renderer.toneMappingExposure=.96
 const scene=new THREE.Scene()
 const camera=new THREE.PerspectiveCamera(29,1,.01,160)
 const controls=new OrbitControls(camera,canvas)
 controls.enablePan=false
 controls.zoomSpeed=.85
 controls.rotateSpeed=.77
 controls.minPolarAngle=.04
 controls.maxPolarAngle=Math.PI-.04
 const room=new RoomEnvironment()
 const generator=new THREE.PMREMGenerator(renderer)
 const studio=generator.fromScene(room,.04)
 scene.environment=studio.texture
 scene.environmentIntensity=.48
 room.dispose()
 generator.dispose()
 const light=(color,power,x,y,z)=>{
    const lamp=new THREE.DirectionalLight(color,power)
    lamp.position.set(x,y,z)
    scene.add(lamp)
 }
 light(0xffefcf,2.32,4,6,4)
 light(0x9accff,1.18,-5,2,1)
 light(0xff985c,2.46,2,3,-5)
 scene.add(new THREE.HemisphereLight(0xe3eefc,0x73513a,.79))
 const loader=new GLTFLoader()
 let pivot=null,originalBox=null,objects=[],nodes=[],serial=0,controller,asset
 let mode='pbr',spread=0,spinning=false,active=false,frame=0
 const draw=()=>{if(pivot && active)renderer.render(scene,camera)}
 const update=()=>{controls.update();draw()}
 function loop(){
    frame=0
    if(!spinning||!active||!pivot)return
    controls.autoRotate=true
    controls.autoRotateSpeed=.85
    update()
    frame=requestAnimationFrame(loop)
 }
 function spin(value){
    spinning=!!value;controls.autoRotate=spinning
    if(frame)cancelAnimationFrame(frame)
    frame=0
    if(spinning)loop()
 }
 function visible(on){
    active=on
    if(!on && frame) {cancelAnimationFrame(frame);frame=0}
    if(on){draw();if(spinning&&!frame)loop()}
 }
 const observer=new IntersectionObserver(([entry])=>visible(entry.isIntersecting))
 observer.observe(canvas)
 function resize(){
    const w=canvas.clientWidth,h=canvas.clientHeight
    if(!w||!h)return
    const changed=Math.abs(camera.aspect-w/h)>.01
    camera.aspect=w/h
    camera.updateProjectionMatrix()
    renderer.setPixelRatio(Math.min(window.devicePixelRatio||1,2,2400/w))
    renderer.setSize(w,h,false)
    if(changed&&pivot)home()
    else draw()
 }
 new ResizeObserver(resize).observe(canvas)
 resize()
 canvas.addEventListener('webglcontextlost',evt=>{evt.preventDefault();spin(false);failed('context')})
 controls.addEventListener('change',draw)
 controls.addEventListener('start',()=>{spin(false);canvas.dispatchEvent(new Event('manual'))})
 function dispose(root){
    const pool=new Set()
    root.traverse(obj=>{
      if(!obj.isMesh)return
      pool.add(obj.geometry)
      const mats=obj.userData.studioMats||[obj.material]
      for(const m of mats){
        pool.add(m)
        for(const link of Object.values(m))if(link?.isTexture)pool.add(link)
      }
    })
    for(const resource of pool){
      if(resource.isTexture)resource.source?.data?.close?.()
      resource.dispose()
    }
 }
 function materials(mesh){
    const normal=mesh.material
    const clay=new THREE.MeshStandardMaterial({color:0xdedbd2,roughness:.65,metalness:.03,side:THREE.DoubleSide})
    const flat=new THREE.MeshBasicMaterial({map:normal.map,side:THREE.DoubleSide,toneMapped:false,alphaTest:normal.alphaTest})
    const surface=new THREE.MeshBasicMaterial({color:0x142c36,side:THREE.DoubleSide,polygonOffset:true,polygonOffsetFactor:1.2,polygonOffsetUnits:1.5,toneMapped:false})
    mesh.userData.studioMats=[normal,clay,flat,surface]
    return {mesh,normal,clay,flat,surface}
 }
 function shade(style){
    mode=style
    for(const row of objects){
      const {mesh,normal,flat,clay,surface}=row
      mesh.visible=!(normal.name==='ink'&&style==='clay')
      mesh.material=({pbr:normal,clay,flat,wire:surface})[style]
      if(style==='wire'&&!row.wire){
        const net=new THREE.MeshBasicMaterial({color:0x79dfd6,wireframe:true,transparent:true,opacity:.63,depthWrite:false,toneMapped:false})
        row.wire=new THREE.Mesh(mesh.geometry,net)
        row.wire.renderOrder=2
        mesh.add(row.wire)
      }
      if(row.wire)row.wire.visible=style==='wire'
    }
    draw()
 }
 const movement=new THREE.Vector3()
 let ratio=1
 function place(value){
    for(const {obj,start,delta}of nodes)obj.position.copy(start).addScaledVector(delta,value)
 }
 function expand(value){
    spread=value
    if(!pivot)return
    place(value)
    const scale=1/(1+value*(ratio-1))
    pivot.scale.setScalar(scale)
    pivot.position.copy(movement).multiplyScalar(-scale*value)
    draw()
 }
 function home(){
    if(!pivot)return
    const [a,b]=asset.start.map(THREE.MathUtils.degToRad)
    const out=new THREE.Vector3(Math.sin(a)*Math.cos(b),Math.sin(b),Math.cos(a)*Math.cos(b))
    const right=new THREE.Vector3(Math.cos(a),0,-Math.sin(a))
    const up=out.clone().cross(right)
    const tan=Math.tan(THREE.MathUtils.degToRad(camera.fov*.5))
    // Fit both endpoints using the real transformed mesh, including off-centre parts.
    function distance(){
      pivot.updateMatrixWorld(true)
      const point=new THREE.Vector3()
      let d=1.5
      for(const {mesh}of objects){
        const v=mesh.geometry.attributes.position
        for(let i=0;i<v.count;i++){
          point.fromBufferAttribute(v,i).applyMatrix4(mesh.matrixWorld)
          const x=Math.abs(point.dot(right))/camera.aspect,y=Math.abs(point.dot(up))
          d=Math.max(d,point.dot(out)+Math.max(x*1.13,y*1.26)/tan)
        }
      }
      return d
    }
    movement.set(0,0,0)
    pivot.position.set(0,0,0)
    pivot.scale.setScalar(1)
    place(0)
    const d=distance()
    ratio=1
    if(nodes.length){
      place(1)
      pivot.updateMatrixWorld(true)
      new THREE.Box3().setFromObject(pivot,true).getCenter(movement)
      pivot.position.copy(movement).multiplyScalar(-1)
      ratio=Math.max(1,distance()/d)
    }
    camera.position.copy(out).multiplyScalar(d)
    controls.target.set(0,0,0)
    controls.minDistance=Math.max(.72,d*.26)
    controls.maxDistance=d*2.25
    expand(spread)
    update()
 }
 async function show(path,info,progress){
    const id=++serial
    if(controller)controller.abort()
    controller=new AbortController()
    const resp=await fetch(path,{signal:controller.signal})
    if(!resp.ok)throw Error('HTTP '+resp.status)
    let bytes
    if(resp.body&&info.bytes){
      const reader=resp.body.getReader(),parts=[]
      let length=0
      while(true){
        const {value,done}=await reader.read()
        if(done)break
        parts.push(value)
        length+=value.length
        if(id===serial)progress(Math.min(.97,length/info.bytes))
      }
      if(length!==info.bytes)throw Error('Size verification failed')
      bytes=await new Blob(parts).arrayBuffer()
    }else bytes=await resp.arrayBuffer()
    if(id!==serial)return false
    const {scene:model}=await loader.parseAsync(bytes,'')
    if(id!==serial){dispose(model);return false}
    if(pivot){scene.remove(pivot);dispose(pivot)}
    objects=[];nodes=[];asset=info
    model.updateMatrixWorld(true)
    originalBox=new THREE.Box3().setFromObject(model,true)
    const scale=2/Math.max(...originalBox.getSize(new THREE.Vector3()).toArray())
    const center=originalBox.getCenter(new THREE.Vector3())
    model.traverse(obj=>{
      if(obj.isMesh)objects.push(materials(obj))
      if(obj.userData.travel)nodes.push({obj,start:obj.position.clone(),delta:new THREE.Vector3().fromArray(obj.userData.travel)})
    })
    const align=new THREE.Group()
    align.add(model)
    align.scale.setScalar(scale)
    align.position.copy(center).multiplyScalar(-scale)
    pivot=new THREE.Group();pivot.add(align);scene.add(pivot)
    pivot.updateMatrixWorld(true)
    home()
    shade(mode)
    if(spinning&&!frame)loop()
    return true
 }
 function steer(x,y,factor=1){
    spin(false)
    const p=new THREE.Spherical().setFromVector3(camera.position)
    p.theta+=x;p.phi=THREE.MathUtils.clamp(p.phi+y,.05,3.09)
    p.radius=THREE.MathUtils.clamp(p.radius*factor,controls.minDistance,controls.maxDistance)
    camera.position.setFromSpherical(p)
    update()
 }
 return {show,spin,expand,steer,home,shade,resize}
}
