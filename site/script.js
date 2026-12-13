(() => {
  "use strict";
  const systemMotion = matchMedia("(prefers-reduced-motion: reduce)");
  const motionButton = document.querySelector("[data-motion-toggle]");
  const motionListeners = new Set();
  let userReduced = false;
  try { userReduced = localStorage.getItem("fc-motion") === "reduce"; } catch (_) {}
  const reduced = {
    get matches(){ return systemMotion.matches || userReduced; },
    addEventListener(type,fn){ if(type==="change")motionListeners.add(fn); }
  };
  function updateMotion(notify=true){
    document.documentElement.dataset.motion=reduced.matches?"reduce":"full";
    if(motionButton){
      motionButton.hidden=false;
      motionButton.setAttribute("aria-pressed",String(reduced.matches));
      motionButton.disabled=systemMotion.matches;
      const status=motionButton.querySelector("[data-motion-status]");
      if(status)status.textContent=systemMotion.matches?motionButton.dataset.systemLabel:
        userReduced?motionButton.dataset.onLabel:motionButton.dataset.offLabel;
    }
    if(notify)motionListeners.forEach(fn=>fn({matches:reduced.matches}));
  }
  motionButton?.addEventListener("click",()=>{
    if(systemMotion.matches)return;
    userReduced=!userReduced;
    try{localStorage.setItem("fc-motion",userReduced?"reduce":"full");}catch(_){}
    updateMotion();
  });
  if(systemMotion.addEventListener)systemMotion.addEventListener("change",()=>updateMotion());
  else systemMotion.addListener?.(()=>updateMotion());
  window.addEventListener("pageshow",()=>updateMotion());
  updateMotion(false);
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
  const activeAnimations = new Map();
  function cancelTransient(){for(const animation of activeAnimations.values())animation.cancel();activeAnimations.clear();}
  reduced.addEventListener("change",()=>{if(reduced.matches)cancelTransient();});
  document.addEventListener("visibilitychange",()=>{if(document.hidden)cancelTransient();});
  window.addEventListener("pagehide",cancelTransient);
  function animateIn(node, keyframes, ms) {
    if (!node) return;
    activeAnimations.get(node)?.cancel();
    if (reduced.matches || document.hidden || typeof node.animate !== "function") return;
    const animation=node.animate(keyframes,{duration:ms,easing,fill:"none"});
    activeAnimations.set(node,animation);
    animation.onfinish=animation.oncancel=()=>{if(activeAnimations.get(node)===animation)activeAnimations.delete(node);};
  }
  document.querySelectorAll("[data-tilt]").forEach(target => {
    const surface=target.querySelector("figure")||target;
    const studio=target.classList.contains("hero-visual");
    let frame=0,last=0,x=0,y=0,tx=0,ty=0,pointer=null,anchor=null;
    const keys=["--rx","--ry","--px","--py","--lx","--ly","--sx","--sy","--shine"];
    function clear(){
      cancelAnimationFrame(frame);frame=0;last=0;x=y=tx=ty=0;pointer=null;anchor=null;
      keys.forEach(key=>{surface.style.removeProperty(key);if(target!==surface)target.style.removeProperty(key);});
      target.classList.remove("motion-driven");
    }
    function schedule(){if(!frame)frame=requestAnimationFrame(tick);}
    function tick(now){
      frame=0;
      if(reduced.matches||!fine.matches||document.hidden||(studio&&innerWidth<=920)){clear();return;}
      if(pointer){
        const r=anchor||target.getBoundingClientRect();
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
    target.addEventListener("pointerenter",()=>{anchor=target.getBoundingClientRect();});
    target.addEventListener("pointermove",e=>{
      if(reduced.matches||!fine.matches||e.pointerType!=="mouse"||(studio&&innerWidth<=920))return;
      if(!anchor)anchor=target.getBoundingClientRect();
      pointer={x:e.clientX,y:e.clientY};schedule();
    });
    function settle(){pointer=null;anchor=null;tx=ty=0;schedule();}
    target.addEventListener("pointerleave",settle);
    target.addEventListener("pointercancel",settle);
    reduced.addEventListener?.("change",clear);
    fine.addEventListener?.("change",clear);
    document.addEventListener("visibilitychange",()=>{if(document.hidden)clear();});
    window.addEventListener("resize",clear,{passive:true});
    window.addEventListener("scroll",()=>{anchor=null;},{passive:true});
    window.addEventListener("pagehide",clear);
  });

  const tabs = document.querySelector("[data-gallery-tabs]");
  const panels = [...document.querySelectorAll("[data-capture]")];
  function highlight(panel, point) {
    panel.querySelectorAll("[data-region]").forEach(region => region.classList.toggle("is-active", region.dataset.region === point));
    panel.querySelectorAll("[data-hotspot]").forEach(button=>button.setAttribute("aria-pressed",String(button.dataset.hotspot===point)));
  }
  // One selected disclosure per panel. Native details remain the no-JS fallback.
  panels.forEach(panel=>{
    const items=[...panel.querySelectorAll("details[data-point]")];
    let selected=items.find(item=>item.open)||null;
    function selectItem(item,animate=true){
      if(selected===item&&(!item||item.open))return;
      selected=item;
      items.forEach(other=>{
        if(other!==item)activeAnimations.get(other.querySelector("p"))?.cancel();
        other.open=other===item;
      });
      highlight(panel,item?.dataset.point||"");
      if(item&&animate)animateIn(item.querySelector("p"),[{opacity:.5,transform:"translateY(-4px)"},{opacity:1,transform:"none"}],duration("--motion-micro",170));
    }
    items.forEach(item=>{
      item.querySelector("summary").addEventListener("click",e=>{
        e.preventDefault();selectItem(selected===item?null:item);
      });
      // Handle external/native open changes without stale queued toggle events.
      item.addEventListener("toggle",()=>{
        if(item.open&&selected!==item)selectItem(item);
        else if(!item.open&&selected===item)selectItem(null);
      });
    });
    panel.querySelectorAll("[data-hotspot]").forEach(button=>{
      button.hidden=false;
      button.addEventListener("click",()=>selectItem(items.find(item=>item.dataset.point===button.dataset.hotspot)||null));
    });
    highlight(panel,selected?.dataset.point||"");
  });
  if(tabs&&panels.length===2){
    const buttons=[...tabs.querySelectorAll("[data-tab]")];
    let selected=null;
    function select(lang,motion=false){
      if(lang===selected)return;
      const direction=lang==="ru"?1:-1;
      selected=lang;
      buttons.forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.tab===lang)));
      panels.forEach(p=>{
        const visible=p.dataset.capture===lang;
        const visual=p.querySelector(".capture-visual"),analysis=p.querySelector(".capture-analysis");
        activeAnimations.get(visual)?.cancel();activeAnimations.get(analysis)?.cancel();
        p.hidden=!visible;
        if(visible&&motion){
          animateIn(visual,[{opacity:.5,transform:"translateX("+(direction*9)+"px)"},{opacity:1,transform:"none"}],duration("--motion-state",240));
          animateIn(analysis,[{opacity:.55,transform:"translateY(4px)"},{opacity:1,transform:"none"}],duration("--motion-micro",170));
        }
      });
    }
    buttons.forEach(b=>b.addEventListener("click",()=>select(b.dataset.tab,true)));
    tabs.addEventListener("keydown",event=>{
      if(!["ArrowLeft","ArrowRight","Home","End"].includes(event.key))return;
      const current=buttons.indexOf(document.activeElement);
      if(current<0)return;
      event.preventDefault();
      const next=event.key==="Home"?0:event.key==="End"?buttons.length-1:(current+(event.key==="ArrowRight"?1:-1)+buttons.length)%buttons.length;
      buttons[next].focus();select(buttons[next].dataset.tab,true);
    });
    select(document.documentElement.lang==="ru"?"ru":"en");
    tabs.hidden=false;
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
      if(dialog.open)return;
      cancelTransient();
      opener = link;
      sourceWidth=sourceHeight=0;
      if(dimensions)dimensions.textContent="";
      zoomButtons.forEach(b=>b.disabled=true);
      zoom("fit");
      preview.alt = link.dataset.alt || "";
      preview.src = link.href;
      original.href = link.href;
      const origin=link.getBoundingClientRect();
      dialog.style.setProperty("--dialog-origin-x",clamp((origin.left+origin.width/2)/innerWidth*100,15,85)+"%");
      dialog.style.setProperty("--dialog-origin-y",clamp((origin.top+origin.height/2)/innerHeight*100,15,85)+"%");
      dialog.showModal();
      if(preview.complete&&preview.naturalWidth)syncImage();
      else preview.decode?.().then(()=>{if(dialog.open)syncImage();}).catch(()=>{});
    }));
    dialog.addEventListener("click", e => {
      if(e.target === dialog) {
        const r = dialog.getBoundingClientRect();
        if(e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) dialog.close();
      }
    });
    function restoreFocus(){if(dialog.open)return;const previous=opener;opener=null;if(previous?.isConnected)previous.focus({preventScroll:true});}
    dialog.addEventListener("close",restoreFocus);
    dialog.addEventListener("cancel",e=>{e.preventDefault();dialog.close();restoreFocus();});
  }

  const canvas = document.getElementById("island");
  const controls = document.getElementById("world-controls");
  const fallback = document.getElementById("world-fallback");
  if (!canvas || !controls || !fallback) return;
  function startIsland(){
  let gl;
  try { gl = canvas.getContext("webgl", {alpha:true,antialias:true,premultipliedAlpha:false}); } catch (_) { return; }
  if (!gl) return;
  // Static geometry, world-space light and a cached directional shadow map.
  const vertices=[];
  const srgbToLinear=v=>v<=.04045?v/12.92:Math.pow((v+.055)/1.055,2.4);
  function rgb(hex){return [0,2,4].map(i=>srgbToLinear(parseInt(hex.slice(i,i+2),16)/255));}
  function box(x,y,z,w,h,d,hex,roughness=.85){
    const p=[[x-w/2,y-h/2,z-d/2],[x+w/2,y-h/2,z-d/2],[x+w/2,y+h/2,z-d/2],[x-w/2,y+h/2,z-d/2],
      [x-w/2,y-h/2,z+d/2],[x+w/2,y-h/2,z+d/2],[x+w/2,y+h/2,z+d/2],[x-w/2,y+h/2,z+d/2]];
    const faces=[[[0,1,2,3],[0,0,-1]],[[4,7,6,5],[0,0,1]],[[0,4,5,1],[0,-1,0]],[[3,2,6,7],[0,1,0]],[[0,3,7,4],[-1,0,0]],[[1,5,6,2],[1,0,0]]];
    const c=rgb(hex);
    faces.forEach(([ids,n])=>[0,1,2,0,2,3].forEach(i=>vertices.push(...p[ids[i]],...n,...c,roughness)));
  }
  // Original miniature: layered terrain, central path, four adventurers, orchard and chest.
  for(let x=-3;x<=3;x++)for(let z=-3;z<=3;z++){
    if(Math.abs(x)+Math.abs(z)>5)continue;
    const edge=Math.abs(x)+Math.abs(z)>=5;
    const soil=edge?.72:1.04;
    const seed=((x+7)*37+(z+7)*19)%7;
    const path=(x===0&&Math.abs(z)<=2)||(z===0&&Math.abs(x)<=1);
    const grass=["81af58","78a751","8bb65d","76a54e"][seed%4];
    box(x,-soil/2-.16,z,.99,soil,.99,seed%2?"75523b":"805d42");
    box(x,-.075,z,1,.25,1,path?(seed%2?"bca078":"c8ac83"):grass);
    if(edge)box(x,-soil-.22,z,.79,.18,.79,"504032");
    if(!path&&seed===0&&Math.abs(x)+Math.abs(z)>3){
      box(x+.23,.13,z-.22,.08,.18,.08,"9fcc63");
      box(x+.33,.105,z-.17,.07,.13,.07,"b6d77e");
    }
  }
  const players=[[-1.65,-1.45],[1.65,-1.35],[-1.45,1.5],[1.55,1.45]];
  players.forEach(([x,z],i)=>{
    const coat=i===0?"eabf57":["71b9d8","8bc9e6","5faacb"][i-1];
    const trim=i===0?"a06b2e":"356d8c";
    // Deliberate pixel silhouettes: boots, trousers, tunic, sleeves, head and face.
    box(x-.14,.13,z,.19,.16,.34,"4d4036");box(x+.14,.13,z,.19,.16,.34,"4d4036");
    box(x-.13,.27,z,.19,.24,.25,trim);box(x+.13,.27,z,.19,.24,.25,trim);
    box(x,.49,z,.43,.38,.32,coat,.7);box(x,.36,z+.015,.45,.08,.34,trim);
    box(x-.30,.48,z,.15,.25,.24,coat);box(x+.30,.48,z,.15,.25,.24,coat);
    box(x-.30,.32,z,.15,.11,.21,"e8e4d1");box(x+.30,.32,z,.15,.11,.21,"e8e4d1");
    box(x,.88,z,.61,.49,.53,"efe8d6",.88);
    box(x,1.135,z,.64,.105,.55,coat,.65);box(x,.99,z-.23,.62,.22,.11,coat);
    box(x-.14,.88,z+.271,.075,.13,.015,"28302e");box(x+.14,.88,z+.271,.075,.13,.015,"28302e");
    box(x,.79,z+.271,.11,.035,.015,"b68d72");
    if(i===0)box(x,.59,z+.18,.115,.115,.04,"fff1a7",.35);
  });
  const trees=[[-2.65,.05],[2.65,-.12],[0,-2.65]];
  trees.forEach(([x,z],i)=>{
    box(x,.49,z,.24,.88,.25,"825436");box(x+.02,.23,z+.02,.40,.20,.38,"936442");
    box(x,.99,z,.91,.53,.85,"3c7844");
    box(x-.28,1.28,z+.13,.53,.40,.60,"5a9850");
    box(x+.24,1.25,z-.15,.59,.48,.60,"54954c");
    box(x,1.54,z,.64,.40,.65,"78aa58");
    box(x-.08,1.77,z+.05,.34,.15,.32,"92bd69");
    if(i!==1){box(x+.34,1.18,z+.38,.12,.12,.12,"c7794d");box(x-.22,1.40,z+.43,.10,.10,.10,"d99a55");}
  });
  // Chest: wooden slats, metal bands and gold latch.
  box(0,.27,0,.76,.44,.60,"98673d",.88);box(0,.51,0,.80,.13,.65,"c18b49");
  [-.27,.27].forEach(x=>{box(x,.30,.305,.08,.40,.035,"5c594e",.38);box(x,.58,0,.08,.03,.64,"a29a77",.35);});
  box(0,.34,.324,.14,.17,.055,"f5cf72",.25);box(0,.33,.36,.045,.055,.01,"59422b");
  [[-.8,.25],[.82,.85],[.34,-.85],[-2.1,2.55],[2.25,2.5]].forEach(([x,z],i)=>{
    box(x,.13,z,.31,.16,.27,"929d99");box(x+.04,.22,z-.025,.22,.10,.19,"b3beb8");
    if(i>2)box(x-.20,.095,z+.09,.12,.08,.12,"717e78");
  });
  [[-2.7,-1.7],[2.75,1.65],[-.75,2.6],[1.0,-2.7]].forEach(([x,z],i)=>{
    box(x,.15,z,.055,.20,.055,"6a9952");box(x,.27,z,.18,.08,.18,i%2?"f2d579":"e2a8b7");
    box(x,.32,z,.07,.035,.07,"fff1c1");
  });
  const data=new Float32Array(vertices);
  const sceneBounds=[[-3.5,-1.4,-3.5],[3.5,1.9,3.5]];
  const corners=[];
  for(const x of [sceneBounds[0][0],sceneBounds[1][0]])for(const y of [sceneBounds[0][1],sceneBounds[1][1]])for(const z of [sceneBounds[0][2],sceneBounds[1][2]])corners.push([x,y,z]);
  const CAMERA=15;
  const dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0);
  const norm=a=>{const n=Math.hypot(...a);return a.map(v=>v/n);};
  const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
  const light=norm([-.55,1,.65]),lightX=norm(cross([0,1,0],light)),lightY=cross(light,lightX);
  const extent=Math.max(...corners.flatMap(p=>[Math.abs(dot(p,lightX)),Math.abs(dot(p,lightY)),Math.abs(dot(p,light))]))+.5;
  const shadowSize=512;
  const projection=`
    uniform float uYaw,uPitch,uAspect,uScale;
    vec3 rotateCamera(vec3 p){
      float cy=cos(uYaw),sy=sin(uYaw),cx=cos(uPitch),sx=sin(uPitch);
      vec3 q=vec3(cy*p.x+sy*p.z,p.y,-sy*p.x+cy*p.z);
      return vec3(q.x,cx*q.y-sx*q.z,sx*q.y+cx*q.z);
    }
    vec4 project(vec3 p){
      vec3 r=rotateCamera(p-vec3(0.,.20,0.));
      float depth=15.-r.z;
      return vec4(r.x*uScale/uAspect,r.y*uScale,1.25*depth-6.75,depth);
    }`;
  const lightProjection=`
    uniform vec3 uLightX,uLightY,uLight;
    uniform float uExtent;
    vec3 lightPosition(vec3 p){
      return vec3(dot(p,uLightX),dot(p,uLightY),-dot(p,uLight))/uExtent;
    }`;
  let program,buffer,shadowTexture,shadowFramebuffer,shadowDepth,shadowProgram;
  let locations,attributes,shadowLocations;
  let hasShadow=false,ready=false;
  const resources=[];
  function resource(kind){const value=gl["create"+kind]();if(!value)throw Error("WebGL allocation: "+kind);resources.push([kind,value]);return value;}
  function dispose(){while(resources.length){const [kind,value]=resources.pop();gl["delete"+kind](value);}ready=false;}
  function compile(kind,source){
    const shader=gl.createShader(kind);gl.shaderSource(shader,source);gl.compileShader(shader);
    if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS)){const error=gl.getShaderInfoLog(shader);gl.deleteShader(shader);throw Error(error);}
    return shader;
  }
  function link(vsCode,fsCode){
    const vs=compile(gl.VERTEX_SHADER,vsCode);let fs;
    try{fs=compile(gl.FRAGMENT_SHADER,fsCode);const p=resource("Program");gl.attachShader(p,vs);gl.attachShader(p,fs);gl.bindAttribLocation(p,0,"aPos");gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));return p;}
    finally{gl.deleteShader(vs);if(fs)gl.deleteShader(fs);}
  }
  function uniforms(p,names){return Object.fromEntries(names.map(n=>[n,gl.getUniformLocation(p,n)]));}
  function setLight(u){gl.uniform3fv(u.uLightX,lightX);gl.uniform3fv(u.uLightY,lightY);gl.uniform3fv(u.uLight,light);gl.uniform1f(u.uExtent,extent);}
  function init(){
    hasShadow=false;
    const precision=gl.getShaderPrecisionFormat(gl.FRAGMENT_SHADER,gl.HIGH_FLOAT)?.precision?"highp":"mediump";
    const lightNames=["uLightX","uLightY","uLight","uExtent"];
    program=link(`
      precision ${precision} float;
      attribute vec3 aPos,aNormal,aColor;attribute float aRough;
      ${projection}${lightProjection}
      varying vec3 vNormal,vColor,vLight,vView;
      varying float vRough;
      void main(){gl_Position=project(aPos);vNormal=aNormal;vColor=aColor;vLight=lightPosition(aPos)*.5+.5;
        vView=vec3(0.,0.,15.)-rotateCamera(aPos-vec3(0.,.20,0.));vRough=aRough;}`,
      `precision ${precision} float;
      varying vec3 vNormal,vColor,vLight,vView;varying float vRough;
      uniform vec3 uLight;uniform float uYaw,uPitch,uHasShadow;
      uniform sampler2D uShadow;
      float shade(){
        if(uHasShadow<.5||vLight.x<=0.||vLight.x>=1.||vLight.y<=0.||vLight.y>=1.)return 1.;
        float bias=.0025+.0035*(1.-max(0.,dot(normalize(vNormal),uLight)));
        float sum=0.;
        for(int x=-1;x<=1;x++){for(int y=-1;y<=1;y++){
          vec2 uv=vLight.xy+vec2(float(x),float(y))/512.;
          vec2 depthSample=texture2D(uShadow,uv).rg;
          float d=depthSample.r+depthSample.g/255.;
          sum+=step(vLight.z-bias,d);
        }}return sum/9.;
      }
      vec3 linearToSRGB(vec3 c){return mix(12.92*c,1.055*pow(max(c,vec3(0.)),vec3(1./2.4))-.055,step(vec3(.0031308),c));}
      void main(){
        vec3 n=normalize(vNormal);float key=max(0.,dot(n,uLight));
        float fill=max(0.,dot(n,normalize(vec3(.8,.35,-.3))));
        float rim=max(0.,dot(n,normalize(vec3(.2,.65,-1.))));
        float shadow=shade();
        vec3 hemi=mix(vec3(.18,.15,.12),vec3(.38,.47,.42),n.y*.5+.5);
        vec3 diffuse=hemi+key*shadow*vec3(1.0,.82,.59)+fill*vec3(.13,.25,.33)+rim*vec3(.12,.25,.19);
        float cy=cos(uYaw),sy=sin(uYaw),cx=cos(uPitch),sx=sin(uPitch);
        vec3 cv=normalize(vView);
        vec3 q=vec3(cv.x,cx*cv.y+sx*cv.z,-sx*cv.y+cx*cv.z);
        vec3 view=vec3(cy*q.x-sy*q.z,q.y,sy*q.x+cy*q.z);
        float spec=pow(max(0.,dot(n,normalize(uLight+view))),mix(64.,10.,vRough))*(1.-vRough)*key*shadow;
        vec3 lit=vColor*diffuse+spec*vec3(.22,.19,.13);
        gl_FragColor=vec4(clamp(linearToSRGB(lit),0.,1.),1.);
      }`);
    locations=uniforms(program,["uYaw","uPitch","uAspect","uScale","uHasShadow","uShadow",...lightNames]);
    attributes=["aPos","aNormal","aColor","aRough"].map(n=>gl.getAttribLocation(program,n));
    buffer=resource("Buffer");gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,data,gl.STATIC_DRAW);
    // A complete color texture allows ambient-only fallback if the framebuffer is incomplete.
    shadowTexture=resource("Texture");gl.bindTexture(gl.TEXTURE_2D,shadowTexture);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
    gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,shadowSize,shadowSize,0,gl.RGBA,gl.UNSIGNED_BYTE,null);
    shadowFramebuffer=resource("Framebuffer");gl.bindFramebuffer(gl.FRAMEBUFFER,shadowFramebuffer);
    gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,shadowTexture,0);
    shadowDepth=resource("Renderbuffer");gl.bindRenderbuffer(gl.RENDERBUFFER,shadowDepth);gl.renderbufferStorage(gl.RENDERBUFFER,gl.DEPTH_COMPONENT16,shadowSize,shadowSize);
    gl.framebufferRenderbuffer(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,gl.RENDERBUFFER,shadowDepth);
    gl.enable(gl.DEPTH_TEST);
    if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)===gl.FRAMEBUFFER_COMPLETE){
      try{
        shadowProgram=link(`precision ${precision} float;attribute vec3 aPos;${lightProjection}void main(){gl_Position=vec4(lightPosition(aPos),1.);}`,
          `precision ${precision} float;void main(){float d=min(gl_FragCoord.z,.99999);vec2 p=vec2(d,fract(d*255.));p.x-=p.y/255.;gl_FragColor=vec4(p,0.,1.);}`);
        shadowLocations=uniforms(shadowProgram,lightNames);
        gl.disable(gl.DITHER);gl.viewport(0,0,shadowSize,shadowSize);gl.clearColor(1,1,1,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
        gl.useProgram(shadowProgram);setLight(shadowLocations);gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
        gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,40,0);
        gl.drawArrays(gl.TRIANGLES,0,data.length/10);gl.disableVertexAttribArray(0);hasShadow=true;
      }catch(e){console.warn("Island shadow fallback",e);}
    }
    gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.bindRenderbuffer(gl.RENDERBUFFER,null);gl.enable(gl.DITHER);gl.clearColor(0,0,0,0);
    ready=true;
    canvas.dataset.shadow=hasShadow?"mapped":"ambient";
    canvas.dataset.triangles=String(data.length/30);
  }
  function cameraScale(yaw,pitch,aspect){
    const cy=Math.cos(yaw),sy=Math.sin(yaw),cx=Math.cos(pitch),sx=Math.sin(pitch);
    let mx=.001,my=.001;
    for(const [x,y,z] of corners){
      const qx=cy*x+sy*z,qy=y-.20,qz=-sy*x+cy*z;
      const ry=cx*qy-sx*qz,rz=sx*qy+cx*qz;
      const depth=CAMERA-rz;
      mx=Math.max(mx,Math.abs(qx/depth));my=Math.max(my,Math.abs(ry/depth));
    }
    return Math.min(3.35,.90*aspect/mx,.87/my);
  }
  let yaw=.75,pitch=.55,targetYaw=.75,targetPitch=.55,raf=0,drag=null,lastFrame=0,inView=true;
  function draw(now){
    raf=0;
    if(!ready||gl.isContextLost() || document.hidden||!inView){lastFrame=0;return;}
    if(!canvas.clientWidth||!canvas.clientHeight){lastFrame=0;return;}
    const dt=lastFrame?clamp(now-lastFrame,1,50):16.67;lastFrame=now;
    if(reduced.matches||drag){yaw=targetYaw;pitch=targetPitch;}else{yaw=approach(yaw,targetYaw,dt,82);pitch=approach(pitch,targetPitch,dt,82);}
    const moving=Math.abs(yaw-targetYaw)+Math.abs(pitch-targetPitch)>.001;
    canvas.dataset.settled=String(!moving);
    if(!moving){yaw=targetYaw;pitch=targetPitch;lastFrame=0;const turns=Math.round(yaw/(2*Math.PI));yaw-=turns*2*Math.PI;targetYaw=yaw;}
    const dpr=Math.min(devicePixelRatio||1,2,Math.sqrt(1000000/(canvas.clientWidth*canvas.clientHeight))),w=Math.max(1,Math.floor(canvas.clientWidth*dpr)),h=Math.max(1,Math.floor(canvas.clientHeight*dpr));
    if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    gl.viewport(0,0,w,h);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    const scale=cameraScale(yaw,pitch,w/h);
    gl.useProgram(program);gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
    attributes.forEach((attribute,i)=>{gl.enableVertexAttribArray(attribute);gl.vertexAttribPointer(attribute,i===3?1:3,gl.FLOAT,false,40,[0,12,24,36][i]);});
    gl.uniform1f(locations.uYaw,yaw);gl.uniform1f(locations.uPitch,pitch);gl.uniform1f(locations.uAspect,w/h);gl.uniform1f(locations.uScale,scale);
    setLight(locations);gl.uniform1f(locations.uHasShadow,hasShadow?1:0);
    gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,shadowTexture);gl.uniform1i(locations.uShadow,0);
    gl.drawArrays(gl.TRIANGLES,0,data.length/10);
    attributes.forEach(attribute=>gl.disableVertexAttribArray(attribute));
    canvas.dataset.yaw=yaw.toFixed(5);canvas.dataset.pitch=pitch.toFixed(5);
    canvas.dataset.draws=String((Number(canvas.dataset.draws)||0)+1);
    if(!moving&&canvas.dataset.renderError!=="true")canvas.dataset.renderState="ready";
    if(moving)schedule();
  }
  function schedule(){if(ready&&!raf&&!document.hidden&&inView)raf=requestAnimationFrame(draw);}
  function reset(){targetYaw=yaw+Math.atan2(Math.sin(.75-yaw),Math.cos(.75-yaw));targetPitch=.55;schedule();}
  function show(){canvas.dataset.renderState="initializing";canvas.classList.add("ready");fallback.hidden=true;controls.hidden=false;schedule();}
  function hide(){cancelAnimationFrame(raf);raf=0;lastFrame=0;canvas.dataset.renderState="fallback";canvas.classList.remove("ready");controls.hidden=true;fallback.hidden=false;}
  canvas.addEventListener("webglcontextlost",e=>{e.preventDefault();ready=false;resources.length=0;stop();hide();});
  canvas.addEventListener("webglcontextrestored",()=>{try{init();show();}catch(e){dispose();hide();console.warn("Island restore failed",e);}});
  try{init();show();}catch(e){dispose();hide();console.warn("Island initialization failed",e);}
  if("ResizeObserver" in window)new ResizeObserver(schedule).observe(canvas);else window.addEventListener("resize",schedule);
  function suspend(){stop();cancelAnimationFrame(raf);raf=0;lastFrame=0;}
  document.addEventListener("visibilitychange",()=>{if(!document.hidden)schedule();else suspend();});
  window.addEventListener("pagehide",suspend);
  window.addEventListener("pageshow",schedule);
  if("IntersectionObserver" in window){
    new IntersectionObserver(entries=>{
      inView=entries.some(entry=>entry.isIntersecting);
      if(inView)schedule();else suspend();
    },{rootMargin:"120px"}).observe(canvas);
  }
  reduced.addEventListener?.("change",schedule);
  controls.querySelectorAll("[data-orbit]").forEach(b=>b.addEventListener("click",()=>{
    if(b.dataset.orbit==="reset")reset();
    else if(b.dataset.orbit==="top"){targetPitch=1.05;schedule();}
    else if(b.dataset.orbit==="front"){targetYaw=yaw+Math.atan2(Math.sin(-yaw),Math.cos(-yaw));targetPitch=.22;schedule();}
    else{targetYaw+=b.dataset.orbit==="left"?-.35:.35;schedule();}
  }));
  // Touch keeps vertical page scrolling and pinch zoom native; horizontal drag orbits.
  canvas.addEventListener("pointerdown",e=>{
    if(!e.isPrimary||e.button!==0||drag)return;
    targetYaw=yaw;targetPitch=pitch;
    drag={id:e.pointerId,x:e.clientX,y:e.clientY,touch:e.pointerType==="touch",active:e.pointerType!=="touch"};
    if(drag.active){canvas.setPointerCapture(e.pointerId);canvas.classList.add("dragging");}
  });
  canvas.addEventListener("pointermove",e=>{
    if(!drag||drag.id!==e.pointerId)return;
    let dx=e.clientX-drag.x,dy=e.clientY-drag.y;
    if(!drag.active){
      if(Math.abs(dy)>Math.abs(dx)&&Math.abs(dy)>8){stop();return;}
      if(Math.abs(dx)<9)return;
      drag.active=true;canvas.setPointerCapture(e.pointerId);canvas.classList.add("dragging");
    }
    targetYaw+=dx*(drag.touch?.010:.012);
    if(!drag.touch)targetPitch=clamp(targetPitch+dy*.009,.15,1.05);
    drag.x=e.clientX;drag.y=e.clientY;schedule();
  });
  function stop(event){
    if(event&&drag&&event.pointerId!==drag.id)return;
    const id=drag?.id;drag=null;canvas.classList.remove("dragging");
    if(id!==undefined&&canvas.hasPointerCapture?.(id))canvas.releasePointerCapture(id);
  }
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
