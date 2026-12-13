(() => {
  "use strict";
  const reduced = matchMedia("(prefers-reduced-motion: reduce)");
  const fine = matchMedia("(hover: hover) and (pointer: fine)");
  // Finite, time-based easing. No perpetual animation loop.
  const clamp = (v, min, max) => Math.min(max, Math.max(min, v));
  const approach = (current, target, dt, tau) => current + (target-current)*(1-Math.exp(-dt/tau));
  const duration = (value, fallback) => {
    const raw = getComputedStyle(document.documentElement).getPropertyValue(value).trim();
    const n = parseFloat(raw);
    return Number.isFinite(n) ? n * (raw.endsWith("ms") ? 1 : raw.endsWith("s") ? 1000 : 1) : fallback;
  };
  const easing = "cubic-bezier(.16,1,.3,1)";
  const activeAnimations = new WeakMap();
  reduced.addEventListener?.("change",()=>{if(reduced.matches)document.querySelectorAll(".capture-visual,.analysis-item p").forEach(node=>activeAnimations.get(node)?.cancel());});
  function animateIn(node, keyframes, ms) {
    if (!node) return;
    activeAnimations.get(node)?.cancel();
    if (reduced.matches || typeof node.animate !== "function") return;
    const animation=node.animate(keyframes,{duration:ms,easing,fill:"none"});
    activeAnimations.set(node,animation);
    animation.onfinish=animation.oncancel=()=>{if(activeAnimations.get(node)===animation)activeAnimations.delete(node);};
  }
  document.querySelectorAll("[data-tilt]").forEach(target => {
    const surface=target.querySelector("figure")||target;
    const studio=target.classList.contains("hero-visual");
    let frame=0,last=0,x=0,y=0,tx=0,ty=0,pointer=null;
    const keys=["--rx","--ry","--px","--py","--lx","--ly","--sx","--sy","--shine"];
    function clear(){
      cancelAnimationFrame(frame);frame=0;last=0;x=y=tx=ty=0;pointer=null;
      keys.forEach(key=>{surface.style.removeProperty(key);if(target!==surface)target.style.removeProperty(key);});
      target.classList.remove("motion-driven");
    }
    function schedule(){if(!frame)frame=requestAnimationFrame(tick);}
    function tick(now){
      frame=0;
      if(reduced.matches||!fine.matches||document.hidden||(studio&&innerWidth<=920)){clear();return;}
      if(pointer){
        const r=target.getBoundingClientRect();
        if(r.width&&r.height){tx=clamp((pointer.x-r.left)/r.width-.5,-.5,.5);ty=clamp((pointer.y-r.top)/r.height-.5,-.5,.5);}
        pointer=null;
      }
      const dt=last?clamp(now-last,1,50):16.67;last=now;
      x=approach(x,tx,dt,65);y=approach(y,ty,dt,65);
      const moving=Math.abs(x-tx)+Math.abs(y-ty)>.0015;
      if(!moving){x=tx;y=ty;last=0;}
      target.classList.add("motion-driven");
      surface.style.setProperty("--rx",(-y*(studio?15:7)).toFixed(2)+"deg");
      surface.style.setProperty("--ry",(x*(studio?19:8)).toFixed(2)+"deg");
      if(studio){
        surface.style.setProperty("--px",(x*16).toFixed(1)+"px");
        surface.style.setProperty("--py",(y*10).toFixed(1)+"px");
        target.style.setProperty("--lx",(x*32).toFixed(1)+"px");
        target.style.setProperty("--ly",(y*22).toFixed(1)+"px");
        target.style.setProperty("--sx",(-x*18).toFixed(1)+"px");
        target.style.setProperty("--sy",(-y*14).toFixed(1)+"px");
        surface.style.setProperty("--shine",(x*65).toFixed(1)+"px");
      }
      if(moving)schedule();else if(tx===0&&ty===0)clear();
      else target.classList.remove("motion-driven");
    }
    target.addEventListener("pointermove",e=>{
      if(reduced.matches||!fine.matches||e.pointerType!=="mouse"||(studio&&innerWidth<=920))return;
      pointer={x:e.clientX,y:e.clientY};schedule();
    });
    function settle(){pointer=null;tx=ty=0;schedule();}
    target.addEventListener("pointerleave",settle);
    target.addEventListener("pointercancel",settle);
    reduced.addEventListener?.("change",clear);
    fine.addEventListener?.("change",clear);
    document.addEventListener("visibilitychange",()=>{if(document.hidden)clear();});
  });

  const tabs = document.querySelector("[data-gallery-tabs]");
  const panels = [...document.querySelectorAll("[data-capture]")];
  function highlight(panel, point) {
    panel.querySelectorAll("[data-region]").forEach(region => region.classList.toggle("is-active", region.dataset.region === point));
    panel.querySelectorAll("[data-hotspot]").forEach(button=>button.setAttribute("aria-pressed",String(button.dataset.hotspot===point)));
  }
  panels.forEach(panel => {
    const items = [...panel.querySelectorAll("details[data-point]")];
    items.forEach(item => {
      item.addEventListener("toggle", () => {
        if (item.open) {
          items.forEach(other => { if (other !== item) other.open = false; });
          highlight(panel,item.dataset.point);
          animateIn(item.querySelector("p"),[{opacity:.4,transform:"translateY(-3px)"},{opacity:1,transform:"none"}],duration("--motion-micro",170));
        } else if (!items.some(other => other.open)) highlight(panel,"");
      });
    });
    panel.querySelectorAll("[data-hotspot]").forEach(button=>{
      button.hidden=false;
      button.addEventListener("click",()=>{
        const item=items.find(v=>v.dataset.point===button.dataset.hotspot);
        if(!item)return;
        items.forEach(other=>{if(other!==item)other.open=false;});
        item.open=true;
        highlight(panel,item.dataset.point);
      });
    });
    highlight(panel,items.find(item => item.open)?.dataset.point || "");
  });
  if (tabs && panels.length === 2) {
    const buttons = [...tabs.querySelectorAll("[data-tab]")];
    let selected=null;
    function select(lang, motion=false) {
      if(lang===selected)return;
      selected=lang;
      buttons.forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.tab===lang)));
      panels.forEach(p=>{
        const visible=p.dataset.capture===lang;
        const visual=p.querySelector(".capture-visual");
        if(!visible)activeAnimations.get(visual)?.cancel();
        p.hidden=!visible;
        if(visible&&motion)animateIn(visual,[{opacity:.55,transform:"translateY(5px) scale(.995)"},{opacity:1,transform:"none"}],duration("--motion-state",240));
      });
    }
    buttons.forEach(b=>b.addEventListener("click",()=>select(b.dataset.tab,true)));
    select(document.documentElement.lang==="ru"?"ru":"en");
    tabs.hidden = false;
  }

  const dialog = document.getElementById("screen-dialog");
  if (dialog && typeof dialog.showModal === "function") {
    const preview = dialog.querySelector("img");
    const original = dialog.querySelector("[data-original]");
    const viewport=dialog.querySelector(".preview-viewport");
    const dimensions=dialog.querySelector(".preview-dimensions");
    const zoomButtons=[...dialog.querySelectorAll("[data-zoom]")];
    let opener=null, sourceWidth=0, sourceHeight=0;
    function zoom(value){
      if(!viewport)return;
      const x=viewport.scrollWidth? (viewport.scrollLeft+viewport.clientWidth/2)/viewport.scrollWidth:.5;
      const y=viewport.scrollHeight? (viewport.scrollTop+viewport.clientHeight/2)/viewport.scrollHeight:.5;
      viewport.dataset.scale=value;
      if(value!=="fit"&&sourceWidth){viewport.style.setProperty("--preview-width",(sourceWidth*Number(value))+"px");}
      else viewport.style.removeProperty("--preview-width");
      zoomButtons.forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.zoom===value)));
      if(value==="fit"){viewport.scrollLeft=0;viewport.scrollTop=0;}
      else {viewport.scrollLeft=x*viewport.scrollWidth-viewport.clientWidth/2;viewport.scrollTop=y*viewport.scrollHeight-viewport.clientHeight/2;}
    }
    function syncImage(){
      if(!preview.naturalWidth)return;
      sourceWidth=preview.naturalWidth;sourceHeight=preview.naturalHeight;
      if(dimensions)dimensions.textContent=sourceWidth+" × "+sourceHeight+" px";
      zoomButtons.forEach(b=>b.disabled=false);
    }
    preview.addEventListener("load",syncImage);
    preview.addEventListener("error",()=>{zoomButtons.forEach(b=>b.disabled=true);});
    zoomButtons.forEach(b=>b.addEventListener("click",()=>zoom(b.dataset.zoom)));
    document.querySelectorAll("[data-preview]").forEach(link => link.addEventListener("click", event => {
      if(event.metaKey || event.ctrlKey || event.shiftKey || event.altKey || event.button !== 0) return;
      event.preventDefault();
      opener = link;
      sourceWidth=sourceHeight=0;
      if(dimensions)dimensions.textContent="";
      zoomButtons.forEach(b=>b.disabled=true);
      zoom("fit");
      preview.alt = link.dataset.alt || "";
      preview.src = link.href;
      original.href = link.href;
      dialog.showModal();
      if(preview.complete&&preview.naturalWidth)syncImage();
    }));
    dialog.addEventListener("click", e => {
      if(e.target === dialog) {
        const r = dialog.getBoundingClientRect();
        if(e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) dialog.close();
      }
    });
    dialog.addEventListener("close",()=>{ opener?.focus(); opener=null; });
  }

  const canvas = document.getElementById("island");
  const controls = document.getElementById("world-controls");
  const fallback = document.getElementById("world-fallback");
  if (!canvas || !controls || !fallback) return;
  function startIsland(){
  let gl;
  try { gl = canvas.getContext("webgl", {alpha:true,antialias:true,premultipliedAlpha:false}); } catch (_) { return; }
  if (!gl) return;
  const vertices = [];
  const shadowVertices = [];
  function rgb(hex) { return [0,2,4].map(i => parseInt(hex.slice(i,i+2),16)/255); }
  function box(x,y,z,w,h,d,hex) {
    const p = [[x-w/2,y-h/2,z-d/2],[x+w/2,y-h/2,z-d/2],[x+w/2,y+h/2,z-d/2],[x-w/2,y+h/2,z-d/2],
      [x-w/2,y-h/2,z+d/2],[x+w/2,y-h/2,z+d/2],[x+w/2,y+h/2,z+d/2],[x-w/2,y+h/2,z+d/2]];
    const faces = [[[0,1,2,3],[0,0,-1]],[[4,7,6,5],[0,0,1]],[[0,4,5,1],[0,-1,0]],[[3,2,6,7],[0,1,0]],[[0,3,7,4],[-1,0,0]],[[1,5,6,2],[1,0,0]]];
    const c=rgb(hex);
    faces.forEach(([ids,n]) => [0,1,2,0,2,3].forEach(i => vertices.push(...p[ids[i]],...n,...c)));
  }
  // An original voxel model, not extracted game assets.
  for(let x=-3;x<=3;x++) for(let z=-3;z<=3;z++){
    if(Math.abs(x)+Math.abs(z)>5) continue;
    const edge=Math.abs(x)+Math.abs(z)>=5;
    const soil=edge?.65:1.05;
    box(x,-soil/2-.12,z,.99,soil,.99, (x+z)%2===0?"79523b":"644631");
    box(x,-.06,z,.99,.23,.99, (x+z)%2===0?"83b858":"70a84b");
    if((x+z+9)%4===0) box(x+.25,.13,z-.22,.13,.2,.13,"b5d77e");
  }
  for(let i=0;i<4;i++){
    const [x,z]=[[-1.8,-1.5],[1.7,-1.4],[-1.5,1.55],[1.6,1.45]][i];
    const color=i===0?"f1ce6b":"72c6e7";
    box(x,.35,z,.29,.45,.32,color);
    box(x-.18,.18,z,.14,.27,.25,"dce8df"); box(x+.18,.18,z,.14,.27,.25,"dce8df");
    box(x,.85,z,.65,.59,.56,color);
    box(x-.15,.86,z+.29,.09,.16,.025,"19262c"); box(x+.15,.86,z+.29,.09,.16,.025,"19262c");
    box(x-.24,.4,z,.15,.27,.23,color); box(x+.24,.4,z,.15,.27,.23,color);
  }
  [[-2.6,.1],[2.5,-.1],[0,-2.5]].forEach(([x,z])=>{
    box(x,.45,z,.2,.9,.2,"805334");box(x,1.05,z,.76,.62,.76,"3e8043");
    box(x,1.47,z,.5,.38,.5,"70ad55");
  });
  box(0,.22,0,.68,.38,.68,"b5833d");box(0,.45,0,.74,.12,.74,"e4b75b");box(0,.38,.35,.13,.16,.05,"f1d78f");
  [[-.8,.2],[.6,.85],[.2,-.8]].forEach(([x,z])=>box(x,.12,z,.32,.16,.28,"a2aab0"));

  // Light-aligned soft contact shadow quads, generated once, not every frame.
  // Limit shadows to the island surface; avoid painting outside its tile outline.
  function shadowQuad(cx,cz,rx,rz,alpha){
    const steps=24;
    for(let i=0;i<steps;i++){
      const a=i/steps*Math.PI*2,b=(i+1)/steps*Math.PI*2;
      const tri=[[cx,.057,cz,alpha],[cx+Math.cos(a)*rx,.057,cz+Math.sin(a)*rz,0],[cx+Math.cos(b)*rx,.057,cz+Math.sin(b)*rz,0]];
      if(tri.some(v=>Math.abs(v[0])>3.48||Math.abs(v[2])>3.48||Math.abs(v[0])+Math.abs(v[2])>5.85))continue;
      tri.forEach(v=>shadowVertices.push(...v));
    }
  }
  // One grounded shadow per character and tree, plus the chest.
  [[-1.8,-1.5],[1.7,-1.4],[-1.5,1.55],[1.6,1.45]].forEach(([x,z])=>shadowQuad(x+.25,z-.25,.53,.45,.43));
  [[-2.6,.1],[2.5,-.1],[0,-2.5]].forEach(([x,z])=>shadowQuad(x+.33,z-.31,.68,.57,.45));
  shadowQuad(.14,-.12,.52,.45,.40);
  let program, buffer, uYaw,uPitch,uAspect,uScale, aPos,aNormal,aColor;
  let shadowProgram,shadowBuffer,shadowUniforms,shadowPosition,shadowAlpha;
  function compile(kind,source) {
    const shader=gl.createShader(kind); gl.shaderSource(shader,source);gl.compileShader(shader);
    if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS)){const err=gl.getShaderInfoLog(shader);gl.deleteShader(shader);throw Error(err);}
    return shader;
  }
  function init() {
    const vs=compile(gl.VERTEX_SHADER,`
      attribute vec3 aPos,aNormal,aColor;
      uniform float uYaw,uPitch,uAspect,uScale;
      varying vec3 vColor;
      void main(){
        float cy=cos(uYaw),sy=sin(uYaw),cx=cos(uPitch),sx=sin(uPitch);
        vec3 p=aPos-vec3(0.,0.15,0.);
        vec3 q=vec3(cy*p.x+sy*p.z,p.y,-sy*p.x+cy*p.z);
        vec3 r=vec3(q.x,cx*q.y-sx*q.z,sx*q.y+cx*q.z);
        float depth=13.-r.z;
        gl_Position=vec4(r.x*uScale/uAspect,r.y*uScale, (depth-8.)*1.3-4.,depth);
        vec3 n=normalize(aNormal);
        float key=max(0.,dot(n,normalize(vec3(-.55,1.,.65))));
        float fill=max(0.,dot(n,normalize(vec3(.8,.35,-.3))));
        float rim=max(0.,dot(n,normalize(vec3(.2,.65,-1.))));
        vec3 hemi=mix(vec3(.22,.17,.13),vec3(.39,.48,.44),n.y*.5+.5);
        vec3 light=hemi+key*vec3(.75,.63,.44)+fill*vec3(.16,.29,.34)+rim*vec3(.17,.33,.23);
        vColor=clamp(aColor*light,0.,1.);
      }`);
    const fs=compile(gl.FRAGMENT_SHADER,`precision mediump float;varying vec3 vColor;void main(){gl_FragColor=vec4(vColor,1.);}`);
    program=gl.createProgram();gl.attachShader(program,vs);gl.attachShader(program,fs);gl.bindAttribLocation(program,0,"aPos");gl.linkProgram(program);
    gl.deleteShader(vs);gl.deleteShader(fs);
    if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
    gl.useProgram(program);
    buffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
    aPos=gl.getAttribLocation(program,"aPos");aNormal=gl.getAttribLocation(program,"aNormal");aColor=gl.getAttribLocation(program,"aColor");
    uYaw=gl.getUniformLocation(program,"uYaw");uPitch=gl.getUniformLocation(program,"uPitch");uAspect=gl.getUniformLocation(program,"uAspect");uScale=gl.getUniformLocation(program,"uScale");
    const sv=compile(gl.VERTEX_SHADER,`
      attribute vec3 aPos;
      attribute float aAlpha;
      uniform float uYaw,uPitch,uAspect,uScale;
      varying float vAlpha;
      void main(){
        float cy=cos(uYaw),sy=sin(uYaw),cx=cos(uPitch),sx=sin(uPitch);
        vec3 p=aPos-vec3(0.,.15,0.);
        vec3 q=vec3(cy*p.x+sy*p.z,p.y,-sy*p.x+cy*p.z);
        vec3 r=vec3(q.x,cx*q.y-sx*q.z,sx*q.y+cx*q.z);
        float depth=13.-r.z;
        gl_Position=vec4(r.x*uScale/uAspect,r.y*uScale,(depth-8.)*1.3-4.,depth);
        vAlpha=aAlpha;
      }`);
    const sf=compile(gl.FRAGMENT_SHADER,`precision mediump float;varying float vAlpha;void main(){gl_FragColor=vec4(.075,.12,.08,vAlpha);}`);
    shadowProgram=gl.createProgram();gl.attachShader(shadowProgram,sv);gl.attachShader(shadowProgram,sf);gl.bindAttribLocation(shadowProgram,0,"aPos");gl.linkProgram(shadowProgram);gl.deleteShader(sv);gl.deleteShader(sf);
    if(!gl.getProgramParameter(shadowProgram,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(shadowProgram));
    shadowBuffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,shadowBuffer);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(shadowVertices),gl.STATIC_DRAW);
    shadowPosition=gl.getAttribLocation(shadowProgram,"aPos");shadowAlpha=gl.getAttribLocation(shadowProgram,"aAlpha");
    shadowUniforms=["uYaw","uPitch","uAspect","uScale"].map(n=>gl.getUniformLocation(shadowProgram,n));
    gl.enable(gl.DEPTH_TEST);gl.clearColor(0,0,0,0);
  }
  let yaw=.75,pitch=.55,targetYaw=.75,targetPitch=.55,raf=0,drag=null,lastFrame=0;
  function draw(now){
    raf=0;
    if(gl.isContextLost() || document.hidden){lastFrame=0;return;}
    if(!canvas.clientWidth||!canvas.clientHeight){lastFrame=0;return;}
    const dt=lastFrame?clamp(now-lastFrame,1,50):16.67;lastFrame=now;
    if(reduced.matches||drag){yaw=targetYaw;pitch=targetPitch;}else{yaw=approach(yaw,targetYaw,dt,82);pitch=approach(pitch,targetPitch,dt,82);}
    const moving=Math.abs(yaw-targetYaw)+Math.abs(pitch-targetPitch)>.001;
    if(!moving){yaw=targetYaw;pitch=targetPitch;lastFrame=0;}
    const dpr=Math.min(devicePixelRatio||1,2,Math.sqrt(1000000/(canvas.clientWidth*canvas.clientHeight))),w=Math.max(1,Math.round(canvas.clientWidth*dpr)),h=Math.max(1,Math.round(canvas.clientHeight*dpr));
    if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    gl.viewport(0,0,w,h);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    const scale=3.0*Math.min(1,w/h/1.25);
    gl.useProgram(program);gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
    [[aPos,0],[aNormal,12],[aColor,24]].forEach(([a,offset])=>{gl.enableVertexAttribArray(a);gl.vertexAttribPointer(a,3,gl.FLOAT,false,36,offset);});
    gl.uniform1f(uYaw,yaw);gl.uniform1f(uPitch,pitch);gl.uniform1f(uAspect,w/h);gl.uniform1f(uScale,scale);gl.drawArrays(gl.TRIANGLES,0,vertices.length/9);
    gl.disableVertexAttribArray(aPos);gl.disableVertexAttribArray(aNormal);gl.disableVertexAttribArray(aColor);
    gl.useProgram(shadowProgram);gl.bindBuffer(gl.ARRAY_BUFFER,shadowBuffer);
    gl.enableVertexAttribArray(shadowPosition);gl.vertexAttribPointer(shadowPosition,3,gl.FLOAT,false,16,0);
    gl.enableVertexAttribArray(shadowAlpha);gl.vertexAttribPointer(shadowAlpha,1,gl.FLOAT,false,16,12);
    [yaw,pitch,w/h,scale].forEach((value,i)=>gl.uniform1f(shadowUniforms[i],value));
    gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);
    gl.drawArrays(gl.TRIANGLES,0,shadowVertices.length/4);
    gl.depthMask(true);gl.disable(gl.BLEND);
    gl.disableVertexAttribArray(shadowPosition);gl.disableVertexAttribArray(shadowAlpha);
    if(moving)schedule();
  }
  function schedule(){if(!raf)raf=requestAnimationFrame(draw);}
  function reset(){targetYaw=yaw+Math.atan2(Math.sin(.75-yaw),Math.cos(.75-yaw));targetPitch=.55;schedule();}
  function show(){canvas.classList.add("ready");fallback.hidden=true;controls.hidden=false;schedule();}
  function hide(){cancelAnimationFrame(raf);raf=0;lastFrame=0;canvas.classList.remove("ready");controls.hidden=true;fallback.hidden=false;}
  try{init();show();}catch(e){hide();return;}
  canvas.addEventListener("webglcontextlost",e=>{e.preventDefault();hide();});
  canvas.addEventListener("webglcontextrestored",()=>{try{init();show();}catch(e){hide();}});
  if("ResizeObserver" in window)new ResizeObserver(schedule).observe(canvas);else window.addEventListener("resize",schedule);
  document.addEventListener("visibilitychange",()=>{if(!document.hidden)schedule();else{cancelAnimationFrame(raf);raf=0;lastFrame=0;}});
  reduced.addEventListener?.("change",schedule);
  controls.querySelectorAll("[data-orbit]").forEach(b=>b.addEventListener("click",()=>{
    if(b.dataset.orbit==="reset")reset();else{targetYaw+=b.dataset.orbit==="left"?-.35:.35;schedule();}
  }));
  canvas.addEventListener("pointerdown",e=>{
    if(e.button!==0||e.pointerType==="touch")return;
    targetYaw=yaw;targetPitch=pitch;
    drag={id:e.pointerId,x:e.clientX,y:e.clientY};canvas.setPointerCapture(e.pointerId);canvas.classList.add("dragging");
  });
  canvas.addEventListener("pointermove",e=>{
    if(!drag||drag.id!==e.pointerId)return;
    targetYaw+=(e.clientX-drag.x)*.012;targetPitch=clamp(targetPitch+(e.clientY-drag.y)*.009,.15,1.05);drag.x=e.clientX;drag.y=e.clientY;schedule();
  });
  function stop(){drag=null;canvas.classList.remove("dragging");}
  ["pointerup","pointercancel","lostpointercapture"].forEach(event=>canvas.addEventListener(event,stop));
  canvas.addEventListener("keydown",e=>{
    if(!["ArrowLeft","ArrowRight","ArrowUp","ArrowDown","Home"].includes(e.key))return;e.preventDefault();
    if(e.key==="Home"){reset();return;}
    if(e.key==="ArrowLeft")targetYaw-=.18;if(e.key==="ArrowRight")targetYaw+=.18;
    if(e.key==="ArrowUp")targetPitch=clamp(targetPitch+.1,.15,1.05);if(e.key==="ArrowDown")targetPitch=clamp(targetPitch-.1,.15,1.05);schedule();
  });
  }
  if("IntersectionObserver" in window){
    const observer=new IntersectionObserver(entries=>{
      if(entries.some(entry=>entry.isIntersecting)){observer.disconnect();startIsland();}
    },{rootMargin:"240px"});
    observer.observe(fallback);
  } else startIsland();
})();
