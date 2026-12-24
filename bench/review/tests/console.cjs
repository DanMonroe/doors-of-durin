const assert=require('node:assert'),fs=require('fs'),vm=require('vm')
const html=fs.readFileSync('simulator/Durin-console.html','utf8')
let elements={},nav=[0,1,2].map(()=>({classList:{toggle(){}}})),now=0
for(let [,key] of html.matchAll(/ id=["']?([a-zA-Z]+)/g))elements[key]={style:{},setAttribute(k,v){this[k]=v}}
let next
let ctx={performance:{now:()=>now},document:{getElementById:k=>elements[k],querySelectorAll:()=>nav},requestAnimationFrame:f=>next=f}
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],ctx)
nav.forEach(x=>x.click=x.onclick)
function step(n){for(let i=0;i<n;i++)next(now+=50)}
function check(k,n,state){elements[k].onclick();step(n);assert(elements.title.textContent.startsWith(state));console.log(k,state)}
check('openBtn',10,'Opening');check('closeBtn',1,'Closing in');check('stop',65,'Stopped');assert(elements.openBtn.disabled)
check('closeBtn',40,'Closed');check('openBtn',120,'Open');check('closeBtn',120,'Closed');check('fault',1,'Fault');check('reset',1,'Closed')
check('link',9,'Closed');step(1);assert.equal(elements.picture.style.visibility,'hidden');check('link',1,'Closed');nav[1].click();step(1);assert(elements.info.innerHTML.includes('Active'))
elements.l.oninput({target:{value:'25'}});step(1);assert.equal(elements.la.textContent,'25%');assert.equal(elements.ra.textContent,'0%')
check('openBtn',12,'Opening');check('closeBtn',62,'Homing')
