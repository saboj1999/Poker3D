// Turn the Sculta original into the diffuse-texture variant used by the current Caldera SDK.
// Bakes Sculta translations and positive scales with matching transformed normals.
import fs from 'node:fs';
import path from 'node:path';
import { deflateSync } from 'node:zlib';
import { fileURLToPath } from 'node:url';
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const modelName = process.argv[2] || 'poker-table';
if (!['poker-table', 'bar-stool', 'pendant', 'avatar', 'avatar-eye'].includes(modelName)) throw Error('Unknown model');
const variant = process.argv[3];
const bodyColors = {red:[242,55,67], blue:[55,137,255], yellow:[255,205,56], purple:[175,88,246]};
if (variant && (modelName !== 'avatar' || !Object.hasOwn(bodyColors,variant))) throw Error('Unknown avatar color');
const outputName = variant ? modelName+'-'+variant : modelName;
const modelDir = path.join(root,'assets','models',modelName === 'avatar-eye' ? 'avatar' : modelName);
const textureDir = path.join(root,'assets','textures');
const raw = fs.readFileSync(path.join(modelDir,modelName+'.glb'));
if (raw.toString('ascii',0,4)!=='glTF' || raw.readUInt32LE(4)!==2) throw Error('Expected GLB v2');
const jsonEnd = 20+raw.readUInt32LE(12);
const g = JSON.parse(raw.toString('utf8',20,jsonEnd));
if (g.buffers.length !== 1 || g.meshes.length < 1 || g.images?.length) throw Error('Unexpected source model');
const data = [raw.subarray(jsonEnd+8,jsonEnd+8+g.buffers[0].byteLength)];
let length = data[0].length;
const align = (b,pad=0) => Buffer.concat([b,Buffer.alloc((4-b.length%4)%4,pad)]);
function crc(b) {
  let x=0xffffffff;
  for (const v of b) { x ^= v; for(let k=0;k<8;k++) x=(x>>>1)^((x&1)?0xedb88320:0); }
  return (x^0xffffffff)>>>0;
}
function chunk(name, body) {
  const tag=Buffer.from(name); const a=Buffer.alloc(4); const b=Buffer.alloc(4);
  a.writeUInt32BE(body.length); b.writeUInt32BE(crc(Buffer.concat([tag,body])));
  return Buffer.concat([a,tag,body,b]);
}
const palette = {
  'Eye white':[250,248,240], 'Eye pupil':[27,30,42],
  'Smoked walnut': [103,58,35], 'Dealer charcoal insert':[56,61,65], 'Rubber cup insert':[35,37,39],
  'Brushed steel':[153,158,163], 'Bottle green velvet':[21,109,59], 'Powder coat':[45,49,55],
  'Black leather':[39,42,47], 'Burnished brass':[170,114,51], 'Warm opal lens':[255,226,163], 'Warm clay':[196,128,93], 'Teal twill':[52,117,108], 'Ivory':[245,228,195], 'Slate trousers':[48,55,70], 'Teal iris':[48,131,146],
};
function texture(rgb,kind) {
  const n=64, matte=kind==='Bottle green velvet', channels=matte ? 4 : 3;
  const rows=Buffer.alloc((n*channels+1)*n), head=Buffer.alloc(13);
  head.writeUInt32BE(n); head.writeUInt32BE(n,4); head[8]=8; head[9]=matte ? 6 : 2;
  for(let y=0;y<n;y++) for(let x=0;x<n;x++) {
    const variation=(((x*17+y*31+x*y*3)%13)-6)*(kind==='Bottle green velvet'?1:.5);
    const px=y*(n*channels+1)+1+x*channels;
    for(let k=0;k<3;k++) rows[px+k]=Math.max(0,Math.min(255,Math.round(rgb[k]+variation)));
    if(matte) rows[px+3]=20; // 8% of the regular highlight; this is not opacity.
  }
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',head),chunk('IDAT',deflateSync(rows)),chunk('IEND',Buffer.alloc(0))]);
}
g.images=[]; g.textures=[];
for (const mat of g.materials) {
  const rgb=mat.name==='Player color' ? bodyColors[variant || 'red'] : palette[mat.name];
  if(!rgb) throw Error('Unknown source material: '+mat.name);
  const file=outputName+'-'+mat.name.toLowerCase().replaceAll(' ','-')+'.png';
  fs.writeFileSync(path.join(textureDir,file),texture(rgb,mat.name));
  const i=g.images.length;
  g.images.push({uri:'../../textures/'+file});
  g.textures.push({source:i});
  mat.pbrMetallicRoughness.baseColorFactor=[1,1,1,1];
  mat.pbrMetallicRoughness.baseColorTexture={index:i};
}
function vec3(i,j) {
  const a=g.accessors[i], v=g.bufferViews[a.bufferView];
  if(a.componentType!==5126||a.type!=='VEC3'||a.sparse) throw Error('Unexpected vertex format');
  const offset=(v.byteOffset||0)+(a.byteOffset||0)+j*(v.byteStride||12);
  return [0,4,8].map(k=>data[0].readFloatLE(offset+k));
}
for(const m of g.meshes) for(const prim of m.primitives) {
  const count=g.accessors[prim.attributes.POSITION].count, uv=Buffer.alloc(count*8);
  for(let i=0;i<count;i++) {
    const p=vec3(prim.attributes.POSITION,i), n=vec3(prim.attributes.NORMAL,i).map(Math.abs);
    const axis=n.indexOf(Math.max(...n)), dims=[0,1,2].filter(k=>k!==axis);
    dims.forEach((k,j)=>uv.writeFloatLE(p[k]*5,i*8+j*4));
  }
  const pad=(4-length%4)%4; if(pad){data.push(Buffer.alloc(pad));length+=pad;}
  const view=g.bufferViews.push({buffer:0,byteOffset:length,byteLength:uv.length,target:34962})-1;
  prim.attributes.TEXCOORD_0=g.accessors.push({bufferView:view,componentType:5126,count,type:'VEC2'})-1;
  data.push(uv); length+=uv.length;
}
// The SDK importer reads vertex positions but does not apply glTF node transforms.
// Sculta instances here use translations and positive scales; bake those without altering source geometry.
function appendVertexData(buf) {
  const pad=(4-length%4)%4;
  if(pad){data.push(Buffer.alloc(pad));length+=pad;}
  const i=g.bufferViews.push({buffer:0,byteOffset:length,byteLength:buf.length,target:34962})-1;
  data.push(buf); length+=buf.length; return i;
}
for(const n of g.nodes) {
  if(n.matrix || n.rotation || n.children?.length) throw Error('Unsupported model node transform');
  if(!n.translation && !n.scale) continue;
  const move=n.translation || [0,0,0], scale=n.scale || [1,1,1];
  if (!scale.every(v=>Number.isFinite(v)&&v>0)) throw Error('Unsupported node scale');
  const m=structuredClone(g.meshes[n.mesh]); m.name=n.name;
  for(const prim of m.primitives) {
    const count=g.accessors[prim.attributes.POSITION].count;
    const pos=Buffer.alloc(count*12), norm=Buffer.alloc(count*12),lo=[Infinity,Infinity,Infinity],hi=[-Infinity,-Infinity,-Infinity];
    for(let i=0;i<count;i++) {
      vec3(prim.attributes.POSITION,i).forEach((v,k)=>{
        const next=Math.fround(v*scale[k]+move[k]); pos.writeFloatLE(next,i*12+k*4);
        lo[k]=Math.min(lo[k],next); hi[k]=Math.max(hi[k],next);
      });
      const unit=vec3(prim.attributes.NORMAL,i).map((v,k)=>v/scale[k]);
      const mag=Math.hypot(...unit)||1;
      unit.forEach((v,k)=>norm.writeFloatLE(v/mag,i*12+k*4));
    }
    prim.attributes.POSITION=g.accessors.push({bufferView:appendVertexData(pos),componentType:5126,count,type:'VEC3',min:lo,max:hi})-1;
    prim.attributes.NORMAL=g.accessors.push({bufferView:appendVertexData(norm),componentType:5126,count,type:'VEC3'})-1;
  }
  n.mesh=g.meshes.push(m)-1;
  delete n.translation; delete n.scale;
}
g.buffers[0].byteLength=length;
const j=align(Buffer.from(JSON.stringify(g)),32), b=align(Buffer.concat(data)); const header=Buffer.alloc(12);
header.write('glTF'); header.writeUInt32LE(2,4); header.writeUInt32LE(28+j.length+b.length,8);
function glbChunk(type,value){ const h=Buffer.alloc(8); h.writeUInt32LE(value.length); h.writeUInt32LE(type,4); return Buffer.concat([h,value]); }
fs.writeFileSync(path.join(modelDir,outputName+'-caldera.glb'),Buffer.concat([header,glbChunk(0x4e4f534a,j),glbChunk(0x004e4942,b)]));
console.log('Prepared Caldera GLB: '+g.meshes.length+' original meshes, '+g.textures.length+' external textures.');
