// Add new characters in unused slots. Retain the ordering and rasters from the previous build.
const {createCanvas,loadImage,GlobalFonts}=require('@napi-rs/canvas')
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const home=path.join(__dirname,'../..'),s=path.join(home,'Source/Dock07Run')
const map=path.join(s,'Marks.inl'),sheet=path.join(home,'SourceArt/Breakers/T_B_Type.png')
const source=fs.readFileSync(map,'utf8'),prev=source.match(/TEXT\("([^"]+)"\)/)[1]
assert(GlobalFonts.registerFromPath('C:/Windows/Fonts/Alibaba-PuHuiTi-Bold.otf','DockCJK'))
const a=new Set([...prev]);assert(a.size===prev.length)
for(let k of fs.readdirSync(s).filter(x=>x.match(/\.(cpp|h|inl)$/)&&x!=='Marks.inl').sort()){
 const src=fs.readFileSync(path.join(s,k),'utf8')
 for(let group of src.matchAll(/TEXT\("([^"]*)"\)/g))for(let ch of [...group[1]])if(ch.codePointAt(0)>127)a.add(ch)
}
const all=[...a];assert(a.size<=1024)
;(async()=>{
 const c=createCanvas(4096,4096),g=c.getContext('2d')
 const original=await loadImage(sheet);g.drawImage(original,0,0)
 g.textAlign='center';g.font='101px DockCJK';g.fillStyle='#fff'
 for(let i=prev.length;i<all.length;i++){
   let t=all[i],m=g.measureText(t),x=i%32*128+64,y=Math.floor(i/32)*128+64
   let size=m.actualBoundingBoxAscent+m.actualBoundingBoxDescent
   assert(size<118&&size>8&&m.width>23,t)
   g.clearRect(x-64,y-64,128,128)
   g.fillText(t,Math.round(x+(m.actualBoundingBoxLeft-m.actualBoundingBoxRight)*.5),Math.round(y+(m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)*.5))
 }
 if(a.size>prev.length){
    fs.writeFileSync(sheet,c.toBuffer('image/png'))
    fs.writeFileSync(map,source.replace(prev,all.join('')))
 }
 console.log('Baked',a.size,'marks. Added',all.slice(prev.length).join(''))
})().catch(e=>{console.error(e);process.exitCode=1})