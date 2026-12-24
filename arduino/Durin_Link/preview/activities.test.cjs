// Run the preview scheduler against a synthetic clock, without browser timers.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const path=require('node:path');
const nodes=new Map();
function get(id){
  if(!nodes.has(id)) nodes.set(id,{
    value:id==='cityMode'?'Living City':'1',
    querySelectorAll(){return this.children},
    children:Array.from({length:24},()=>({style:{},dataset:{}})),
    setAttribute(k,v){this[k]=v},append(){}
  });
  return nodes.get(id);
}
const math=Object.create(Math);
math.random=()=>.5;
const ctx=vm.createContext({get,Math:math,on:true,paused:false,clock:0,
  document:{createElement(){return {querySelector:()=>({value:'1'})}}},
  render(){},scene:{},choose(){}});
const run=s=>vm.runInContext(s,ctx);
run(fs.readFileSync(path.join(__dirname,'activities.js'),'utf8'));
run('resetActivities(); clock=10; play(0)');
assert.equal(run('active'),null);
run('clock=12;play(0)');
assert.equal(run('active.id'),'forge');
run("mode.value='Festival';mode.onchange();acts[1].rate.value='2';defer(acts[1])");
assert(run('acts[1].due>acts[2].due && acts[1].due-clock<11'));
run("mode.value='Showcase';mode.onchange();acts[0].enabled.checked=true;play(0)");
for(const id of ['lift','forge','tavern','homes','bridge','lift']){
  assert.equal(run('active.id'),id);
  run('play(active.duration);play(0)');
}
run("mode.value='Quiet Office';mode.onchange();clock+=100;play(0)");
assert.equal(run('active.machine'),undefined);
run('acts.forEach(a=>a.enabled.checked=false); resetActivities(); clock+=100;play(0)');
assert.equal(run('active'),null);
console.log('PASS activity timing, frequency, Showcase order, quiet exclusions and all disabled');
