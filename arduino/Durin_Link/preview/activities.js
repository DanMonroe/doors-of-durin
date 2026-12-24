// A single foreground story at a time. All times use the visible preview clock.
const mode=get('cityMode');
const quiet=()=>['Quiet Office','Night'].includes(mode.value);
const acts=[
  {id:'lift',name:'Ore delivery',duration:9,machine:true},
  {id:'forge',name:'Blacksmith',duration:5,machine:true},
  {id:'tavern',name:'Tavern guests',duration:6},
  {id:'homes',name:'Upper windows',duration:5},
  {id:'bridge',name:'Lantern patrol',duration:5}
];
let active=null,elapsed=0,cursor=0;
const allowed=a=>a.enabled.checked && !(quiet() && a.machine);
const lamps=[...get('cityLamps').children];
const panes=[...get('cityWindows').querySelectorAll('[data-house]')];
const fires=[...get('cityFires').children];
function defer(a){
  const factor={'Quiet Office':4,Night:3,Festival:.35}[mode.value]||1;
  a.due=clock+(5+Math.random()*12)*Number(a.rate.value)*factor;
}
function resetActivities(){
  active=null;
  elapsed=cursor=0;
  for(const a of acts) defer(a);
  get('smith').setAttribute('visibility','hidden');
  get('cityCage').setAttribute('transform','translate(482 174)');
  for(const g of [...lamps,...panes,...fires]) g.style.opacity=1;
}
function controls(){
  const once=get('oreOnce');
  once.disabled=!on || paused || quiet();
  once.textContent=quiet()?'Lift off in '+mode.value:
    active?.id==='lift'?'Replay ore delivery':'Play ore delivery once';
  for(const a of acts){
    a.enabled.disabled=!on || (quiet() && a.machine);
    a.demo.disabled=!on || paused || !allowed(a);
    a.rate.disabled=!allowed(a) || mode.value==='Showcase';
  }
  const text=!on?'Start preview to run activities.':paused?'Activities paused':
    active?active.name+' · '+active.phase:
    acts.some(allowed)?mode.value+' · between activities':'No activities enabled';
  if(get('story').textContent!==text) get('story').textContent=text;
}
// A one-time request never changes the recurring activity selection.
get('oreOnce').onclick=()=>begin(acts[0],true);
function begin(a,once=false){
  if(!on || paused || (once?quiet():!allowed(a))) return;
  active=a;
  elapsed=0;
  a.phase='Starting';
  render();
  play(0);
}
for(const a of acts){
  const row=document.createElement('div');
  row.className='act';
  row.innerHTML='<label><input type="checkbox" id="'+a.id+'Cue"> '+a.name+'</label>'+
    '<select aria-label="'+a.name+' frequency"><option value="2">Rare</option><option value="1" selected>Regular</option><option value=".4">Often</option></select>'+
    '<button id="'+a.id+'Demo" aria-label="Demo '+a.name+'">Demo</button>';
  get('activities').append(row);
  a.enabled=row.querySelector('input');
  a.enabled.checked=a.id!=='lift';
  a.rate=row.querySelector('select');
  a.demo=row.querySelector('button');
  a.demo.onclick=()=>begin(a);
  a.rate.onchange=()=>defer(a);
  a.enabled.onchange=()=>{
    if(!a.enabled.checked && active===a) resetActivities();
    defer(a);
    if(a.id==='lift' && a.enabled.checked) begin(a);
    render();
  };
}
mode.onchange=()=>{
  if(mode.value==='Night'){scene.value='Night';choose()}
  if(quiet()){get('mirrorCue').checked=false;align=0}
  resetActivities();
  render();
};
function play(dt){
  if(!active){
    let next;
    if(mode.value==='Showcase'){
      for(let n=0;n<acts.length;n++){
        const a=acts[cursor++%acts.length];
        if(allowed(a)){next=a;break}
      }
    }else next=acts.filter(allowed).sort((a,b)=>a.due-b.due).find(a=>clock>=a.due);
    if(next){begin(next);return}
  }
  elapsed+=dt;
  const id=active?.id;
  const lift=id==='lift';
  const hammer=id==='forge' || (acts[1].enabled.checked && lift && elapsed>=3 && elapsed<6);
  const guests=id==='tavern' || (acts[2].enabled.checked && lift && elapsed>=6);
  const soft=quiet();
  get('smith').setAttribute('visibility',hammer?'visible':'hidden');
  if(hammer) get('hammer').setAttribute('transform','rotate('+(10+28*Math.sin(elapsed*9))+' 530 195)');
  if(lift){
    const travel=Math.min(1,elapsed/3,(9-elapsed)/3);
    const y=174-126*(1-Math.cos(Math.PI*travel))/2;
    get('cityCage').setAttribute('transform','translate(482 '+y+')');
  }
  fires.forEach((g,i)=>g.style.opacity=hammer && i===2?1:
    soft?.48:.57+.12*Math.sin(clock*7+i)+.06*Math.sin(clock*13+i*4));
  panes.forEach((g,i)=>{
    const lit=guests && g.dataset.house==='tavern' ||
      id==='homes' && g.dataset.house==='homes' && g.dataset.row==='0';
    g.style.opacity=lit?1:(soft?.34:.58)+.12*Math.sin(clock*.4+i*17);
  });
  lamps.forEach((g,i)=>g.style.opacity=id==='bridge'?
    .24+.76*Math.exp(-Math.pow(i-elapsed*2+1,2)):(soft?.42:.82));
  if(active){
    const phase=lift?(elapsed<3?'Cage rising':elapsed<6?(hammer?'Hammer at work':'Unloading'):(guests?'Cage returning · windows light up':'Cage returning')):
      {forge:'Hammer at work',homes:'Households waking',tavern:'Guests arriving',bridge:'Crossing the viaduct'}[id];
    if(active.phase!==phase){active.phase=phase;controls()}
    if(elapsed>=active.duration){
      defer(active);
      active=null;
      get('smith').setAttribute('visibility','hidden');
      render();
    }
  }
}
