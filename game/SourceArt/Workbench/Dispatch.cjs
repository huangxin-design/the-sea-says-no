// Render the five 3840 x 2160 menu plates. Keep the original paintings and the live controls separate.
// Uses locally installed Alibaba PuHuiTi & Consolas. No font binaries are included.
const {createCanvas,loadImage,GlobalFonts}=require('@napi-rs/canvas')
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const art=path.join(__dirname,'../Dispatch')
for(const [id,f] of Object.entries({Head:'Alibaba-PuHuiTi-Heavy.otf',Book:'Alibaba-PuHuiTi-Bold.otf',Mono:'consolab.ttf'}))
    assert(GlobalFonts.registerFromPath('C:/Windows/Fonts/'+f,'Dock'+id),f)
let seed=7
function rand(){seed=Math.imul(seed,1664525)+1013904223>>>0;return seed/4294967296}
const navy='#0c1421', black='#19191b', paper='#ffe8b5', gold='#ffbe38',red='#ad331c'
const canvas=createCanvas(3840,2160)
const g=canvas.getContext('2d')
g.scale(2,2);g.imageSmoothingQuality='high'
function box(x,y,w,h,c){g.fillStyle=c;g.fillRect(x,y,w,h)}
function line(x,y,X,Y,w,c){
 g.beginPath();g.moveTo(x,y);g.lineTo(X,Y);g.lineWidth=w;g.strokeStyle=c;g.stroke()
}
function fill(points,c){
 g.beginPath();for(let [x,y]of points)g.lineTo(x,y);g.closePath();g.fillStyle=c;g.fill()
}
function ring(x,y,r,c,w=0){
 g.beginPath();g.arc(x,y,r,0,Math.PI*2)
 if(w){g.lineWidth=w;g.strokeStyle=c;g.stroke()}
 else {g.fillStyle=c;g.fill()}
}
function label(value,x,y,pt,col=black,style='Book',align='left',spacing=0){
 g.fillStyle=col;g.textAlign=align;g.textBaseline='alphabetic'
 g.font=pt+'px Dock'+style
 if(spacing===0){g.fillText(value,x,y);return}
 assert(align==='left')
 for(const ch of value){g.fillText(ch,x,y);x+=g.measureText(ch).width+spacing}
}
function locator(x,y,scale,c){
 g.save();g.translate(x,y);g.scale(scale,scale)
 fill([[1,1],[31,1],[21,11],[15,11],[12,20],[17,20],[17,16],[27,12],[29,28],[23,27],[20,33],[4,33],[0,24],[6,10],[-5,10]],c)
 for(let i=0;i<2;i++) fill([[-4,33+i*6],[6,36+i*6],[24,36+i*6],[34,33+i*6],[34,37+i*6],[24,40+i*6],[5,40+i*6],[-4,37+i*6]],c)
 g.restore()
}
function barcode(x,y,w,h,c){
 for(let i=0;i<w-5;){let k=Math.floor(1+rand()**1.8*6);box(x+i,y,k,h,c);i+=k+Math.floor(1+rand()*4)}
}
function grain(strength){
 g.save();g.resetTransform()
 const data=g.getImageData(0,0,canvas.width,canvas.height),p=data.data
 for(let i=0;i<p.length;i+=4){
   let shade=(rand()+rand()-1)*strength
   p[i]+=shade;p[i+1]+=shade;p[i+2]+=shade
 }
 g.putImageData(data,0,0);g.restore()
}
function scratches(ctx,x,y,w,h,density){
 ctx.save();ctx.globalCompositeOperation='destination-out'
 for(let i=0;i<density;i++){
    const ox=x+rand()*w,oy=y+rand()*h,k=.25+rand()**5*1.8
    ctx.globalAlpha=.14+.86*rand()
    ctx.beginPath();ctx.ellipse(ox,oy,k*(1+rand()**8*11),k*(.4+rand()*.6),rand()-.77,0,Math.PI*2)
    ctx.fill()
 }
 ctx.restore()
}
function logo(){
 // Raised right edge and staggered punches match the slope of the crane cables.
 const b=createCanvas(1540,500),p=b.getContext('2d')
 p.scale(2,2);p.translate(40,54);p.transform(1,-.064,-.093,1,0,0)
 p.font='162px DockHead'
 const glyphs=[['大',0,143],['海',157,145],['拒',319,146],['收',474,144]]
 for(let [ch,x,y]of glyphs){
    p.fillStyle=navy;p.lineWidth=8;p.strokeStyle=navy;p.strokeText(ch,x-4,y+9);p.fillText(ch,x-4,y+9)
 }
 for(let [ch,x,y]of glyphs){
    p.fillStyle=x>=319?gold:paper;p.fillText(ch,x,y)
 }
 // Narrow diagonal manufacturing seams through the last two punches.
 p.save();p.globalCompositeOperation='destination-out'
 for(let [x,y,w,h] of [[414,10,3,47],[443,80,23,3],[566,4,3,38],[570,99,3,53]])p.fillRect(x,y,w,h)
 p.restore()
 scratches(p,0,-4,645,160,2860)
 g.drawImage(b,46,78,770,250)
}
async function title(){
 seed=705
 const bg=await loadImage(path.join(art,'Door.png'))
 g.drawImage(bg,0,0,1920,1080)
 let shade=g.createLinearGradient(0,0,725,102)
 shade.addColorStop(0,'#0b1421f8');shade.addColorStop(.55,'#0b1421cf');shade.addColorStop(.77,'#0b142145');shade.addColorStop(1,'#0b142100')
 box(0,0,1920,1080,shade)
 fill([[0,0],[557,0],[517,118],[565,191],[403,1080],[0,1080]],'#0c142150')
 for(let i=0;i<1800;i++){
    let x=416+rand()*162,y=336+rand()*717
    box(x-y*.06,y,rand()**3*24,rand()*2.8,'#0c142165')
 }
 locator(94,62,.74,gold)
 label('海洋退运处',139,89,23,paper,'Head','left',5)
 label('MARINE RETURNS BUREAU',331,88,17,paper,'Mono','left',1)
 logo()
 g.save();g.translate(97,327);g.rotate(-.064)
 fill([[-5,-20],[299,-20],[291,27],[-13,27]],gold)
 label('07 号废港',12,15,27,black,'Head','left',2)
 line(167,-13,159,19,3,black)
 label('雷 潮',190,15,27,black,'Head','left',3)
 label('STORMBREAK',319,11,21,paper,'Mono','left',3)
 g.restore()
 for(let i=0;i<3;i++)fill([[1822+11*i,61],[1829+11*i,61],[1818+11*i,84],[1811+11*i,84]],navy)
 grain(8)
 fs.writeFileSync(path.join(art,'T_D_Title.png'),canvas.toBuffer('image/png'))
}

