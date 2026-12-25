import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';

const [pack,game] = process.argv.slice(2);
if(!pack || !game) throw Error('Usage: node Stage-GuntherV053.mjs EXTRACTED_PACK GAME_SOURCE');
const cache = path.join(pack,'caldera','extended');
const manifest = JSON.parse(fs.readFileSync(path.join(cache,'cat-pose-manifest.json')));
const facts = manifest.facts;
const sha = b=>crypto.createHash('sha256').update(b).digest('hex');
const glb=fs.readFileSync(path.join(pack,'standard','tuxedo-cat-game.glb'));
const atlas=fs.readFileSync(path.join(cache,'poker-cat-atlas.png'));
const source=fs.readFileSync(path.join(cache,'poker-cat-poses.bin'));
if(sha(glb)!==facts.source_sha256 || sha(atlas)!==facts.atlas_sha256 || sha(source)!==facts.pose_sha256)
    throw Error('Asset files disagree with the supplied v053 manifests');
const v=source.readUInt32LE(4), i=source.readUInt32LE(8), old=source.readUInt32LE(12);
const stride=12*v, begin=16+8*v+4*i;
const glbMeta=JSON.parse(glb.toString('utf8',20,20+glb.readUInt32LE(12)));
if(source.readUInt32LE(0)!==0x31544143 || v!==facts.vertices || i!==facts.indices || old!==facts.frames ||
    source.length!==begin+stride*old || glbMeta.animations.length!==34)
    throw Error('Invalid v053 CAT1/GLB source');
const ord=['idle','walk','settle','rise','hopUp','hopDown','laugh','goofyWalk','startle','hopMedium',
    'floorNap','rollOver','run','stretch','sitDown','seatedIdle','standUp','mousePlay','mouseSwat',
    'mouseLoop','eat','drink','squat','goToSleep','sleep','wakeUp','dance','turnLeft','turnRight',
    'landSoft','landHeavy','lickPaw','washFace','groomBody','archBack'];
const tags={dance:'rare',archBack:'rare',rollOver:'rare',laugh:'bad-beat-event',
    lickPaw:'grooming',washFace:'grooming',groomBody:'grooming'};
const dormant=new Set(['startle','hopMedium','squat','turnLeft','turnRight','landSoft','landHeavy']);
const fast=new Set(['walk','run','goofyWalk','hopUp','hopDown','mouseSwat','rollOver']);
const slower=new Set(['idle','settle','rise','seatedIdle','sleep']);
const modelDir=path.join(game,'assets','models','room-cat');
const rows=[], frames=[], clips={};
let end=0;
for (const name of ord) {
    const m=manifest[name];
    if(!m || m.start!==end || !(m.count>1) || !(m.seconds>0) ||
       !glbMeta.animations.some(a=>a.name===m.clip)) throw Error('Bad clip '+name);
    end+=m.count;
    const fps=fast.has(name)?16:slower.has(name)?4:6;
    const count=dormant.has(name)?0:Math.min(m.count,Math.ceil(fps*m.seconds)+1);
    const start=frames.length;
    for(let j=0;j<count;++j) {
        const index=m.start+Math.round(j*(m.count-1)/(count-1));
        frames.push(source.subarray(begin+index*stride,begin+(index+1)*stride));
    }
    rows.push('{'+start+','+count+','+m.seconds.toFixed(8)+'f}, // '+name);
    clips[name]={...m,source_start:m.start,source_samples:m.count,start,count,
        behavior:dormant.has(name)?'not scheduled':tags[name]??'routine'};
}
if(end!==old || ord.length!==facts.slots || !frames.length) throw Error('Clip ranges do not cover CAT1');
const prefix=Buffer.from(source.subarray(0,begin));
prefix.writeUInt32LE(frames.length,12);
const out=Buffer.concat([prefix,...frames]);
const raw=frames.length*(44*v+4*i);
fs.writeFileSync(path.join(modelDir,'poker-cat-poses.bin'),out);
fs.writeFileSync(path.join(modelDir,'CatClips.inl'),rows.join('\n')+'\n');
fs.writeFileSync(path.join(game,'assets','textures','poker-cat-atlas.png'),atlas);
const meta={revision:'Gunther v053',...clips,facts:{...facts,
    source_frames:old,source_pose_sha256:facts.pose_sha256,frames:frames.length,runtime_meshes:frames.length,
    cache_bytes:out.length,cache_mib:out.length/2**20,estimated_raw_vertex_index_mib:raw/2**20,pose_sha256:sha(out)}};
fs.writeFileSync(path.join(modelDir,'cat-pose-manifest.json'),JSON.stringify(meta,null,2)+'\n');
console.log(JSON.stringify(meta.facts,null,2));
