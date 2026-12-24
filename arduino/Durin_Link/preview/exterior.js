// Read-only observer of the desktop replay. Never dispatch motion or network requests.
let reveal=0,gateFrame=0,gateLast=0;
const gatePanel=el('exterior');
function gateOff(){
  cancelAnimationFrame(gateFrame);
  gateFrame=gateLast=reveal=0;
  gateUpdate();
}
function gateUpdate(){
  const blocked=startup.failures.length || asleep || offline || testing || rehearsing() || earlyLimit ||
    state===stopped || state===fault || state===missing || document.hidden || !gatePanel.open;
  const travel=state===opening || state===closing || step>0 || rightStep>0;
  if(blocked || travel){
    cancelAnimationFrame(gateFrame);
    gateFrame=gateLast=0;
    if(blocked) reveal=0;
  }
  const clamp=n=>Math.max(0,Math.min(1,n));
  const ramp=n=>clamp(n)**2*(3-2*clamp(n));
  const level=el('gateBrightness').valueAsNumber;
  const cue=reveal===0?'Unlit':reveal<.16?'Moonlight':reveal<.31?'Speak':
    reveal<.46?'Friend':reveal<.61?'And':reveal<.76?'Enter':reveal<1?'Mithril reveal':'Revealed';
  const title=blocked?'Preview off':travel && reveal?(state===closing?'Closing fade · ':'Opening fade · ')+Math.round(100*(1-(step+rightStep)/120))+'%':cue;
  if(el('gateCue').textContent!==title) el('gateCue').textContent=title;
  el('gateArt').style.color=el('gateColor').value;
  el('gateLight').style.opacity=blocked?0:level/100;
  el('gateTrees').style.opacity=.24*ramp(reveal/.16)+.76*ramp((reveal-.76)/.24);
  el('gateStars').style.opacity=ramp((reveal-.68)/.24);
  el('gateSweep').setAttribute('width',620*clamp((reveal-.16)/.60));
  for(const [id,n,x] of [['gateLeft',step,190],['gateRight',rightStep,810]]){
    const progress=blocked?0:n/60;
    el(id).setAttribute('transform','translate('+x+' 0) scale('+(1-progress)+' 1) translate('+(-x)+' 0)');
    el(id).style.opacity=1-progress;
  }
  el('gateLevel').value=level+'%';
  el('gatePercent').value=Math.round(reveal*100)+'%';
  el('gateTime').value=Math.round(reveal*100);
  el('gatePlay').disabled=el('gateTime').disabled=blocked || travel;
  el('gatePlay').textContent=gateFrame?'Pause reveal':reveal>0 && reveal<1?'Resume reveal':'Play reveal';
  el('gateHint').textContent=blocked?'Return to an idle, connected demo to start.':
    travel?'Use Close to return to the inscription.':
    'Illustrative timing only. Use Open above to preview the fade. The reveal never opens the doors.';
}
function gateTick(now){
  if(gateLast) reveal=Math.min(1,reveal+Math.min(100,now-gateLast)/9000);
  gateLast=now;
  gateFrame=reveal<1?requestAnimationFrame(gateTick):0;
  gateUpdate();
}
el('gatePlay').onclick=()=>{
  gateLast=0;
  if(gateFrame){cancelAnimationFrame(gateFrame);gateFrame=0}
  else{
    if(reveal===1) reveal=0;
    gateFrame=requestAnimationFrame(gateTick);
  }
  gateUpdate();
};
el('gateTime').oninput=()=>{
  cancelAnimationFrame(gateFrame);
  gateFrame=gateLast=0;
  reveal=el('gateTime').valueAsNumber/100;
  gateUpdate();
};
el('gateColor').onchange=el('gateBrightness').oninput=gateUpdate;
el('gateDark').onclick=gateOff;
gatePanel.ontoggle=gateUpdate;
document.addEventListener('visibilitychange',gateUpdate);