const cases=[
 { file:'Dump',index:'DISPOSAL',label:'稽查附件',mark:'虚报',headline:'零填埋',note:'连续三年，市政考核第一名。',
   evidence:['碎屏场下游，排污管还在运转。','旧电池在海里裂开，黑水已经','穿过了鱼群的产卵场。'],
   field:'去向记录',call:'报废电器',target:'近海倾倒',foot:'西排口  /  水下取样',code:'A · 019'},
 { file:'Host',index:'CLAIMANT',label:'异常报告',mark:'活体',headline:'退货申请',note:'申请人，一只巨型寄居蟹。',
   evidence:['旧电视爬上蟹背，焊成了硬壳。','三座中继塔接管了它的动作。','它只是想把壳脱下来。'],
   field:'现场代号',call:'潮汐暴君',target:'拆除中继',foot:'防波堤  /  目击记录',code:'B · 202'},
 { file:'Agent',index:'DISPATCH',label:'派工记录',mark:'急派',headline:'你去签收',note:'回收员，带上你的家伙。',
   evidence:['从碎屏场穿过潮池，抵达海堤。','击毁壳上亮起的中继，关掉泵。','留它一条回海里的路。'],
   field:'现场装备',call:'回收器',target:'带回电池',foot:'工务科  /  装备交接',code:'C · 007'}
]
function seal(x,y,txt){
 const b=createCanvas(540,240),p=b.getContext('2d')
 p.scale(2,2);p.translate(6,5)
 p.lineWidth=4;p.strokeStyle=red;p.strokeRect(4,3,232,97)
 p.lineWidth=1.75;p.strokeRect(11,10,218,83)
 p.font='65px DockHead';p.fillStyle=red
 p.fillText(txt[0],42,76);p.fillText(txt[1],131,76)
 scratches(p,0,0,240,105,1830)
 g.save();g.translate(x,y);g.rotate(-.154);g.globalAlpha=.9;g.drawImage(b,0,0,270,120);g.restore()
}
async function page(data,id){
 seed=7107+id
 box(0,0,1920,1080,navy)
 box(0,0,1920,956,'#725439')
 const sg=g.createLinearGradient(0,0,1560,1270)
 sg.addColorStop(0,'#d49954');sg.addColorStop(.4,'#fff0c6');sg.addColorStop(.8,'#efcc98');sg.addColorStop(1,'#c49963')
 box(16,13,1910,937,sg)
 fill([[16,13],[45,16],[53,945],[16,947]],'#a76339')
 const sheet=g.createLinearGradient(160,0,1970,249)
 sheet.addColorStop(0,'#e5c59b');sheet.addColorStop(.62,'#ffe8bf');sheet.addColorStop(.73,'#ffedc9');sheet.addColorStop(1,'#e5bf8b')
 let edge=[[58,951],[46,15],[1876,15],[1910,54],[1910,949]]
 for(let x=1908;x>54;x-=3+rand()*9)edge.push([x,947+rand()*6])
 fill(edge,sheet)
 for(let i=0;i<22000;i++){
    let x=rand()*1850+52,y=rand()*926+19
    box(x,y,.4+rand()**6*5,.5+rand()*1.6,rand()>.49?'#6e3a1515':'#fff7d929')
 }
 for(let i=0;i<4;i++){
    ring(62,164+i*206,13,'#744e35');ring(62,165+i*206,10,'#382316');ring(61,165+i*206,9,'#94623d')
 }
 // Photographic insert. Keep the entire field drawing, labels outside the painting.
 box(98,111,1140,774,'#6e4d2c98')
 box(90,103,1140,774,'#ffedc8')
 const pic=await loadImage(path.join(art,data.file+'.png'))
 g.drawImage(pic,98,111,1124,750)
 for(let x of [98,1222])for(let y of [111,861]){
    line(x-11,y,x+11,y,1.2,black);line(x,y-11,x,y+11,1.2,black)
 }
 locator(101,41,.81,black)
 label('宝藏之城    /    海洋退运处',159,72,29,black,'Head','left',1)
 line(564,64,1029,64,2,black)
 label('内部卷宗',1067,74,30,red,'Head','left',9)
 label('FIG.  0'+(id+1),99,921,23,black,'Mono')
 label(data.foot,273,921,23,black,'Book','left',3)
 label('PORT  07     /     MARINE RETURNS     /     '+data.code,1218,918,20,black,'Mono','right')
 line(1252,39,1252,920,2.2,'#704f35')
 for(let y=116;y<810;y+=15)line(1240,y,1246,y,1,'#6b472a')
 // Filing column
 box(1293,43,559,66,black)
 label('0'+(id+1),1311,94,55,paper,'Mono')
 label('/ 03',1392,89,25,paper,'Mono')
 label(data.index,1830,87,29,paper,'Mono','right')
 label(data.label,1297,176,28,red,'Head','left',7)
 line(1460,165,1851,165,2,red)
 label(data.headline,1290,300,101,black,'Head','left',1)
 label(data.note,1297,365,32,black,'Book')
 line(1296,405,1852,405,5,black)
 data.evidence.forEach((val,j)=>label(val,1297,475+52*j,29,black,'Book','left',.5))
 line(1296,623,1852,623,2,black)
 label(data.field,1296,670,24,red,'Head','left',4)
 label(data.call,1295,730,39,black,'Head')
 line(1500,712,1572,712,5,black)
 fill([[1560,696],[1587,712],[1560,728]],black)
 label(data.target,1622,730,39,red,'Head','left',2)
 box(1295,760,556,3,black)
 barcode(1296,819,206,53,black);label('D07    /    '+data.code,1296,910,22,black,'Mono')
 seal(1578,827,data.mark)
 for(let i=0;i<3;i++) box(1880,145+218*i,40,200,i===id?red:'#786049')
 box(0,956,1920,124,navy)
 grain(12)
 fs.writeFileSync(path.join(art,'T_D_Page'+id+'.png'),canvas.toBuffer('image/png'))
}

