from playwright.sync_api import sync_playwright
from pathlib import Path
with sync_playwright() as p:
 b=p.chromium.launch()
 a=b.new_page()
 errors=[]
 a.on('pageerror',lambda e:errors.append(str(e)))
 a.goto(Path('Durin-R4-Console.html').resolve().as_uri())
 a.wait_for_timeout(400)
 a.get_by_role("button",name="Speed",exact=True).click()
 assert a.text_content('#times')=='Open 6.6 s  ·  Close 6.6 s'
 assert a.evaluate("""()=>[profile(0,90,0,true),profile(2,0,1,false)].every((p,i)=>{
   const x=Array.from({length:101},(_,j)=>p.at(p.duration*j/100));
   return x.every((v,j)=>!j||(i?v<=x[j-1]:v>=x[j-1])) &&
     Math.abs(x[1]-x[0])<Math.abs(x[50]-x[49]) &&
     Math.abs(x[100]-x[99])<Math.abs(x[50]-x[49]) && p.at(p.duration)===(i?0:90)
 })""")
 a.locator('#rise').fill('0')
 a.locator('#fall').fill('0')
 a.locator('#opening').fill('50')
 a.locator('#closing').fill('125')
 assert a.text_content('#times')=='Open 11.3 s  ·  Close 4.5 s'
 a.click('#defaults')
 a.click('#openBtn')
 a.wait_for_function("document.getElementById('opening').disabled")
 a.wait_for_timeout(900)
 a.click('#stop')
 assert a.evaluate("source===null && state==='Stopped'")
 frozen=a.evaluate('pos.slice()')
 a.wait_for_timeout(200)
 assert frozen==a.evaluate('pos')
 a.click('#closeBtn')
 a.wait_for_function("state==='Closed'")
 a.get_by_role('button',name='Speed',exact=True).click()
 a.click('#defaults')
 assert a.evaluate("settings.every(c=>c.opening===100 && c.closing===100)")
 a.click('#targets button:text-is("Right")')
 a.locator('#openWait').fill('0.5')
 a.locator('#closing').fill('75')
 a.click('#targets button:text-is("Left")')
 a.locator('#closeWait').fill('1')
 a.locator('#opening').fill('60')
 a.click('#targets button:text-is("Both")')
 assert a.text_content('#openingValue')=='Mixed'
 a.locator('#fall').fill('1.5')
 assert a.evaluate("settings[0].opening===60 && settings[1].opening===100 && settings.every(c=>c.fall===1.5)")
 a.check('#sync')
 assert a.evaluate("""()=>[true,false].every(up=>{
   const pair=plan(up?[0,0]:[85,45],up);
   const t=pair[0].duration;
   return pair[1].duration===t && pair.every((p,i)=>{
     const target=up?max[i]:0;
     return p.at(t)===target && p.at(t-.1)!==target &&
      p.at(.25)===(up?0:[85,45][i]) === (up?i===1:i===0);
   })
 })""")
 a.locator('#openWait').fill('1')
 a.click('#openBtn')
 a.wait_for_timeout(150)
 assert a.evaluate("pos.every(x=>x===0) && !source")
 a.click('#stop')
 a.wait_for_timeout(1100)
 assert a.evaluate("state==='Stopped' && pos.every(x=>x===0) && !source")
 a.click('#reset')
 a.get_by_role('button',name='Speed',exact=True).click()
 a.click('#defaults')
 assert a.evaluate("!$('sync').checked && settings.every(c=>!c.openWait && !c.closeWait)")
 for name in ['Lights','Sound','Diagnostics','Setup']:
  a.get_by_role("button",name=name,exact=True).first.click()
  if name=='Sound':
   a.click('#play')
   assert a.evaluate("source.loop")
   a.click('#mute')
   assert a.evaluate("!source")
 a.get_by_role('button',name='Diagnostics',exact=True).click()
 a.click('#testInputs')
 a.wait_for_function("document.getElementById('openBtn').disabled")
 assert a.is_disabled('#closeBtn')
 assert a.evaluate("testing && !source && state==='Stopped'")
 a.locator('#hand0').fill('35')
 a.locator('#hand1').fill('55')
 for i in range(4):
  button=a.locator('#switches button').nth(i)
  button.click()
  assert 'disagree' in a.text_content('#agreement')
  button.click()
 assert a.evaluate("pos[0]===35 && pos[1]===55 && virtual.every(x=>x===null)")
 a.click('#link')
 assert a.is_disabled('#hand0')
 a.click('#link')
 a.click('#exitTest')
 a.wait_for_function("!testing && document.getElementById('openBtn').disabled")
 assert a.evaluate("state==='Stopped' && pos[0]===35 && pos[1]===55")
 assert not a.is_disabled('#closeBtn')
 a.click('#link')
 a.wait_for_timeout(650)
 assert a.text_content('#title')=='Link lost'
 assert a.evaluate("indicators.every(b=>b.lastChild.textContent==='Unknown')")
 a.click('#link')
 a.click('#fault')
 a.wait_for_timeout(150)
 assert a.text_content('#title')=='Fault'
 a.click('#reset')
 a.click('#openBtn')
 a.click('#closeBtn')
 assert a.evaluate("state==='Delay'")
 a.click('#stop')
 assert not errors,errors
 b.close()
