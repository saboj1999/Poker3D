'use strict';
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
let game;
const code=fs.readFileSync(process.argv[2],'utf8');
assert(code.includes('return {tick,paint,snapshot:'));
vm.runInNewContext(code.replace('return {tick,paint,snapshot:', 'return {tick,paint,_get:()=>s,_set:v=>{s=v;},snapshot:'),{ArcadeWorkshop:{register:make=>{game=make({width:1280,height:960});}}});
const snapshot=()=>game.snapshot(), tap=(k)=>game.tick(1/60,{pressed:{[k]:true}});
tap('start');
const levelOne=structuredClone(game._get());
const actions=['right','down','left','up'];
const offset=[1,19,-1,-19];
const flood=(grid,start)=>{const d=Array(grid.length).fill(1000),q=[start]; d[start]=0;
 for(let j=0;j<q.length;j++)for(const off of offset){const i=q[j]+off;if(grid[i]&&d[i]===1000){d[i]=d[q[j]]+1;q.push(i);}}return d;};
const advance=(n,jam)=>game.tick(.112,{pressed:{[actions[n]]:true,jam:jam}});
let dispatches=0;
for(let sector=1;sector<=3;sector++){
  assert.equal(snapshot().sector,sector);
  const g=game._get();
  assert(g.cargo.every(c=>flood(g.grid,g.p.i)[c.home]<1000&&flood(g.grid,g.p.i)[c.dest]<1000));
  while(game._get().phase==='playing'){
    const start=structuredClone(game._get());
    const carrying=start.carry;
    const goals=carrying>=0?[start.cargo[carrying].dest]:start.cargo.filter(c=>!c.done).map(c=>c.home);
    const lookup=goals.map(goal=>flood(start.grid,goal));
    let beam=[{s:start,inputs:[]}], solution;
    for(let depth=0;depth<70&&!solution;depth++){
      const next=[],seen=new Set();
      for(const b of beam)for(let n=0;n<4&&!solution;n++){
        if(!start.grid[b.s.p.i+offset[n]])continue;
        for(const jam of [false,true]){
          if(jam&&(!b.s.charge||b.s.pulse>0))continue;
          game._set(structuredClone(b.s));advance(n,jam);
          const t=game._get();if(t.lives<start.lives)continue;
          const inputs=[...b.inputs,[n,jam]];
          if(t.carry!==carrying){solution=inputs;break;}
          const tag=[t.p.i,...t.drones.map(d=>d.i),t.charge,Math.ceil(t.pulse*10)].join(',');
          if(seen.has(tag))continue;seen.add(tag);
          const distance=Math.min(...lookup.map(d=>d[t.p.i]));
          const threat=Math.min(...t.drones.map(d=>Math.abs(d.i%19-t.p.i%19)+Math.abs(Math.floor(d.i/19)-Math.floor(t.p.i/19))));
          const cost=distance+(t.pulse>0?0:Math.max(0,4-threat)*.45)-t.charge*.6;
          next.push({s:structuredClone(t),inputs,cost});
        }
      }
      beam=next.sort((a,b)=>a.cost-b.cost).slice(0,96);
    }
    assert(solution,'no safe route to package or terminal');
    game._set(start);for(const [n,jam] of solution)advance(n,jam);
    if(carrying>=0)dispatches++;
  }
  assert.equal(snapshot().phase,sector===3?'won':'sector');
  if(sector!==3)tap('start');
}
assert.equal(dispatches,9);
assert(snapshot().score>=2700&&snapshot().lives===3);
const result=snapshot();
const bust=structuredClone(levelOne);
bust.lives=1;bust.safe=0;bust.drones[0].i=bust.p.i;
game._set(bust);game.tick(.112,{});
assert.equal(snapshot().phase,'gameover');
tap('start');assert.equal(snapshot().phase,'playing');assert.equal(snapshot().score,0);
console.log('PASS: 3 sectors, 9 packages delivered, score '+result.score+', collision, game over and retry.');