// Chart.py extracts the actual UCX decks. This is fixed art, live orders and player pins use the same projection in Dispatch.h.
function chart(){
 seed=804
 const areas=JSON.parse(fs.readFileSync(path.join(art,'../Quay/Chart.json'),'utf8'))
 const tc='#e7d2a3',nav='#121d27',hue='#122e37',edge='#55928a',teal='#56e3be'
 box(0,0,1920,1080,navy)
 for(let n=0;n<1650;n++)box(rand()*1920,rand()*1080,rand()*5+1,rand()*1.4,'#ffd68517')
 locator(98,52,1.54,gold)
 label('港区图',184,115,65,paper,'Head','left',1)
 label('07  /  电子废港',452,89,28,teal,'Head','left',2)
 label('TRANSIT    +    SALVAGE',453,119,19,tc,'Mono','left',1)
 box(64,166,1792,584,hue)
 box(64,166,1792,4,edge)
 box(64,746,1792,4,edge)
 const X=x=>100+(x+11900)*.084,Y=y=>492+y*.084
 g.save()
 g.beginPath();g.rect(66,171,1788,575);g.clip()
 for(let i=-1;i<21;i++){
    let x=X(i*1000-11900)
    for(let j=0;j<8;j++){
        let y=Y(1000*(j-4));box(x,y,84,84,(i+j)%2?'#16323c':'#17343d')
    }
 }
 for(let i=0;i<22;i++)for(let j=-3;j<=3;j++){
   let x=X(i*1000-11900),y=Y(j*1000)
   line(x-3,y,x+3,y,1.1,edge);line(x,y-3,x,y+3,1.1,edge)
 }
 for(let i=0;i<530;i++){
    const x=rand()*1900,y=248+rand()*512
    line(x,y,x+rand()**4*75,y,.7+rand()*1.3,'#92d5d222')
 }
 // Wakes on the outside of the sea wall.
 for(const [cx,cy,r] of [[X(6790),Y(1860),.85],[X(267),Y(1750),.6]]){
    g.save();g.translate(cx,cy);g.rotate(-.19);g.scale(r,r)
    for(let i=-1;i<=1;i+=2) for(let k=0;k<3;k++) line(36,0,-118-25*k,i*(21+8*k),1,'#528188')
    fill([[-32,-14],[23,-14],[43,0],[23,14],[-32,14]],edge)
    box(-23,-8,33,16,hue)
    g.restore()
 }
 label('P A C I F I C    /    0 7',X(3910),Y(2000),17,edge,'Mono','center')
 // Fourteen metre deep old warehouse shell is inaccessible beyond the original north wall.
 g.save()
 g.beginPath()
 for(const [x,y]of [[-12000,-2310],[0,-2310],[0,-1280],[8700,-1280],[8700,2310],[-12000,2310]])g.lineTo(X(x),Y(y))
 g.clip()
 for(const kind of ['walk','rise','wall','fitting'])for(const row of areas){
    if(row.kind!==kind)continue
    const poly=row.poly.map(([x,y])=>[X(x),Y(y)])
    g.beginPath();for(const v of poly)g.lineTo(...v);g.closePath()
    const deck=kind==='walk',rise=kind==='rise'
    g.lineWidth=deck?2:1.6;g.strokeStyle=deck?'#eacc99':rise?'#73421c':'#28393b'
    g.fillStyle=deck?'#cebb92':rise?'#ffbd55':kind==='fitting'?'#70412f':row.z>154?'#213640':'#596669'
    g.fill();g.stroke()
    if(rise || (kind==='wall' && row.z>180)){
        g.save();g.clip()
        const b=poly.map(x=>x[0]),q=poly.map(x=>x[1])
        for(let x=Math.min(...b)-7;x<Math.max(...b)+7;x+=10)line(x,Math.min(...q),x+12,Math.max(...q),2,rise?'#a4511645':'#e9d4b21a')
        g.restore()
    }
 }
 for(let x=100;x<1820;x+=7)line(x,492,x+3.4,492,2,'#784e3467')
 for(let x=225;x<1780;x+=126)for(let i of [-1,1])line(x-8,492+i*5,x,492,3,'#72412ab8')
 g.restore()
 const limits=[-11900,-8250,-3920,0,2700,4550,6600,8600]
 const sectors=['碎屏场','过滤潮池','吊装区','七号闸门','干船坞','吊车栈桥','防波堤']
 box(64,170,1792,100,nav)
 for(let i=0;i<7;i++){
    const l=X(limits[i]),r=X(limits[i+1])
    if(i) {
        for(let y=269;y<695;y+=11)box(l,y,1.4,5,'#5f8a89be')
        box(l,183,1,67,edge)
    }
    label('0'+(i+1),(l+r)/2,204,20,teal,'Mono','center')
    label(sectors[i],(l+r)/2,242,26,tc,'Head','center')
 }
 // Ruler at the bottom, independent of screen aspect.
 for(let i=0;i<4;i++)box(1560+i*42,707,42,6,i%2?edge:tc)
 label('20 m',1745,718,21,tc,'Mono')
 g.restore()
 grain(10)
 fs.writeFileSync(path.join(art,'T_D_Chart.png'),canvas.toBuffer('image/png'))
}

