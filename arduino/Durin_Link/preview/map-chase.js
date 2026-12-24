// The chase reads markers only. Keep ranges compact, even for sparse numbering.
const panel=document.getElementById('ledMap');
const review=byId('Review'),source=byId('Source'),ring=byId('Highlight');
let run=[],cursor=0,offset=0,timer=null,blocked=false;
function pauseChase(){
  clearInterval(timer);
  timer=null;
  byId('Play').textContent='Play once';
}
function displayChase(){
  const entry=run[cursor];
  const enabled=entry && review.open && panel.open && !blocked && !document.hidden;
  ring.setAttribute('visibility',enabled?'visible':'hidden');
  byId('Play').disabled=!enabled;
  byId('Back').disabled=!enabled || (!cursor && !offset);
  byId('Next').disabled=!enabled || (cursor===run.length-1 && offset===entry.length-1);
  if(!enabled){
    pauseChase();
    byId('Current').textContent=blocked?'Return to idle to review the map.':
      markers.length?'No matching markers. Check the zone and controller.':'Add a marker to begin.';
    return;
  }
  const {m,index,length}=entry;
  ring.setAttribute('cx',m.x);
  ring.setAttribute('cy',m.y);
  const pixel=m.first+Math.sign(m.last-m.first)*offset;
  const address=source.value?'LED '+pixel+' · '+(offset+1)+' of '+length:'Marker '+(index+1);
  byId('Current').textContent=address+' · '+description(m,index);
}
function loadRun(){
  pauseChase();
  cursor=offset=0;
  run=[];
  markers.forEach((m,index)=>{
    if(!visible(m)) return;
    if(source.value && (m.first===null || m.device.trim().toLowerCase()!==source.value)) return;
    run.push({m,index,length:source.value?Math.abs(m.last-m.first)+1:1});
  });
  byId('Gaps').textContent=source.value?'All zones · '+controllers.get(source.value).gapText:
    'Includes unassigned markers. Choose a controller to step through LEDs.';
  displayChase();
}
function describeGaps(spans){
  if(!spans.length) return 'No addresses recorded.';
  const gaps=[];
  spans.sort((a,b)=>a[0]-b[0]);
  for(let i=1;i<spans.length;i++){
    const low=spans[i-1][1]+1,high=spans[i][0]-1;
    if(low<=high) gaps.push(low===high?String(low):low+'–'+high);
  }
  return gaps.length?'Unmapped between runs · '+gaps.join(', '):'No internal gaps. Strip endpoints unknown.';
}
const controllers=new Map();
function refreshSources(){
  const selectedSource=source.value;
  source.replaceChildren(new Option('All markers',''));
  const progress=byId('Progress');
  progress.replaceChildren();
  controllers.clear();
  let unnamed=0;
  for(const m of markers){
    const name=m.device.trim(),id=name.toLowerCase();
    if(!name){unnamed++;continue}
    if(!controllers.has(id)) controllers.set(id,{name,spans:[],pending:0,total:0});
    const group=controllers.get(id);
    if(m.first===null){group.pending++;continue}
    group.spans.push([Math.min(m.first,m.last),Math.max(m.first,m.last)]);
    group.total+=Math.abs(m.last-m.first)+1;
  }
  for(const [id,group] of controllers){
    const {name,spans,pending,total}=group;
    if(spans.length) source.add(new Option(name,id));
    group.gapText=describeGaps(spans);
    const row=document.createElement('p');
    const title=document.createElement('strong');
    title.textContent=name;
    row.append(title,' · '+total+' assigned LED'+(total===1?'':'s')+' · '+spans.length+' of '+
      (spans.length+pending)+' markers assigned · '+pending+' unassigned',document.createElement('br'),group.gapText);
    progress.append(row);
  }
  if(unnamed){
    const row=document.createElement('p');
    row.textContent='No controller selected · '+unnamed+' unassigned';
    progress.append(row);
  }
  if(controllers.get(selectedSource)?.spans.length) source.value=selectedSource;
  loadRun();
}
function advance(){
  if(offset+1<run[cursor].length) offset++;
  else if(cursor+1<run.length){cursor++;offset=0}
  else {pauseChase();return}
  displayChase();
  if(byId('Next').disabled) pauseChase();
}
byId('Next').onclick=()=>{pauseChase();advance()};
byId('Back').onclick=()=>{
  pauseChase();
  if(offset) offset--;
  else if(cursor) offset=run[--cursor].length-1;
  displayChase();
};
byId('Play').onclick=()=>{
  if(timer!==null){pauseChase();return}
  if(byId('Next').disabled){cursor=offset=0;displayChase()}
  if(byId('Next').disabled) return;
  byId('Play').textContent='Pause';
  timer=setInterval(advance,Number(byId('Rate').value));
};
source.onchange=loadRun;
byId('Rate').onchange=pauseChase;
review.ontoggle=displayChase;
panel.addEventListener('toggle',displayChase);
document.addEventListener('visibilitychange',displayChase);
panel.addEventListener('previewstate',e=>{
  if(blocked!==e.detail){blocked=e.detail;displayChase()}
});
