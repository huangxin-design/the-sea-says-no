const $=s=>document.getElementById(s)
const en=document.documentElement.lang==='en'?1:0,t=(a,b)=>en?b:a
const groups={
 all:t('全部','All'),play:t('试玩','Windows'),film:t('实机与影片','Film & stills'),build:t('UE 工程','UE core'),
 assets:t('制作原件','Source assets'),studio:t('渲染图','Render passes'),review:t('评审图','Reviews'),
 archive:t('开发档案','Development'),verify:t('校验','Checksums')
}
const notes={
 play:t('解压整包后，手动打开 Dock07_Windows / Dock07Run.exe。','Extract the full ZIP, then manually open Dock07_Windows / Dock07Run.exe.'),
 film:t('实机来自作者录制的 v0.5.6 和更早版本。制作纪实有中英文两版。','Author captures are from v0.5.6 and earlier. The making-of has Mandarin and English editions.'),
 build:t('UE-01 到 UE-05 合在同一目录。第一个包中有 .uproject 和制作脚本。','Extract UE-01 to UE-05 into one folder. The first pack includes the .uproject and source scripts.'),
 assets:t('UE-06 是 Tripo 初模，UE-07 是 Blender 文件，UE-08 是 FBX。贴图在 UE-09 至 UE-12。','UE-06 holds Tripo outputs, UE-07 Blender files and UE-08 FBXs. Textures span UE-09 through UE-12.'),
 studio:t('Blender 离线静帧，带透明背景。装配版展示局部拆解。','Transparent Blender renders. The assemblies include exploded views.'),
 review:t('项目制作期间保留的静态画面与声音对照。五个压缩包合在一起可还原 Review 目录。','Offline visual and audio studies. The five packs restore the full Review folder.'),
 archive:t('历史资料按制作阶段分组，部分专题跨包。请用上方搜索定位原始路径。','Earlier materials by production stage. Some studies span two packs. Search for the original path above.'),
 verify:t('用于逐一核对还原后的工程文件。完整发布包的 SHA-256 汇总在页尾。','Verify files inside the restored UE project. Individual archive checksums are linked at the bottom.')
}
const read=path=>fetch('catalog/'+path+'.json').then(res=>{if(!res.ok)throw Error(res.status);return res.json()})
const [release,index,live]=await Promise.all(['downloads','members','live'].map(read))
const sum=items=>items.reduce((s,x)=>s+x.size,0)
const bytes=n=>n>=1e9?(n/1e9).toFixed(2)+' GB':n>=1e6?(n/1e6).toFixed(1)+' MB':n>=1000?Math.round(n/1000)+' KB':n+' B'
const escape=s=>s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;')
const records=release.assets
const ready=x=>live.ready.includes(x.name)
const count=records.filter(ready).length
const where=()=>Object.hasOwn(groups,location.hash.slice(1))?location.hash.slice(1):'all'
$('summary').textContent=count===records.length?`${count} ${t('项可下载','downloads')}　/　${bytes(sum(records))}　/　SHA-256`:`${count} / ${records.length} ${t('项已公开，其余仍在上传校验','available, remaining uploads in progress')}`
$('types').innerHTML=Object.entries(groups).map(([key,label])=>`<button data-group="${key}">${label}</button>`).join('')
$('types').onclick=e=>{
 const id=e.target.dataset.group
 if(!id)return
 history.replaceState(null,'','#'+id)
 display()
}
function display(){
 const group=where(),term=$('query').value.toLowerCase().trim()
 $('lang').hash=location.hash
 $('lang').search=term?'?q='+encodeURIComponent($('query').value):''
 $('sub').textContent=groups[group]
 $('note').textContent=notes[group]||t('点开「明细」可查看 SHA-256、原始路径和每个文件的大小。','Expand an entry for its SHA-256, original file paths and sizes.')
 document.querySelectorAll('[data-group]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.group===group)))
 const included=[]
 const rows=[]
 for(let r of records){
   if(group!=='all'&&group!==r.group)continue
   const members=index[r.name]||[]
   const hits=term?members.filter(m=>m[0].toLowerCase().includes(term)):members
   if(!hits.length&&![r.name,...r.title].some(n=>n.toLowerCase().includes(term)))continue
   included.push(r)
   const content=hits.length?hits:members
   const title=term&&hits.length?t(`匹配 ${hits.length} 项`,`${hits.length} matches`):t('明细','Details')
   const listing=content.length?`<ul class="paths">${content.map(([f,n])=>`<li><span>${escape(f)}</span><b>${bytes(n)}</b></li>`).join('')}</ul>`:''
   const button=ready(r)?`<a class="primary" href="${release.base}${r.name}">${bytes(r.size)} ↓</a>`:`<span class="pending">${t('待发布','Pending')}</span>`
   rows.push(`<article><div><div><h3>${r.title[en]}</h3><small class="mono">${r.name} ${r.count?'　·　'+r.count+' '+t('项','files'):''}</small></div>${button}</div>
   <details ${term&&hits.length?'open':''}><summary>${title}　/　SHA-256</summary><div class="codes"><div class="hash"><code>${r.sha256}</code><button data-copy="${r.sha256}">${t('复制','Copy')}</button></div>${listing}</div></details></article>`)
 }
 $('match').textContent=included.length+'　/　'+bytes(sum(included))
 $('files').innerHTML=rows.join('')||`<p class="empty">${t('没有匹配项。可切换到“全部”或试试文件名。','No matches. Try All or another filename.')}</p>`
}
$('query').oninput=display
$('clear').onclick=()=>{$('query').value='';history.replaceState(null,'',location.pathname+'#all');display();$('query').focus()}
$('files').onclick=async e=>{
 const b=e.target
 if(!b.dataset.copy)return
 try{
  await navigator.clipboard.writeText(b.dataset.copy)
  b.textContent=t('已复制','Copied')
 }catch{
  const range=document.createRange();range.selectNodeContents(b.previousElementSibling)
  const selection=window.getSelection();selection.removeAllRanges();selection.addRange(range)
 }
}
window.onhashchange=display
$('query').value=new URLSearchParams(location.search).get('q')||''
display()

if(window.self!==window.top)document.addEventListener('keydown',e=>{
 if(e.key==='Escape'&&!document.querySelector('dialog[open]')&&!document.fullscreenElement)window.parent.postMessage('return-to-pages','*')
})
