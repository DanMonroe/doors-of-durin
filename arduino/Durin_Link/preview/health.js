// Local session only. No real sensor data or device commands.
const events=[];
const doors=['Left','Right'].map(side=>({side,cycles:0,phase:null,last:null}));
const incidents={
  tracking:{title:'Right tracking fault',help:'Right feedback did not follow the command. Review the simulated obstruction and encoder trace.'},
  loss:{title:'Both encoders disconnected',help:'The controller reports the first failure on the left. Both readings are absent in this exercise.'},
  restart:{title:'Restart · position unknown',help:'The controller lost its reference. Opening must remain inhibited until both references are established.'}
};
let incident=null, earlyLimit=false;
function inject(kind){
  incident=kind;
  select(fault);
}
el('loss').onclick=()=>inject('loss');
el('restart').onclick=()=>inject('restart');
el('limit').onclick=()=>{
  // Freeze the left path at its current sample. The right path retains its clock.
  earlyLimit=true;
  const held=step;
  paths[0]={duration:0,at:()=>held};
  doors[0].phase=null;
  record('Left open limit · left stopped early');
  paint();
};
function healthUpdate(){
  const blocked=testing || rehearsing() || offline || state===fault || state===stopped;
  el('loss').disabled=el('restart').disabled=blocked;
  el('limit').disabled=blocked || state!==opening || !step || step===60 || !paths[0].duration;
  const now=performance.now();
  doors.forEach((d,i)=>{
    const pos=i?rightStep:step;
    const valid=!offline && !testing && state!==fault && state!==stopped && !(state===missing && !i);
    if(valid) d.last=pos*(i?13:15)/10;
    if(!valid || state===missing) d.phase=null;
    else if(state===opening){
      if(pos===0 && paths[i].duration) d.phase='out';
      if(d.phase==='out' && pos===60 && now-started>=paths[i].duration*1000) d.phase='return';
    } else if(state===closing && d.phase==='out') d.phase=null;
    else if(state===idle){
      if(d.phase==='out' && pos===60) d.phase='return';
      if(d.phase==='return' && pos===0){d.cycles++;d.phase=null}
    }
    d.encoder=testing?(sensors&(1<<i)?'present':'missing'):
      incident==='loss'?'disconnected':'unverified';
    d.switches=testing?['closed','open'].map((label,j)=>{
      const bit=1<<(i*2+j);
      return label+' '+Number(!!(raw&bit))+'/'+Number(!!(stable&bit));
    }).join(' · '):'unverified';
    d.current=valid?d.last:null;
    el('door'+i).textContent=d.side+' · cycles '+d.cycles+'\n'+
      (valid?'Demo angle ': 'Unknown · last demo ')+(d.last===null?'—':d.last.toFixed(1)+'°')+
      '\nEncoder '+d.encoder+'\nSwitches '+d.switches;
  });
  const message=offline?'Link unavailable. Reconnect to inspect status. Motion will not resume.':
    incident?incidents[incident].help+' Reset demo clears this exercise only.':
    state===stopped?'STOP canceled travel. Reset demo to start over.':
    testing?'Input test active. Exit the test to enable travel.':
    rehearsing()?'Finish or discard the sample review to enable travel.':
    state===missing?'Restore the missing angle before continuing.':
    earlyLimit?'Left stopped early. The right door can finish independently. Reset demo to clear the simulated limit.':
    state===idle?'Demo idle. Idle alone does not prove either endpoint.':'Simulated travel in progress.';
  if(el('recovery').textContent!==message) el('recovery').textContent=message;
}
el('download').onclick=()=>{
  const report={simulation:true,created:new Date().toISOString(),calibration:'unverified',
    readiness,status:previous,incident,earlyLimit,cycles,doors,events,guidance:el('recovery').textContent};
  const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));
  const a=document.createElement('a');
  a.href=url;
  a.download='durin-demo-report.json';
  a.click();
  setTimeout(()=>URL.revokeObjectURL(url),1000);
};
