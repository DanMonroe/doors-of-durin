const assert=require('node:assert'),fs=require('fs'),vm=require('vm')
const html=fs.readFileSync('Durin-Light-Sound.html','utf8')
let elements={},nav=[0,1,2].map(()=>({classList:{toggle(){}}})),now=0
for(let [,key] of html.matchAll(/ id=["']?([a-zA-Z]+)/g))elements[key]={style:{setProperty(k,v){this[k]=v}},setAttribute(k,v){this[k]=v}}
let next
let ctx={performance:{now:()=>now},document:{addEventListener(){},getElementById:k=>elements[k],querySelectorAll:()=>nav},requestAnimationFrame:f=>next=f,atob,clearTimeout,setTimeout,window:{AudioContext:class{
createGain(){return {gain:{},connect(){}}}
createBuffer(n,len){return {getChannelData:()=>new Float32Array(len)}}
createBufferSource(){return {connect(){},start(){},stop(){},disconnect(){}}}
}}}
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],ctx)
nav.forEach(x=>x.click=x.onclick)
function step(n){for(let i=0;i<n;i++)next(now+=50)}
function check(k,n,state){elements[k].onclick();step(n);assert(elements.title.textContent.startsWith(state));console.log(k,state,elements.soundState.textContent)}
let e=elements;e.level.value=85;e.vol.value=28;e.scene.value='auto';e.impact.checked=true
step(2);let blue=e.strip.style.background;check('openBtn',40,'Opening');assert.equal(e.soundState.textContent,'Grinding');assert.notEqual(blue,e.strip.style.background);check('stop',5,'Stopped');assert.equal(e.soundState.textContent,'Ready');assert.equal(e.panel['data-frozen'],'true');check('closeBtn',65,'Closed');assert.equal(e.soundState.textContent,'Settling')
check('openBtn',40,'Opening');check('closeBtn',30,'Closing in');assert.equal(e.soundState.textContent,'Ready');check('stop',60,'Stopped');check('reset',1,'Closed');check('mute',1,'Closed');check('openBtn',30,'Opening');assert.equal(e.soundState.textContent,'Muted');check('mute',1,'Opening');assert.equal(e.soundState.textContent,'Grinding');check('fault',1,'Fault');assert.equal(e.soundState.textContent,'Ready');check('reset',2,'Closed');e.scene.value='#ff592e';step(1);console.log(e.strip.style.background);check('lamp',1,'Closed');assert.equal(e.strip.style.background,'#344052');check('play',1,'Closed');check('stop',1,'Stopped')
