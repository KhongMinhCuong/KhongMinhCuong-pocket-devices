// Run: node tests/interp_test.js   (extracts the Interp class from GamePage.h and compares it with the old linear playback)
// A fake board flies a curved path and sends a packet every 25 ms; a fake Wi-Fi link delays them unevenly (jitter, bursts, stalls). The browser samples at 60 Hz.
// Metric: smoothness of the displayed path. jerk = change of speed from one frame to the next; hitch = frame whose step is far from the true motion.
const fs=require('fs');const src=fs.readFileSync(__dirname+'/../GamePage.h','utf8');
const code=src.slice(src.indexOf('// INTERP-BEGIN'),src.indexOf('// INTERP-END'));
const Interp=new Function(code.replace('const IP=new Interp(Q,OFFS,45);','')+';return Interp')();
let seed=7;const rnd=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296};
function truth(t){const s=t/1000;return{p:[40*Math.sin(s*0.5)+s*6,30*Math.cos(s*0.4),20+4*Math.sin(s*0.9)],v:[40*0.5*Math.cos(s*0.5)+6,-30*0.4*Math.sin(s*0.4),4*0.9*Math.cos(s*0.9)],a:[0.3*Math.sin(s*0.7),0.2*Math.cos(s*0.6),(s*0.8)%(2*Math.PI)-Math.PI]}}
function run(profile,mode){seed=7;const Q=[],O=[],ip=new Interp(Q,O,45);const T=12000,evs=[];let lastArr=0;
 for(let ts=0;ts<T;ts+=25){const tr=truth(ts);let d=profile.base+rnd()*profile.jit;if(profile.burst&&ts>3000&&ts<3400)d=3400-ts+rnd()*20;if(profile.stall&&ts>7000&&ts<7300)d=7300-ts+rnd()*20;
  const at=Math.max(lastArr,ts+d);lastArr=at;evs.push({at,m:{ts,p:tr.p,v:tr.v,a:tr.a}})}
 evs.sort((x,y)=>x.at-y.at);let ei=0;const out=[];
 for(let now=0;now<T+400;now+=1000/60){while(ei<evs.length&&evs[ei].at<=now){const e=evs[ei++];if(mode==='new')ip.push(e.m,e.at);else{Q.push(e.m);if(Q.length>40)Q.shift();O.push([e.at,e.at-e.m.ts]);while(O.length&&e.at-O[0][0]>4000)O.shift()}}
  let r;if(mode==='new')r=ip.sample(now);else r=oldSample(Q,O,now);if(r&&now>1500)out.push({now,p:r.p.slice(),a:(r.a||[0,0,0]).slice()})}
 let jerk=0,hitch=0,maxStep=0,n=0;const steps=[];for(let i=1;i<out.length;i++){steps.push(Math.hypot(out[i].p[0]-out[i-1].p[0],out[i].p[1]-out[i-1].p[1],out[i].p[2]-out[i-1].p[2]))}
 const med=steps.slice().sort((a,b)=>a-b)[steps.length>>1];for(let i=1;i<steps.length;i++){const dj=Math.abs(steps[i]-steps[i-1]);jerk+=dj;n++;if(steps[i]>1.6*med||steps[i]<0.4*med)hitch++;maxStep=Math.max(maxStep,steps[i])}
 let aj=0;for(let i=2;i<out.length;i++){const w=d=>{while(d>Math.PI)d-=2*Math.PI;while(d<-Math.PI)d+=2*Math.PI;return d};aj+=Math.abs(w(out[i].a[2]-out[i-1].a[2])-w(out[i-1].a[2]-out[i-2].a[2]))}
 return{jerk:jerk/n,hitch:100*hitch/steps.length,maxStep:maxStep/med,frames:out.length,ajerk:aj/out.length*57.3}}
// the previous implementation (linear, delay 90 ms, clock = fastest packet), for comparison
function oldSample(Q,O,now){let off=1e18;for(const o of O)off=Math.min(off,o[1]);const tt=now-90-off;let A=null,B=null;for(let i=Q.length-1;i>=0;i--){if(Q[i].ts<=tt){A=Q[i];B=Q[i+1]||null;break}}if(!A&&Q.length){A=Q[0];B=null}if(!A)return null;
 let al=0,Bp=A;if(B){al=Math.max(0,Math.min(1,(tt-A.ts)/Math.max(1,B.ts-A.ts)));Bp=B}const L=(a,b)=>a+(b-a)*al;let p=[L(A.p[0],Bp.p[0]),L(A.p[1],Bp.p[1]),L(A.p[2],Bp.p[2])];
 if(!B){const e=Math.max(0,Math.min(0.12,(tt-A.ts)/1000));p=[A.p[0]+A.v[0]*e,A.p[1]+A.v[1]*e,A.p[2]+A.v[2]*e]}
 const aw=(x,y)=>{let d=y-x;while(d>Math.PI)d-=2*Math.PI;while(d<-Math.PI)d+=2*Math.PI;return x+d*al};return{p,a:[aw(A.a[0],Bp.a[0]),aw(A.a[1],Bp.a[1]),aw(A.a[2],Bp.a[2])]}}
const profiles=[{name:'clean Wi-Fi (5 ms +-3)',base:5,jit:6},{name:'normal Wi-Fi (8 ms + 0..30)',base:8,jit:30},{name:'bad Wi-Fi (10 ms + 0..80)',base:10,jit:80},{name:'bursts at 3 s',base:8,jit:25,burst:1},{name:'stall 300 ms at 7 s',base:8,jit:25,stall:1}];
let ok=true;console.log('profile'.padEnd(30),'mode  jerk(m/frame)  yaw jerk(deg)  worst step / median');
for(const p of profiles){const o=run(p,'old'),n=run(p,'new');for(const [m,r] of[['old',o],['new',n]])console.log(p.name.padEnd(30),m.padEnd(5),r.jerk.toFixed(4).padStart(12),(r.ajerk===undefined?0:r.ajerk).toFixed(4).padStart(11),r.maxStep.toFixed(2).padStart(16));
 if(!(n.jerk<=o.jerk*1.05+0.0005))ok=false; if((p.burst||p.stall)&&!(n.maxStep<3))ok=false}
console.log(ok?'ALL OK':'NOT BETTER');process.exit(ok?0:1)
