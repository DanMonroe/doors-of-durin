// Only the desktop controls represented here can be restored.
function preferences(){
  return {format:'durin-preview',version:1,left:{...profiles[0]},right:{...profiles[1]},
    volume:el('volume').valueAsNumber,muted,scene:el('scene').value,
    brightness:el('brightness').valueAsNumber};
}
const initialPreferences=preferences();
function validatePreferences(data){
  function exact(obj,keys){
    return obj && typeof obj==='object' && !Array.isArray(obj) &&
      Object.keys(obj).length===keys.length && keys.every(k=>Object.hasOwn(obj,k));
  }
  if(data?.format!=='durin-preview' || data.version!==1)
    throw Error('Expected a Durin preview settings file, version 1.');
  if(!exact(data,Object.keys(initialPreferences))) throw Error('Missing or unexpected settings.');
  for(const door of ['left','right']){
    if(!exact(data[door],fields.map(f=>f[0]))) throw Error('Invalid '+door+' profile.');
    for(const [key,title,min,max,inc] of fields){
      const v=data[door][key];
      if(!Number.isFinite(v) || v<min || v>max ||
         (inc<1 ? !Number.isInteger(v*10) : (v-min)%inc!==0))
        throw Error('Invalid '+door+' '+title.toLowerCase()+'.');
    }
  }
  for(const k of ['volume','brightness'])
    if(!Number.isInteger(data[k]) || data[k]<0 || data[k]>100) throw Error('Invalid '+k+'.');
  if(typeof data.muted!=='boolean' || typeof data.scene!=='string' || !Object.hasOwn(scenes,data.scene))
    throw Error('Invalid mute or lighting selection.');
}
let pendingPrefs=null,readToken=0,readingPrefs=false;
const prefsStatus=el('prefsStatus');
function canRestore(){
  return !startup.failures.length && state===idle && !offline && !testing && !asleep &&
    !rehearsing() && !earlyLimit && !el('tools').hidden && el('preferences').open;
}
function cancelPreferences(){
  readToken++;
  if(readingPrefs || pendingPrefs) prefsStatus.textContent='Review canceled. No settings changed.';
  pendingPrefs=null;
  readingPrefs=false;
  el('backupActions').hidden=true;
  el('backupReview').textContent='';
}
function syncPreferences(){
  const locked=!canRestore();
  if(locked && (readingPrefs || pendingPrefs)) cancelPreferences();
  el('factoryPrefs').disabled=el('loadPrefs').disabled=el('applyPrefs').disabled=locked;
  if(locked && el('preferences').open) prefsStatus.textContent='Restore requires an idle, connected preview with no active tests or limits.';
  else if(!locked && prefsStatus.textContent.startsWith('Restore requires'))
    prefsStatus.textContent='Load a file to review its settings before applying.';
}
el('preferences').ontoggle=syncPreferences;
function reviewPreferences(data,label){
  const line=(name,p)=>name+' · open '+p.opening+'% · close '+p.closing+
    '% · ease in '+p.rise+' s · ease out '+p.fall+' s';
  pendingPrefs=data;
  prefsStatus.textContent=label+' · Review before applying.';
  el('backupReview').textContent=[line('Left',data.left),line('Right',data.right),
    'Volume '+data.volume+'% · '+(data.muted?'muted':'unmuted'),
    data.scene+' · brightness '+data.brightness+'%'].join('\n');
  el('backupActions').hidden=false;
}
el('savePrefs').onclick=()=>{
  const link=document.createElement('a');
  link.href=URL.createObjectURL(new Blob([JSON.stringify(preferences(),null,2)],{type:'application/json'}));
  link.download='durin-preview-v1.json';
  link.click();
  setTimeout(()=>URL.revokeObjectURL(link.href),1000);
};
el('loadPrefs').onclick=()=>{cancelPreferences();el('prefsFile').click()};
el('prefsFile').onchange=async e=>{
  const file=e.target.files[0];
  e.target.value='';
  cancelPreferences();
  if(!file || !canRestore()) return;
  const token=readToken;
  readingPrefs=true;
  try{
    if(file.size>8192) throw Error('File exceeds 8 KiB.');
    const data=JSON.parse(await file.text());
    if(token!==readToken || !canRestore()) return;
    validatePreferences(data);
    reviewPreferences(data,'Version 1');
  }catch(error){
    if(token===readToken) prefsStatus.textContent='Rejected. '+(error instanceof SyntaxError?'Invalid JSON.':error.message);
  }finally{
    if(token===readToken) readingPrefs=false;
  }
};
el('factoryPrefs').onclick=()=>{
  cancelPreferences();
  if(canRestore()) reviewPreferences(initialPreferences,'Preview defaults');
};
el('cancelPrefs').onclick=cancelPreferences;
el('applyPrefs').onclick=()=>{
  if(!pendingPrefs || !canRestore()) return;
  const data=pendingPrefs;
  profiles=[{...data.left},{...data.right}];
  muted=data.muted;
  for(const key of ['volume','brightness','scene']) el(key).value=data[key];
  cancelPreferences();
  showProfile();
  paint();
  prefsStatus.textContent='Settings applied to this session.';
  record('Desktop preferences applied');
};
