let lit=true,audible=true,ac,master,source,testTimer,clips={},lastLight=0;
function lights(t){
 let f=($('level').value/100)*($('pulse').checked?.74+.26*Math.sin(t*.0025):1);
 let v=$('scene').value;
 let c=v==='auto'?[86+Math.round(lastLight*96),188-Math.round(lastLight*97),255]:(v==='custom'?$('tint').value:v).slice(1).match(/../g).map(x=>parseInt(x,16));
 if(loss===null)lastLight=(pos[0]+pos[1])/200;
 let rgb='rgb('+c.map(x=>Math.round(x*f)).join(',')+')';
 $('panel').style.setProperty('--light',lit&&f?rgb:'#384859');
 $('strip').style.background=lit?rgb:'#344052';
 $('strip').style.boxShadow=lit?'0 0 15px '+rgb:'none';
 $('lamp').textContent=lit?'Lights on':'Lights off';$('lamp').setAttribute('aria-pressed',lit);
}
$('lamp').onclick=()=>lit=!lit;
$('tint').oninput=()=>$('scene').value='custom';
function silence(){
 clearTimeout(testTimer);if(source){source.onended=null;source.stop();source.disconnect();source=null}
 $('soundState').textContent=audible?'Ready':'Muted';$('play').textContent='Test sound'
}
function startAudio(kind){
 if(!audible)return;
 try{
 if(!ac){ac=new (window.AudioContext||window.webkitAudioContext)();master=ac.createGain();master.connect(ac.destination)}
 if(ac.state==='suspended')ac.resume();
 master.gain.value=+$('vol').value/100;
 if(!clips[kind]){
 let bytes=atob(kind==='grind'?'GRIND_DATA':'THUD_DATA');
 let buffer=ac.createBuffer(1,bytes.length/2,22050),a=buffer.getChannelData(0);
 for(let i=0;i<a.length;i++){let x=bytes.charCodeAt(i*2)+256*bytes.charCodeAt(i*2+1);a[i]=(x>32767?x-65536:x)/32768}
 clips[kind]=buffer}
 source=ac.createBufferSource();source.buffer=clips[kind];source.loop=kind==='grind';source.connect(master);source.start();
 $('soundState').textContent=source.loop?'Grinding':'Settling';
 source.onended=()=>{source=null;$('soundState').textContent='Ready'}
 }catch(e){$('soundState').textContent='Audio unavailable'}
}
$('vol').oninput=()=>{if(master)master.gain.value=+$('vol').value/100};
$('mute').onclick=()=>{audible=!audible;silence();$('mute').textContent=audible?'Sound on':'Muted';$('mute').setAttribute('aria-pressed',audible);if(audible&&['Opening','Homing'].includes(mode))startAudio('grind')};
$('play').onclick=()=>{
 if(['Opening','Homing','Delay','Fault','Stopped'].includes(mode))return;
 if(source){silence();return}
 if(!audible)$('mute').onclick();
 startAudio('grind');$('play').textContent='End test';testTimer=setTimeout(()=>{silence();if($('impact').checked)startAudio('thud')},2200)
};
document.addEventListener('visibilitychange',()=>{
 if(document.hidden){silence();if(['Opening','Homing','Delay'].includes(mode))change('Stopped')}
})
