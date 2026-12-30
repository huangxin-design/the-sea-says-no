'use strict'
const el=id=>document.getElementById(id)
const string=n=>String(n).padStart(2,'0')
const last=chapters.length
const offline=location.protocol==='file:'
const repo='https://github.com/huangxin-design/the-sea-says-no'
const film='film/stormbreak.mp4'
const current=()=>Math.max(1,Math.min(last,Number(location.hash.slice(1))||1))|0
const make=(node,props,body)=>{
 const e=Object.assign(document.createElement(node),props)
 if(body)e.textContent=body
 return e
}
const src=n=>'brief/p-'+string(n)+'.jpg'
const focusBox=el('focus'),c=el('content'),toc=el('toc')
const fullscreen=async()=>{
 if(document.fullscreenElement)await document.exitFullscreen()
 else await document.documentElement.requestFullscreen()
}
el('full').hidden=!document.fullscreenEnabled
el('full').onclick=fullscreen
document.addEventListener('fullscreenchange',()=>{el('full').textContent=document.fullscreenElement?'退出':'全屏'})
function end(){
 const v=c.querySelector('video')
 if(v){v.pause();v.removeAttribute('src');v.load()}
 c.replaceChildren()
}
function url(code){
 if(code==='HUB')return repo
 if(code==='assets')return offline?'prompts.html':repo+'/blob/main/workshop/assets.md'
 return code.startsWith('#')||!code?'index.html'+code:code
}
function go(code,label){
 const dest=url(code)
 if(/^https:/.test(dest)){
    window.open(dest,'_blank','noopener')
    return
 }
 end()
 el('back').textContent='← 第 '+string(current())+' 页'
 el('subject').textContent=label
 el('expand').href=dest
 if(code==='#watch'){
    const v=make('video',{controls:true,playsInline:true,poster:'photos/entrance.jpg',src:film})
    v.append(make('track',{kind:'captions',label:'中文',srclang:'zh',src:'film/zh.vtt',default:true}),make('track',{kind:'captions',label:'English',srclang:'en',src:'film/en.vtt'}))
    c.append(v)
    v.play().catch(()=>{})
 }else if(['gallery/gate-b.jpg','gallery/gate-a.jpg'].includes(code)){
    el('subject').textContent='07 号入口　/　两轮布景与材质'
    const block=make('div',{id:'compare'})
    block.innerHTML='<div id="gate"><img alt="早期入口" src="gallery/gate-b.jpg"><img alt="分区烘焙后" src="gallery/gate-a.jpg"><i></i><input type="range" min="0" max="100" value="49" aria-label="两轮场景对照"></div><p>左侧为原型，右侧为分区烘焙后。拖动分界线比较门牌与路面。</p>'
    c.append(block)
    el('gate').querySelector('input').oninput=e=>el('gate').style.setProperty('--cut',e.target.value+'%')
 }else if(/\.(webp|jpg)$/.test(code)){
    const photo=make('img',{src:dest,alt:label,className:'photo'})
    photo.onclick=()=>photo.classList.toggle('full')
    c.append(photo)
 }else{
    const pane=make('iframe',{src:dest,title:label,allow:'fullscreen; autoplay'})
    c.append(pane)
 }
 focusBox.showModal()
}
window.addEventListener('message',e=>{
 const target=c.querySelector('iframe')
 if(target&&target.contentWindow===e.source&&e.data==='return-to-pages')focusBox.close()
})
focusBox.onclose=end
el('back').onclick=()=>focusBox.close()
el('index').onclick=()=>{
 if(!el('list').children.length)chapters.forEach((entry,i)=>{
    const btn=make('button',{onclick:()=>{toc.close();show(i+1)}})
    btn.append(make('img',{alt:'',loading:'lazy',src:src(i+1),width:512,height:288}),string(i+1)+'　 '+entry.short)
    el('list').append(btn)
 })
 for(const [i,item]of [...el('list').children].entries())item.toggleAttribute('aria-current',i+1===current())
 toc.showModal()
 el('list').children[current()-1].focus()
}
el('return').onclick=()=>toc.close()
function show(n){
 if(n<1||n>last)return
 history.replaceState(null,'','#'+n)
 const entry=chapters[n-1],note=el('transcript')
 el('prev').disabled=n===1
 el('next').disabled=n===last
 el('page').textContent=string(n)
 el('key').textContent=entry.key[0]+' ↗'
 el('key').onclick=()=>go(entry.key[1],entry.key[0])
 el('areas').replaceChildren()
 el('sheet').src=src(n)
 el('sheet').alt=entry.short
 el('message').textContent=string(n)+' / '+last+'　'+entry.short
 document.title=entry.short+' · 大海拒收 · '+string(n)+' / '+last
 for(const [route,title,x,y,w,h] of entry.links){
   const btn=make('button',{title,onclick:()=>go(route,title)})
   btn.setAttribute('aria-label',title)
   Object.assign(btn.style,{left:x+'%',top:y+'%',width:w+'%',height:h+'%'})
   el('areas').append(btn)
 }
 note.replaceChildren()
 entry.text.forEach(([tag,line])=>note.append(make(tag,{},line)))
 const actions=make('div',{className:'actions'})
 for(const [k,l]of entry.more)actions.append(make('button',{onclick:()=>go(k,l)},l+' ↗'))
 note.append(actions,make('a',{href:'index.html'},'打开作品展厅'),make('a',{href:el('pdf').getAttribute('href'),target:'_blank',rel:'noopener'},'下载项目册 PDF'))
 window.scrollTo(0,0)
}
el('prev').onclick=()=>show(current()-1)
el('next').onclick=()=>show(current()+1)
window.onhashchange=()=>show(current())
document.onkeydown=e=>{
 if(toc.open||focusBox.open||e.ctrlKey||e.metaKey||e.altKey)return
 if(['ArrowRight','PageDown'].includes(e.key))show(current()+1)
 else if(['ArrowLeft','PageUp'].includes(e.key))show(current()-1)
 else if(e.key==='Home')show(1)
 else if(e.key==='End')show(last)
 else if(e.key==='f'&&document.fullscreenEnabled)fullscreen()
 else if(e.key==='m')el('index').click()
 else return
 e.preventDefault()
}
let touch
el('canvas').addEventListener('touchstart',e=>{touch=e.touches.length===1?e.touches[0]:null},{passive:true})
el('canvas').addEventListener('touchend',e=>{
 if(!touch||e.touches.length||window.visualViewport?.scale>1.05)return
 const t=e.changedTouches[0],dx=t.clientX-touch.clientX,dy=t.clientY-touch.clientY
 if(Math.abs(dx)>Math.max(55,2*Math.abs(dy))){if(e.cancelable)e.preventDefault();show(current()+Math.sign(-dx))}
 touch=null
},{passive:false})
show(current())
