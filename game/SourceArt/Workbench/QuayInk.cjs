// Screen-print master used by the actual dock geometry. All text is rasterized into one masked sheet.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createCanvas,GlobalFonts,Path2D}=require('@napi-rs/canvas')
for(const [f,name] of [['Alibaba-PuHuiTi-Heavy.otf','QuayHeavy'],['Alibaba-PuHuiTi-Bold.otf','QuayBold'],['consolab.ttf','QuaySerial']])
  assert(GlobalFonts.registerFromPath('C:/Windows/Fonts/'+f,name))
const dir=path.join(__dirname,'../Quay'),c=createCanvas(4096,4096),g=c.getContext('2d')
const bone='#f9deab',amber='#ffaf24',grey='#20222c',aqua='#8af9d9',black='#221817',rust='#9f2f19',green='#075551'
let seed=4563;function u(){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return seed/4294967296}
function rect(x,y,w,h,col){g.fillStyle=col;g.fillRect(x,y,w,h)}
function path0(d,col){g.fillStyle=col;g.fill(new Path2D(d))}
function txt(s,x,y,h,col,max,family='QuayHeavy'){
 g.textBaseline='alphabetic';g.font=h+'px '+family;g.fillStyle=col
 g.fillText(s,x,y,max)
}
function sign(k,fn){
 g.save();g.translate(k%4*1024,Math.floor(k/4)*512)
 g.beginPath();g.rect(22,20,980,472);g.clip();fn()
 g.restore()
}
function stripes(x,y,len,z,col){
 for(let i=0;i<len;i++){const a=x+i*z*1.27;path0('M'+a+' '+y+'h'+z*.76+'l'+(-z*.77)+' '+(z*1.57)+'h'+(-z*.76)+'z',col)}
}
function chev(x,y,col){
 g.save();g.translate(x,y);path0('M-99 -83L0 -16L99 -83V4L0 71L-99 4Z',col);g.restore()
}
const section=[['01','碎屏场','CRT  /  BREAKERS'],['02','过滤潮池','BRINE  /  FILTERS'],['03','吊装区','MAGNETIC  /  CRANE'],['07','旧船坞','MAIN  /  OUTFALL']]
section.forEach(([no,name,eng],i)=>sign(i,()=>{
 const fill=i===1?aqua:bone
 rect(40,39,934,16,fill)
 rect(41,438,932,23,fill)
 txt(no,33,381,382,fill,345,'QuaySerial')
 rect(403,79,16,326,fill)
 txt(name,465,275,197,fill,499)
 txt(eng,470,385,46,fill,490,'QuaySerial')
 rect(467,299,476,9,fill)
}))
// Arrows are positive local V. The sea bank gets the second ink colour.
for(let i=0;i<3;i++)sign(i+4,()=>{
 const fill=[bone,amber,aqua,grey][i]
 if(i<3){
  path0('M 42 183 H 630 V 41 L 978 254 L 630 469 V 329 H 42 L 137 255 Z',fill)
  if(i<2){g.clearRect(269,148,16,212);g.clearRect(304,148,37,212)}
 }else for(let n=0;n<3;n++){g.save();g.translate(180+n*325,248);g.scale(1.45,2.4);chev(0,0,fill);g.restore()}
})
const words=[
 ['退货窗口','谢绝投海','RETURNS  /  CRT ONLY',bone],
 ['过滤阀','净水旁路','SERVICE  /  RELEASE',aqua],
 ['抓斗落区','严禁站人','LIFT  /  STAND CLEAR',amber],
 ['回收员','优先通道','07  /  TRANSFER',bone],
 ['海里没地方了','别再扔了','THE SEA IS FULL',bone],
 ['今日无填埋','昨日也没有','ABSOLUTELY ZERO',amber],
 ['鱼不吃电池','送回放生闸','CELLS TO HATCH',aqua],
 ['你扔掉的','正在往回爬','RETURN TO SENDER',bone]]
words.forEach(([a,b,eng,color],i)=>sign(8+i,()=>{
 stripes(70,56,4,30,color);txt(eng,255,98,48,color,710,'QuaySerial')
 rect(51,132,915,9,color);txt(a,53,337,191,color,920)
 txt(b,70,460,96,color,878,'QuayBold')
}))
for(let j=0;j<4;j++)sign(16+j,()=>{
 txt(section[j][0],32,455,602,bone,933,'QuaySerial')
 g.clearRect(0,216,1024,11);g.clearRect(0,368,1024,4)
})
sign(21,()=>{for(let n=0;n<2;n++){g.save();g.translate(260+n*507,234);g.rotate(-Math.PI*.5);g.scale(2.17,2.47);chev(0,0,bone);g.restore()}})
sign(22,()=>{
 path0('M40 277 Q175 10 540 205 L735 83 L709 241 L772 402 L560 326 Q230 509 40 277Z',aqua)
 g.globalCompositeOperation='destination-out'
 g.beginPath();g.arc(208,249,28,0,Math.PI*2);g.fill()

})
for(let j=0;j<3;j++)sign(24+j,()=>{
 txt(['停 机','通 水','起 吊','拆 解'][j],73,392,326,[bone,aqua,amber,bone][j],865)
})
// Rubber marks and ruptures occupy otherwise unused plate cells.
for (const i of [7,20,23,27,28,29,30,31]) sign(i,()=>{
 g.clearRect(0,0,1024,512)
 if(i===7||i===23||i===27){
  for(let n=0;n<460;n++){
   const x=u()*885+49
   const y=200+Math.cos(x*.006)*18+(n%2)*131+(u()-.5)*80
   rect(x,y,10+u()*47,u()*4,n%3===1?'#52393a':'#996948')
  }
  return
 }
 if(i===20||i===28||i===29){
  for(let n=0;n<350;n++){
   const a=u()*6.283,r=u()**.72
   const x=495+Math.cos(a)*394*r,y=255+Math.sin(a)*188*r
   g.fillStyle=['#724739','#352f34','#875d44','#47363b','#513836'][n%5];g.beginPath()
   g.ellipse(x,y,u()*74*(1-r)+5,u()*34*(1-r)+3,u()*.5,0,6.284);g.fill()
  }
  return
 }
 let x=32,y=236
 function tear(x,y,a,n,d){
  for(let j=0;j<n;j++){
   a+=u()*.79-.36;let z=12+30*u(),b=x+Math.cos(a)*z,h=y+Math.sin(a)*z
   const thick=Math.max(1,d*(1-j/n)*u()*1.7)
   for(let t of [1,0]){
    g.beginPath();g.lineWidth=thick+1;g.strokeStyle=t?'#f3cc94':'#49332d';g.moveTo(x,y+t*5);g.lineTo(b,h+t*5);g.stroke()
   }
   if(d>3.2&&u()<.26)tear(x,y,a+(u()>.5?1:-1),7,3)
   x=b;y=h
  }
 }
 tear(x,y,-.12,46,7);tear(375,202,.29,26,6)
})
// Ink loss follows long seam gouges and small salt pits. Letter stems remain legible.
g.globalCompositeOperation='destination-out'
for(let i=0;i<22800;i++){
 const x=u()*4096,y=u()*4096,r=.8+u()**6*7
 g.fillStyle='#fff';g.beginPath();g.ellipse(x,y,r,r*(.3+u()*.6),u()*2,0,Math.PI*2);g.fill()
 if(i%14===0){g.save();g.translate(x,y);g.rotate(u()*.57-.21);g.fillRect(0,0,11+u()*121,1+u()*3);g.restore()}
}
fs.writeFileSync(path.join(dir,'T_Q_Ink.png'),c.toBuffer('image/png'))
