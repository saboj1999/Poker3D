const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),{spawn}=require('node:child_process');
const home=process.cwd(),dir=fs.mkdtempSync(path.join(home,'bridge-proof-'));
const child=spawn(process.execPath,[path.join(home,'bridge','Bridge.cjs'),'--project',path.join(home,'cartridge'),'--session',dir],{windowsHide:true,stdio:['ignore','ignore','inherit']});
const wait=ms=>new Promise(r=>setTimeout(r,ms));
let seq=0;
function put(active,down={},pressed={}){
 const f=path.join(dir,'input.json');fs.writeFileSync(f+'.proof',JSON.stringify({seq:++seq,active,down,pressed}));fs.renameSync(f+'.proof',f);
}
async function status(ok){
 const end=Date.now()+6500;while(Date.now()<end){
  let s;try{s=JSON.parse(fs.readFileSync(path.join(dir,'status.json'),'utf8'));}catch{}
  if(s?.phase==='failed')throw Error(JSON.stringify(s));if(s?.phase==='ready'&&ok(s))return s;
  if(child.exitCode!==null)throw Error('Bridge quit '+child.exitCode);
  await wait(35);
 }throw Error('Bridge status timed out, seq '+seq);
}
(async()=>{
 try{
  const init=await status(s=>s.snapshot.phase==='title');assert.equal(init.cartridge,'neon-dispatch');
  put(true,{right:true},{start:true});let v=await status(s=>s.ack===seq&&s.snapshot.x>=6);assert.equal(v.snapshot.y,1);assert.equal(v.snapshot.cue&255,1);
  put(true,{right:true});await status(s=>s.ack===seq&&s.snapshot.x>=12);put(true,{right:true});await status(s=>s.ack===seq&&s.snapshot.x===17);put(true,{down:true},{jam:true});
  v=await status(s=>s.ack===seq&&s.snapshot.y>1);assert.equal(v.snapshot.charge,0);assert(v.snapshot.pulse>0);assert.equal(v.snapshot.cue&255,4);
  put(true,{up:true});await status(s=>s.ack===seq&&s.snapshot.y===1);
  put(true,{left:true});await status(s=>s.ack===seq&&s.snapshot.x<16);
  put(false);const frozen=await status(s=>s.ack===seq&&!s.active);
  await wait(300);assert.equal((await status(s=>s.ack===seq)).snapshot.turn,frozen.snapshot.turn);
  const frame=fs.readFileSync(path.join(dir,'frame.rgba'));assert.equal(frame.toString('ascii',0,4),'AWF1');
  assert.equal(frame.length,32+1280*960*4); assert.equal(frame.readUInt32LE(28),frozen.snapshot.cue); assert.equal(frame.readUInt32LE(28)&255,4);
  console.log('PASS Neon Dispatch cabinet bridge: 4 directions, start, jam, focus freeze, 1280x960 frame.');
 }finally{fs.writeFileSync(path.join(dir,'stop'),'stop\n');}
})().catch(e=>{console.error(e);process.exitCode=1;});