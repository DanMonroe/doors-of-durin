import numpy as np, scipy.signal as sig,base64,re
rng=np.random.default_rng(23)
def sound(kind):
 sr=22050;t=np.arange(sr*(6 if kind==0 else 1))/sr
 def band(a,b):
  x=sig.sosfilt(sig.butter(3,[a,b],btype='bandpass',output='sos',fs=sr),rng.normal(size=len(t)))
  return x/x.std()
 if not kind:
  grit=band(360,1650); x=band(48,128)*.9+band(150,310)*.32+grit*(.11+.055*np.sin(t*19))+.16*np.sin(2*np.pi*77*t+np.sin(t*7))
  x*=.73+.16*np.sin(7*t)+.11*np.sin(17*t)
  for start in rng.uniform(0,5.9,145):
   i=int(start*sr);x[i:i+1700]+=rng.uniform(.07,.5)*grit[i:i+1700]*np.exp(-t[:1700]*rng.uniform(45,280))
  n=2205;w=np.linspace(0,1,n);x[n:2*n]=x[n:2*n]*w+x[-n:]*(1-w);x=x[n:-n]
 else:
  x=(2*np.sin(2*np.pi*(60*t+1.8*(1-np.exp(-t*38))))+band(60,180))*np.exp(-8*t)+band(350,2400)*np.exp(-38*t)
 x=np.tanh(x*.36);print(len(x),np.std(x));return base64.b64encode((x*28500).astype('<i2')).decode()
s=open('Durin-STOP-comparison.html').read()
s=s.replace('Console study','Light &amp; sound').replace('OFFLINE SIMULATOR','LIGHT + SOUND DEMO')
s=s.replace('</style>','''#tools{margin:16px 0 0;padding:12px;background:#192735;border-radius:12px}#tools .row{margin:6px 0}select{color:white;background:#0c1925;padding:9px;border:1px solid #436078;border-radius:6px;font-size:14px}#tools input[type=checkbox]{width:auto}#tools button{padding:9px 12px}#scene{flex:1}#strip{height:5px;border-radius:6px;margin:12px 0}#tools button[aria-pressed=true]{color:#9bf2df;border-color:#5dbba8}#panel{border:0}#rig{margin-top:10px;padding:12px}#rig .row+.row{margin-top:9px}#soundState{font-size:13px;color:#a3cfe8}#tools label{font-size:14px}#tools input[type=range]{width:102px}#tools input[type=color]{width:36px;height:29px;border:0;padding:0}#panel[data-frozen=false] :is(#leaf,#leaf rect,#rim){stroke:var(--light)}#panel[data-frozen=false] :is(#stars,#leaf path[fill]){fill:var(--light)}
</style>''')
s=re.sub('<div id=compare.*?</div>', '''<section id=tools>
<div class=row><button id=lamp>Lights on</button><select id=scene aria-label="Lighting scene"><option value=auto>Follow doors</option><option value="#56bcff">Mithril blue</option><option value="#b65bff">Moria violet</option><option value="#53ecae">Rivendell</option><option value="#ff592e">Balrog fire</option><option value=custom>Custom</option></select><input type=color id=tint value="#56bcff" aria-label="Custom color"><label>Brightness<input id=level type=range min=0 max=100 value=85></label><label><input id=pulse type=checkbox> Breathe</label></div>
<div id=strip></div>
<div class=row><button id=mute>Sound on</button><label>Volume<input id=vol type=range min=0 max=100 value=28></label><label><input type=checkbox id=impact checked> End thud</label><button id=play>Test sound</button><span id=soundState>Ready</span></div></section>''',s)
s=re.sub('<p>Switch A.*?</p>', '''<p>Press Open to hear stone grinding and see blue change to violet. Use STOP to freeze both leaves in amber, then Close to home. The thin light strip previews the selected effect even during STOP. Diagnostics and Display are local tabs. Sliders simulate travel. All lighting presets are examples.</p>''',s)
s=s.replace('pos=[42,38];change(\'Stopped\');requestAnimationFrame(frame)','requestAnimationFrame(frame)')
s=s[:s.index('function choose')]+open('effects.js').read()+s[s.index('function change'):]
s=s.replace('function change(m){mode=m;',"""function change(m){
let old=mode; mode=m; silence();
if(m==='Opening'||m==='Homing'){if(pos.some(x=>x!==(m==='Opening'?100:0)))startAudio('grind')}
else if($('impact').checked&&((old==='Opening'&&m==='Open')||(old==='Homing'&&m==='Closed')))startAudio('thud');
""").replace("let offline=loss", "$('play').disabled=['Opening','Homing','Delay','Fault','Stopped'].includes(mode);lights(t);let offline=loss").replace("$('stop').onclick=()=>{","$('stop').onclick=()=>{silence();buttons[0].click();").replace("function frame(t){","function frame(t){")
s=s.replace('GRIND_DATA',sound(0)).replace('THUD_DATA',sound(1))
open('Durin-Light-Sound.html','w').write(s)
