const $ = s=>document.getElementById(s)
const list = s=>[...document.querySelectorAll(s)]
const en = document.documentElement.lang==='en'?1:0
const t = (zh,uk)=>en?uk:zh
const txt = pair=>pair[en]
const pages=t('files.html','files-en.html')
const get = (name)=>'https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/'+name
const scroll = el=>el.scrollIntoView({block:'start'})
const size = n=>(n/1e6).toFixed(1)+' MB'
const comma = n=>n.toLocaleString('en-US')
const number = n=>String(n).padStart(2,'0')
const stamp = seconds=>number(Math.floor(seconds/60))+':'+number(Math.floor(seconds%60))
const by = (s,fn)=>list(s).forEach(e=>e.onclick=()=>fn(e))
const select = (s,active)=>list(s).forEach(b=>b.setAttribute('aria-pressed',String(active(b))))
const link = (id,text)=>`<button data-to="${id}">${text} ↗</button>`
const metric = rows=>`<div class="meter">${rows.map(([n,v])=>`<div><small>${n}</small><b>${v}</b></div>`).join('')}</div>`
const player=$('player')
const dialog=$('lightbox')
const large=$('large')
const foot=$('lightfoot')
let activeAudio=null,stillIndex=-1
function resetSound(){
  player.pause()
  if(activeAudio){
    activeAudio.classList.remove('playing')
    activeAudio.setAttribute('aria-pressed','false')
    activeAudio.querySelectorAll('i').forEach(e=>e.classList.remove('played'))
  }
  activeAudio=null
}
player.onended=resetSound
player.ontimeupdate=()=>{
 if(!activeAudio||!player.duration)return
 const pct=player.currentTime/player.duration
 activeAudio.querySelectorAll('i').forEach((e,i)=>e.classList.toggle('played',i/120<pct))
}
async function playSound(node){
 const same=activeAudio===node
 resetSound()
 if(same)return
 activeAudio=node
 player.src='sound/'+node.dataset.clip+'.wav'
 activeAudio.classList.add('playing')
 activeAudio.setAttribute('aria-pressed','true')
 try{await player.play()}catch(e){if(e.name!=='AbortError'){resetSound();node.querySelector('time').textContent=t('重试','Retry')}}
}
function open(label,body,footer=''){
 resetSound()
 $('caption').textContent=label
 large.innerHTML=body
 foot.innerHTML=footer
 if(!dialog.open)dialog.showModal()
}
function release(){
 if(location.hash==='#watch'||location.hash.startsWith('#shot/'))history.replaceState(null,'','#film')
 if(location.hash.startsWith('#process/'))history.replaceState(null,'','#model/'+current.id)
 stillIndex=-1
 const v=large.querySelector('video')
 if(v){v.pause();v.removeAttribute('src');v.load()}
 large.replaceChildren()
 foot.replaceChildren()
}
dialog.onclose=release
$('close').onclick=()=>dialog.close()
dialog.onclick=e=>{if(e.target===dialog){
 const box=dialog.getBoundingClientRect()
 if(e.clientX<box.left||e.clientX>box.right||e.clientY<box.top||e.clientY>box.bottom)dialog.close()
}}
function reel(){
 const source='film/stormbreak.mp4'
 const tracks=`<track kind="captions" label="中文" srclang="zh" src="film/zh.vtt" ${en?'':'default'}><track kind="captions" label="English" srclang="en" src="film/en.vtt" ${en?'default':''}>`
 open(t('实机剪辑 · 作者录制 v0.5.6','Gameplay reel · Author capture v0.5.6'),
  `<video controls playsinline preload="auto" poster="photos/entrance.jpg" src="${source}">${tracks}</video>`,
  `<small>huangxin-design　 /　 01:00　 /　 CC　中文 + EN</small><a href="${get('Stormbreak-Gameplay-60s-CC.mp4')}">${t('下载完整版','Download')} · 1080p60 ↓</a>`)
 large.querySelector('video').play().catch(()=>{})
}
by('[data-play]',reel)
function plate(path,title){
 open(title,`<img src="${path}" alt="">`,`<a href="${path}" target="_blank" rel="noopener">${t('查看原尺寸','Full resolution')} ↗</a><a href="${path}" download>${t('保存图像','Save image')} ↓</a>`)
}
$('menu').onclick=()=>$('menu').setAttribute('aria-expanded',String($('nav').classList.toggle('open')))
$('nav').onclick=()=>{
 $('nav').classList.remove('open');$('menu').setAttribute('aria-expanded','false')
}
const navObserver=new IntersectionObserver(entries=>{
 for(const entry of entries)if(entry.isIntersecting)list('#nav a').forEach(a=>a.classList.toggle('active',a.hash==='#'+entry.target.id))
},{rootMargin:'-10% 0px -58% 0px'})
list('main section').forEach(s=>navObserver.observe(s))
$('lang').onclick=()=>{$('lang').hash=location.hash}
const loadJSON=p=>fetch(p).then(r=>{if(!r.ok)throw Error(r.status+' '+p);return r.json()})
const [{items,zones,arms,frames},tracks]=await Promise.all([loadJSON('guide.json'),loadJSON('sound/tracks.json')])
const find=id=>items.find(m=>m.id===id)
function sound(k,title){
 const clip=tracks[k]
 return `<button type="button" class="player" data-clip="${k}" aria-pressed="false"><span class="start"><b class="play"></b></span><span class="clip">${title}</span><span class="wave" aria-hidden="true">${clip.peaks.map(h=>`<i style="height:${Math.max(4,h)}%"></i>`).join('')}</span><time>${clip.seconds.toFixed(1)} s</time></button>`
}
function shot(i){
 stillIndex=(i+frames.length)%frames.length
 const row=frames[stillIndex]
 const path='photos/'+row.id+'.jpg'
 const footer=`<div class="arrows"><button id="prev" aria-label="${t('上一张','Previous')}">←</button><small class="mono">${number(stillIndex+1)} / ${frames.length}</small><button id="next" aria-label="${t('下一张','Next')}">→</button></div><a href="${path}" target="_blank">1920 × 1080 ↗</a><a href="${get('Stormbreak-Frames-1080p-PNG.zip')}">${t('下载全套 PNG','All PNGs')} ↓</a>`
 open(`${txt(row.name)}　 /　${stamp(row.time)} · v0.5.6`,`<img src="${path}" alt="${txt(row.name)}">`,footer)
 $('prev').onclick=()=>shot(stillIndex-1)
 $('next').onclick=()=>shot(stillIndex+1)
}
dialog.addEventListener('keydown',e=>{
 if(stillIndex>=0&&['ArrowRight','ArrowLeft'].includes(e.key)){e.preventDefault();shot(stillIndex+(e.key==='ArrowRight'?1:-1))}
})
$('showframes').onclick=()=>shot(0)
$('stills').innerHTML=[14,0,9,10,18].map(i=>{
 const row=frames[i]
 return `<button data-shot="${i}"><img src="photos/${row.id}.jpg" alt="${txt(row.name)}" loading="lazy" width="1920" height="1080"><span class="index">${stamp(row.time)}</span></button>`
}).join('')
by('[data-shot]',e=>shot(Number(e.dataset.shot)))