// 24-bit bottom-up Windows splash in UE's supported uncompressed BMP representation.
async function splash(){
 const w=960,h=540,tiny=createCanvas(w,h),p=tiny.getContext('2d')
 p.imageSmoothingEnabled=true;p.imageSmoothingQuality='high'
 p.drawImage(await loadImage(path.join(art,'T_D_Title.png')),0,0,w,h)
 p.fillStyle=navy;p.fillRect(0,h-49,w,49)
 p.fillStyle=gold;p.fillRect(0,h-51,w,2)
 p.font='17px DockBook';p.fillText('宝藏之城    /    海洋退运处',43,h-19)
 p.font='17px DockMono';p.fillStyle=paper;p.textAlign='right'
 p.fillText('DOCK  07     /     V 0.6.0 R3',w-43,h-19)
 const src=p.getImageData(0,0,w,h).data,b=Buffer.alloc(54+w*h*3)
 b.write('BM');b.writeUInt32LE(b.length,2);b.writeUInt32LE(54,10);b.writeUInt32LE(40,14)
 b.writeUInt32LE(w,18);b.writeUInt32LE(h,22);b.writeUInt16LE(1,26);b.writeUInt16LE(24,28)
 b.writeUInt32LE(w*h*3,34)
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const i=(y*w+x)*4,j=54+3*((h-y-1)*w+x)
    b[j]=src[i+2];b[j+1]=src[i+1];b[j+2]=src[i]
 }
 fs.writeFileSync(path.join(art,'../../Content/Splash/Splash.bmp'),b)
}
;(async()=>{
 if(process.argv.includes('--splash'))return splash()
 chart()
 if(process.argv.includes('--chart'))return
 await title()
 await splash()
 for(let i=0;i<3;i++)await page(cases[i],i)
 console.log('Dispatch • title + chart + 3 field plates • 3840 x 2160')
})().catch(err=>{console.error(err);process.exitCode=1})
