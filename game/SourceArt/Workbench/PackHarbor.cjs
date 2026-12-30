// Pack imported GLB PBR sets. Pad the atlas boundaries, preserve the artist UVs and encode DirectX tangent normals.
const fs=require('node:fs'),path=require('node:path'),sharp=require('sharp'),assert=require('node:assert/strict')
sharp.concurrency(2)
const out=path.join(__dirname,'../Quay')
const parts=JSON.parse(fs.readFileSync(path.join(out,'Baked.json'),'utf8'))
const edge=2032,pad=8
const sat=v=>Math.max(0,Math.min(255,Math.round(v)))
async function surface(p){
 const buf=fs.readFileSync(path.join(out,'tripo-out',p.source,'model.glb'))
 assert.equal(buf.readUInt32LE(8),buf.length)
 const jLen=buf.readUInt32LE(12),doc=JSON.parse(buf.subarray(20,20+jLen))
 const mat=doc.materials[0],base=mat.pbrMetallicRoughness
 function input(tex){
  const vv=doc.bufferViews[doc.images[doc.textures[tex.index].source].bufferView]
  const i=28+jLen+(vv.byteOffset||0)
  return sharp(buf.subarray(i,i+vv.byteLength)).resize(edge,edge,{fit:'fill'}).toColourspace('srgb').removeAlpha()
 }
 const baseImg=input(base.baseColorTexture)
 const bc=await baseImg.clone().raw().toBuffer()
 const avg=await baseImg.clone().blur(2.1).raw().toBuffer()
 const mr=await input(base.metallicRoughnessTexture).raw().toBuffer()
 const nm=await input(mat.normalTexture).raw().toBuffer()
 for(const a of [bc,mr,nm])assert.equal(a.length,edge*edge*3)
 for(let i=0;i<bc.length;i+=3){
   const y=.25*bc[i]+.62*bc[i+1]+.13*bc[i+2]
   const delta=y-.25*avg[i]-.62*avg[i+1]-.13*avg[i+2]
   const ao=Math.min(1,.98+Math.min(delta,0)*.0078)
   const ink=Math.min(1,Math.max(.19,.99+Math.min(delta+7,0)*.018))
   const l=(y-103)*1.08+100
   const hi=delta>12?Math.min(20,(delta-12)*.87):delta*.24
   const m=mr[i+2]*.004
   for(let c=0;c<3;c++){
      const chroma=bc[i+c]-y
      bc[i+c]=sat((l+chroma*1.17+hi+[3,0,-3][c])*(ink*.83+.17)+[8,6,8][c])
   }
   mr[i]=sat(ao*255)
   mr[i+1]=sat(Math.max(68,Math.min(241,mr[i+1]*.86+34+m*3)))
   mr[i+2]=sat(mr[i+2]*.95)
   nm[i+1]=255-nm[i+1]
 }
 const result=[]
 for(const data of [bc,mr,nm])result.push(await sharp(data,{raw:{width:edge,height:edge,channels:3}})
   .extend({top:pad,bottom:pad,left:pad,right:pad,extendWith:'copy'}).raw().toBuffer())
 return result
}
async function pack(group){
 const pp=Object.values(parts).filter(q=>q.group===group)
 const W=4096,H=pp.length===4?4096:2048
 const atlas=[0,1,2].map(()=>Buffer.alloc(W*H*3))
 for(const p of pp){
   const units=await surface(p)
   for(let n=0;n<3;n++){
     const image=units[n],step=2048*3,row=Math.floor(p.cell/2)*2048
     for(let y=0;y<2048;y++)image.copy(atlas[n],(row+y)*W*3+p.cell%2*step,y*step,y*step+step)
   }
 }
 for(let n=0;n<3;n++)await sharp(atlas[n],{raw:{width:W,height:H,channels:3}}).png({compressionLevel:6}).toFile(path.join(out,'T_Q_'+group+'_'+['BC','ORM','NRM'][n]+'.png'))
 console.log(group,W,H,pp.length)
}
(async()=>{await pack('Haul');await pack('Sea')})().catch(e=>{console.error(e.message);process.exitCode=1})