// The gallery works as a still-image exhibit first. WebGL is loaded on entry.
let current,style='pbr',studio,webPromise,failed=false,inView=false,requested=0,spinning=false
const stage=$('stage')
const assetPath=m=>(m.group?'models/':'builds/')+m.id+'.glb'
function spin(on){
 spinning=on
 $('spin').setAttribute('aria-pressed',String(on))
 studio?.spin(on)
}
function setGroup(id){
 const categories=[t('整组装配','Assemblies'),t('生物与机体','Creatures & bots'),t('枪身与模组','Receivers & mods'),t('港机与道具','Harbour props')]
 $('filters').innerHTML=categories.map((label,k)=>`<button data-group="${k}" aria-pressed="${id===k}">${label}<small>${items.filter(m=>m.group===k).length}</small></button>`).join('')
 $('shelf').innerHTML=items.filter(m=>m.group===id).map(m=>`<button data-load="${m.id}" class="sample" aria-pressed="${m.id===current?.id}"><img src="badges/${m.id}.webp" alt="" loading="lazy"><span>${txt(m.name)}</span></button>`).join('')
 by('[data-group]',b=>setGroup(+b.dataset.group))
 by('[data-load]',b=>choose(b.dataset.load,true))
}
function metrics(m){
 return metric(m.group?[
  [t('原始面数','Original'),comma(m.original)],[t('游戏面数','In game'),comma(m.mesh)],[t('减面率','Reduction'),(100-100*m.mesh/m.original).toFixed(1)+'%']
 ]:[
  [t('装配节点','Nodes'),m.nodes],[t('三角面','Triangles'),comma(m.mesh)],[t('网格文件','Mesh files'),m.sources.length]
 ])
}
function still(){
 const k=current.id
 let tail=''
 if(style==='clay')tail='-clay'
 else if(current.group&&style==='flat')tail='-color'
 else if(!current.group&&+$('spread').value>50)tail='-parts'
 $('study').src='plates/'+k+tail+'.webp'
 $('study').alt=txt(current.name)
}
function lost(){
 failed=true
 stage.classList.remove('ready')
 $('loading').textContent=t('静态预览 · 可下载 GLB','Still preview · GLB available')
 $('surface').hidden=true
 $('transport').hidden=true
 list('[data-shade]').forEach(b=>b.disabled=b.dataset.shade==='wire'||(!current.group&&b.dataset.shade==='flat'))
 if(style==='wire'||(style==='flat'&&!current.group))shade('pbr')
 still()
}
async function draw(){
 if(!inView||failed)return
 const ticket=++requested,m=current
 $('loading').textContent=t('准备模型','Loading')+'　'+size(m.bytes)
 try{
    webPromise??=import('./viewer.js').then(api=>api.openStudio($('surface'),lost))
    studio=await webPromise
    if(ticket!==requested)return
    studio.shade(style);studio.expand(+$('spread').value/100)
    const loaded=await studio.show(assetPath(m),m,p=>{
      if(ticket===requested)$('loading').textContent='3D　'+Math.floor(p*100)+'%'
    })
    if(ticket!==requested||!loaded||failed)return
    stage.classList.add('ready')
    $('loading').textContent=''
 }catch(e){
    if(ticket!==requested||e.name==='AbortError')return
    if(!studio){lost();return}
    $('loading').innerHTML=`<button type="button">${t('重试 3D','Retry 3D')} ↻</button>`
    $('loading').querySelector('button').onclick=draw
 }
}
function choose(id,target=false){
 const m=find(id)
 if(!m)return
 const other=m.link.map(key=>link(key,txt(find(key).name))).join('')
 const atlas=m.group?`<button class="trail" data-history="${m.id}">${t('提示词与制作单','Prompt & process')} ↗</button>`:''
 const inset=`<button data-pic="${m.scene}.jpg" data-title="${txt(m.name)}" class="inset"><img src="${m.scene}.jpg" loading="lazy" alt=""><span><small>${m.scene.startsWith('photos/')?t('v0.5.6 实机','v0.5.6 gameplay'):t('项目离线评审','Offline review')}</small>${t('看项目画面','View context')}　↗</span></button>`
 $('model-info').innerHTML=`<span class="tag">${number(items.indexOf(m)+1)} / ${items.length}　·　${m.group?'TRIPO H3.5':'ASSEMBLY'}　·　${size(m.bytes)}</span><h3>${txt(m.name)}</h3><p>${txt(m.note)}</p>${metrics(m)}${inset}<div class="bits">${atlas}${other}${m.group?`<a href="${pages}?q=${encodeURIComponent(m.raw)}#assets">${t('原版 GLB','Raw GLB')} ↗</a>`:''}<a href="${pages}${m.group?'?q='+encodeURIComponent(m.sources[0].split('/').pop().replace(/\.fbx$/,'')):''}#assets">${m.group?'FBX':t('工程原件','Source assets')} ↗</a></div>`
 $('getmodel').href=assetPath(m)
 $('getmodel').download=m.id+'.glb'
 $('surface').setAttribute('aria-label',txt(m.name)+t(' · 拖动旋转，滚轮缩放',' · Drag to orbit, scroll to zoom'))
 current=m
 stage.classList.remove('ready')
 $('explode').hidden=!!m.group
 spin(false);setGroup(m.group);spread(0)
 if(failed)lost()
 else draw()
 if(target){
    history.replaceState(null,'','#model/'+m.id)
    scroll($('desk'))
 }
}
function spread(p){
 $('spread').value=p
 $('pull').textContent=p>50?t('合拢 ↙','Collapse ↙'):t('拆解 ↗','Explode ↗')
 studio?.expand(p/100)
 still()
}
function shade(s){
 style=s
 select('[data-shade]',b=>b.dataset.shade===style)
 studio?.shade(s)
 still()
}
$('surface').addEventListener('manual',()=>spin(false))
$('surface').onkeydown=e=>{
 const actions={ArrowLeft:[-.16,0],ArrowRight:[.16,0],ArrowUp:[0,-.12],ArrowDown:[0,.12],'+':[0,0,.83],'=':[0,0,.83],'-':[0,0,1.2]}
 if(e.key in actions){e.preventDefault();spin(false);studio?.steer(...actions[e.key])}
 else if(e.key==='0')$('home').click()
}
by('[data-shade]',b=>shade(b.dataset.shade))
$('spread').oninput=e=>spread(+e.target.value)
$('pull').onclick=()=>spread(+$('spread').value>50?0:100)
$('spin').onclick=()=>spin(!spinning)
$('home').onclick=()=>{spin(false);spread(0);studio?.home()}
$('zoomin').onclick=()=>{spin(false);studio?.steer(0,0,.83)}
$('zoomout').onclick=()=>{spin(false);studio?.steer(0,0,1.2)}
$('fullscreen').hidden=!document.fullscreenEnabled
$('fullscreen').onclick=async()=>document.fullscreenElement?document.exitFullscreen():stage.requestFullscreen()
$('copyperma').onclick=async()=>{
 const addr=location.href.split('#')[0]+'#model/'+current.id
 try{
  await navigator.clipboard.writeText(addr)
  $('copyperma').textContent=t('已复制 ✓','Copied ✓')
  setTimeout(()=>$('copyperma').textContent=t('复制链接','Copy link'),1900)
 }catch{open(t('模型链接','Model link'),`<input class="share" readonly value="${addr}">`);large.querySelector('input').select()}
}
const begin=new IntersectionObserver(([entry])=>{
 if(entry.isIntersecting&&!inView){
    inView=true;draw();begin.disconnect()
 }
},{rootMargin:'140px'})

