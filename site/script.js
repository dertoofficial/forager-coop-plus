(() => {
  "use strict";
  const reduced = matchMedia("(prefers-reduced-motion: reduce)");
  const fine = matchMedia("(hover: hover) and (pointer: fine)");
  document.querySelectorAll("[data-tilt]").forEach(target => {
    const surface = target.querySelector("figure") || target;
    let frame = 0;
    function reset() {
      cancelAnimationFrame(frame);
      for (const key of ["--rx","--ry","--mx","--my"]) surface.style.removeProperty(key);
    }
    target.addEventListener("pointermove", e => {
      if (reduced.matches || !fine.matches || e.pointerType !== "mouse") return;
      const r = target.getBoundingClientRect();
      if (!r.width || !r.height) return;
      const x = Math.max(0, Math.min(1, (e.clientX-r.left)/r.width));
      const y = Math.max(0, Math.min(1, (e.clientY-r.top)/r.height));
      cancelAnimationFrame(frame);
      frame = requestAnimationFrame(() => {
        surface.style.setProperty("--rx", ((.5-y)*10).toFixed(2)+"deg");
        surface.style.setProperty("--ry", ((x-.5)*12).toFixed(2)+"deg");
        surface.style.setProperty("--mx", x*100+"%");
        surface.style.setProperty("--my", y*100+"%");
      });
    });
    target.addEventListener("pointerleave", reset);
    reduced.addEventListener?.("change", reset);
  });

  const tabs = document.querySelector("[data-gallery-tabs]");
  const panels = [...document.querySelectorAll("[data-capture]")];
  function highlight(panel, point) {
    panel.querySelectorAll("[data-region]").forEach(region => region.classList.toggle("is-active", region.dataset.region === point));
  }
  panels.forEach(panel => {
    const items = [...panel.querySelectorAll("details[data-point]")];
    items.forEach(item => {
      item.addEventListener("toggle", () => {
        if (item.open) {
          items.forEach(other => { if (other !== item) other.open = false; });
          highlight(panel,item.dataset.point);
        } else if (!items.some(other => other.open)) highlight(panel,"");
      });
    });
    highlight(panel,items.find(item => item.open)?.dataset.point || "");
  });
  if (tabs && panels.length === 2) {
    const buttons = [...tabs.querySelectorAll("[data-tab]")];
    function select(lang) {
      buttons.forEach(b => b.setAttribute("aria-pressed", String(b.dataset.tab === lang)));
      panels.forEach(p => { p.hidden = p.dataset.capture !== lang; });
    }
    buttons.forEach(b => b.addEventListener("click", () => select(b.dataset.tab)));
    select(document.documentElement.lang === "ru" ? "ru" : "en");
    tabs.hidden = false;
  }

  const canvas = document.getElementById("island");
  const controls = document.getElementById("world-controls");
  const fallback = document.getElementById("world-fallback");
  if (!canvas || !controls || !fallback) return;
  let gl;
  try { gl = canvas.getContext("webgl", {alpha:true,antialias:true,premultipliedAlpha:false}); } catch (_) { return; }
  if (!gl) return;
  const vertices = [];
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

  let program, buffer, uYaw,uPitch,uAspect,uScale, aPos,aNormal,aColor;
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
        float light=max(0.,dot(normalize(aNormal),normalize(vec3(-.6,1.,.7))));
        vColor=aColor*(.53+.47*light);
      }`);
    const fs=compile(gl.FRAGMENT_SHADER,`precision mediump float;varying vec3 vColor;void main(){gl_FragColor=vec4(vColor,1.);}`);
    program=gl.createProgram();gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);
    gl.deleteShader(vs);gl.deleteShader(fs);
    if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
    gl.useProgram(program);
    buffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
    aPos=gl.getAttribLocation(program,"aPos");aNormal=gl.getAttribLocation(program,"aNormal");aColor=gl.getAttribLocation(program,"aColor");
    [[aPos,0],[aNormal,12],[aColor,24]].forEach(([a,offset])=>{gl.enableVertexAttribArray(a);gl.vertexAttribPointer(a,3,gl.FLOAT,false,36,offset);});
    uYaw=gl.getUniformLocation(program,"uYaw");uPitch=gl.getUniformLocation(program,"uPitch");uAspect=gl.getUniformLocation(program,"uAspect");uScale=gl.getUniformLocation(program,"uScale");
    gl.enable(gl.DEPTH_TEST);gl.clearColor(0,0,0,0);
  }
  let yaw=.75,pitch=.55,raf=0,drag=null;
  function draw(){
    raf=0;
    if(gl.isContextLost())return;
    const dpr=Math.min(devicePixelRatio||1,2),w=Math.max(1,Math.round(canvas.clientWidth*dpr)),h=Math.max(1,Math.round(canvas.clientHeight*dpr));
    if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    gl.viewport(0,0,w,h);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    gl.useProgram(program);gl.uniform1f(uYaw,yaw);gl.uniform1f(uPitch,pitch);gl.uniform1f(uAspect,w/h);gl.uniform1f(uScale,3.0*Math.min(1,w/h/1.25));gl.drawArrays(gl.TRIANGLES,0,vertices.length/9);
  }
  function schedule(){if(!raf)raf=requestAnimationFrame(draw);}
  function reset(){yaw=.75;pitch=.55;schedule();}
  function show(){canvas.classList.add("ready");fallback.hidden=true;controls.hidden=false;schedule();}
  function hide(){cancelAnimationFrame(raf);raf=0;canvas.classList.remove("ready");controls.hidden=true;fallback.hidden=false;}
  try{init();show();}catch(e){hide();return;}
  canvas.addEventListener("webglcontextlost",e=>{e.preventDefault();hide();});
  canvas.addEventListener("webglcontextrestored",()=>{try{init();show();}catch(e){hide();}});
  if("ResizeObserver" in window)new ResizeObserver(schedule).observe(canvas);else window.addEventListener("resize",schedule);
  controls.querySelectorAll("[data-orbit]").forEach(b=>b.addEventListener("click",()=>{
    if(b.dataset.orbit==="reset")reset();else{yaw+=b.dataset.orbit==="left"?-.35:.35;schedule();}
  }));
  canvas.addEventListener("pointerdown",e=>{
    if(e.button!==0||e.pointerType==="touch")return;
    drag={id:e.pointerId,x:e.clientX,y:e.clientY};canvas.setPointerCapture(e.pointerId);canvas.classList.add("dragging");
  });
  canvas.addEventListener("pointermove",e=>{
    if(!drag||drag.id!==e.pointerId)return;
    yaw+=(e.clientX-drag.x)*.012;pitch=Math.max(.15,Math.min(1.05,pitch+(e.clientY-drag.y)*.009));drag.x=e.clientX;drag.y=e.clientY;schedule();
  });
  function stop(){drag=null;canvas.classList.remove("dragging");}
  ["pointerup","pointercancel","lostpointercapture"].forEach(event=>canvas.addEventListener(event,stop));
  canvas.addEventListener("keydown",e=>{
    if(!["ArrowLeft","ArrowRight","ArrowUp","ArrowDown","Home"].includes(e.key))return;e.preventDefault();
    if(e.key==="Home"){reset();return;}
    if(e.key==="ArrowLeft")yaw-=.18;if(e.key==="ArrowRight")yaw+=.18;
    if(e.key==="ArrowUp")pitch=Math.min(1.05,pitch+.1);if(e.key==="ArrowDown")pitch=Math.max(.15,pitch-.1);schedule();
  });
})();
