// Observe only the checkpoints produced by the relayed graphical interface.
const assert = require('node:assert/strict');
const {decide} = require('../../../bench/console/wled.js');
const events = require('node:fs').readFileSync(0,'utf8').trim().split('\n');
const ids = {reveal:2, return:4, pause:5, warning:6};
const actual = events.map(line => {
  const [,audio,title] = /^EVENT ([01]) (.+)$/.exec(line);
  const state = title.startsWith('STOP') ? 'Stopped' :
    title.startsWith('Fault') ? 'Fault' : title==='Closing' ? 'Homing' : title;
  const command = decide({state,linked:title!=='Link lost'},ids);
  return [state,Number(audio),command?.body.ps ?? null];
});
// Idle is not an endpoint. Reconnection during motion must leave audio quiet.
assert.deepEqual(actual,[
  ['Opening',1,2],['Stopped',0,5],['Homing',1,4],['Link lost',0,null],
  ['Homing',0,4],['Idle',0,null],['Opening',1,2],['Opening',1,2],
  ['Link lost',0,null],['Opening',0,2],['Idle',0,null],['Homing',1,4],
  ['Fault',0,6]
]);
console.log('PASS graphical states, Mega playback intent and offline WLED decisions');