let origins
async function processSheet(id){
 const m=find(id)
 if(!m?.group)return
 let src
 try{
   origins??=await loadJSON('provenance.json')
   src=origins[id]
 }catch{
   open(txt(m.name),`<a class="primary" href="provenance.json">${t('打开原始索引','Open source index')} ↗</a>`)
   return
 }
 const fig=(path,what)=>`<a href="${path}" target="_blank" rel="noopener"><img src="${path}" alt="${what}"><b>${what} ↗</b></a>`
 const cards=fig('thumbs/'+id+'.webp',t('01　Tripo 预览','01　Tripo preview'))+
    fig('plates/'+id+'-clay.webp',t('02　减面白模','02　Reduced mesh'))+
    fig('plates/'+id+'-color.webp',t('03　底色','03　Base colour'))+
    fig('plates/'+id+'.webp',t('04　Blender 渲染','04　Blender PBR'))
 const path=(label,token,group)=>`<a href="${pages}?q=${encodeURIComponent(token)}#${group}">${label} ↗</a>`
 const links=[path(t('Tripo 初模','Tripo GLB'),m.raw,'assets'),path('FBX',src.mesh,'assets'),path(src.material,src.material,'assets'),path('UE5',src.ue,'build'),path(t('制作计划','Original brief'),src.brief,'all')]
 open(`${txt(m.name)}   /   ${t('制作单','Production sheet')}`,
    `<div class="history"><div class="stages">${cards}</div>
    <div class="record"><div><h3>Tripo H3.5　/　${t('原始提示词','Original prompt')}</h3><p lang="en" id="original"></p></div>
    <div><h3>${t('几何与贴图','Geometry and maps')}</h3><p>${txt(m.note)}</p>${metrics(m)}
    <p class="mono">${comma(m.rays)} AO　/　${src.map_size.join(' × ')}　/　${src.material.split('/')[1]}</p></div></div></div>`,
    `<div class="bits paths">${links.join('')}</div><button class="under" id="focus-model">${t('立体查看','View in 3D')} ↗</button>`)
 $('original').textContent=src.text
 $('focus-model').onclick=()=>{dialog.close();choose(id,true)}
 dialog.scrollTop=0
}

