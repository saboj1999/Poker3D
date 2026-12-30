/* Workshop host API v1; independent of any specific cartridge. */
(() => {
  "use strict";
  const data=window.ARCADE_BUNDLE;
  const names=["left","right","up","down","start","reset","pause"];
  const keys={ArrowUp:"up",KeyW:"up",ArrowDown:"down",KeyS:"down",ArrowLeft:"left",KeyA:"left",ArrowRight:"right",KeyD:"right",Enter:"start",Space:"start",KeyR:"reset",KeyP:"pause"};
  let entry;
  const register=fn => {
    if(typeof fn!=="function" || entry) throw new Error("A cartridge must register exactly one game factory.");
    entry=fn;
  };
  const width=1280,height=960,step=1/60;
  const snapshotOf = game => {
    const state=game.snapshot();
    if(!state || typeof state!=="object" || Array.isArray(state))
      throw new Error("snapshot() must return a plain state object.");
    return state;
  };
  function makePresenter(screen) {
    let gl;
    try{ gl=screen.getContext("webgl",{alpha:false,antialias:false,preserveDrawingBuffer:false}); }catch{}
    if(!gl) {
      const painter=screen.getContext("2d",{alpha:false});
      if(!painter) throw new Error("No browser canvas context available.");
      return {backend:"canvas",present:(frame,crt)=>{
        if(!crt){painter.drawImage(frame,0,0);return;}
        // Portable curved fallback: bow verticals in narrow horizontal bands.
        painter.fillStyle="#020911";painter.fillRect(0,0,width,height);
        const band=12;
        for(let y=0;y<height;y+=band){
          const dy=(y+band/2-height/2)/(height/2);
          const inset=Math.round(15*dy*dy);
          painter.drawImage(frame,0,y,width,band,inset,y,width-2*inset,band);
        }
      }};
    }
    const vertex=`
      attribute vec2 corner;
      varying vec2 point;
      void main(){point=corner;gl_Position=vec4(corner,0.0,1.0);}
    `;
    const fragment=`
      precision mediump float;
      uniform sampler2D image;
      uniform float amount;
      varying vec2 point;
      void main(){
        vec2 warp=point * (1.0 + amount * point.yx * point.yx);
        vec2 uv=warp * 0.5 + 0.5;
        float edge=max(abs(warp.x),abs(warp.y));
        vec3 rgb=texture2D(image,clamp(uv,0.0,1.0)).rgb;
        vec3 background=vec3(0.008,0.035,0.067);
        gl_FragColor=vec4(mix(rgb,background,smoothstep(1.0,1.008,edge)),1.0);
      }
    `;
    const compile=(kind,source)=>{
      const shader=gl.createShader(kind);gl.shaderSource(shader,source);gl.compileShader(shader);
      if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(shader)||"CRT shader compile failed.");
      return shader;
    };
    const program=gl.createProgram();
    gl.attachShader(program,compile(gl.VERTEX_SHADER,vertex));gl.attachShader(program,compile(gl.FRAGMENT_SHADER,fragment));
    gl.linkProgram(program);
    if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(program)||"CRT shader link failed.");
    gl.useProgram(program);gl.viewport(0,0,width,height);
    const vertices=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vertices);
    gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,1,-1,-1,1,1,1]),gl.STATIC_DRAW);
    const p=gl.getAttribLocation(program,"corner");gl.enableVertexAttribArray(p);gl.vertexAttribPointer(p,2,gl.FLOAT,false,0,0);
    const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,true);
    for(const edge of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,edge,gl.CLAMP_TO_EDGE);
    for(const filter of [gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,filter,gl.LINEAR);
    gl.uniform1i(gl.getUniformLocation(program,"image"),0);
    const amount=gl.getUniformLocation(program,"amount");
    return {backend:"webgl",present:(frame,crt)=>{
      gl.bindTexture(gl.TEXTURE_2D,t);
      gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,frame);
      gl.uniform1f(amount,crt ? 0.028 : 0);
      gl.drawArrays(gl.TRIANGLE_STRIP,0,4);
    }};
  }
  const boot=async()=>{
    const status=document.querySelector("#status");
    const fail=e=>{
      document.documentElement.dataset.workshopCheck="FAIL";
      status.setAttribute("role","alert");
      status.textContent="Cannot start: "+(e && e.message ? e.message : String(e));
      console.error(e);
    };
    try{
      if(!entry)throw new Error("No cartridge registered. Check src/game.js.");
      const assets=Object.create(null);
      await Promise.all(Object.entries(data.assets).map(([name,url])=>{
        const image=new Image();assets[name]=image;image.src=url;
        return image.decode().catch(()=>{throw new Error("Image did not decode: "+name);});
      }));
      const frame=document.createElement("canvas");frame.width=width;frame.height=height;
      const draw=frame.getContext("2d",{alpha:false});
      const screen=document.querySelector("#screen");
      let view;
      try{view=makePresenter(screen);}catch(error){
        const fresh=screen.cloneNode();
        screen.replaceWith(fresh);
        view={...makeFlatFallback(fresh),warning:error.message};
      }
      const makeGame=()=>entry({width,height,assets});
      let game=makeGame();
      for(const method of ["tick","paint","snapshot"])
        if(!game||typeof game[method]!=="function")throw new Error("Cartridge is missing "+method+"().");
      const down=Object.create(null);
      let pressed=Object.create(null), last=0, carry=0, failed=false;
      const apply=(action,on)=>{
        if(!names.includes(action))return;
        if(on&&!down[action])pressed[action]=true;
        down[action]=on;
      };
      window.addEventListener("keydown",e=>{
        const action=keys[e.code];
        if(!action||e.altKey||e.ctrlKey||e.metaKey || (e.target instanceof HTMLButtonElement && (e.code==="Enter"||e.code==="Space")))return;
        e.preventDefault();apply(action,true);
      });
      window.addEventListener("keyup",e=>apply(keys[e.code],false));
      window.addEventListener("blur",()=>{
        for(const action of names)down[action]=false;
        pressed=Object.create(null);
      });
      for(const b of document.querySelectorAll("[data-action]")){
        b.addEventListener("pointerdown",e=>{
          if(!["left","right","up","down"].includes(b.dataset.action))return;
          b.setPointerCapture(e.pointerId);apply(b.dataset.action,true);
        });
        for(const type of ["pointerup","pointercancel","lostpointercapture"])
          b.addEventListener(type,()=>apply(b.dataset.action,false));
        b.addEventListener("click",()=>{
          const a=b.dataset.action;
          if(!["left","right","up","down"].includes(a))pressed[a]=true;
        });
      }
      const button=document.querySelector("#crt"),cabinet=document.querySelector("#cabinet");
      let crt=data.cartridge.theme?.crt!==false;
      const setCrt=on=>{
        crt=!!on;
        button.textContent=crt?"CRT: On":"CRT: Off";
        button.setAttribute("aria-pressed",String(crt)); cabinet.classList.toggle("crt",crt);
      };
      button.addEventListener("click",()=>setCrt(!crt));
      setCrt(crt);
      document.documentElement.style.setProperty("--accent",data.cartridge.theme.accent);
      document.title=data.cartridge.title+" - Arcade Workshop";
      document.querySelector("#title").textContent=data.cartridge.title;
      const paint=()=>{
        draw.save();
        try{game.paint(draw);}finally{draw.restore();}
        view.present(frame,crt);
      };
      const state=()=>snapshotOf(game);
      const tick=()=>{
        game.tick(step,{down,pressed});
        pressed=Object.create(null);
      };
      window.WorkshopDebug=Object.freeze({state,viewport:[width,height],
        backend:view.backend,assets:()=>Object.keys(assets),crt:()=>crt});
      if(location.hash.startsWith("#workshop-check")){
        const check=(yes,why)=>{if(!yes)throw new Error("Validation: "+why);};
        check(screen.width===1280&&screen.height===960,"expected 1280×960 canvas");
        state();
        paint();
        const prior=crt;button.click();check(crt!==prior,"CRT toggle did not change");
        paint();
        button.click();
        tick(); state();
          check(state().phase==="title","Neon Dispatch did not begin at title");
          const key=(type,code)=>window.dispatchEvent(new KeyboardEvent(type,{code,cancelable:true}));
          key("keydown","Enter");tick();key("keyup","Enter");
          check(state().phase==="playing","Enter did not start the game");
          const first=state(), right=first.grid[1*19+2];
          const dir=right?"ArrowRight":"ArrowDown";
          key("keydown",dir);for(let i=0;i<8;i++)tick();key("keyup",dir);
          check(state().x!==first.x||state().y!==first.y,"arrow key did not move");
          key("keydown","Space");tick();key("keyup","Space");
          check(state().charge===0&&state().pulse>0,"Space did not jam drones");
          key("keydown","KeyP");tick();key("keyup","KeyP");
          const stop=state();for(let i=0;i<20;i++)tick();
          check(stop.paused&&state().turn===stop.turn,"pause did not freeze the game");
          key("keydown","KeyR");tick();key("keyup","KeyR");
          check(state().phase==="title"&&state().lives===3,"reset failed");paint();
        const verified=state();
        status.textContent="VALIDATION PASS "+view.backend+"; "+Object.keys(assets).length+" image(s); "+Object.entries(assets).map(([k,v])=>k+" "+v.naturalWidth+"x"+v.naturalHeight).join(", ")+"; "+JSON.stringify(verified);
        document.documentElement.dataset.workshopCheck="PASS";
        return;
      }
      status.textContent="1280 × 960 · 60 ticks/s · "+view.backend.toUpperCase()+" · Offline";
      function animate(now){
        if(failed)return;
        try{
          if(last)carry+=Math.min(.1,(now-last)/1000);
          last=now;
          while(carry>=step){tick();carry-=step;}
          paint();
          requestAnimationFrame(animate);
        }catch(e){failed=true;fail(e);}
      }
      requestAnimationFrame(animate);
    }catch(e){fail(e);}
  };
  function makeFlatFallback(canvas){
    const c=canvas.getContext("2d",{alpha:false});
    if(!c)throw new Error("Fallback canvas is not available.");
    return {backend:"canvas",present:(frame)=>c.drawImage(frame,0,0)};
  }
  window.ArcadeWorkshop=Object.freeze({register,boot});
})();