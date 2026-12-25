const {chromium}=require(process.env.PLAYWRIGHT_PATH || 'playwright');
const assert=require('node:assert/strict');
const {pathToFileURL}=require('node:url');
(async()=>{
  const browser=await chromium.launch({channel:'chrome'});
  try{
    const p=await browser.newPage();
    const errors=[];
    p.on('pageerror',e=>errors.push(e.message));
    p.on('request',r=>{if(/^https?:/.test(r.url())) errors.push(r.url())});
    p.setDefaultTimeout(4500);
    await p.goto(pathToFileURL(__dirname+'/electronics.html').href);
    await p.click('a[href="field-guide.html#power"]');
    await p.waitForSelector('#A-name');
    const results=()=>p.innerText('#results');
    const fill=async(id,data)=>{
      for(const [field,value] of Object.entries(data)){
        const selector='#'+id+'-'+field;
        if(field==='rail') await p.selectOption(selector,value);
        else await p.fill(selector,String(value));
      }
    };
    assert.match(await results(),/unknown/);
    assert.equal(await p.locator('#identify svg').count(),6);
    for(const id of ['E0','EL','ER','U1','U2','U3','A1'])
      assert.equal(await p.locator('#tags b').filter({hasText:new RegExp('^'+id+' ')}).count(),2);
    await fill('A',{name:'Test only',volts:5,limit:2});
    await fill('L1',{rail:'A',name:'Fixture',qty:2,volts:5,run:250});
    assert.match(await results(),/Incomplete/);
    await fill('L1',{peak:750});
    assert.match(await results(),/Run 0.5 A \/ 2.5 W · Peak 1.5 A \/ 7.5 W · Difference 0.5 A/);
    await fill('L2',{name:'Unassigned'});
    assert.doesNotMatch(await results(),/Difference/);
    await fill('L2',{rail:'A',qty:1,volts:12,run:200,peak:600});
    assert.match(await results(),/voltage mismatch/);
    await fill('L2',{volts:5});
    assert.match(await results(),/OVER LIMIT by 0.1 A/);
    await fill('L3',{name:'Unknown'});
    assert.match(await results(),/OVER LIMIT/);
    await fill('L3',{name:''});
    await fill('L2',{peak:500});
    assert.match(await results(),/AT LIMIT/);
    await fill('B',{name:'Second fixture',volts:12,limit:1});
    await fill('L2',{rail:'B',volts:12});
    assert.match(await results(),/B · Run 0.2 A \/ 2.4 W/);
    await fill('L2',{qty:1.5});
    assert.match(await results(),/B · Incomplete/);
    await fill('L2',{qty:1,peak:100});
    assert.match(await results(),/B · Incomplete/);
    await fill('L2',{peak:500});
    await p.reload();
    assert.equal(await p.inputValue('#L2-rail'),'B');
    const [backup]=await Promise.all([p.waitForEvent('download'),p.click('#export')]);
    p.on('dialog',d=>d.accept());
    await fill('A',{volts:12});
    await p.setInputFiles('#file',{name:'invalid.json',mimeType:'application/json',buffer:Buffer.from('{}')});
    await p.waitForSelector('#status:text("Invalid plan")');
    assert.equal(await p.inputValue('#A-volts'),'12');
    await p.setInputFiles('#file',await backup.path());
    await p.waitForFunction(()=>document.querySelector('#A-volts').value==='5');
    await p.click('#filters button:text("Audio")');
    assert.equal(await p.locator('#diagnose tbody:visible').count(),1);
    await fill('C',{name:'Test only',volts:12,limit:1});
    await fill('L3',{rail:'C',volts:5});
    await fill('L4',{name:'Unknown'});
    await p.emulateMedia({media:'print'});
    assert.equal(await p.locator('#diagnose tbody:visible').count(),5);
    const margins=await p.evaluate(()=>[...document.querySelectorAll('article')].map(a=>
      a.getBoundingClientRect().bottom-a.querySelector('footer').getBoundingClientRect().bottom));
    assert(margins.every(n=>n>20),JSON.stringify(margins));
    const pdf=await p.pdf({preferCSSPageSize:true,printBackground:true});
    assert.equal(pdf.toString('latin1').match(/\/Type \/Page\b/g).length,6);
    await p.emulateMedia({media:'screen'});
    await p.setViewportSize({width:375,height:800});
    assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    await p.addInitScript(()=>Object.defineProperty(window,'localStorage',{get(){throw Error('blocked')}}));
    await p.reload();
    await fill('A',{name:'Fixture'});
    assert.match(await p.innerText('#status'),/Storage unavailable/);
    assert.deepEqual(errors,[]);
    console.log('PASS field guide, cable pairs, load budgets, fault filters, backups, print, mobile and offline checks');
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
