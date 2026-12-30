// Neon Dispatch: original offline Arcade Workshop cartridge.
ArcadeWorkshop.register(({width,height}) => {
  const W=19,H=13,C=52,X=(width-W*C)/2,Y=165;
  const dirs=[[1,0],[0,1],[-1,0],[0,-1]], colors=["#ffd074","#82f7f3","#c8a0ff"];
  const labels=["AMBER","CYAN","VIOLET"], dz=["DOCK NINE","THE SERVICE GRID","NIGHT EXCHANGE"];
  const at=(x,y)=>y*W+x, cx=i=>X+(i%W+.5)*C, cy=i=>Y+(Math.floor(i/W)+.5)*C;
  const step=(i,d)=>{const [dx,dy]=dirs[d];return i+dx+dy*W;};
  let s,best=0,cueId=0,cue=0,run=0;
  function sound(id){cueId=(cueId+1)&0xffffff;cue=(cueId*256+id)>>>0;}
  const drone=(i,offset)=>({...body(i),roam:-1,chase:0,wait:32+offset,motion:0});
  function random(n){s.rand=(Math.imul(s.rand,1664525)+1013904223)>>>0;return Math.floor(s.rand/4294967296*n);}
  function maze(seed){
    const rand=n=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return Math.floor(seed/4294967296*n);};
    const grid=new Uint8Array(W*H), stack=[at(1,1)]; grid[stack[0]]=1;
    while(stack.length){
      const i=stack[stack.length-1],x=i%W,y=Math.floor(i/W);
      const choices=dirs.map(([dx,dy],d)=>[x+dx*2,y+dy*2,d])
        .filter(([px,py])=>px>0&&px<W-1&&py>0&&py<H-1&&!grid[at(px,py)]);
      if(!choices.length){stack.pop();continue;}
      const [px,py,d]=choices[rand(choices.length)]; grid[step(i,d)]=1;grid[at(px,py)]=1;stack.push(at(px,py));
    }
    const loops=[];
    for(let y=1;y<H-1;y++)for(let x=1;x<W-1;x++){
      const i=at(x,y);if(!grid[i]&&((x%2===0&&y%2===1)||(x%2===1&&y%2===0)))loops.push(i);
    }
    for(let n=0;n<25;n++)grid[loops.splice(rand(loops.length),1)[0]]=1;
    return grid;
  }
  const stations=[[17,11],[3,11],[17,3]], pickups=[[5,3],[13,9],[9,7]];
  const tile=([x,y])=>at(x,y);
  const body=i=>({i,prev:i,d:0});
  function level(n,score=0,lives=3){
    s={n,score,lives,grid:maze([20903,61841,81733][n]),p:body(at(1,1)),drones:[drone(at(15,7),0),drone(at(11,11),14)],
       rand:(20903+Math.imul(run+1,2999)+n*14779)>>>0,
       cargo:pickups.map((p,index)=>({i:tile(p),home:tile(p),dest:tile(stations[index]),done:false})),
       carry:-1,phase:"playing",paused:false,want:-1,clock:0,turn:0,safe:1.9,pulse:0,charge:1,note:""};
  }
  function reset(){level(0);s.phase="title";}
  function distance(goal){
    const ds=new Int16Array(W*H);ds.fill(999);ds[goal]=0;const q=[goal];
    for(let j=0;j<q.length;j++)for(let d=0;d<4;d++){
      const a=step(q[j],d);if(s.grid[a]&&ds[a]===999){ds[a]=ds[q[j]]+1;q.push(a);}
    }
    return ds;
  }
  function move(b,d){b.prev=b.i;if(s.grid[step(b.i,d)]){b.i=step(b.i,d);b.d=d;}}
  function pickup(){
    if(s.carry>=0){
      const item=s.cargo[s.carry];
      if(s.p.i===item.dest){
        item.done=true;s.carry=-1;s.score+=300+Math.round(Math.max(0,120-s.turn)/3);
        best=Math.max(best,s.score);s.charge=Math.min(2,s.charge+1);s.note="DELIVERY ACCEPTED";
        if(s.cargo.every(c=>c.done)){s.phase=s.n===2?"won":"sector";sound(6);}else sound(3);
      }
    }else{
      const index=s.cargo.findIndex(c=>!c.done&&s.p.i===c.i);
      if(index>=0){s.carry=index;s.note="ROUTE TO "+labels[index]+" TERMINAL";sound(2);}
    }
  }
  function hit(){
    if(s.safe>0||s.pulse>0||!s.drones.some(d=>d.i===s.p.i||(d.prev===s.p.i&&d.i===s.p.prev)))return;
    s.lives--;if(!s.lives){s.phase="gameover";sound(7);return;}sound(5);
    if(s.carry>=0){s.cargo[s.carry].i=s.cargo[s.carry].home;s.carry=-1;}
    s.p=body(at(1,1));s.drones=[drone(at(15,7),0),drone(at(11,11),14)];
    s.safe=2.2;s.note="INTERCEPTED / BACK AT DEPOT";
  }
  const pace=.112;
  function tick(dt,{down={},pressed={}}){
    if(pressed.reset){reset();return;}
    if(s.phase!=="playing"){
      if(pressed.start){if(s.phase==="sector")level(s.n+1,s.score,s.lives);else {run++;level(0);}sound(1);}
      return;
    }
    if(pressed.pause)s.paused=!s.paused;
    if(s.paused)return;
    if(pressed.jam&&s.charge&&s.pulse<=0){s.charge--;s.pulse=3.1;s.note="JAMMER ACTIVE";sound(4);}
    const direction=["right","down","left","up"].findIndex(k=>pressed[k]);
    const held=["right","down","left","up"].findIndex(k=>down[k]);
    if(direction>=0||held>=0)s.want=direction>=0?direction:held;
    s.safe=Math.max(0,s.safe-dt);s.pulse=Math.max(0,s.pulse-dt);s.clock+=dt;
    while(s.clock>=pace&&s.phase==="playing"){
      s.clock-=pace;s.turn++;
      s.p.prev=s.p.i;
      if(s.want>=0&&s.grid[step(s.p.i,s.want)])move(s.p,s.want);
      else if(s.want>=0)move(s.p,s.p.d);
      for(let j=0;j<s.drones.length;j++){
        const d=s.drones[j];d.prev=d.i;
        if(s.pulse>0){d.chase=0;d.wait=Math.max(d.wait,12);continue;}
        if(d.wait>0)d.wait--;
        // Movement budget is independent of path choice: 52%, 59%, 66% of courier speed.
        d.motion += [52,59,66][s.n];
        if(d.motion<100 || s.turn<(j?16:10))continue;
        d.motion %= 100;
        const toPlayer=distance(s.p.i)[d.i];
        if(d.chase===0&&d.wait===0&&s.safe===0&&toPlayer<=4+s.n&&random(4)===0){
          d.chase=5+s.n;d.wait=24+random(24);
        }
        let aim=s.p.i;
        if(d.chase>0){d.chase--;if(toPlayer>8+s.n)d.chase=0;}
        if(d.chase===0){
          const fromHere=distance(d.i);
          if(d.roam<0||d.i===d.roam){
            const targets=[];
            for(let i=0;i<s.grid.length;i++)if(s.grid[i]&&fromHere[i]>=5&&fromHere[i]<=12)targets.push(i);
            d.roam=targets.length?targets[random(targets.length)]:at(15,7);
          }
          aim=d.roam;
        }
        const ds=distance(aim);let pick=-1,min=1000;
        const bias=random(4);
        for(let k=0;k<4;k++){const t=(k+bias)%4,f=step(d.i,t);if(s.grid[f]&&ds[f]<min){pick=t;min=ds[f];}}
        if(pick>=0&&d.i!==aim)move(d,pick);
      }
      const lives=s.lives; hit();if(s.lives===lives)pickup();
    }
  }
  function paint(ctx){
    function txt(t,x,y,size,col="#e3f2fc",align="left",family="Consolas, monospace"){
      ctx.fillStyle=col;ctx.font="700 "+size+"px "+family;ctx.textAlign=align;ctx.textBaseline="top";ctx.fillText(t,x,y);
    }
    function rect(x,y,w,h,fill,stroke){
      ctx.fillStyle=fill;ctx.fillRect(x,y,w,h);
      if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=1;ctx.strokeRect(x+.5,y+.5,w-1,h-1);}
    }
    function shape(x,y,pts,fill){
      ctx.fillStyle=fill;ctx.beginPath();pts.forEach(([dx,dy],j)=>j?ctx.lineTo(x+dx,y+dy):ctx.moveTo(x+dx,y+dy));ctx.closePath();ctx.fill();
    }
    const grad=ctx.createLinearGradient(0,0,1280,960);grad.addColorStop(0,"#0c192c");grad.addColorStop(1,"#140d25");
    rect(0,0,width,height,grad);rect(30,30,width-60,height-60,"#0d1725","#31455c");
    txt("NEON DISPATCH",72,50,49,"#80f7ea","left","Arial,sans-serif");
    txt("NIGHT SHIFT / 0"+(s.n+1)+"  "+dz[s.n],75,113,23,"#9db5d1");
    const stats=[["SCORE",String(s.score).padStart(5,"0")],["LIVES",s.lives+" / 3"],["JAMMER",s.pulse>0?s.pulse.toFixed(1)+"s":s.charge+" READY"]];
    stats.forEach(([label,value],i)=>{const x=716+i*168;rect(x,59,152,69,"#14233b","#304562");txt(label,x+13,68,15,"#98b4cf");txt(value,x+13,92,23,i===2?"#80f7ea":"#edf6ff");});
    rect(X-7,Y-7,W*C+14,H*C+14,"#121b32","#465a82");
    for(let i=0;i<s.grid.length;i++){
      const x=cx(i)-C/2,y=cy(i)-C/2;
      if(!s.grid[i]){rect(x,y,C,C,(i%3===0?"#202a4c":"#1b2542"),"#263555");if(i%5===2)rect(x+10,y+23,13,2,"#4b5d83");}
      else {rect(x,y,C,C,"#0b1326");rect(x+25,y+25,2,2,"#2b415b");}
    }
    for(let k=0;k<3;k++){
      const c=s.cargo[k],col=colors[k],x=cx(c.dest),y=cy(c.dest),active=s.carry===k;
      rect(x-20,y-20,40,40,active?"#304156":"#172439",c.done?"#516278":col);
      txt(c.done?"OK":String(k+1),x,y-10,c.done?15:20,c.done?"#8aa0b6":col,"center");
      if(!c.done&&s.carry!==k){const a=cx(c.i),b=cy(c.i);shape(a,b,[[0,-16],[17,0],[0,16],[-17,0]],col);txt(String(k+1),a,b-8,17,"#0b1326","center");}
    }
    const point=b=>{const a=Math.min(1,s.clock/pace);return [cx(b.prev)*(1-a)+cx(b.i)*a,cy(b.prev)*(1-a)+cy(b.i)*a];};
    for(const d of s.drones){
      const [x,y]=point(d),col=s.pulse>0?"#69839a":d.chase>0?"#ffb36b":"#ff7399";
      shape(x,y,[[-18,-12],[10,-12],[18,0],[10,12],[-18,12],[-12,0]],col);
      rect(x-6,y-4,18,8,"#281630");rect(x+4,y-2,5,4,"#fff0f5");
    }
    const [px,py]=point(s.p);
    ctx.save();ctx.translate(px,py);ctx.rotate(s.p.d*Math.PI/2);
    shape(0,0,[[19,0],[-10,16],[-17,9],[-12,0],[-17,-9],[-10,-16]],"#7cf9c7");
    shape(0,0,[[8,0],[-7,6],[-7,-6]],"#113947");
    if(s.carry>=0)rect(-16,-6,8,12,colors[s.carry]);ctx.restore();
    const done=s.cargo.filter(c=>c.done).length;
    txt("DELIVERIES "+done+" / 3",72,858,22,"#d6e4fa");txt(s.note||"MATCH EACH PACKAGE TO ITS NUMBERED TERMINAL",342,860,19,"#a8c4de");
    txt("WASD / ARROWS   MOVE       SPACE   JAM       P   PAUSE       R   RESET",width/2,895,20,"#a8c4de","center");
    if(s.phase!=="playing"||s.paused){
      const titles={title:"NIGHT SHIFT",sector:"SECTOR CLEARED",won:"SHIFT COMPLETE",gameover:"SIGNAL LOST"};
      rect(0,0,width,height,"rgba(4,9,20,.52)");
      rect(242,284,796,334,"#101e34","#80f7ea");rect(242,284,796,6,"#80f7ea");
      txt("NEON DISPATCH  /  COURIER OPERATIONS",width/2,320,22,"#80f7ea","center");
      txt(s.paused?"PAUSED":titles[s.phase],width/2,376,64,"#f0f9ff","center","Arial,sans-serif");
      txt(s.phase==="title"?"Pick up numbered packages. Deliver them. Dodge patrols.":"SCORE "+s.score+"   /   BEST THIS SESSION "+best,width/2,472,22,"#b7cde7","center");
      txt(s.paused?"P  RESUME":s.phase==="sector"?"ENTER  NEXT SECTOR":s.phase==="title"?"ENTER  START SHIFT":"ENTER  PLAY AGAIN",width/2,552,28,"#ffcf82","center");
    }
  }
  reset();
  return {tick,paint,snapshot:()=>({x:s.p.i%W,y:Math.floor(s.p.i/W),phase:s.phase,paused:s.paused,lives:s.lives,
    score:s.score,best,sector:s.n+1,charge:s.charge,pulse:s.pulse,carry:s.carry,turn:s.turn,
    grid:Array.from(s.grid),cargo:s.cargo.map(c=>({...c})),drones:s.drones.map(d=>d.i),chasing:s.drones.map(d=>d.chase>0),cue})};
});