// Use matching camera passes from the same reduced geometry.
let specimen='guard',pass='clay'
function compare(){
 $('before').src='plates/'+specimen+'-'+pass+'.webp'
 $('before').alt=pass==='clay'?t('白模','Clay render'):t('底色','Base colour')
 select('[data-pass]',b=>b.dataset.pass===pass)
}
by('[data-pass]',b=>{pass=b.dataset.pass;compare()})
function lab(key){
 const m=find(key)
 select('[data-spec]',b=>b.dataset.spec===key)
 $('after').src='plates/'+m.id+'.webp'
 specimen=key
 compare()
 const links=['BC','ORM','NRM'].map((code,i)=>{
   const label=[t('底色','Base colour'),t('遮蔽 / 粗糙 / 金属','AO / rough / metal'),t('法线 GL','Normal GL')][i]
   const path=`plates/${m.id}-${code}.webp`
   return `<button data-pic="${path}" data-title="${label}"><img src="${path}" alt="" loading="lazy"><span>${label}</span></button>`
 }).join('')
 $('technical').innerHTML=`<h3>${txt(m.name)}</h3>${metrics(m)}<p>${t('贴图组','Set')} <b class="mono">${m.material.split('/')[1]}</b><br>${comma(m.rays)} ${t('次局部遮蔽取样。下方为该部件的贴图预览。','occlusion samples. Select a texture below for a closer look.')}</p><div class="materials">${links}</div><div class="bits"><button data-history="${key}">${t('提示词与制作单','Prompt & process')} ↗</button>${link(key,t('查看三维','Open 3D'))}</div>`
}
$('wipe').oninput=e=>$('compare').style.setProperty('--split',e.target.value+'%')
$('specimens').innerHTML=['guard','spider','pistol','fork','mill'].map((key,i)=>`<button data-spec="${key}">${[t('盾手','Guard'),t('裂线蛛','Spider'),'P8',t('叉车','Forklift'),t('绞线兽','Winch')][i]}</button>`).join('')
by('[data-spec]',b=>lab(b.dataset.spec))
lab('guard')

