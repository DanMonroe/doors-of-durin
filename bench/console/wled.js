// Shared by the offline console and the optional local Node bench client.
const Wled = (() => {
  const automatic = {Closed:'moon', Opening:'reveal', Open:'violet',
    Homing:'return', Delay:'pause', Stopped:'pause', Fault:'warning'};
  function decide({state,scene='auto',power=true,level=100,linked=true,maintenance=false},ids) {
    if (maintenance || (!linked && scene==='auto')) return null;
    if (!Number.isFinite(level) || level<0 || level>100) throw Error('Invalid brightness');
    if (!power || !level) return {name:'off',body:{on:false}};
    const name=scene==='auto'?automatic[state]:scene;
    if (!name) return null;
    const ps=ids[name];
    if (!Number.isInteger(ps)||ps<1||ps>250) throw Error('Unmapped WLED scene: '+name);
    return {name,body:{ps,on:true,bri:Math.max(1,Math.round(level*255/100))}};
  }
  // Only one outstanding operation. New intent replaces pending work.
  function sender(post,report=()=>{}) {
    let busy=false,pending=null,last='';
    async function drain(){
      if(busy)return;
      busy=true;
      try{
        while(pending){
          const next=pending;
          pending=null;
          const key=JSON.stringify(next.body);
          if(key===last)continue;
          try{
            await post(next.body);
            last=key;
            report('accepted',next);
          } catch {
            last='';
            report('unavailable',next);
          }
        }
      } finally {busy=false}
    }
    return command=>{
      pending=command;
      if(!command)last='';
      return drain();
    };
  }
  async function post(base,body){
    const response=await fetch(new URL('/json/state',base),{method:'POST',
      headers:{'Content-Type':'application/json'},body:JSON.stringify(body),
      redirect:'error',signal:AbortSignal.timeout(1200)});
    if(!response.ok || (await response.json()).success!==true)throw Error('WLED did not acknowledge');
  }
  return {decide,sender,post};
})();
if(typeof module!=='undefined')module.exports=Wled;
