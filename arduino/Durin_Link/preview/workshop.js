// Observer and local exercises only. No device, microphone or storage APIs.
let previous='Idle', cycles=0, opened=false, fullStart=false, stage=-1, voice='off';
const checks=['Closed reference','Encoder direction','Open limit','Travel profile'];
const samples=[
  ['Closed input changes alone. Encoder sample A = 120 counts.',
   '120 → 135 → 150 counts. Check for an increasing sequence.',
   'Closed input returns to baseline before the open input changes.',
   'Left opening and closing ramps are independent of the right door.'],
  ['Closed input changes alone. Encoder sample X = 850 counts.',
   '850 → 825 → 800 counts. Check for a decreasing sequence.',
   'Closed input returns to baseline before the open input changes.',
   'Right opening and closing ramps are independent of the left door.']
];
const checkName=i=>(i<4?'Left':'Right')+' · '+checks[i%4];
const rehearsing=()=>stage>=0 && stage<8;
const reply=el('reply').querySelector('input');
function record(text){
  events.unshift({time:new Date().toISOString(),text});
  if(events.length>20) events.pop();
  const item=document.createElement('li');
  item.textContent=new Date().toLocaleTimeString()+' · '+text;
  const log=el('history');
  log.prepend(item);
  if(log.children.length>20) log.lastChild.remove();
}
function voiceState(next,message){
  voice=next;
  reply.value='';
  el('result').textContent=message;
}
function discard(message){
  stage=-1;
  el('guide').textContent=message;
}
function resetWorkshop(){
  discard('Review discarded. Begin with the left door.');
  voiceState('off','Listening off');
  doors.forEach(d=>d.phase=null);
  opened=false;
  record('Demo reset');
}
el('advance').onclick=()=>{
  if(stage===8) stage=-1;
  stage++;
  if(stage===8) record('Sample review complete · hardware unverified');
  paint();
};
el('reject').onclick=()=>{
  const reason=checkName(stage)+' mismatch · review discarded';
  record(reason);
  discard(reason);
  paint();
};
el('cancel').onclick=()=>{discard('Review discarded');paint()};
el('promptStart').onclick=()=>{voiceState('prompt','Prompt active · input blocked');paint()};
el('promptEnd').onclick=()=>{
  voiceState('listen','Waiting for one typed reply');
  paint();
  reply.focus();
};
el('quiet').onclick=()=>{voiceState('off','Listening off');paint()};
el('reply').onsubmit=e=>{
  e.preventDefault();
  if(voice!=='listen') return;
  const match=['friend','mellon'].includes(reply.value.trim().toLowerCase());
  voiceState('off',match?'Recognized · no action taken':'No match · listening off');
  paint();
};
function workshop(){
  const name=offline?(expired?'Link lost':'Disconnected'):testing?'Input test':
    ['','Idle','Opening','Closing','Left angle unavailable','','STOP',incidents[incident]?.title][state];
  const ready=name==='Idle';
  if(previous!==name){
    if(name==='Opening') fullStart=previous==='Idle' && !step && !rightStep;
    if(ready && previous==='Opening') opened=fullStart && step===60 && rightStep===60;
    if(ready && previous==='Closing'){
      if(opened && !step && !rightStep) cycles++;
      opened=false;
    }
    if(!ready && name!=='Closing') opened=false;
    record(name);
    previous=name;
  }
  if(!ready && stage>=0) discard('Interrupted · start a new review');
  if((!ready || rehearsing() || step || rightStep) && voice!=='off')
    voiceState('off','Interrupted · listening off');
  el('health').textContent=name+'  ·  '+cycles+' complete demo cycle'+(cycles===1?'':'s');
  const bits=n=>[0,1,2,3].map(i=>(n>>i)&1).join(' ');
  el('readings').textContent=testing?
    'Left closed / open, right closed / open · raw '+bits(raw)+' · settled '+bits(stable)+
    ' · Encoders L '+(sensors&1?'present':'missing')+' / R '+(sensors&2?'present':'missing'):
    'Switches and encoders unavailable outside the isolated Diagnostics test.';
  el('progress').value=Math.max(stage,0);
  if(rehearsing()) el('guide').textContent=(stage+1)+'/8 · '+checkName(stage)+' — '+
    samples[Math.floor(stage/4)][stage%4];
  if(rehearsing() && stage%4===3){
    const profile=profiles[Math.floor(stage/4)];
    el('guide').textContent+=' Demo speeds '+profile.opening+'% open / '+profile.closing+
      '% close. Ease in '+profile.rise+' s / out '+profile.fall+' s.';
  }
  if(stage===8) el('guide').textContent='Sample review complete. Physical calibration remains unverified.';
  el('review').textContent=Array.from({length:Math.max(stage,0)},(_,i)=>'✓ '+checkName(i)).join('\n');
  el('advance').textContent=rehearsing()?'Accept sample':stage===8?'Review again':'Begin rehearsal';
  el('advance').disabled=!ready || voice!=='off';
  el('reject').disabled=!rehearsing();
  el('cancel').disabled=stage<0;
  const blocked=offline?'Reconnect the demo first.':
    testing?'Exit the isolated input test in Diagnostics first.':
    rehearsing()?'Finish or discard the calibration review first.':
    state===missing?'Restore the missing left angle first.':
    state===fault || state===stopped?'Click Reset demo to clear the stop or fault.':
    !ready?'Wait for motion to finish or click Reset demo.':
    step || rightStep?'Close both demo doors or click Reset demo.':'';
  const hint=blocked?'Reply locked. '+blocked:
    voice==='prompt'?'Step 2 of 3 · Click Prompt finished to unlock the reply box.':
    voice==='listen'?'Step 3 of 3 · Type Friend or Mellon and press Enter or click Check reply.':
    'Step 1 of 3 · Click Simulate prompt to begin. The reply box unlocks after step 2.';
  if(el('voiceHelp').textContent!==hint) el('voiceHelp').textContent=hint;
  reply.placeholder=voice==='listen'?'Type Friend or Mellon':'Reply locked';
  el('promptStart').disabled=!!blocked || voice!=='off';
  el('promptStart').toggleAttribute('data-next',!el('promptStart').disabled);
  el('promptEnd').toggleAttribute('data-next',voice==='prompt');
  reply.toggleAttribute('data-next',voice==='listen');
  el('promptEnd').disabled=voice!=='prompt';
  el('quiet').disabled=voice==='off';
  reply.disabled=el('recognize').disabled=voice!=='listen';
}
