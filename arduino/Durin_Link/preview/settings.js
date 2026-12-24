// Desktop-only settings. Positions are indices into synthetic firmware frames.
const defaults=()=>({opening:100,closing:100,rise:0.6,fall:0.6});
let profiles=[defaults(),defaults()],side=0,paths=[],started=0;
const fields=[
  ['opening','Opening speed',25,200,5,'%'],
  ['closing','Closing speed',25,200,5,'%'],
  ['rise','Ease in',0,3,0.1,' s'],
  ['fall','Ease out',0,3,0.1,' s']
];

// Integrate smoothstep velocity, as in bench/console/panel.html.
// Short runs scale both ramps down so their combined distance fits.
function profile(from,to,c){
  const distance=Math.abs(to-from);
  if(!distance) return {duration:0,at:()=>to};
  const speed=(to>from?c.opening:c.closing)/10;
  const scale=Math.min(1,Math.sqrt(2*distance/(speed*(c.rise+c.fall))));
  const a=c.rise*scale,b=c.fall*scale,peak=speed*scale;
  const duration=distance/peak+(a+b)/2;
  const ramp=x=>x*x*x*(1-x/2);
  return {duration,at(t){
    if(t>=duration) return to;
    const remaining=duration-t;
    const d=t<a?peak*a*ramp(t/a):
      remaining<b?distance-peak*b*ramp(remaining/b):peak*(t-a/2);
    return Math.round(from+Math.sign(to-from)*d);
  }};
}
function move(next){
  const target=next===opening?60:0;
  paths=[step,rightStep].map((from,i)=>profile(from,target,profiles[i]));
  audioArmed=!muted && Number(el("volume").value)>0;
  started=performance.now();
  select(next);
}
function tick(){
  if(offline || (state!==opening && state!==closing)) return;
  const t=(performance.now()-started)/1000;
  [step,rightStep]=paths.map(path=>path.at(t));
  if(paths.every(path=>t>=path.duration)) state=idle;
  paint();
}

for(const [key,title,min,max,inc] of fields){
  const label=document.createElement('label');
  label.innerHTML=title+' <output id="'+key+'Out"></output><input aria-label="'+title+
    '" type="range" id="'+key+'" min="'+min+'" max="'+max+'" step="'+inc+'">';
  el('sliders').append(label);
  el(key).oninput=()=>{
    profiles[side][key]=el(key).valueAsNumber;
    showProfile();
  };
}
function showProfile(){
  const c=profiles[side];
  for(const [key,title,min,max,inc,unit] of fields){
    el(key).value=c[key];
    el(key+'Out').value=c[key].toFixed(inc<1?1:0)+unit;
  }
  el('leftSide').setAttribute('aria-pressed',side===0);
  el('rightSide').setAttribute('aria-pressed',side===1);
  const times=profiles.map(p=>[profile(0,60,p),profile(60,0,p)].map(x=>x.duration.toFixed(1)));
  el('times').textContent='Full travel (open / close)   ·   Left '+times[0].join(' / ')+
    ' s   ·   Right '+times[1].join(' / ')+' s';
}
el('leftSide').onclick=()=>{side=0;showProfile()};
el('rightSide').onclick=()=>{side=1;showProfile()};
el('defaults').onclick=()=>{profiles=[defaults(),defaults()];showProfile()};
showProfile();

const scenes={Moonlight:'#b6deff',Reveal:'#ffda8f',Violet:'#c491ff',Return:'#61c3ef',
  Pause:'#ffa94f',Warning:'#ff6258',Fire:'#f78236',Green:'#64df9a'};
for(const name of Object.keys(scenes)) el('scene').add(new Option(name,name));
let muted=false,audioArmed=false;
function effects(){
  const moving=state===opening || state===closing;
  const level=Number(el('volume').value);
  // Restoring the level never restarts a silenced movement.
  if(!moving || offline || muted || !level) audioArmed=false;
  const active=audioArmed;
  el('level').value=level+'%';
  el('mute').textContent=muted?'Unmute':'Mute';
  el('meter').value=active?level:0;
  el('sound').textContent=muted?'Muted':active?'Grinding · '+level+'%':'Silent';
  const scene=offline?'Off':state===fault?'Warning':state===stopped?'Pause':el('scene').value;
  el('strip').style.background=scenes[scene]||'transparent';
  el('strip').title=scene;
  el('brightnessOut').value=el('brightness').value+'%';
  el('strip').style.opacity=Number(el('brightness').value)/100;
  el('sceneName').textContent=scene;
}
el('mute').onclick=()=>{muted=!muted;effects();updateReadiness()};
for(const id of ['volume','brightness','scene']) el(id).oninput=effects;