function zone(i){
 resetSound()
 const z=zones[i]
 select('[data-place]',el=>+el.dataset.place===i)
 $('zonepic').innerHTML=`<button class="proof" data-plate="${z.picture}"><img loading="lazy" src="${z.picture}.jpg" alt="${txt(z.name)}"><span>${number(i+1)}　 /　${txt(z.name)} ↗</span></button>`
 const rate=z.count?t(`驻点 ${z.count}　 /　 接战上限 ${z.cap}　 /　 同时预警 ${z.attack}`,`${z.count} SENTRIES　·　${z.cap} ACTIVE　·　${z.attack} WIND-UPS`):t('三座中继　 /　 三种幼蟹','3 RELAYS　·　3 CRAB DRONES')
 $('zone').innerHTML=`<span class="tag">${rate}</span><h3>${txt(z.title)}</h3><p>${txt(z.text)}</p><div class="radio">${sound(z.cue,t('港务广播','Port radio'))}<p class="trans">“${txt(z.radio)}”</p></div><button class="under" data-to="${z.ex}">${t('立体查看','Inspect in 3D')} · ${txt(find(z.ex).name)} ↗</button>`
}
$('pins').innerHTML=zones.map((z,i)=>`<button class="pin mono" data-place="${i}" style="left:${z.x}%" aria-label="${txt(z.name)}">${number(i+1)}</button>`).join('')
$('zones').innerHTML=zones.map((z,i)=>`<button data-place="${i}">${txt(z.name)}</button>`).join('')
by('[data-place]',b=>zone(+b.dataset.place))
function arm(i){
 resetSound()
 const a=arms[i],m=find('arm-'+a.code)
 select('[data-arm]',b=>+b.dataset.arm===i)
 const info=metric([[t('基础弹量','Base capacity'),a.mag],[t('基础间隔','Interval'),a.interval+' ms'],[t('弱点倍率','Weak point'),'×'+a.weak]])
 $('weapon').innerHTML=`<div class="weapon-pic"><span class="designation">${a.code.toUpperCase()}</span><img src="plates/${m.id}.webp" loading="lazy" alt="${txt(m.name)}"><button data-to="${m.id}" class="under">${t('拆开这把枪','Inspect parts')}　↗</button></div><div class="gun-data">${info}</div>`
 $('sounds').innerHTML=`<span class="tag">${txt(a.type)}</span><h3>${txt(m.name)}</h3><div class="listen">${sound('gun'+i,t('开火与换弹','Fire + reload'))}<p>${txt(a.action)}</p></div><div class="listen">${sound('hit'+i,t('命中反馈','Impact'))}<p>${txt(a.hit)}</p></div><small>${t('获取位置','Found at')}　/　${txt(a.find)}</small>`
}
$('gun-tabs').innerHTML=arms.map((a,i)=>`<button data-arm="${i}">${a.code.toUpperCase()}</button>`).join('')
by('[data-arm]',b=>arm(+b.dataset.arm))
document.addEventListener('click',event=>{
 const el=event.target.closest('button')
 if(!el)return
 const d=el.dataset
 if(d.to){resetSound();choose(d.to,true)}
 if(d.history)processSheet(d.history)
 if(d.plate)plate(d.plate+'.jpg',el.textContent.replace('↗','').trim()||el.querySelector('img').alt)
 if(d.pic)plate(d.pic,d.title)
 if(d.clip)playSound(el)
})
function route(){
 const [dest,id]=location.hash.slice(1).split('/')
 const model=(dest==='model'||dest==='process')&&find(id)
 if(model||!current)choose(model?model.id:'carrier')
 const index=dest==='gun'?arms.findIndex(a=>a.code===id):0
 arm(Math.max(0,index))
 zone(dest==='port'&&zones[+id-1]?Number(id)-1:0)
 if(dest==='lab'&&list('[data-spec]').some(b=>b.dataset.spec===id)){
   lab(id)
   for(const pic of [$('before'),$('after')]){pic.fetchPriority='high';pic.loading='eager'}
 }
 if(dest==='process'&&model?.group)processSheet(id)
 if(dest==='receipt')requestAnimationFrame(()=>scroll($('receipt')))
 if(dest==='watch'){reel();return}
 if(dest==='shot'&&frames[+id-1]){shot(+id-1);return}
 const el={model:'desk',process:'desk',gun:'guns',port:'map',lab:'making'}[dest]
 if(el)requestAnimationFrame(()=>scroll($(el)))
}
route()
begin.observe(stage)
window.addEventListener('hashchange',()=>{if(location.hash.includes('/')||location.hash==='#watch')route()})

if(window.self!==window.top)document.addEventListener('keydown',e=>{
 if(e.key==='Escape'&&!document.querySelector('dialog[open]')&&!document.fullscreenElement)window.parent.postMessage('return-to-pages','*')
})
