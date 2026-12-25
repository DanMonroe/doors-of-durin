// Browser-only artwork tracks. No device IDs or LED addresses.
(()=>{
  const fx=id=>document.getElementById('fx'+id);
  const details=['Crown','Central star','Anvil and hammer','Lower symbol',
    ...Array.from({length:7},(_,i)=>'Star '+(i+1))];
  const names=['Inscription','Trees','Columns','Arch','Emblems',...details];
  const palette=['#c0eaff','#78c8ff','#e6f7ff'];
  let tracks=[
    {color:palette[0],mode:'Sweep right',start:0,duration:5,level:95},
    {color:palette[1],mode:'Rise',start:3,duration:6,level:80},
    {color:palette[2],mode:'Breathe',start:7,duration:5,level:100}
  ];
  const separateStone=list=>[list[0],list[1],{...list[1]},{...list[1]},...list.slice(2)];
  tracks=separateStone(tracks);
  let active=0,time=0,frame=0,last=0;
  const end=()=>Math.max(...tracks.map((t,i)=>i===4 && tracks.length>5?0:t.start+t.duration));
  const allowed=()=>panel.open && fx('Designer').open && !blocked && !document.hidden;
  // Original artwork order. Top star and crown share a path.
  const symbols=[...document.querySelectorAll('#gateEmblems path')];
  symbols.forEach((node,i)=>node.id='gateSymbol'+i);
  const groups=['Letters','Stone','Stone','Stone','Emblems',...[0,1,2,3,5,8,6,0,7,4,9].map(i=>'Symbol'+i)];
  // The source joins the vines and pillars. Trace the visible pillar segments
  // between the two crossings in local 700 x 910 artwork coordinates.
  const pillar=[
    [[30,297],[170,297],[170,340],[140,340],[145,466],[137,462],[75,430],[65,420],[65,361],[30,361]],
    [[62,434],[72,440],[126,470],[140,484],[147,494],[153,597],[145,593],[75,555],[62,545]],
    [[60,566],[74,572],[133,605],[147,621],[154,644],[171,817],[185,821],[185,875],[30,875],[30,810],[57,810]]
  ];
  const columns=pillar.flatMap(points=>[false,true].map(right=>
    'M'+points.map(([x,y])=>(right?700-x:x)+','+y).join(' ')+'Z')).join('')+'M185 865H515V875H185Z';
  const regions={
    Trees:'M0 297H700V880H0Z'+columns,
    Columns:columns,
    Arch:'M0 0H700V297H0Z'
  };
  const layers=groups.map((group,i)=>{
    const layer=document.createElementNS(art.namespaceURI,'g');
    layer.innerHTML='<clipPath id="fxClip'+i+'"><rect/></clipPath>'+
      '<use href="#gate'+group+'" clip-path="url(#fxClip'+i+')"/>';
    const region=regions[names[i]];
    if(region){
      layer.insertAdjacentHTML('afterbegin','<clipPath id="fxRegion'+i+'"><path transform="translate(150 45)" clip-rule="evenodd" d="'+region+'"/></clipPath>');
      layer.setAttribute('clip-path','url(#fxRegion'+i+')');
    }
    if(i===5 || i===12){
      const clip='fxPart'+i;
      const top=i===12;
      layer.insertAdjacentHTML('afterbegin','<clipPath id="'+clip+'"><rect x="150" width="700" y="'+
        (top?0:210)+'" height="'+(top?210:790)+'"/></clipPath>');
      layer.setAttribute('clip-path','url(#'+clip+')');
    }
    byId('Effects').append(layer);
    const button=document.createElement('button');
    button.onclick=()=>{active=i;sync()};
    fx('Timeline').append(button);
    return {button,rect:layer.querySelector('#fxClip'+i+' rect'),light:layer.querySelector('use')};
  });
  fx('Split').onclick=()=>{
    const base=tracks[4];
    tracks.push(...details.map(()=>({...base})));
    active=5;
    sync();
    fx('Status').textContent='Stars numbered left to right. Each symbol starts with the previous emblem settings.';
  };
  function pause(){
    cancelAnimationFrame(frame);
    frame=last=0;
    fx('Play').textContent='Play';
  }
  function render(){
    const enabled=allowed();
    if(!enabled){pause();time=0}
    fx('Play').disabled=fx('Time').disabled=!enabled;
    fx('Time').value=time;
    fx('Clock').value=time.toFixed(1)+' / '+end()+' s';
    tracks.forEach(({color,mode,start,duration,level},i)=>{
      const {rect,light}=layers[i];
      const p=Math.min(1,Math.max(0,(time-start)/duration));
      const sweep=mode.startsWith('Sweep');
      rect.setAttribute('width',700*(sweep?p:1));
      rect.setAttribute('height',910*(mode==='Rise'?p:1));
      rect.setAttribute('x',150+(mode==='Sweep left'?700*(1-p):0));
      rect.setAttribute('y',45+(mode==='Rise'?910*(1-p):0));
      const fade=mode==='Breathe'?Math.sin(Math.PI*p)**2:mode==='Fade'?p:Math.min(1,p*10);
      light.style.fill=light.style.stroke=color;
      light.style.opacity=enabled && !(mode==='Breathe' && p===1)?level*fade/100:0;
    });
  }
  const fields=['Color','Mode','Start','Duration','Level'];
  function sync(){
    const total=end();
    const split=tracks.length>5;
    fx('Split').hidden=split;
    layers.forEach(({button,light},i)=>{
      button.hidden=i===4?split:i>=tracks.length;
      light.style.display=button.hidden?'none':'';
    });
    time=Math.min(time,total);
    fx('Time').max=total;
    tracks.forEach((track,i)=>{
      const {button}=layers[i];
      const bar=document.createElement('span');
      bar.style.background=track.color;
      bar.style.left=100*track.start/total+'%';
      bar.style.width=100*track.duration/total+'%';
      button.replaceChildren(names[i]+' · '+track.start+'–'+(track.start+track.duration)+' s',bar);
      button.setAttribute('aria-pressed',active===i);
    });
    for(const field of fields){
      const value=tracks[active][field.toLowerCase()];
      fx(field).value=value;
      if(fx(field+'Value')) fx(field+'Value').value=value+(field==='Level'?'%':' s');
    }
    render();
  }
  for(const field of fields) fx(field).oninput=e=>{
    const input=e.target;
    tracks[active][field.toLowerCase()]=input.type==='range'?input.valueAsNumber:input.value;
    sync();
  };
  function tick(now){
    if(last) time=Math.min(end(),time+(now-last)/1000);
    last=now;
    if(time>=end()) pause();
    else frame=requestAnimationFrame(tick);
    render();
  }
  fx('Play').onclick=()=>{
    if(frame){pause();return}
    if(time>=end()) time=0;
    fx('Play').textContent='Pause';
    frame=requestAnimationFrame(tick);
  };
  fx('Time').oninput=()=>{pause();time=fx('Time').valueAsNumber;render()};
  fx('Reset').onclick=()=>{pause();time=0;render()};
  fx('Silver').onclick=()=>{tracks.forEach((t,i)=>t.color=palette[i===0?0:i<=3?1:2]);sync()};
  fx('Save').onclick=()=>{
    const link=document.createElement('a');
    link.download='durin-effect.json';
    link.href=URL.createObjectURL(new Blob([JSON.stringify({format:'durin-effect-3',tracks},null,2)],{type:'application/json'}));
    link.click();
    setTimeout(()=>URL.revokeObjectURL(link.href),1000);
  };
  const valid=(v,min,max,step)=>Number.isFinite(v) && v>=min && v<=max && Number.isInteger(v/step);
  fx('Load').onclick=()=>fx('File').click();
  fx('File').onchange=async e=>{
    const file=e.target.files[0];
    e.target.value='';
    if(!file) return;
    try{
      if(file.size>8192) throw Error();
      const data=JSON.parse(await file.text());
      const count=data.format==='durin-effect-1'?3:data.format==='durin-effect-2'?names.length-2:
        data.format==='durin-effect-3' && [5,names.length].includes(data.tracks?.length)?data.tracks.length:0;
      if(!count || !Array.isArray(data.tracks) || data.tracks.length!==count ||
         !data.tracks.every(t=>Object.keys(t).length===5 && typeof t.color==='string' &&
           /^#[a-f0-9]{6}$/i.test(t.color) && [...fx('Mode').options].some(o=>o.value===t.mode) &&
           valid(t.start,0,15,.5) && valid(t.duration,.5,15,.5) && valid(t.level,0,100,1))) throw Error();
      pause();time=active=0;tracks=data.format==='durin-effect-3'?data.tracks:separateStone(data.tracks);sync();
      fx('Status').textContent='Loaded effect. Press Play to preview.';
    }catch{fx('Status').textContent='Invalid effect. Tracks unchanged.'}
  };
  fx('Designer').ontoggle=render;
  panel.addEventListener('toggle',render);
  panel.addEventListener('previewstate',()=>{if(fx("Play").disabled===allowed()) render()});
  document.addEventListener('visibilitychange',render);
  sync();
})();
