/* Browser baseline for pass 4.1. Run with Node and Playwright installed. */
const playwright=require(process.env.PLAYWRIGHT_MODULE||"playwright");
const engine=process.env.QA_BROWSER||"chromium";
const browserType=playwright[engine];
if(!["chromium","firefox","webkit"].includes(engine)||!browserType)throw Error("Unsupported browser "+engine);
const fs=require("node:fs/promises"),path=require("node:path"),http=require("node:http");
const assert=require("node:assert/strict");
const root=path.resolve(process.argv[2]||"site"),out=path.resolve(process.argv[3]||"site-qa");
const baseline=process.env.QA_BASELINE==="1";
const mime={".html":"text/html; charset=utf-8",".css":"text/css; charset=utf-8",".js":"text/javascript; charset=utf-8",".png":"image/png"};
(async()=>{
 await fs.mkdir(out,{recursive:true});
 const server=http.createServer(async(req,res)=>{
  try{const u=new URL(req.url,"http://localhost");let p=path.resolve(root,"."+decodeURIComponent(u.pathname));if(p!==root&&!p.startsWith(root+path.sep))throw Error("Outside root");if((await fs.stat(p)).isDirectory())p=path.join(p,"index.html");res.setHeader("Content-Type",mime[path.extname(p)]||"application/octet-stream");res.end(await fs.readFile(p));}catch{res.statusCode=404;res.end("Not found");}
 });
 await new Promise(resolve=>server.listen(0,"127.0.0.1",resolve));
 let browser;const rows=[];const failures=[];
 try{
 browser=await browserType.launch(engine==="chromium"?{headless:true,args:["--use-gl=angle","--use-angle=swiftshader","--enable-unsafe-swiftshader"]}:{headless:true});
 const url="http://127.0.0.1:"+server.address().port;
 for(const lang of ["en","ru"])for(const theme of ["light","dark"])for(const width of (engine==="chromium"?[360,390,768,1024,1440]:[390,1440])){
   const page=await browser.newPage({viewport:{width,height:900},colorScheme:theme,reducedMotion:"no-preference"});
   const errors=[],warnings=[];page.on("pageerror",e=>errors.push(String(e)));page.on("console",m=>{if(/Island (initialization|restore|shadow)/.test(m.text()))warnings.push(m.text());});
   let phase="navigation";
   try{
    await page.addInitScript(()=>{
      window.__lab={lcp:null,shifts:[],longTasks:[]};
      const supported=PerformanceObserver.supportedEntryTypes||[];
      for(const type of ["largest-contentful-paint","layout-shift","longtask"]){
        if(!supported.includes(type))continue;
        const observer=new PerformanceObserver(list=>{
          for(const e of list.getEntries()){
            if(type==="largest-contentful-paint")window.__lab.lcp=e.startTime;
            if(type==="layout-shift"&&!e.hadRecentInput)window.__lab.shifts.push({time:e.startTime,value:e.value});
            if(type==="longtask")window.__lab.longTasks.push(e.duration);
          }
        });observer.observe({type,buffered:true});
      }
    });
    await page.goto(url+(lang==="ru"?"/ru/":"/"),{waitUntil:"load"});
    await page.locator(".hero .studio-front img").evaluate(img=>img.decode());
    const state=await page.evaluate(()=>{
      const vp=document.documentElement.clientWidth;
      const all=[...document.querySelectorAll("main,main>*,.site-nav,.hero .studio-front,.hero figcaption,.feature-card,.capture-visual")].filter(e=>e.getClientRects().length);
      return {viewport:vp,scrollWidth:document.documentElement.scrollWidth,
        offscreen:all.map(e=>({name:e.id||e.className,left:e.getBoundingClientRect().left,right:e.getBoundingClientRect().right})).filter(e=>e.left< -1||e.right>vp+1),
        image:document.querySelector(".hero img").naturalWidth,regions:document.querySelectorAll("[data-region]").length,lang:document.documentElement.lang};
    });
    const initialLab=await page.evaluate(async()=>{
      await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
      const m=window.__lab;
      let max=0,total=0,first=-1,last=-1;
      for(const s of m.shifts){if(first<0||s.time-last>1000||s.time-first>5000){first=s.time;total=0;}last=s.time;total+=s.value;max=Math.max(max,total);}
      return {lcpMs:m.lcp,cls:(PerformanceObserver.supportedEntryTypes||[]).includes("layout-shift")?max:null,longTasks:m.longTasks.slice(),resources:performance.getEntriesByType("resource").map(r=>({name:new URL(r.name).pathname,transferSize:r.transferSize,decodedBodySize:r.decodedBodySize}))};
    });
    phase="keyboard skip link";
    let focus=false;
    await page.keyboard.press("Tab");
    focus=await page.evaluate(()=>document.activeElement?.classList.contains("skip-link"));
    if(focus){await page.keyboard.press("Enter");focus=await page.evaluate(()=>document.activeElement?.id==="main-content");}
    await page.evaluate(()=>window.scrollTo({top:0,behavior:"instant"}));
    await page.locator(".hero").screenshot({path:path.join(out,lang+"-"+theme+"-"+width+"-hero.png"),animations:"disabled"});
    await page.screenshot({path:path.join(out,lang+"-"+theme+"-"+width+".png"),fullPage:true,animations:"disabled"});
    phase="hover bounds";
    const hovered=[];
    if(width>=921){
      const rect=await page.locator(".hero-visual").boundingBox();
      if(rect)for(const [x,y] of [[.05,.05],[.95,.05],[.95,.95],[.05,.95]]){
        await page.mouse.move(rect.x+rect.width*x,rect.y+rect.height*y);
        await page.waitForTimeout(600);
        hovered.push(await page.evaluate(()=>({scrollWidth:document.documentElement.scrollWidth,viewport:document.documentElement.clientWidth})));
      }
    }
    phase="gallery and modal";
    let studio=null;
    if(!baseline && await page.locator(".capture-hotspot").count()){
      await page.locator(".gallery-tabs").scrollIntoViewIfNeeded();
      for(const capture of ["en","ru"]){
        await page.locator('[data-tab="'+capture+'"]').click();
        const panel=page.locator('[data-capture="'+capture+'"]');
        await panel.waitFor({state:"visible"});
        for(let point=0;point<5;point++){
          const button=panel.locator('[data-hotspot="'+point+'"]');
          await button.click();
          await page.waitForFunction(({capture,point})=>{const panel=document.querySelector('[data-capture="'+capture+'"]');return panel.querySelector('[data-hotspot="'+point+'"]').getAttribute("aria-pressed")==="true"&&panel.querySelector('[data-point="'+point+'"]').open&&panel.querySelector('[data-region="'+point+'"]').classList.contains("is-active");},{capture,point});
        }
      }
      const link=page.locator('[data-capture="ru"] [data-preview]');
      await link.click();
      const dialog=page.locator("#screen-dialog");
      await dialog.waitFor({state:"visible"});
      await dialog.locator("img").evaluate(img=>img.decode());
      await page.waitForFunction(()=>!document.querySelector('[data-zoom="1"]').disabled);
      await page.waitForFunction(()=>document.querySelector("#screen-dialog").getAnimations().every(a=>a.playState!=="running"));
      await dialog.locator('[data-zoom="1"]').click();
      assert.equal(await dialog.locator(".preview-viewport").getAttribute("data-scale"),"1");
      assert.equal(await dialog.locator("img").evaluate(img=>Math.round(img.getBoundingClientRect().width)),await dialog.locator("img").evaluate(img=>img.naturalWidth));
      await dialog.locator('[data-zoom="2"]').click();
      assert.equal(await dialog.locator("img").evaluate(img=>Math.round(img.getBoundingClientRect().width)),await dialog.locator("img").evaluate(img=>img.naturalWidth*2));
      await dialog.locator('[data-zoom="fit"]').click();
      assert.equal(await dialog.locator(".preview-viewport").getAttribute("data-scale"),"fit");
      await page.keyboard.press("Escape");
      await page.waitForFunction(()=>!document.querySelector("#screen-dialog").open);
      await page.waitForFunction(()=>document.activeElement===document.querySelector('[data-capture="ru"] [data-preview]'));
      studio={regions:10,zoomModes:3,focusReturned:true};
    }
    phase="WebGL";
    let world=null;
    if(!baseline && engine==="chromium" && theme==="dark" && [390,1440].includes(width) && await page.locator('[data-orbit="top"]').count()){
      const canvas=page.locator("#island");
      await page.locator("#world").scrollIntoViewIfNeeded();
      await canvas.waitFor({state:"visible",timeout:15000});
      await page.waitForFunction(()=>document.querySelector("#island").dataset.renderState==="ready");
      assert.equal(await canvas.getAttribute("data-shadow"),"mapped","Geometry shadow map must be active");
      // Sample immediately after a real default-framebuffer draw, before compositor clears it.
      const pixels=await page.evaluate(()=>new Promise((resolve,reject)=>{
        const c=document.querySelector("#island"),gl=c.getContext("webgl"),original=gl.drawArrays;
        const timer=setTimeout(()=>{gl.drawArrays=original;reject(Error("No frame for pixel probe"));},6000);
        gl.drawArrays=function(...args){
          original.apply(this,args);
          if(this.getParameter(this.FRAMEBUFFER_BINDING)!==null)return;
          gl.drawArrays=original;clearTimeout(timer);
          const data=new Uint8Array(c.width*c.height*4);this.readPixels(0,0,c.width,c.height,this.RGBA,this.UNSIGNED_BYTE,data);
          let opaque=0,transparent=0;const colors=new Set();
          for(let i=0;i<data.length;i+=4){if(data[i+3]>200){opaque++;if(colors.size<256)colors.add((data[i]<<16)|(data[i+1]<<8)|data[i+2]);}else if(data[i+3]<5)transparent++;}
          resolve({opaque,transparent,colors:colors.size,total:c.width*c.height,glError:this.getError()});
        };
        document.querySelector('[data-orbit="right"]').click();
      }));
      assert(pixels.opaque>pixels.total*.03&&pixels.transparent>0&&pixels.colors>12&&pixels.glError===0,"WebGL must render varied visible geometry, not an empty canvas");
      const angles=[];
      for(const preset of ["reset","front","top"]){
        await page.locator('[data-orbit="'+preset+'"]').click();
        await page.waitForFunction(preset=>{
          const c=document.querySelector("#island"),yaw=Number(c.dataset.yaw),pitch=Number(c.dataset.pitch);
          return c.dataset.settled==="true"&&(preset==="reset"?Math.abs(yaw-.75)<.002&&Math.abs(pitch-.55)<.002:preset==="front"?Math.abs(yaw)<.002&&Math.abs(pitch-.22)<.002:Math.abs(pitch-1.05)<.002);
        },preset);
        const info=await canvas.evaluate(c=>({yaw:Number(c.dataset.yaw),pitch:Number(c.dataset.pitch),draws:Number(c.dataset.draws),pixels:c.width*c.height,triangles:Number(c.dataset.triangles)}));
        assert(info.pixels<=1000000 && info.triangles>0);
        await page.waitForTimeout(200);
        assert.equal(Number(await canvas.getAttribute("data-draws")),info.draws,"Idle rendering did not stop");
        await page.locator(".world-stage").screenshot({path:path.join(out,lang+"-"+width+"-world-"+preset+".png")});
        angles.push(info);
      }
      assert(Math.abs(angles[0].yaw-angles[1].yaw)>.5 && angles[2].pitch-angles[1].pitch>.7);
      const lost=await canvas.evaluate(c=>{const ext=c.getContext("webgl").getExtension("WEBGL_lose_context");if(!ext)return false;window.__qaLoss=ext;ext.loseContext();return true;});
      if(lost){await page.locator("#world-fallback").waitFor({state:"visible"});await page.waitForTimeout(250);await page.evaluate(()=>window.__qaLoss.restoreContext());await canvas.waitFor({state:"visible",timeout:15000});assert.equal(await canvas.getAttribute("data-shadow"),"mapped");}
      await page.waitForFunction(()=>document.querySelector("#island").dataset.renderState==="ready");
      const samples=await page.evaluate(async()=>{
        const times=[];let last=performance.now(),start=last;
        document.querySelector('[data-orbit="left"]').click();
        await new Promise(resolve=>{function tick(now){times.push(now-last);last=now;if(now-start<700)requestAnimationFrame(tick);else resolve();}requestAnimationFrame(tick);});
        const sorted=times.slice(1).sort((a,b)=>a-b);
        return {count:sorted.length,medianMs:sorted[Math.floor(sorted.length/2)]??null,p95Ms:sorted[Math.min(sorted.length-1,Math.floor(sorted.length*.95))]??null,maxMs:sorted.at(-1)??null};
      });
      world={angles,contextRestored:lost?true:"extension unavailable",rafIntervals:samples,pixels};
    }
    phase="motion and media preference";
    let motion=null;
    if(!baseline && theme==="dark" && [390,1440].includes(width) && await page.locator("[data-motion-toggle]").count()){
      await page.locator(".gallery-tabs").scrollIntoViewIfNeeded();
      await page.evaluate(()=>{
        const tabs=document.querySelectorAll("[data-tab]");
        for(let i=0;i<12;i++)tabs[i%2].click();
      });
      await page.locator('[data-capture="ru"]').waitFor({state:"visible"});
      await page.locator('[data-tab="ru"]').focus();
      await page.keyboard.press("Home");
      await page.locator('[data-capture="en"]').waitFor({state:"visible"});
      await page.evaluate(()=>{const b=document.querySelectorAll('[data-capture="en"] [data-hotspot]');for(let i=0;i<18;i++)b[i%5].click();});
      await page.waitForFunction(()=>{const p=document.querySelector('[data-capture="en"]');return p.querySelectorAll("details[open]").length===1&&p.querySelector('[data-point="2"]').open&&p.querySelector('[data-hotspot="2"]').getAttribute("aria-pressed")==="true";});
      const toggle=page.locator("[data-motion-toggle]");
      await toggle.click();
      assert.equal(await toggle.getAttribute("aria-pressed"),"true");
      assert.equal(await page.locator("html").getAttribute("data-motion"),"reduce");
      await page.reload({waitUntil:"load"});
      assert.equal(await toggle.getAttribute("aria-pressed"),"true");
      await toggle.click();
      assert.equal(await page.locator("html").getAttribute("data-motion"),"full");
      await page.emulateMedia({reducedMotion:"reduce"});
      await page.waitForFunction(()=>document.querySelector("[data-motion-toggle]").disabled&&document.documentElement.dataset.motion==="reduce");
      await page.emulateMedia({reducedMotion:"no-preference"});
      await page.waitForFunction(()=>document.documentElement.dataset.motion==="full");
      motion={rapidGallery:12,rapidHotspots:18,keyboard:true,persisted:true,systemPreference:true};
    }
    phase="report";
    const lab=await page.evaluate(()=>{
      const m=window.__lab;
      let max=0,total=0,first=-1,last=-1;
      for(const s of m.shifts){if(first<0||s.time-last>1000||s.time-first>5000){first=s.time;total=0;}last=s.time;total+=s.value;max=Math.max(max,total);}
      return {lcpMs:m.lcp,cls:(PerformanceObserver.supportedEntryTypes||[]).includes("layout-shift")?max:null,longTasks:m.longTasks,resources:performance.getEntriesByType("resource").map(r=>({name:new URL(r.name).pathname,transferSize:r.transferSize,decodedBodySize:r.decodedBodySize}))};
    });
    const row={lang,theme,width,...state,skipFocus:focus,hovered,errors,warnings,studio,world,motion,initialLab,lab};rows.push(row);
    if(state.scrollWidth>state.viewport+1||state.offscreen.length||hovered.some(v=>v.scrollWidth>v.viewport+1)||!state.image||state.regions!==10||state.lang!==lang||errors.length||(!baseline&&!focus))failures.push(row);
   }catch(e){failures.push({lang,theme,width,phase,error:String(e),stack:e.stack,errors,warnings});}
   finally{await page.close();}
 }
 let noWebGL=null,noJS=null;
 if(!baseline){
   const page=await browser.newPage({viewport:{width:390,height:844},reducedMotion:"reduce"});
   try{
     await page.addInitScript(()=>{const original=HTMLCanvasElement.prototype.getContext;HTMLCanvasElement.prototype.getContext=function(kind,...args){if(kind==="webgl"||kind==="webgl2")return null;return original.call(this,kind,...args);};});
     await page.goto(url+"/ru/",{waitUntil:"load"});
     await page.locator("#world").scrollIntoViewIfNeeded();
     await page.waitForTimeout(350);
     assert.equal(await page.locator("#world-fallback").isVisible(),true);
     assert.equal(await page.locator("#world-controls").isVisible(),false);
     assert.equal(await page.locator("#island").isVisible(),false);
     assert.equal(await page.locator('[data-capture="ru"] .capture-hotspot').first().isVisible(),true);
     noWebGL=true;
   }catch(e){noWebGL=false;failures.push({test:"no-webgl",error:String(e)});}
   finally{await page.close();}
 }
 if(!baseline){
   const page=await browser.newPage({viewport:{width:390,height:844},javaScriptEnabled:false});
   try{
     await page.goto(url+"/ru/",{waitUntil:"load"});
     assert.equal(await page.locator('[data-capture="en"]').isVisible(),true,"No-JS EN screenshot");
     assert.equal(await page.locator('[data-capture="ru"]').isVisible(),true,"No-JS RU screenshot");
     assert.equal(await page.locator("#world-fallback").isVisible(),true);
     assert.equal(await page.locator("[data-motion-toggle]").isVisible(),false);
     assert.equal(await page.locator('[data-capture="ru"] [data-preview]').getAttribute("href"),"../assets/menu-ru.png");
     noJS=true;
   }catch(e){noJS=false;failures.push({test:"no-js",error:String(e),stack:e.stack});}
   finally{await page.close();}
 }
 await fs.writeFile(path.join(out,"report.json"),JSON.stringify({engine,browser:browser.version(),baseline,rows,failures,noWebGL,noJS},null,2));
 console.log(JSON.stringify({engine,browser:browser.version(),baseline,cases:rows.length,failed:failures.length,noWebGL,noJS,world:rows.filter(r=>r.world).map(r=>({lang:r.lang,width:r.width,...r.world})),failures},null,2));
 if(!baseline)assert.equal(failures.length,0,"Responsive / keyboard baseline failed");
 }finally{await browser?.close();await new Promise(resolve=>server.close(resolve));}
})().catch(e=>{console.error(e);process.exitCode=1;});
