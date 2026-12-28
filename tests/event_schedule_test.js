// The yearly schedule of an event: on from 00:00 to 24:00 (Vietnam time, UTC+7) of 9 Jan and 9 Oct, off at every other moment.
// It loads the real evtActive() out of tools/gl/0_events.js and feeds it times. Run: node tests/event_schedule_test.js
const fs=require('fs'),src=fs.readFileSync(__dirname+'/../tools/gl/0_events.js','utf8');
// take the function text by counting braces from its first "{"
const a=src.indexOf('function evtActive(ev)');let i=src.indexOf('{',a),depth=0,j=i;for(;j<src.length;j++){if(src[j]==='{')depth++;else if(src[j]==='}'){depth--;if(depth===0)break}}
const fn=src.slice(a,j+1);
let NOW=0,EVT_FORCE=null;function evtNowMs(){return NOW}
globalThis.evtActive=eval('('+fn+')');
const ev={id:'x',type:'birthday',days:[[1,9],[10,9]],tz:7};
const vn=(y,m,d,h,mi,s)=>Date.UTC(y,m-1,d,h-7,mi,s);   // a Vietnam wall-clock time as epoch ms
let n=0;const ok=(name,got,want)=>{n++;if(got!==want){console.log('FAIL',name,'got',got,'want',want);process.exitCode=1}};
for(const y of[2026,2027,2028]){
  for(const [m,d] of[[1,9],[10,9]]){
    NOW=vn(y,m,d-1,23,59,59);ok(`${y}-${m}-${d-1} 23:59:59 (the day before)`,evtActive(ev),false);
    NOW=vn(y,m,d,0,0,0);ok(`${y}-${m}-${d} 00:00:00 starts`,evtActive(ev),true);
    NOW=vn(y,m,d,12,0,0);ok(`${y}-${m}-${d} noon`,evtActive(ev),true);
    NOW=vn(y,m,d,23,59,59);ok(`${y}-${m}-${d} 23:59:59 still on`,evtActive(ev),true);
    NOW=vn(y,m,d+1,0,0,0);ok(`${y}-${m}-${d+1} 00:00:00 ended`,evtActive(ev),false);
  }
  NOW=vn(y,5,20,12,0,0);ok(`${y}-05-20 an ordinary day`,evtActive(ev),false);
  NOW=vn(y,9,10,12,0,0);ok(`${y}-09-10 (9 Oct written as 10 Sep must NOT count)`,evtActive(ev),false);
}
NOW=0;ok('no clock at all',evtActive(ev),false);
EVT_FORCE='x';NOW=vn(2026,5,20,12,0,0);ok('forced on by the menu button',evtActive(ev),true);EVT_FORCE='off';NOW=vn(2026,1,9,12,0,0);ok('forced off by the menu button',evtActive(ev),false);EVT_FORCE=null;
// a phone in another time zone does not matter: the epoch time is the same, and the day is decided in Vietnam time
NOW=Date.UTC(2026,0,8,17,0,0);ok('08 Jan 17:00 UTC = 9 Jan 00:00 in Vietnam',evtActive(ev),true);
NOW=Date.UTC(2026,0,9,16,59,59);ok('09 Jan 16:59:59 UTC = 23:59:59 in Vietnam',evtActive(ev),true);
NOW=Date.UTC(2026,0,9,17,0,0);ok('09 Jan 17:00 UTC = 10 Jan 00:00 in Vietnam',evtActive(ev),false);
if(!process.exitCode)console.log('ALL OK ('+n+' checks)');
