// DOCK 07. Hand-painted shapes, type and wear are baked to a single masked atlas. No fonts bundled.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createCanvas,GlobalFonts,Path2D}=require('@napi-rs/canvas')
const out=path.join(__dirname,'../Shore')
fs.mkdirSync(out,{recursive:true})
for(const [f,name] of [['Alibaba-PuHuiTi-Heavy.otf','Shore'],['Alibaba-PuHuiTi-Bold.otf','Office'],['consolab.ttf','Serial']])
  assert(GlobalFonts.registerFromPath('C:/Windows/Fonts/'+f,name))
const w=4096,h=2048,paint=createCanvas(w,h),g=paint.getContext('2d')
let seed=713244
function rand(){seed=(1664525*seed+1013904223)>>>0;return seed/4294967296}
const tar='#211b1c',red='#8b2617',white='#ffe8ac',foam='#88f4d6',aqua='#18ac98',denim='#122f35',sun='#efa02a',ochre='#bb4420'
const op=(x,y,r,sx,sy,fn)=>{g.save();g.translate(x,y);g.rotate(r*Math.PI/180);g.scale(sx,sy);fn();g.restore()}
function p(s,fill,stroke,n=1){
 const a=new Path2D(s)
 if(fill){g.fillStyle=fill;g.fill(a)}
 if(stroke){g.strokeStyle=stroke;g.lineWidth=n;g.stroke(a)}
}
function dot(x,y,r,c){g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.fillStyle=c;g.fill()}
function block(x,y,w,h,c){g.fillStyle=c;g.fillRect(x,y,w,h)}
function band(x,y,w,h,c){
 op(x,y,0,w/1000,h/240,()=>{
   p('M17 45 L104 10 L655 13 L848 0 L828 14 L983 9 L946 44 L1000 49 L982 99 L955 109 L990 135 L970 143 L981 191 L944 191 L990 203 L889 228 L341 220 L37 239 L61 214 L-2 208 L28 182 L0 163 L26 144 L4 109 L40 87 Z',c)
   for(let i=0;i<43;i++){let x0=rand()*850;block(x0,rand()>.45?rand()*30:211+rand()*18,16+rand()*130,.75+rand()*6,c)}
 })
}
function type(str,x,y,w0,h0,c,font='Shore',outline=null,lw=0){
 g.font='220px '+font;g.textAlign='left';g.textBaseline='alphabetic'
 let m=g.measureText(str),a=m.actualBoundingBoxLeft,b=m.actualBoundingBoxRight,t=m.actualBoundingBoxAscent,d=m.actualBoundingBoxDescent
 op(x,y,0,w0/(a+b),h0/(t+d),()=>{
   if(outline){g.lineWidth=lw;g.strokeStyle=outline;g.strokeText(str,a,t)}
   g.fillStyle=c;g.fillText(str,a,t)
 })
}
function letters(s,x,y,width,height,c,lean=-.105,fall=0){
 const dx=width/s.length
 for(let [i,a] of [...s].entries()){
   op(x+dx*i,y+fall*i/(s.length-1)+height*rand()*.036,-5+8*rand(),1,1,()=>{
     g.transform(1,0,lean,1,0,0)
     type(a,9,12,dx*.94,height,tar)
     type(a,0,0,dx*.94,height,c,'Shore',tar,10)
   })
 }
}
function drips(y,left,right,c,k){
 for(let i=0;i<k;i++){
   let x=left+rand()*(right-left),r=rand()*4+1,L=10+rand()*57
   block(x,y-9,1.4*r,L+7,c);dot(x+.7*r,y+L,r,c)
 }
}
function dryCell(x,y,size,rot,cut=false){
 op(x,y,rot,size,size,()=>{
   block(-133,-54,260,108,tar)
   block(126,-32,12,64,tar)
   block(-123,-43,242,86,white)
   block(-104,-43,136,86,foam)
   block(-87,-8,38,16,tar)
   block(55,-8,44,16,tar);block(69,-23,16,46,tar)
   block(-105,17,96,9,aqua)
   if(cut){
     p('M-97 -91 L112 103 M110 -91 L-114 94',null,tar,41)
     p('M-97 -91 L112 103 M110 -91 L-114 94',null,ochre,23)
   }
 })
}
function fish(x,y,size,r,bones,c){
 op(x,y,r,size,size,()=>{
   p('M-332 -107 L-196 -10 L-151 -28 L-143 34 L-208 15 L-322 117 L-293 3 Z',c,tar,16)
   p('M-183 4 Q-46 -97 74 -85 L64 -132 L123 -94 L104 -58 Q201 -27 266 12 L141 37 Q-5 121 -185 17 Z',bones?tar:c,tar,13)
   if(bones){
     p('M-265 0 Q-61 -12 157 -1',null,c,23)
     for(let j=0;j<5;j++){
       let a=-137+j*60,b=48+20*Math.sin(j*.9)
       p('M'+(a+21)+' '+(-b)+' L'+a+' -1 L'+(a+23)+' '+b,null,c,16)
     }
   }else{
     p('M-185 -12 Q-9 -85 122 -55 Q-54 -39 -185 -12 Z',white)
     p('M-157 12 Q4 38 149 6 Q61 87 -157 12 Z',denim)
     p('M41 -9 L-43 62 L16 41 Z',white,tar,7)
     for(let i=0;i<7;i++)op(-141+i*32,-18-22*Math.sin(i*.48),-14,1,1,()=>block(0,0,10,31,tar))
   }
   p('M106 -81 Q206 -82 299 -6 L247 4 L295 29 L133 57 Q157 -12 106 -81 Z',c,tar,12)
   dot(196,-32,24,tar);dot(203,-36,9,white)
   p('M-291 -62 L-228 -11 M-291 61 L-243 13',null,tar,9)
   for(let i=0;i<3;i++)dot(333+i*43,-21-i*(16+i*8),10+rand()*6,c)
 })
}
// Three rows on a breakable shutter. Each cell is its own UV patch.
for(let i=0;i<6;i++){
 const x=i%2*1024,y=Math.floor(i/2)*512
 op(x,y,0,1,1,()=>{
   if(i<2){
     band(108,101,808,259,tar)
     letters(i===0?'海里':'没有',181,95,712,246,white,-.11,-20)
     drips(309,188,760,white,6)
     p('M169 360 L892 308 L839 331 L125 389 Z',aqua)
   }else if(i===2){
     band(67,87,832,254,denim)
     letters('删除',165,92,724,257,foam,-.14,-18)
     drips(314,354,822,foam,7)
   }else if(i===3){
     p('M119 118 L175 72 L878 58 L914 96 L871 326 L791 366 L97 364 Z',foam,tar,29)
     op(204,105,-3,1,1,()=>type('键',0,0,295,226,tar))
     p('M558 185 L614 114 L830 114 L803 256 L602 256 Z',tar)
     type('DEL',632,146,144,79,white,'Serial')
     drips(351,138,775,foam,8)
   }else if(i===4){
     fish(459,219,1.06,-6,true,white)
   }else{
     dryCell(434,217,1.55,-11,true)
     p('M118 156 L90 122 M98 224 L53 221 M139 282 L102 320 M784 117 L861 70 M780 207 L885 208',null,white,18)
   }
 })
}
// City notice under the original 07. Its skyline is a wave crossed by the survey line.
op(2104,12,0,1,1,()=>{
 p('M50 76 L1838 10 L1914 95 L1944 678 L1851 716 L58 768 L22 161 Z',denim)
 p('M90 97 L1884 41 L1919 673 L70 733 Z',white)
 p('M109 122 L1856 68 L1881 653 L96 699 Z',null,denim,18)
 op(150,171,-1.7,1,1,()=>{
   dot(170,177,143,denim)
   p('M64 154 L107 154 L148 125 L181 154 L218 125 L269 154 M64 210 L107 210 L148 181 L181 210 L218 181 L269 210',null,white,22)
   block(55,226,229,19,white);block(163,68,12,209,white)
   type('D07',17,376,297,83,denim,'Serial')
   type('市容考核',391,18,906,180,denim,'Office')
   type('环卫署',1363,38,304,123,red,'Office')
   block(370,227,1309,15,denim)
   type('止于岸线',392,292,1296,199,red)
 })
 p('M40 712 L105 649 L219 694 L277 671 L342 704 L331 720 L217 723 L119 695 Z',ochre)
 for(let [x,y] of [[95,146],[1852,101],[121,661],[1846,614]]){dot(x,y,21,tar);dot(x-3,y-3,15,'#a89269');block(x-12,y-5,24,5,tar)}
})
// Unofficial reply stencilled onto a concrete barrier.
op(2112,824,0,1,1,()=>{
 band(34,75,1832,295,denim)
 dryCell(295,210,1.35,-9,true)
 letters('鱼不吃电池',591,102,1273,209,white,-.08,-22)
 p('M618 334 L1870 286 L1791 331 L705 364 Z',foam)
 drips(339,733,1498,aqua,8)
})
// Waybill on the container beside the terminal.
op(2112,1312,0,1,1,()=>{
 band(24,38,1898,642,tar)
 band(61,60,1823,566,white)
 op(147,141,-1,1,1,()=>{
   type('退回发件人',6,110,1145,220,red)
   type('拒收件    /    海洋退运处',4,0,783,67,denim,'Office')
   type('D07  0001',908,0,260,59,denim,'Serial')
   type('寄件人    大海',13,359,544,68,denim,'Office')
   type('收件人    我们',631,359,533,68,denim,'Office')
   for(let x=1263;x<1661;){
     const a=5+Math.floor(rand()*17);block(x,12,a,153,denim);x+=a+Math.floor(rand()*13)+6
   }
   op(1460,321,11,1,1,()=>{
     dot(0,0,156,red);dot(0,0,143,white);dot(0,0,130,red)
     p('M-75 -38 L29 -38 L-3 -72 M31 -38 L0 -2 M82 32 L-24 32 L4 -5 M-24 32 L4 68',null,white,22)
   })
 })
})
// Cable becomes a fish line when the barricade comes down.
op(0,1536,0,1,1,()=>{
 fish(474,260,1.09,-5,true,white)
 p('M810 261 Q1090 391 1354 224 Q1627 66 1824 185',null,tar,49)
 p('M810 261 Q1090 391 1354 224 Q1627 66 1824 185',null,foam,24)
 dryCell(1747,254,1.4,11)
 p('M1066 91 L1014 214 L1117 164 L1076 300 L1247 96 L1144 140 L1197 56 Z',white,tar,11)
})
// Offset grains and dry spray tracked to the painted contour.
let a=g.getImageData(0,0,w,h),src=new Uint8ClampedArray(a.data)
for(let y=1;y<h-1;y++)for(let x=1;x<w-1;x++){
 let k=(y*w+x)*4,scale=1.8+Math.abs(Math.sin(x*.019+y*.026))*1.8
 let i=x+Math.round((rand()-.5)*scale),j=y+Math.round((rand()-.5)*scale)
 i=Math.min(w-1,Math.max(i,0));j=Math.min(h-1,Math.max(j,0))
 if(!src[(j*w+i)*4+3]&&rand()<.035){i=Math.round(x+rand()*38-19);j=Math.round(y+rand()*38-19)}
 let u=4*(j*w+i),c=src[u+3]
 if(!c){a.data[k+3]=0;continue}
 const v=.85+.18*rand()+.027*Math.sin(.034*x+.061*y)
 for(let z=0;z<3;z++)a.data[k+z]=src[u+z]*v
 a.data[k+3]=rand()<.018?0:c
}
g.putImageData(a,0,0)
g.globalCompositeOperation='destination-out'
for(let i=0;i<2710;i++){
 let x=rand()*w,y=rand()*h,k=rand()**4
 op(x,y,rand()*130-65,1,1,()=>p('M0 0 L'+(k*21+2)+' -4 L'+(k*30+1)+' 1 L'+(k*5)+' 4 Z',tar))
}
for(let i=0;i<204;i++)op(rand()*w,rand()*h,rand()*140-70,1,1,()=>block(0,0,37+rand()*324,1+rand()*3,tar))
fs.writeFileSync(path.join(out,'T_E_Writ.png'),paint.toBuffer('image/png'))
const records={'Skin':'海里没有删除键','Office':'市容考核  止于岸线','Rampart':'鱼不吃电池','Waybill':'退回发件人  寄件人 大海  收件人 我们','Pier':'电缆与鱼骨'}
fs.writeFileSync(path.join(out,'Paint.json'),JSON.stringify({resolution:[w,h],records,fonts:['Alibaba PuHuiTi Heavy','Alibaba PuHuiTi Bold','Consolas Bold'],distribute_fonts:false,seed:713244},null,2))