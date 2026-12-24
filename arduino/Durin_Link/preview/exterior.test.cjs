const {chromium}=require(process.env.PLAYWRIGHT_PATH || 'playwright');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
const path=require('node:path');
(async()=>{
  const browser=await chromium.launch({channel:'chrome'});
  try{
    const p=await browser.newPage({viewport:{width:960,height:850}});
    const errors=[];
    p.on('pageerror',e=>errors.push(e.message));
    p.setDefaultTimeout(4000);
    await p.goto(pathToFileURL(path.join(__dirname,'Durin-Preview.html')).href);
    const click=id=>p.click('#'+id);
    await p.click('#exterior summary');
    await click('gatePlay');
    await p.waitForFunction(()=>reveal>.02);
    await click('gatePlay');
    for(const [pct,word] of [[22,'Speak'],[40,'Friend'],[52,'And'],[70,'Enter'],[100,'Revealed']]){
      await p.fill('#gateTime',String(pct));
      assert.equal(await p.innerText('#gateCue'),word);
    }
    assert(await p.evaluate(()=>state===idle && !step && !rightStep));
    if(process.env.GATE_SHOT) await p.locator('#gateLayout').screenshot({path:process.env.GATE_SHOT});
    await click('open');
    await p.waitForFunction(()=>step>3);
    assert(await p.isDisabled('#gatePlay'));
    assert(await p.evaluate(()=>Number(el('gateLeft').style.opacity)<1));
    await click('stop');
    assert(await p.evaluate(()=>!reveal && !gateFrame));
    await click('reset');
    await click('gatePlay');
    await click('sleep');
    await click('sleep');
    assert(await p.evaluate(()=>!reveal && !gateFrame));
    await p.setViewportSize({width:375,height:780});
    assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    assert.deepEqual(errors,[]);
    console.log('PASS exterior cues, motion isolation, opening fade, STOP, Sleep and narrow layout');
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
