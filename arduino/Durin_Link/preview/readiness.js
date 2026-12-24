// Inspect local assets without issuing commands or changing the simulated state.
function startupChecks(){
  const failed=[];
  const valid=key=>{
    const pieces=frames[key];
    return Array.isArray(pieces) && pieces.length>0 &&
      pieces.every(i=>Number.isInteger(i) && typeof parts[i]==='string') &&
      parts[pieces[0]].startsWith('<svg ') && parts[pieces.at(-1)]==='/svg>';
  };
  const tabs=[0,1,2,3];
  for(const status of [lost,idle,opening,closing,missing,stopped,fault]){
    for(let pos=0;pos<=60;pos++){
      if(!tabs.every(t=>valid(pos+'/'+status+'/'+t))){
        failed.push('Door display frames');
        break;
      }
    }
  }
  for(let mask=0;mask<256;mask++){
    if(!tabs.every(s=>valid('test/'+mask+'/'+s))){
      failed.push('Diagnostic frames');
      break;
    }
  }
  if(![0,1].every(i=>tabs.every(t=>valid('incident/'+i+'/'+t)))) failed.push('Incident frames');
  if(!['open','close','stop','reset','link'].every(id=>typeof el(id)?.onclick==='function'))
    failed.push('Control handlers');
  return {checked:new Date().toISOString(),failures:[...new Set(failed)]};
}
let startup,readiness;
function checkPreview(){
  startup=startupChecks();
  const failed=startup.failures.length>0;
  el('startupWarning').hidden=!failed;
  if(failed){
    el('startupWarning').textContent='Preview check failed. Rebuild and reload the preview. Hardware remains unverified.';
    el('screen').replaceChildren();
    for(const id of ['open','close','test','fault','missing','restart','loss','limit','advance','link','reset'])
      el(id).disabled=true;
    el('panel').inert=true;
    el('panel').hidden=true;
    maintenance(true);
    el('maintenance').disabled=true;
    el('sleep').disabled=true;
    el('recheck').disabled=true;
    syncPreferences();
    el('city').dispatchEvent(new Event('sleep'));
    el('city').hidden=true;
    gateOff();
    el('exterior').hidden=true;
    el('ledMap').dispatchEvent(new CustomEvent('previewstate',{detail:true}));
    clearTimeout(timeout);
    record("Preview checks failed");
    updateReadiness();
  }else paint();
}
function updateReadiness(){
  const failed=startup.failures.length>0;
  const encoder=i=>offline?'No telemetry':incident==='loss'?'Simulated loss':
    testing?(sensors&(1<<i)?'Sample present':'Sample missing'):'Unverified';
  const status=failed?'Startup check failed':asleep?'Asleep':offline?'Link unavailable':
    state===fault?incidents[incident].title:state===stopped?'STOP latched':
    testing?'Input test active':rehearsing()?'Calibration review active':
    state===missing?'Left angle missing':earlyLimit?'Left open limit active':
    state===opening?'Opening':state===closing?'Closing':'Idle';
  const rows={
    'Local startup checks':failed?startup.failures.join(', '):'Passed · frames and controls',
    'Controller link':offline?'Disconnected':'Simulated only',
    'Door preview':status,
    'Available commands':['open','close'].filter(id=>!failed && !asleep && !el(id).disabled)
      .map(id=>id==='open'?'Open':'Close').join(' · ') || 'None',
    'Left encoder':encoder(0),'Right encoder':encoder(1),
    'Limit switches':testing?(raw===stable?'Synthetic levels settled':'Synthetic change pending'):'Unverified',
    'Touchscreen':failed?'Preview unavailable':'Browser only · touch untested',
    'Audio':muted?'Optional · muted':'Optional · silent simulation',
    'Physical calibration':'Required · both doors',
    'Hardware motion':'Inhibited · offline preview'
  };
  readiness={startup,rows};
  const list=el('readiness');
  if(list.dataset.snapshot!==JSON.stringify(rows)){
    list.dataset.snapshot=JSON.stringify(rows);
    list.replaceChildren();
    for(const [label,value] of Object.entries(rows)){
      const term=document.createElement('dt'),description=document.createElement('dd');
      term.textContent=label;
      description.textContent=value;
      list.append(term,description);
    }
  }
  el('checkedAt').textContent='Last local check · '+new Date(startup.checked).toLocaleTimeString();
  el('recheck').disabled=failed || asleep || state===opening || state===closing;
}
