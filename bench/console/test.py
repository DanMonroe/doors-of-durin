from playwright.sync_api import sync_playwright
from pathlib import Path
with sync_playwright() as p:
 b=p.chromium.launch()
 a=b.new_page()
 errors=[]
 a.on('pageerror',lambda e:errors.append(str(e)))
 a.goto(Path('Durin-R4-Console.html').resolve().as_uri())
 a.wait_for_timeout(400)
 a.click('#openBtn')
 a.wait_for_timeout(900)
 a.click('#stop')
 assert a.evaluate("source===null && state==='Stopped'")
 a.click('#closeBtn')
 a.wait_for_function("state==='Closed'")
 for name in ['Lights','Sound','Diagnostics','Setup']:
  a.get_by_role("button",name=name,exact=True).first.click()
  if name=='Sound':
   a.click('#play')
   assert a.evaluate("source.loop")
   a.click('#mute')
   assert a.evaluate("!source")
 a.click('#link')
 a.wait_for_timeout(650)
 assert a.text_content('#title')=='Link lost'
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
