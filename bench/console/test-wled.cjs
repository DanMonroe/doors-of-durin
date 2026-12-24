const assert=require('node:assert/strict');
const http=require('node:http');
const {decide,sender,post}=require('./wled.js');
const ids={moon:1,reveal:2,violet:3,return:4,pause:5,warning:6,fire:7};
const cmd=(state,opts={})=>decide({state,...opts},ids);
for(const [name,id] of Object.entries({Closed:1,Opening:2,Open:3,Homing:4,Delay:5,Stopped:5,Fault:6}))
  assert.equal(cmd(name).body.ps,id);
assert.equal(cmd('Opening',{linked:false}),null);
assert.equal(cmd('Open',{maintenance:true}),null);
assert.equal(cmd('unknown'),null);
assert.deepEqual(cmd('Fault',{power:false}).body,{on:false});
assert.deepEqual(cmd('Opening',{scene:'fire',level:50}).body,{ps:7,on:true,bri:128});
assert.throws(()=>cmd('Open',{scene:'bad'}));
assert.throws(()=>cmd('Open',{level:101}));
async function test(){
 const received=[],reports=[];
 const server=http.createServer((req,res)=>{
   assert.equal(req.url,'/json/state');
   assert.equal(req.method,'POST');
   let data='';
   req.on('data',c=>data+=c);
   req.on('end',()=>{
    const body=JSON.parse(data);
    received.push(body.ps);
    if(body.ps===6){res.writeHead(503);res.end();return}
    res.end(JSON.stringify({success:body.ps!==7}));
   });
 });
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 try{
   const send=sender(body=>post('http://127.0.0.1:'+server.address().port,body),status=>reports.push(status));
   const first=send(cmd('Closed'));
   send(cmd('Opening'));
   send(cmd('Stopped'));
   await first;
   await send(cmd('Stopped'));
   assert.deepEqual(received,[1,5]);
   const start=send(cmd('Homing'));
   send(cmd('Open'));
   send(null);
   await start;
   assert.deepEqual(received,[1,5,4]);
   await send(cmd('Fault'));
   await send(cmd('Open',{scene:'fire'}));
   await send(cmd('Closed'));
   assert.deepEqual(reports.slice(-3),['unavailable','unavailable','accepted']);
 }finally{server.close()}
 console.log('PASS WLED presets, override, cancellation, HTTP, rejection and recovery');
}
test().catch(e=>{console.error(e);process.exitCode=1});
