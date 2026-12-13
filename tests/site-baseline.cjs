/* Browser baseline for pass 4.1. Run with Node and Playwright installed. */
const {chromium}=require(process.env.PLAYWRIGHT_MODULE||"playwright");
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
 browser=await chromium.launch({headless:true,args:["--use-gl=angle","--use-angle=swiftshader","--enable-unsafe-swiftshader"]});
 const url="http://127.0.0.1:"+server.address().port;
 for(const lang of ["en","ru"])for(const theme of ["light","dark"])for(const width of [360,390,768,1024,1440]){
   const page=await browser.newPage({viewport:{width,height:900},colorScheme:theme,reducedMotion:"no-preference"});
   const errors=[];page.on("pageerror",e=>errors.push(String(e)));
   try{
    await page.goto(url+(lang==="ru"?"/ru/":"/"),{waitUntil:"load"});
    await page.locator(".hero .studio-front img").evaluate(img=>img.decode());
    const state=await page.evaluate(()=>{
      const vp=document.documentElement.clientWidth;
      const all=[...document.querySelectorAll("main,main>*,.site-nav,.hero .studio-front,.hero figcaption,.feature-card,.capture-visual")].filter(e=>e.getClientRects().length);
      return {viewport:vp,scrollWidth:document.documentElement.scrollWidth,
        offscreen:all.map(e=>({name:e.id||e.className,left:e.getBoundingClientRect().left,right:e.getBoundingClientRect().right})).filter(e=>e.left< -1||e.right>vp+1),
        image:document.querySelector(".hero img").naturalWidth,regions:document.querySelectorAll("[data-region]").length,lang:document.documentElement.lang};
    });
    let focus=false;
    await page.keyboard.press("Tab");
    focus=await page.evaluate(()=>document.activeElement?.classList.contains("skip-link"));
    if(focus){await page.keyboard.press("Enter");focus=await page.evaluate(()=>document.activeElement?.id==="main-content");}
    await page.evaluate(()=>window.scrollTo({top:0,behavior:"instant"}));
    await page.locator(".hero").screenshot({path:path.join(out,lang+"-"+theme+"-"+width+"-hero.png"),animations:"disabled"});
    await page.screenshot({path:path.join(out,lang+"-"+theme+"-"+width+".png"),fullPage:true,animations:"disabled"});
    const hovered=[];
    if(width>=921){
      const rect=await page.locator(".hero-visual").boundingBox();
      if(rect)for(const [x,y] of [[.05,.05],[.95,.05],[.95,.95],[.05,.95]]){
        await page.mouse.move(rect.x+rect.width*x,rect.y+rect.height*y);
        await page.waitForTimeout(600);
        hovered.push(await page.evaluate(()=>({scrollWidth:document.documentElement.scrollWidth,viewport:document.documentElement.clientWidth})));
      }
    }
    let studio=null;
    if(!baseline && await page.locator(".capture-hotspot").count()){
      await page.locator(".gallery-tabs").scrollIntoViewIfNeeded();
      for(const capture of ["en","ru"]){
        await page.locator('[data-tab="'+capture+'"]').click();
        const panel=page.locator('[data-capture="'+capture+'"]');
        assert.equal(await panel.isVisible(),true);
        for(let point=0;point<5;point++){
          const button=panel.locator('[data-hotspot="'+point+'"]');
          await button.click();
          await page.waitForFunction(({capture,point})=>{const panel=document.querySelector('[data-capture="'+capture+'"]');return panel.querySelector('[data-hotspot="'+point+'"]').getAttribute("aria-pressed")==="true"&&panel.querySelector('[data-point="'+point+'"]').open&&panel.querySelector('[data-region="'+point+'"]').classList.contains("is-active");},{capture,point});
        }
      }
      const link=page.locator('[data-capture="ru"] [data-preview]');
      await link.click();
      const dialog=page.locator("#screen-dialog");
      assert.equal(await dialog.isVisible(),true);
      await dialog.locator("img").evaluate(img=>img.decode());
      await dialog.locator('[data-zoom="1"]').click();
      assert.equal(await dialog.locator(".preview-viewport").getAttribute("data-scale"),"1");
      assert.equal(await dialog.locator("img").evaluate(img=>Math.round(img.getBoundingClientRect().width)),await dialog.locator("img").evaluate(img=>img.naturalWidth));
      await dialog.locator('[data-zoom="2"]').click();
      assert.equal(await dialog.locator("img").evaluate(img=>Math.round(img.getBoundingClientRect().width)),await dialog.locator("img").evaluate(img=>img.naturalWidth*2));
      await dialog.locator('[data-zoom="fit"]').click();
      assert.equal(await dialog.locator(".preview-viewport").getAttribute("data-scale"),"fit");
      await page.keyboard.press("Escape");
      await page.waitForFunction(()=>!document.querySelector("#screen-dialog").open);
      assert.equal(await link.evaluate(el=>document.activeElement===el),true);
      studio={regions:10,zoomModes:3,focusReturned:true};
    }
    let world=null;
    if(!baseline && theme==="dark" && [390,1440].includes(width) && await page.locator('[data-orbit="top"]').count()){
      const canvas=page.locator("#island");
      await page.locator("#world").scrollIntoViewIfNeeded();
      await canvas.waitFor({state:"visible",timeout:15000});
      await page.waitForFunction(()=>Number(document.querySelector("#island").dataset.draws)>0);
      assert.equal(await canvas.getAttribute("data-shadow"),"mapped");
      const angles=[];
      for(const preset of ["reset","front","top"]){
        await page.locator('[data-orbit="'+preset+'"]').click();
        await page.waitForTimeout(1000);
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
      world={angles,contextRestored:lost?true:"extension unavailable"};
    }
    let motion=null;
    if(!baseline && theme==="dark" && [390,1440].includes(width) && await page.locator("[data-motion-toggle]").count()){
      await page.locator(".gallery-tabs").scrollIntoViewIfNeeded();
      await page.evaluate(()=>{
        const tabs=document.querySelectorAll("[data-tab]");
        for(let i=0;i<12;i++)tabs[i%2].click();
      });
      assert.equal(await page.locator('[data-capture="ru"]').isVisible(),true);
      await page.locator('[data-tab="ru"]').focus();
      await page.keyboard.press("Home");
      assert.equal(await page.locator('[data-capture="en"]').isVisible(),true);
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
      assert.equal(await toggle.isDisabled(),true);
      assert.equal(await page.locator("html").getAttribute("data-motion"),"reduce");
      await page.emulateMedia({reducedMotion:"no-preference"});
      await page.waitForFunction(()=>document.documentElement.dataset.motion==="full");
      motion={rapidGallery:12,rapidHotspots:18,keyboard:true,persisted:true,systemPreference:true};
    }
    const row={lang,theme,width,...state,skipFocus:focus,hovered,errors,studio,world,motion};rows.push(row);
    if(state.scrollWidth>state.viewport+1||state.offscreen.length||hovered.some(v=>v.scrollWidth>v.viewport+1)||!state.image||state.regions!==10||state.lang!==lang||errors.length||(!baseline&&!focus))failures.push(row);
   }catch(e){failures.push({lang,theme,width,error:String(e)});}
   finally{await page.close();}
 }
 let noWebGL=null;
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
 await fs.writeFile(path.join(out,"report.json"),JSON.stringify({browser:browser.version(),baseline,rows,failures,noWebGL},null,2));
 console.log(JSON.stringify({browser:browser.version(),baseline,cases:rows.length,failed:failures.length,failures},null,2));
 if(!baseline)assert.equal(failures.length,0,"Responsive / keyboard baseline failed");
 }finally{await browser?.close();await new Promise(resolve=>server.close(resolve));}
})().catch(e=>{console.error(e);process.exitCode=1;});
