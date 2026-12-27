import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';

// Use only exact approved source; never stage into a live game or source tree.
const [pack,output] = process.argv.slice(2);
assert(pack && output, 'Usage: node Stage-GuntherV059.mjs EXTRACTED_APPROVED_PACK NEW_EMPTY_OVERLAY');
assert(!fs.existsSync(output),'Output must be new; never overwrite current cache');
const root=path.resolve(pack), dest=path.resolve(output);
assert(root!==dest && !dest.startsWith(root+path.sep),'Output must be separate from authorized source');
const sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const dir=path.join(root,'caldera','extended');
const expected={
 'CatClips.inl':'a28e5f873da357f013950ac1366ff343b4cb9da672c3dce646395ba3b1ae1489',
 'cat-pose-manifest.json':'f2bd9e571a563b2dbcc6c8f30576a377b54801cfe653216e10f0c0c87015e89c',
 'poker-cat-poses.bin':'c89bf2788cbf5d111dcc50e6fe6858fe24e62a1797af7e62748d7d1a077f8798',
 'poker-cat-atlas.png':'a477fc5400b37832dd0f5fcfa667a683961ded1f1928bcc390fe74154d923db1'
};
const files=Object.fromEntries(Object.entries(expected).map(([k,h])=>{
 const b=fs.readFileSync(path.join(dir,k)); assert.equal(sha(b),h,'approved v059 SHA mismatch '+k);return[k,b];
}));
const glb=fs.readFileSync(path.join(root,'standard','cat-animations-portable.glb'));
assert.equal(sha(glb),'02928cc69b59bf7e74faadf39f5a1853378f86f466c49f9e37c1544c0ed2c702');
const gm=JSON.parse(glb.toString('utf8',20,20+glb.readUInt32LE(12)));
assert.equal(gm.animations.length,34);
const manifest=JSON.parse(files['cat-pose-manifest.json']);
const p=files['poker-cat-poses.bin'];
const [magic,v,i,n]=[0,4,8,12].map(k=>p.readUInt32LE(k));
assert.deepEqual([magic,v,i,n],[0x31544143,9725,47016,1596]);
assert.equal(p.length,16+8*v+4*i+12*v*n);
const order=['idle','walk','settle','rise','hopUp','hopDown','laugh','goofyWalk','startle','hopMedium',
 'floorNap','rollOver','run','stretch','sitDown','seatedIdle','standUp','mousePlay','mouseSwat','mouseLoop',
 'eat','drink','squat','goToSleep','sleep','wakeUp','dance','turnLeft','turnRight','landSoft','landHeavy',
 'lickPaw','washFace','groomBody','archBack'];
const rows=files['CatClips.inl'].toString().trim().split(/\r?\n/);
assert.equal(rows.length,order.length);
// Source uses repo-native LF; exact staged artist bytes retain their CRLF.
const compiledRows=fs.readFileSync(new URL('../assets/models/room-cat/CatClipsV059.inl',import.meta.url),'utf8').trim().split(/\r?\n/);
assert.deepEqual(compiledRows,rows,'compiled v059 rows disagree with exact artist cache');
let end=0;
for(let index=0;index<order.length;index++){
 const key=order[index], slot=manifest[key], a=rows[index].match(/^\{(\d+),(\d+),([\d.]+)f\}, \/\/ (\w+)$/);
 assert(a&&a[4]===key,'invalid clip row '+key);
 assert(slot.start===end&&slot.count>1&&slot.seconds>0&&gm.animations.some(x=>x.name===slot.clip));
 assert.equal(Number(a[1]),slot.start);assert.equal(Number(a[2]),slot.count);
 assert(Math.abs(Number(a[3])-slot.seconds)<1e-6,'seconds mismatch');
 end+=slot.count;
}
assert.equal(end,n);
assert.equal(manifest.dance.start,1024);assert.equal(manifest.dance.count,161);
assert.equal(manifest.facts.frames,n);assert.equal(manifest.facts.slots,35);
assert.equal(manifest.facts.pose_sha256,expected['poker-cat-poses.bin']);assert.equal(manifest.facts.atlas_sha256,expected['poker-cat-atlas.png']);
for(let k=0;k<2*v;k++){const x=p.readFloatLE(16+4*k);assert(Number.isFinite(x)&&x>=0&&x<=1,'invalid UV');}
for(let k=0;k<i;k++) assert(p.readUInt32LE(16+8*v+4*k)<v,'bad index');
const targets={'CatClips.inl':'assets/models/room-cat/CatClipsV059.inl','cat-pose-manifest.json':'assets/models/room-cat/cat-pose-manifest.json','poker-cat-poses.bin':'assets/models/room-cat/poker-cat-poses.bin','poker-cat-atlas.png':'assets/textures/poker-cat-atlas.png'};
const pins=JSON.parse(fs.readFileSync(new URL('./LocalCasinoAssets-GuntherV059.json',import.meta.url)));
for(const [key,relative] of Object.entries(targets))assert(pins.some(x=>x.path===relative&&x.sha256===expected[key]));
fs.mkdirSync(dest,{recursive:false});
for(const [k,relative] of Object.entries(targets)){
 const target=path.join(dest,relative);fs.mkdirSync(path.dirname(target),{recursive:true});
 fs.writeFileSync(target,files[k],{flag:'wx'});assert.equal(sha(fs.readFileSync(target)),expected[k]);
}
const receipt={scope:'Private opt-in source overlay, exact full v059. No downsample, native profiling pending.',
 frames:n,slots:35,vertices:v,indices:i,rawEagerVertexIndexMiB:n*(44*v+4*i)/2**20,
 sourceManifestReportedMeshes:manifest.facts.runtime_meshes,loaderUploads:n,manifestOriginalPreserved:true,pins};
fs.writeFileSync(path.join(dest,'GuntherV059-stage-receipt.json'),JSON.stringify(receipt,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(receipt,null,2));
