// Explicit single-preset test only. No network access without --send.
const Wled=require('./wled.js');
const {isIPv4}=require('node:net');
const [ip,id,flag,...extra]=process.argv.slice(2);
if(!isIPv4(ip)||! /^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)/.test(ip)||
   !/^\d{1,3}$/.test(id)||Number(id)<1||Number(id)>250||
   (flag!==undefined&&flag!=='--send')||extra.length){
  console.error('Usage: node wled-bench.cjs PRIVATE_IPV4 EXISTING_PRESET [--send]');
  process.exit(2);
}
const base='http://'+ip;
const body={ps:Number(id)};
console.log(flag?'Sending':'Preview only',base+'/json/state',body);
if(flag)Wled.post(base,body).then(()=>console.log('Request accepted')).catch(e=>{
  console.error(e.message);
  process.exitCode=1;
});
