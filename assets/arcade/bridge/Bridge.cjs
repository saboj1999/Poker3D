
"use strict";
// Trusted local arcade cartridges only. No server, socket or external packages.
const fs=require("node:fs"), path=require("node:path"), {spawn}=require("node:child_process");
const {inflateSync}=require("node:zlib"), {setTimeout:delay}=require("node:timers/promises");
const W=1280,H=960,STRIDE=W*4,PIXELS=STRIDE*H, STEP_MS=1000/60;
const O=(k)=>{const i=process.argv.indexOf(k);return i>=0?process.argv[i+1]:undefined;};
const project=path.resolve(O("--project")||path.join(__dirname,"stock-signal-catcher"));
const arg=O("--session");if(!arg){console.error("Usage: node Bridge.cjs --project <trusted-folder> --session <new-session-dir>");process.exit(2);}
const session=path.resolve(arg);
const inputFile=path.join(session,"input.json"), frameFile=path.join(session,"frame.rgba"), statFile=path.join(session,"status.json");
const stopFile=path.join(session,"stop");
const mime={".png":"image/png",".jpg":"image/jpeg",".jpeg":"image/jpeg",".gif":"image/gif",".webp":"image/webp",".svg":"image/svg+xml"};
let stopping=false, child=null, browserError="", dropped=0, currentPhase="starting";
process.on("SIGINT",()=>{stopping=true;});process.on("SIGTERM",()=>{stopping=true;});
function inside(root,p){
  if(!p.startsWith(root+path.sep))throw Error("Asset escapes the supplied project");
  return p;
}
function load(p){
  const root=fs.realpathSync(p);
  const m=JSON.parse(fs.readFileSync(inside(root,fs.realpathSync(path.join(root,"cartridge.json"))),"utf8").replace(/^\uFEFF/,""));
  if(m.schema!=="caldera.arcade.cartridge/1" || m.viewport?.join("x")!=="1280x960" || m.ticksPerSecond!==60)throw Error("Unsupported arcade cartridge schema, viewport or tick rate");
  const codePath=inside(root,fs.realpathSync(path.join(root,"src","game.js")));
  if(fs.statSync(codePath).size>256*1024)throw Error("Cartridge JS exceeds 256 KiB");
  const code=fs.readFileSync(codePath,"utf8");if(/<\/script/i.test(code))throw Error("Cartridge source contains a raw closing script tag");
  const assets={}, requestedImages=path.join(root,"assets");let total=0,imageDir=null;
  // Asset-free cartridges need no empty directory in a packaged runtime. Reject linked or malformed existing directories.
  let imageStat;try{imageStat=fs.lstatSync(requestedImages);}catch(e){if(e.code!=="ENOENT")throw e;}
  if(imageStat){if(!imageStat.isDirectory()||imageStat.isSymbolicLink())throw Error("Arcade image folder must be an ordinary directory");imageDir=inside(root,fs.realpathSync(requestedImages));}
  for(const item of (imageDir?fs.readdirSync(imageDir,{withFileTypes:true}):[])){
    if(!item.isFile())throw Error("Arcade assets must be ordinary files: "+item.name);
    const ext=path.extname(item.name).toLowerCase(),key=path.basename(item.name,path.extname(item.name)).toLowerCase();
    const real=inside(root,fs.realpathSync(path.join(imageDir,item.name))), n=fs.statSync(real).size;
    total+=n;
    const own=Object.prototype.hasOwnProperty.call(assets,key);
    if(!mime[ext]||!/^[a-z0-9][a-z0-9-]{0,63}$/.test(key)||own||n<1||n>3*1024*1024||total>24*1024*1024)throw Error("Invalid, duplicate or oversized image "+item.name);
    assets[key]="data:"+mime[ext]+";base64,"+fs.readFileSync(real).toString("base64");
  }
  return {m,code,assets};
}
function browser(){
  const list=[];
  for(const root of [process.env.ProgramFiles,process.env["ProgramFiles(x86)"],process.env.LOCALAPPDATA].filter(Boolean)){
    list.push(path.join(root,"Microsoft","Edge","Application","msedge.exe"),path.join(root,"Google","Chrome","Application","chrome.exe"));
  }
  const found=list.find(p=>fs.existsSync(p));if(!found)throw Error("A local Edge or Chrome installation is required");
  return found;
}
function atom(file,data){
  const temp=file+".tmp";fs.writeFileSync(temp,data);
  try{fs.renameSync(temp,file);return true;}
  catch(e){if(e.code==="EPERM"||e.code==="EBUSY"||e.code==="EACCES"){dropped++;return false;}throw e;}
}
function status(phase,extra={}){
  currentPhase=phase;atom(statFile,JSON.stringify({schema:"p3d-arcade-status/1",phase,pid:process.pid,...extra}));
}
function cdp(){
  const pending=new Map();let request=0,bytes=Buffer.alloc(0),closed=false;
  child=spawn(browser(),[
    "--headless=new","--remote-debugging-pipe","--no-first-run","--no-default-browser-check",
    "--disable-background-networking","--disable-default-apps","--disable-extensions","--disable-component-update",
    "--disable-sync","--user-data-dir="+path.join(session,"browser-profile"),"about:blank"
  ],{windowsHide:true,stdio:["ignore","ignore","pipe","pipe","pipe"]});
  const die=why=>{closed=true;for(const p of pending.values()){clearTimeout(p.timer);p.reject(Error(why));}pending.clear();};
  child.once("error",e=>die(e.message));child.once("exit",()=>die("Private browser stopped unexpectedly"));
  child.stderr.on("data",x=>{browserError=(browserError+x.toString()).slice(-2048);});
  child.stdio[3].on("error",e=>die(e.message));
  child.stdio[4].on("data",x=>{
    bytes=Buffer.concat([bytes,x]);
    if(bytes.length>48*1024*1024){die("Browser response exceeded limit");child.kill();return;}
    for(let match;(match=bytes.indexOf(0))>=0;){
      let msg;
      try{msg=JSON.parse(bytes.subarray(0,match).toString("utf8"));}catch{die("Malformed browser response");return;}
      bytes=bytes.subarray(match+1);
      const p=pending.get(msg.id);if(!p)continue;
      pending.delete(msg.id);clearTimeout(p.timer);
      if(msg.error)p.reject(Error(msg.error.message));else p.resolve(msg.result);
    }
  });
  return (method,params={},sessionId)=>new Promise((resolve,reject)=>{
    if(closed){reject(Error("Private browser already closed"));return;}
    const id=++request;
    const timer=setTimeout(()=>{pending.delete(id);reject(Error("Browser command timed out: "+method));},7000);
    pending.set(id,{resolve,reject,timer});child.stdio[3].write(JSON.stringify({id,method,params,sessionId})+"\0");
  });
}
function cartridgeMarkup({m,code,assets}){
  const encoded=JSON.stringify(assets).replace(/</g,"\\u003c");
  return '<!doctype html><meta charset="utf-8"><meta http-equiv="Content-Security-Policy" content="default-src \'none\'; img-src data:; script-src \'unsafe-inline\'; base-uri \'none\'; form-action \'none\'"><canvas width="1280" height="960"></canvas><script>\n'+
    'window.__awError=""; window.addEventListener("error",e=>window.__awError=e.message); let factory; const ArcadeWorkshop={register(f){if(factory||typeof f!=="function")throw Error("Expected exactly one cartridge factory");factory=f;}};\n'+code+'\n</script><script>\n'+
    'window.__awStart=async()=>{if(window.__awError)throw Error(window.__awError);if(!factory)throw Error("Missing ArcadeWorkshop.register");const assets=Object.create(null);await Promise.all(Object.entries('+encoded+').map(async ([name,url])=>{const image=new Image();image.src=url;await image.decode();assets[name]=image;}));const canvas=document.querySelector("canvas"),ctx=canvas.getContext("2d",{alpha:false});const game=factory({width:1280,height:960,assets});for(const k of ["tick","paint","snapshot"])if(!game||typeof game[k]!=="function")throw Error("Missing cartridge "+k);window.__awFrame=(ticks,down,pressed)=>{for(let i=0;i<ticks;++i) game.tick(1/60,{down,pressed:i===0?pressed:{}});ctx.save();try{game.paint(ctx);}finally{ctx.restore();}const state=game.snapshot();if(!state||typeof state!=="object"||Array.isArray(state))throw Error("Invalid cartridge snapshot");return {image:canvas.toDataURL("image/png").slice(22),state};};return true;};\n</script>';
}
function paeth(a,b,c){
  const t=a+b-c,da=Math.abs(t-a),db=Math.abs(t-b),dc=Math.abs(t-c);
  return da<=db&&da<=dc?a:db<=dc?b:c;
}
function decodeRgb(png){
  if(png.length>8*1024*1024||png.length<45||!png.subarray(0,8).equals(Buffer.from([137,80,78,71,13,10,26,10])))throw Error("Invalid browser PNG");
  let channels=0;const chunks=[];
  for(let at=8;at+12<=png.length;){
    const n=png.readUInt32BE(at), type=png.toString("ascii",at+4,at+8), start=at+8;
    if(start+n+4>png.length)throw Error("Browser PNG chunk overflow");
    if(type==="IHDR"){
      if(n!==13||png.readUInt32BE(start)!==W||png.readUInt32BE(start+4)!==H||png[start+8]!==8||
         ![2,6].includes(png[start+9])||png[start+10]||png[start+11]||png[start+12])throw Error("Unexpected browser PNG format");
      channels=png[start+9]===6?4:3;
    } else if(type==="IDAT")chunks.push(png.subarray(start,start+n));
    else if(type==="IEND")break;
    at=start+n+4;
  }
  if(!channels||!chunks.length)throw Error("Missing browser PNG data");
  const row=W*channels;
  const flat=inflateSync(Buffer.concat(chunks),{maxOutputLength:(row+1)*H});
  if(flat.length!==(row+1)*H)throw Error("Unexpected browser PNG payload length");
  const result=Buffer.allocUnsafe(32+PIXELS);
  let cur=Buffer.alloc(row),prior=Buffer.alloc(row),out=32;
  for(let y=0,s=0;y<H;++y){
    const filter=flat[s++];if(filter>4)throw Error("Unknown browser PNG filter");
    if(filter===0){flat.copy(cur,0,s,s+row);s+=row;}
    else for(let x=0;x<row;++x){
      const a=x>=channels?cur[x-channels]:0,b=prior[x],c=x>=channels?prior[x-channels]:0;
      const add=filter===1?a:filter===2?b:filter===3?(a+b)>>1:paeth(a,b,c);
      cur[x]=(flat[s++]+add)&255;
    }
    if(channels===4){cur.copy(result,out);out+=row;}
    else for(let i=0;i<row;i+=3){result[out++]=cur[i];result[out++]=cur[i+1];result[out++]=cur[i+2];result[out++]=255;}
    [cur,prior]=[prior,cur];
  }
  return result;
}
function readInput(){
  try{
    if(fs.statSync(inputFile).size>2048)return null;
    const a=JSON.parse(fs.readFileSync(inputFile,"utf8").replace(/^\uFEFF/,""));
    if(!Number.isInteger(a.seq)||a.seq<1||a.seq>0xffffffff||typeof a.active!=="boolean")return null;
    if(a.stop===true)stopping=true;
    const down={left:a.down?.left===true,right:a.down?.right===true,up:a.down?.up===true,down:a.down?.down===true};
    const pressed={start:a.pressed?.start===true,reset:a.pressed?.reset===true,pause:a.pressed?.pause===true,jam:a.pressed?.jam===true};
    return {seq:a.seq,active:a.active,down,pressed};
  } catch(e){if(e.code!=="ENOENT"&&!(e instanceof SyntaxError))throw e;return null;}
}
async function main(){
  fs.mkdirSync(session,{recursive:true});
  if(fs.existsSync(stopFile)||fs.existsSync(frameFile)||fs.existsSync(path.join(session,"browser-profile")))throw Error("Supply a unique, fresh session directory");
  const cartridge=load(project);status("starting",{cartridge:cartridge.m.id});
  const rpc=cdp();
  await rpc("Browser.getVersion");
  const {targetId}=await rpc("Target.createTarget",{url:"about:blank"});
  const {sessionId}=await rpc("Target.attachToTarget",{targetId,flatten:true});
  const page=(m,p)=>rpc(m,p,sessionId);
  await page("Page.enable",{});
  const {frameTree}=await page("Page.getFrameTree",{});
  await page("Page.setDocumentContent",{frameId:frameTree.frame.id,html:cartridgeMarkup(cartridge)});
  const evaluate=async expression=>{
    const r=await page("Runtime.evaluate",{expression,awaitPromise:true,returnByValue:true});
    if(r.exceptionDetails)throw Error(r.exceptionDetails.exception?.description||r.exceptionDetails.text);
    return r.result.value;
  };
  await evaluate("window.__awStart()");
  let frame=0,ack=0,active=false,down={},seq=0,lastInput=0,lastTime=performance.now(),nextFrame=lastTime,carry=0,lastStatus=0,dirty=true,failedFrame=false,edges={};
  let lastSnap=null, lastReportedActive=null;
  while(!stopping&&!fs.existsSync(stopFile)){
    const now=performance.now(),a=readInput();
    if(a&&a.seq>seq){
      seq=a.seq;lastInput=now;
      active=a.active;down=active?a.down:{};edges=active?a.pressed:{};
      dirty=true;
    }
    if(active&&now-lastInput>1250){active=false;down={};edges={};carry=0;dirty=true;}
    if(active)carry+=Math.min(100,Math.max(0,now-lastTime));else carry=0;
    lastTime=now;
    if(now>=nextFrame&&(active||dirty||failedFrame)){
      let count=active?Math.min(6,Math.floor(carry/STEP_MS)):0;
      if(active&&dirty&&count===0&&Object.values(edges).some(Boolean)){count=1;}
      carry=Math.max(0,carry-count*STEP_MS);
      const {image,state}=await evaluate("window.__awFrame("+count+","+JSON.stringify(down)+","+JSON.stringify(edges)+")");
      if(count>0||!active){ack=seq;edges={};}
      const payload=decodeRgb(Buffer.from(image,"base64"));
      payload.write("AWF1",0,"ascii");
      payload.writeUInt32LE(++frame,4);payload.writeUInt32LE(ack,8);
      payload.writeUInt32LE(W,12);payload.writeUInt32LE(H,16);payload.writeUInt32LE(STRIDE,20);
      payload.writeUInt32LE(PIXELS,24);payload.writeUInt32LE(Number.isInteger(state.cue) && state.cue>=0 && state.cue<=0xffffffff && (state.cue&255)<=7 ? state.cue>>>0 : 0,28);
      failedFrame=!atom(frameFile,payload);
      if(!failedFrame){lastSnap=state;dirty=false;}
      nextFrame=performance.now()+Math.max(0,50-(performance.now()-now));
      if(!failedFrame&&(currentPhase!=="ready"||lastReportedActive!==active||now-lastStatus>200)){
        status("ready",{cartridge:cartridge.m.id,active,frame,ack,dropped,snapshot:lastSnap});
        lastStatus=now;lastReportedActive=active;
      }
    }
    await delay(11);
  }
  status("stopped",{cartridge:cartridge.m.id,frame,ack});
  await rpc("Browser.close").catch(()=>{});
}
main().catch(e=>{
  try{if(fs.existsSync(session))status("error",{detail:String(e.message).slice(0,500)});}catch{}
  console.error("Arcade bridge: "+e.message);
  if(browserError)console.error(browserError);
  process.exitCode=1;
}).finally(()=>{if(child&&!child.killed)child.kill();});
