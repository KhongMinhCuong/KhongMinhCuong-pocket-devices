#pragma once
// Drone simulator page: third-person chase camera, pseudo-3D canvas. State arrives over WebSocket at ~30 Hz and is interpolated.
const char GAME_PAGE[] = R"GAMEPAGE(<!DOCTYPE html><html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="theme-color" content="#0b1520"><title>Drone</title>
<style>html,body{margin:0;height:100%;height:100dvh;background:#0b1520;color:#dfe;font:13px system-ui,sans-serif;overflow:hidden}#gl,#c{position:fixed;left:0;top:0;width:100vw;height:100vh;height:100dvh;display:block}#c{touch-action:none}
#hud{position:fixed;left:8px;top:8px;background:#0008;padding:6px 9px;border-radius:6px;line-height:1.5;white-space:pre}
#bar{position:fixed;right:10px;bottom:10px;width:22px;height:46vh;border:1px solid #9ab;background:#0006}#hov{position:absolute;left:-6px;right:-6px;bottom:50%;border-top:2px dashed #ffd166}#hovt{position:fixed;right:38px;bottom:calc(10px + 23vh);color:#ffd166;font-size:11px}#fill{position:absolute;left:0;right:0;bottom:0;background:#4c8}
#btn{position:fixed;left:8px;bottom:50px;display:none;flex-wrap:wrap;gap:4px;max-width:min(70vw,560px);background:#0b1520e6;padding:6px;border:1px solid #567;border-radius:8px}#btn.open{display:flex}button{font:inherit;padding:5px 8px;margin:0;background:#234c;color:#dfe;border:1px solid #567;border-radius:6px}#menu{position:fixed;left:8px;bottom:8px;width:36px;height:36px;padding:0;font-size:20px;line-height:1;opacity:.75}#hud{font-size:12px;padding:4px 7px;line-height:1.35}
#msg{position:fixed;left:50%;top:40%;transform:translateX(-50%);font-size:34px;color:#f66;text-shadow:0 0 8px #000;display:none}</style></head><body>
<canvas id="gl"></canvas><canvas id="c"></canvas><div id="ldw" style="position:fixed;left:50%;top:44%;transform:translateX(-50%);width:min(70vw,420px);display:none;z-index:50;background:#0b1520ee;border:1px solid #567;border-radius:8px;padding:10px 12px;font-size:12px"><div id="ldt">Đang tải bản đồ…</div><div style="height:8px;margin-top:8px;background:#234;border-radius:4px;overflow:hidden"><div id="ldb" style="height:100%;width:0;background:linear-gradient(90deg,#2cffb0,#22e5ff);transition:width .12s"></div></div><div id="ldp" style="margin-top:6px;opacity:.7;text-align:right">0%</div></div><div id="hud">Đang kết nối…</div><div id="cred" style="position:fixed;right:6px;top:6px;font-size:10px;opacity:.6;max-width:50vw;text-align:right"></div><div id="bar"><div id="fill"></div><div id="hov"></div></div><div id="hovt">lơ lửng</div><div id="msg">ĐÃ RƠI</div>
<button id="menu" aria-label="Menu">☰</button><div id="btn"><button id="fs">Toàn màn hình</button><button id="rst">Đặt lại drone</button><button id="rc">Về tâm</button><button id="gc">Hiệu chỉnh con quay</button><button id="sw">Đổi trục</button><button id="fr">Đảo roll</button><button id="fp">Đảo pitch</button><button id="fy">Đảo yaw</button><button id="so">Âm: thiết bị này</button><button id="ul">Bỏ giới hạn góc: tắt</button><button id="dn" title="Ngày / đêm / tự động (30 phút = 1 ngày game)">Giờ: tự động</button><button id="ev" title="Thử sự kiện: bật ngay / tắt / theo lịch" style="display:none">Sự kiện: theo lịch</button><button id="rt">Màu: đầy đủ</button><button id="mw">Bản đồ: nông thôn</button></div>
<script>
const cv=document.getElementById('c'),g=cv.getContext('2d'),$=id=>document.getElementById(id);let ws,S=null,P=null,tS=0,n=0,t0=performance.now(),hz=0;const Q=[],OFFS=[],DELAY=90;   // DELAY is unused now (kept so the test pages that seed Q still load); see Interp
// INTERP-BEGIN
// Smooth playback of the board's state packets (tests/interp_test.js drives this exact code).
// Each packet carries the board send time ts (ms). Wi-Fi delivers them unevenly, so:
//  1. the playback clock is STEERED, never stepped: its speed changes by a few percent at most, so a packet burst or a new delay estimate cannot make it jump
//  2. cubic Hermite interpolation: position uses the velocity in each packet, angles use finite-difference tangents, so speed stays continuous across packets
//  3. a correction filter: if the path still jumps (a long stall), the picture glides back to it instead of snapping
function Interp(Q,O,minDelay){this.Q=Q;this.O=O;this.minD=minDelay;this.tt=null;this.last=0;this.sh=null;this.dl=minDelay;this.ivl=20;this.p10=0}
Interp.prototype.push=function(m,at){const Q=this.Q,O=this.O;
 if(Q.length&&m.ts<Q[Q.length-1].ts-1000){Q.length=0;O.length=0;this.tt=null;this.sh=null}
 m.at=at;Q.push(m);if(Q.length>60)Q.shift();O.push([at,at-m.ts]);while(O.length&&at-O[0][0]>3000)O.shift();
 if(O.length>=8){const a=O.map(o=>o[1]).sort((x,y)=>x-y),n=a.length,lo=a[Math.floor(n*0.1)],hi=a[Math.min(n-1,Math.floor(n*0.95))];this.p10=lo;
  const iv=[];for(let i=Math.max(1,Q.length-20);i<Q.length;i++)iv.push(Q[i].ts-Q[i-1].ts);iv.sort((x,y)=>x-y);this.ivl=(iv.length&&iv[iv.length>>1])||20;
  this.dl=Math.max(this.minD,Math.min(220,(hi-lo)+this.ivl+12))}};   // delay = arrival spread + one packet interval: the next packet is there before the playhead needs it
const wrapA=d=>{while(d>Math.PI)d-=2*Math.PI;while(d<-Math.PI)d+=2*Math.PI;return d};
function herm(p0,m0,p1,m1,h,s){const s2=s*s,s3=s2*s;return[(2*s3-3*s2+1)*p0+(s3-2*s2+s)*h*m0+(-2*s3+3*s2)*p1+(s3-s2)*h*m1,((6*s2-6*s)*p0+(3*s2-4*s+1)*h*m0+(-6*s2+6*s)*p1+(3*s2-2*s)*h*m1)/h]}
Interp.prototype.sample=function(now){const Q=this.Q,n=Q.length;if(!n)return null;const last=Q[n-1];
 const dt=this.last?Math.min(0.1,Math.max(0,(now-this.last)/1000)):0;this.last=now;
 const valid=this.O.length>=8,want=valid?now-this.p10-this.dl:last.ts-this.minD+(now-last.at);
 let snap=false;if(this.tt===null||Math.abs(want-this.tt)>400){this.tt=want;snap=true}
 const e=want-this.tt;let r=1+Math.max(-0.04,Math.min(0.015,e/1000));   // slow down quickly (more delay), speed up gently (less delay)
 if(last.ts-this.tt<2)r=Math.min(r,0.35);   // about to run dry: nearly stop the playhead rather than run past the newest packet
 this.tt+=dt*1000*r;const tt=this.tt;
 let i=n-1;while(i>0&&Q[i].ts>tt)i--;const A=Q[i],B=Q[i+1],A0=Q[i-1],B1=Q[i+2];let p=[0,0,0],v=[0,0,0],a=[0,0,0],w=[0,0,0];
 if(B&&tt>=A.ts){const h=(B.ts-A.ts)/1000||0.001,s=Math.max(0,Math.min(1,(tt-A.ts)/(B.ts-A.ts)));
  for(let k=0;k<3;k++){const q=herm(A.p[k],A.v[k],B.p[k],B.v[k],h,s);p[k]=q[0];v[k]=q[1];
   const a0=A.a[k],a1=a0+wrapA(B.a[k]-a0),fd=(a1-a0)/h,hA=A0?(A.ts-A0.ts)/1000:0,hB=B1?(B1.ts-B.ts)/1000:0,
    mA=hA>0?0.5*(fd+wrapA(A.a[k]-A0.a[k])/hA):fd,mB=hB>0?0.5*(fd+wrapA(B1.a[k]-B.a[k])/hB):fd,z=herm(a0,mA,a1,mB,h,s);a[k]=z[0];w[k]=z[1]}}
 else{const ex=Math.max(0,Math.min(0.12,(tt-A.ts)/1000)),hA=A0?(A.ts-A0.ts)/1000:0;   // no newer packet: coast on the last velocity, at most 120 ms
  for(let k=0;k<3;k++){p[k]=A.p[k]+A.v[k]*ex;v[k]=A.v[k];const m=hA>0?wrapA(A.a[k]-A0.a[k])/hA:0;a[k]=A.a[k]+m*ex;w[k]=m}}
 const far=this.sh&&Math.hypot(p[0]-this.sh.p[0],p[1]-this.sh.p[1],p[2]-this.sh.p[2])>25;
 if(!this.sh||snap||far)this.sh={p:p.slice(),a:a.slice()};
 else{const f=Math.min(1,7*dt),st=dt*r,S=this.sh;   // follow the path's own velocity exactly, pull the leftover error to zero (time constant 1/7 s)
  for(let k=0;k<3;k++){S.p[k]+=v[k]*st+(p[k]-S.p[k])*f;S.a[k]+=w[k]*st+wrapA(a[k]-S.a[k])*f}}
 return{p:this.sh.p,a:this.sh.a,tt}};
const IP=new Interp(Q,OFFS,45);
// INTERP-END
function open(){ws=new WebSocket('ws://'+location.hostname+':8080/ws');ws.onopen=()=>{$('hud').textContent='Đã kết nối';ws.send('unl:'+(noLimit?1:0));ws.send(soundWeb?'sound:web':'sound:board')};ws.onclose=()=>{$('hud').textContent='Mất kết nối, thử lại…';setTimeout(open,1000)};
 ws.onmessage=e=>{try{const m=JSON.parse(e.data);m.at=performance.now();
  IP.push(m,m.at);S=m;if(m.ut>0){BOARD_UT=m.ut;BOARD_UT_AT=m.at}if(typeof pxIngest==='function')pxIngest(m)}catch{};n++;const t=performance.now();if(t-t0>1000){hz=n*1000/(t-t0);n=0;t0=t}}}
let noLimit=false;$('ul').onclick=()=>{noLimit=!noLimit;$('ul').textContent='Bỏ giới hạn góc: '+(noLimit?'BẬT':'tắt');if(ws&&ws.readyState===1)ws.send('unl:'+(noLimit?1:0))};
open();for(const [id,m] of [['rst','reset'],['rc','recenter'],['gc','gyrocal'],['sw','swap'],['fr','flipRoll'],['fp','flipPitch'],['fy','flipYaw']])$(id).onclick=()=>ws&&ws.readyState===1&&ws.send(m);
// ---- Sound. Output is either the board speaker (default) or this device. Same model as Audio.h so both sound alike. ----
let AC=null,SND=null,soundWeb=true;   // default: the sound plays on this device; the board speaker is the other choice
function sndInit(){if(AC)return;AC=new (window.AudioContext||window.webkitAudioContext)();
 const master=AC.createGain();master.gain.value=0;master.connect(AC.destination);
 const lim=AC.createDynamicsCompressor();lim.threshold.value=-14;lim.ratio.value=8;lim.connect(master);
 const motors=[],dets=[1.000,1.013,0.991,1.026];
 for(const dt of dets){const o=AC.createOscillator(),sh=AC.createWaveShaper(),g=AC.createGain();
  const curve=new Float32Array(257);for(let i=0;i<257;i++){const x=i/128-1;curve[i]=Math.tanh(1.7*x)}sh.curve=curve;   // gives the buzzy odd/even harmonics of a brushless motor
  o.type='sawtooth';o.connect(sh);sh.connect(g);g.gain.value=0;g.connect(lim);o.start();motors.push({o,g,dt})}
 const buf=AC.createBuffer(1,AC.sampleRate*2,AC.sampleRate),ch=buf.getChannelData(0);for(let i=0;i<ch.length;i++)ch[i]=Math.random()*2-1;
 const mk=(type,f,q)=>{const src=AC.createBufferSource();src.buffer=buf;src.loop=true;const fl=AC.createBiquadFilter();fl.type=type;fl.frequency.value=f;fl.Q.value=q;const g=AC.createGain();g.gain.value=0;src.connect(fl);fl.connect(g);g.connect(lim);src.start();return{g,fl}};
 SND={master,motors,hiss:mk('highpass',2500,0.5),wind:mk('lowpass',700,0.7),whoosh:mk('bandpass',1800,0.9),crash:mk('lowpass',900,0.8),crashed:false}}
function sndUpdate(S){if(!AC||!SND)return;const t=AC.currentTime,thrust=Math.max(0,Math.min(1,S.e)),speed=Math.hypot(S.v[0],S.v[1],S.v[2]);
 const f=85+(330-85)*thrust,on=!(S.t<0.02&&thrust<0.02)&&!S.c,amp=on?0.30+0.55*thrust:0,vol=Math.pow(Math.max(0,Math.min(1,(S.sv||60)/100)),2)*0.7;
 SND.master.gain.setTargetAtTime(soundWeb?vol:0,t,0.05);
 SND.motors.forEach((m,i)=>{m.o.frequency.setTargetAtTime(f*m.dt,t,0.06);m.g.gain.setTargetAtTime(0.07*amp,t,0.1)});     // one gain per motor so engines fade with the throttle
 const wind=Math.min(1,speed/14),turn=Math.min(1,S.tn||0);
 SND.hiss.g.gain.setTargetAtTime(amp*0.05*(0.4+thrust),t,0.08);
 SND.wind.g.gain.setTargetAtTime(wind*wind*(0.3+0.7*wind)*0.9,t,0.2);SND.wind.fl.frequency.setTargetAtTime(300+900*wind,t,0.2);
 SND.whoosh.g.gain.setTargetAtTime(turn*0.55,t,0.1);
 if(S.c&&!SND.crashed){SND.crashed=true;SND.crash.g.gain.cancelScheduledValues(t);SND.crash.g.gain.setValueAtTime(1.2,t);SND.crash.g.gain.exponentialRampToValueAtTime(0.001,t+0.9)}
 if(!S.c)SND.crashed=false}
function setOutput(web){soundWeb=web;$('so').textContent='Âm: '+(web?'thiết bị này':'board');if(ws&&ws.readyState===1)ws.send(web?'sound:web':'sound:board');if(web)sndInit();if(AC&&AC.state==='suspended')AC.resume()}
$('so').onclick=()=>setOutput(!soundWeb);
// browsers keep audio locked until the first touch: unlock it then, so the default (this device) is heard without pressing anything
addEventListener('pointerdown',()=>{if(soundWeb){sndInit();if(AC&&AC.state==='suspended')AC.resume()}},{once:false,passive:true});
document.addEventListener('pointerdown',()=>{if(soundWeb){sndInit();if(AC&&AC.state==='suspended')AC.resume()}},{passive:true});
// Keep the screen on while playing. The Wake Lock API only exists on HTTPS (this page is plain HTTP, so it is usually missing).
// Fallback: a tiny muted looping video fed by a canvas; browsers do not dim the screen during video playback.
let wl=null,nsVideo=null,nsTick=0;
async function keepAwake(){
 try{if('wakeLock' in navigator&&!wl){wl=await navigator.wakeLock.request('screen');wl.addEventListener('release',()=>{wl=null})}}catch{}
 if(!nsVideo){try{const c=document.createElement('canvas');c.width=c.height=16;const x=c.getContext('2d'),v=document.createElement('video');
  v.setAttribute('playsinline','');v.muted=true;v.loop=true;v.style.cssText='position:fixed;left:0;top:0;width:2px;height:2px;opacity:0.01;pointer-events:none';
  x.fillStyle='#000';x.fillRect(0,0,16,16);v.srcObject=c.captureStream(5);document.body.appendChild(v);nsVideo=v;
  setInterval(()=>{x.fillStyle=(nsTick++%2)?'#000':'#020202';x.fillRect(0,0,16,16)},500)}catch{}}   // changing frames keep the stream alive
 if(nsVideo&&nsVideo.paused)nsVideo.play().catch(()=>{})}
document.addEventListener('visibilitychange',()=>{if(!document.hidden)keepAwake()});
document.addEventListener('pointerdown',keepAwake,{passive:true});
keepAwake();
let cityShown=-1,cityLoading=false,mapWant=null;   // mapWant: the map index this page asked the board for, until the board confirms it
// ONE button switches between the two maps. The board is told too, so its flight physics use the same ground.
const MAPS=['lai_chau','night_city'],MAPNAME={lai_chau:'Lai Châu',night_city:'Night City'};let mapSlug=null;   // the board lists /maps in the same (sorted) order as MAPS
const MAPTXT=()=>'Bản đồ: '+(WD.real?(MAPNAME[mapSlug]||'thành phố'):'nông thôn');
$('mw').onclick=async()=>{if(cityLoading)return;
 const next=!WD.real?0:MAPS.indexOf(mapSlug)+1;   // rural -> map 0 -> map 1 ... -> rural
 if(next<=0&&WD.real||next>=MAPS.length){mapSlug=null;setWorld(WD0);mapWant=-1;if(ws&&ws.readyState===1)ws.send('city:rural')}
 else{const slug=MAPS[next];cityLoading=true;$('mw').textContent='Đang tải…';const ok=await loadCity(slug);cityLoading=false;if(ok){mapSlug=slug;mapWant=next;if(ws&&ws.readyState===1)ws.send('city:'+slug)}}
 $('mw').textContent=MAPTXT()};
$('menu').onclick=()=>$('btn').classList.toggle('open');
// fire a tag round from the page too: tap the screen with a second finger, or press Space / Enter (BOOT on the board does the same)
addEventListener('keydown',e=>{if(e.code==='Space'||e.code==='Enter'){if(ws&&ws.readyState===1)ws.send('fire');e.preventDefault()}});
cv.addEventListener('dblclick',()=>{if(ws&&ws.readyState===1)ws.send('fire')});
$('dn').onclick=dayCycle;$('ev').onclick=evtCycle;
$('rt').onclick=()=>{if(GLV)setRetro(!RETRO)};
// Fullscreen hides the browser address bar. Browsers only allow it after a tap, so the first tap on the scene enters it.
function goFull(){const e=document.documentElement;if(document.fullscreenElement)return;const f=e.requestFullscreen||e.webkitRequestFullscreen;if(f)try{f.call(e)}catch{}}
$('fs').onclick=()=>{if(document.fullscreenElement)document.exitFullscreen&&document.exitFullscreen();else goFull()};
let triedFull=false;cv.addEventListener('pointerdown',()=>{if(!triedFull){triedFull=true;goFull()}},{passive:true});

let RS=1;   // render scale: backing pixels per CSS pixel, capped so the canvas never exceeds about 1.1 megapixels
let PIXCAP=1.1e6;   // megapixel cap of the 3D canvas; Night City lowers it (see setWorld)
function resize(){RS=Math.min(devicePixelRatio,Math.sqrt(PIXCAP/Math.max(1,innerWidth*innerHeight)));cv.width=Math.round(innerWidth*RS);cv.height=Math.round(innerHeight*RS);if(typeof glResize==='function')glResize()}addEventListener('resize',resize);resize();

// ---- World (port of World.h; the board and this page must agree exactly) ----
const WD0=(()=>{const clamp=(v,a,b)=>v<a?a:v>b?b:v,sstep=(a,b,x)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t)};
 const imul=Math.imul;
 function hash2(x,y,seed=7){let h=(imul(x|0,374761393)+imul(y|0,668265263)+imul(seed|0,-2048144777))>>>0;h=imul(h^(h>>>13),1274126177)>>>0;return(((h^(h>>>16))>>>0)&0xFFFFFF)/16777215}
 function vnoise(x,y,seed=7){const xi=Math.floor(x),yi=Math.floor(y),fx=x-xi,fy=y-yi,u=fx*fx*(3-2*fx),v=fy*fy*(3-2*fy);const a=hash2(xi,yi,seed),b=hash2(xi+1,yi,seed),c=hash2(xi,yi+1,seed),d=hash2(xi+1,yi+1,seed);return a+(b-a)*u+(c-a)*v+(a-b-c+d)*u*v}
 function fbm(x,y,oct,seed=7){let s=0,a=0.5,f=1;for(let i=0;i<oct;i++){s+=a*vnoise(x*f,y*f,seed+i*13);a*=0.5;f*=2.03}return s}
 function ridged(x,y,oct,seed){let s=0,a=0.5,f=1,w=1;for(let i=0;i<oct;i++){let n=1-Math.abs(2*vnoise(x*f,y*f,seed+i*17)-1);n*=n;n*=w;w=clamp(n*1.6,0,1);s+=n*a;a*=0.5;f*=2.1}return s}
 const PAD_R=22,VALLEY_HALF=260,VALLEY_END_X=200,ROAD_HALF=4.0,VILLAGES=3,ROAD_SPAN=760,RIVER_HALF=5.0,RIVER_DEPTH=1.8,PONDS=3,PARCEL_X=80,PARCEL_Y=60,HEDGE_W=1.4,ROAD_LIMIT=210;
 const valleyCentreY=x=>60*Math.sin(x*0.0021+0.6)+25*Math.sin(x*0.0057+2.1),valleyDist=(x,y)=>{const e=Math.max(0,Math.abs(x)-VALLEY_END_X),s=y-valleyCentreY(x);return Math.sqrt(s*s+e*e)};
 function baseHeight(x,y){const vd=valleyDist(x,y),wall=sstep(VALLEY_HALF*0.9,VALLEY_HALF*3.1,vd);
  const rolling=6*(fbm(x*0.006,y*0.006,3,11)-0.5)+2*(fbm(x*0.03,y*0.03,2,31)-0.5),foothill=sstep(VALLEY_HALF*0.5,VALLEY_HALF*1.2,vd)*70*fbm(x*0.004,y*0.004,3,21);
  const range=ridged(x*0.0021+3,y*0.0021-5,5,41),peaks=wall*wall*(90+640*range),valleyBed=4*(fbm(x*0.002,y*0.002,2,51)-0.5);
  return valleyBed+rolling*(1-wall*0.6)+foothill+peaks}
 const roadCurveY=(id,x)=>id===0?valleyCentreY(x)*0.5-18+14*Math.sin(x*0.011):0;
 const crossRoadX=(id,y)=>id===0?150+14*Math.sin(y*0.017+1):-140+16*Math.sin(y*0.014+2.4);
 function roadDist(x,y,out){const d0=Math.abs(y-roadCurveY(0,x))*0.97,d1=Math.abs(x-crossRoadX(0,y))*0.97,d2=Math.abs(x-crossRoadX(1,y))*0.97;let d=d0,w=0;if(d1<d){d=d1;w=1}if(d2<d){d=d2;w=2}if(out)out.w=w;if(valleyDist(x,y)>ROAD_LIMIT)d=1e6;return d}
 const roadMask=(x,y)=>(1-sstep(ROAD_HALF*0.7,ROAD_HALF*1.25,roadDist(x,y)))*sstep(PAD_R*1.2,PAD_R*2.2,Math.hypot(x,y));
 const riverY=x=>valleyCentreY(x)+125+12*Math.sin(x*0.0085+1)+6*Math.sin(x*0.021),riverDist=(x,y)=>Math.abs(y-riverY(x))*0.99;
 function village(i){const xs=[150,-140,320],x=xs[i],y=i===2?roadCurveY(0,x)+40:(i===0?roadCurveY(0,x)+6:roadCurveY(0,x)-6);return{x,y,houses:i===0?11:(i===1?8:6)}}
 function pond(i){const ox=[-75,70,65],oy=[-60,-65,60],rr=[24,20,18],v=village(i);return{x:v.x+ox[i],y:v.y+oy[i],r:rr[i]}}
 function nearestVillageDist(x,y){let m=1e9;for(let i=0;i<VILLAGES;i++){const v=village(i);m=Math.min(m,Math.hypot(x-v.x,y-v.y))}return m}
 function house(vi,k){const v=village(vi),a=hash2(vi*31+k,5,91)*6.2832,r=14+10*Math.sqrt(k+0.5)+8*hash2(vi,k,17);const h={x:v.x+Math.cos(a)*r,y:v.y+Math.sin(a)*r*0.7};
  for(let it=0;it<4;it++){const o={},rd=roadDist(h.x,h.y,o);if(rd>=10)break;const push=10.5-rd;if(o.w===0)h.y+=(h.y>=roadCurveY(0,h.x)?1:-1)*push;else h.x+=(h.x>=crossRoadX(o.w-1,h.y)?1:-1)*push}
  for(let p=0;p<PONDS;p++){const pd=pond(p);let dx=h.x-pd.x,dy=h.y-pd.y,dd=Math.hypot(dx,dy);const lim=pd.r+12;if(dd<lim){if(dd<1e-3){dx=1;dy=0;dd=1}h.x=pd.x+dx/dd*lim;h.y=pd.y+dy/dd*lim}}
  h.kind=(k%5===4)?1:((k%4===3)?2:0);h.w=h.kind===1?11:(h.kind===2?4.5:7+2*hash2(vi,k,3));h.d=h.kind===1?8:(h.kind===2?4:6+1.5*hash2(vi,k,5));h.wall=hash2(vi,k,23);h.roof=hash2(vi,k,29);h.rot=hash2(vi,k,37)*0.6-0.3;return h}
 function villageMask(x,y){let m=0;for(let i=0;i<VILLAGES;i++){const v=village(i),d=Math.hypot(x-v.x,y-v.y);m=Math.max(m,1-sstep(55,95,d))}return m}
 const FH_X=[-60,250,40,-290],FH_Y=[95,-90,-150,-60],FH_R=[50,60,45,50];
 function flowerHill(x,y){let m=0;for(let i=0;i<4;i++){const d=Math.hypot(x-FH_X[i],y-FH_Y[i]);m=Math.max(m,1-sstep(FH_R[i]*0.45,FH_R[i],d))}return m}
 function shapeHeight(x,y){let h=baseHeight(x,y);h+=flowerHill(x,y)*(9+4*fbm(x*0.03,y*0.03,2,61));const r=Math.hypot(x,y),flat=1-sstep(PAD_R,PAD_R*4.5,r);h=h+(0-h)*flat;const inner=1-sstep(PAD_R*0.95,PAD_R*1.15,r);return h*(1-inner)}
 function waterCarve(x,y){let c=RIVER_DEPTH*(1-sstep(RIVER_HALF,RIVER_HALF+6,riverDist(x,y)));for(let i=0;i<PONDS;i++){const p=pond(i),d=Math.hypot(x-p.x,y-p.y);c=Math.max(c,1.6*(1-sstep(p.r*0.85,p.r*1.35,d)))}return c}
 const terrainHeight=(x,y)=>shapeHeight(x,y)-0.35*roadMask(x,y)-waterCarve(x,y);
 const riverLevel=x=>shapeHeight(x,riverY(x))-RIVER_DEPTH+0.7,pondLevel=i=>{const p=pond(i);return shapeHeight(p.x,p.y)-1.6+0.7};
 const slopeAt=(x,y)=>{const e=2,dx=(terrainHeight(x+e,y)-terrainHeight(x-e,y))/(2*e),dy=(terrainHeight(x,y+e)-terrainHeight(x,y-e))/(2*e);return Math.hypot(dx,dy)};
 function waterDistance(x,y){let d=riverDist(x,y)-RIVER_HALF;for(let i=0;i<PONDS;i++){const p=pond(i);d=Math.min(d,Math.hypot(x-p.x,y-p.y)-p.r)}return d}
 function parcelCrop(bx,by,x,y){const r=hash2(bx,by,83),vd=nearestVillageDist(x,y),vf=valleyDist(x,y);if(vf>VALLEY_HALF*0.62)return r<0.7?0:2;if(vd<260)return r<0.45?1:(r<0.80?2:3);return r<0.35?0:(r<0.60?2:(r<0.85?1:3))}
 const fieldCropAt=(x,y)=>parcelCrop(Math.floor(x/PARCEL_X),Math.floor(y/PARCEL_Y),x,y);
 function onHedge(x,y){let fx=x%PARCEL_X;if(fx<0)fx+=PARCEL_X;let fy=y%PARCEL_Y;if(fy<0)fy+=PARCEL_Y;return fx<HEDGE_W||fx>PARCEL_X-HEDGE_W||fy<HEDGE_W||fy>PARCEL_Y-HEDGE_W}
 // zones: 0 water 1 road 2 village 3 bank 4 flower 5 snow 6 rock 7 forest 8 alpine 9 field 10 meadow
 function zoneAt(x,y,h){if(h===undefined)h=terrainHeight(x,y);const wd=waterDistance(x,y);if(wd<0)return 0;if(roadDist(x,y)<ROAD_HALF*1.9)return 1;if(villageMask(x,y)>0.6)return 2;if(wd<5)return 3;if(flowerHill(x,y)>0.35)return 4;
  const sl=slopeAt(x,y);if(h>430)return 5;if(h>250||sl>0.95)return 6;if(h>95)return 7;if(h>45)return fbm(x*0.01,y*0.01,2,71)>0.5?7:8;
  if(valleyDist(x,y)<VALLEY_HALF*0.9&&h<30&&sl<0.12)return 9;return 10}
 const VT=[[0,1,11,0.1],[0,-1,8,0.55],[0,1,4.5,0.8],[1,-1,3,0.25],[2,1,9,0.6],[0,-1,2.2,0.35],[1,1,6,0.9]],VK=[0,1,2,3,0,4,2];
 function vehicleAt(i,t){const [rid,dir,sp,ph]=VT[i],SP=rid===0?ROAD_SPAN:280;let s=(t*sp*dir+ph*SP*2)%(SP*2);if(s<0)s+=SP*2;const fw=s<SP,u=fw?s:SP*2-s,pos=-SP*0.5+u,off=(dir>0?1:-1)*2.0*(fw?1:-1);
  const pt=a=>rid===0?[a,roadCurveY(0,a)]:[crossRoadX(rid===1?0:1,a),a],p0=pt(pos),p1=pt(pos+(fw?1:-1)),hd=Math.atan2(p1[1]-p0[1],p1[0]-p0[0]);return{x:p0[0]-Math.sin(hd)*off,y:p0[1]+Math.cos(hd)*off,heading:hd,speed:sp,kind:VK[i]}}
 return{terrainHeight,zoneAt,roadDist,roadMask,village,house,villageMask,flowerHill,valleyDist,valleyCentreY,vehicleAt,hash2,fbm,slopeAt,waterDistance,riverY,riverDist,riverLevel,pondLevel,pond,fieldCropAt,onHedge,roadCurveY,crossRoadX,VILLAGES,PONDS,VEHICLES:7,PAD_R,ROAD_HALF,RIVER_HALF,PARCEL_X,PARCEL_Y,ROAD_LIMIT}})();
// ---- Real-map world: same interface as WD (the rule-based world) so the renderer is shared. Built from a city pack (see tools/build_city.py). ----
function makeRealWorld(P){
 const clamp=(v,a,b)=>v<a?a:v>b?b:v,sstep=(a,b,x)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t)};
 const G=P.grid,half=P.half,step=2*half/(G-1),H=P.h,HS=P.hs||1;
 const hash2=(x,y,seed=7)=>{let h=(Math.imul(x|0,374761393)+Math.imul(y|0,668265263)+Math.imul(seed|0,-2048144777))>>>0;h=Math.imul(h^(h>>>13),1274126177)>>>0;return(((h^(h>>>16))>>>0)&0xFFFFFF)/16777215};
 function vnoise(x,y,seed=7){const xi=Math.floor(x),yi=Math.floor(y),fx=x-xi,fy=y-yi,u=fx*fx*(3-2*fx),v=fy*fy*(3-2*fy);const a=hash2(xi,yi,seed),b=hash2(xi+1,yi,seed),c=hash2(xi,yi+1,seed),d=hash2(xi+1,yi+1,seed);return a+(b-a)*u+(c-a)*v+(a-b-c+d)*u*v}
 const fbm=(x,y,oct,seed=7)=>{let s=0,a=0.5,f=1;for(let i=0;i<oct;i++){s+=a*vnoise(x*f,y*f,seed+i*13);a*=0.5;f*=2.03}return s};
 // ---- height: bilinear on the pack's grid, plus fine noise so the 47 m lattice does not look like facets; outside the pack it blends to a flat plain ----
 const FADE=P.fade||0,fadeK=(x,y)=>{if(!FADE)return 1;const d=Math.max(Math.abs(x)-half,Math.abs(y)-half,0);return Math.max(0,1-d/FADE)};   // outside the pack the ground sinks to 0 over FADE metres (instead of the edge row repeated for kilometres)
 function gridAt(x,y){const gx=clamp((x+half)/step,0,G-1.001),gy=clamp((y+half)/step,0,G-1.001),i=Math.floor(gx),j=Math.floor(gy),fx=gx-i,fy=gy-j;
  const h00=H[j*G+i],h10=H[j*G+i+1],h01=H[(j+1)*G+i],h11=H[(j+1)*G+i+1];return(h00+(h10-h00)*fx+(h01-h00)*fy+(h00-h10-h01+h11)*fx*fy)/HS*fadeK(x,y)}
 const inside=(x,y)=>Math.abs(x)<=half&&Math.abs(y)<=half;
 // ---- vector features, indexed in a coarse grid for fast distance queries ----
 const CELL=200,NC=Math.ceil(2*half/CELL)+1,idx=(x,y)=>{const i=Math.floor((x+half)/CELL),j=Math.floor((y+half)/CELL);return(i<0||j<0||i>=NC||j>=NC)?-1:j*NC+i};
 const segGrid=new Map(),addSeg=(kind,ax,ay,bx,by,w,id)=>{const i0=Math.floor((Math.min(ax,bx)-w+half)/CELL),i1=Math.floor((Math.max(ax,bx)+w+half)/CELL),j0=Math.floor((Math.min(ay,by)-w+half)/CELL),j1=Math.floor((Math.max(ay,by)+w+half)/CELL);
  for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++){if(i<0||j<0||i>=NC||j>=NC)continue;const k=j*NC+i;let a=segGrid.get(k);if(!a){a=[];segGrid.set(k,a)}a.push({kind,ax,ay,bx,by,w,id})}};
 const roads=P.roads,rivers=P.rivers;
 roads.forEach((r,ri)=>{for(let k=0;k<r.p.length-1;k++)addSeg(0,r.p[k][0],r.p[k][1],r.p[k+1][0],r.p[k+1][1],r.w,ri)});
 rivers.forEach((r,ri)=>{for(let k=0;k<r.p.length-1;k++)addSeg(1,r.p[k][0],r.p[k][1],r.p[k+1][0],r.p[k+1][1],r.w,ri)});
 const dseg=(x,y,s)=>{const dx=s.bx-s.ax,dy=s.by-s.ay,l2=dx*dx+dy*dy;let t=l2?((x-s.ax)*dx+(y-s.ay)*dy)/l2:0;t=clamp(t,0,1);return Math.hypot(x-(s.ax+dx*t),y-(s.ay+dy*t))};
 function nearest(kind,x,y){const k=idx(x,y);if(k<0)return{d:1e6,w:0};const a=segGrid.get(k);let d=1e6,w=0;if(a)for(const s of a)if(s.kind===kind){const dd=dseg(x,y,s)-s.w*0.5;if(dd<d){d=dd;w=s.w}}return{d,w}}
 const roadD=(x,y)=>nearest(0,x,y),riverD=(x,y)=>nearest(1,x,y);
 // lakes: polygons with a water level. Residential areas: polygons. Both tested with point-in-polygon, indexed by bounding box.
 const pip=(x,y,Pp)=>{let c=false;for(let i=0,j=Pp.length-1;i<Pp.length;j=i++){const a=Pp[i],b=Pp[j];if(((a[1]>y)!==(b[1]>y))&&(x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]))c=!c}return c};
 const lakes=P.lakes.map(L=>{let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(const q of L.p){x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])}return{p:L.p,lv:L.lv,x0,x1,y0,y1}});
 const areas={residential:[],forest:[],grass:[],pwood:[],pgrass:[],pbare:[],pplaza:[]},AK={park_wood:'pwood',park_grass:'pgrass',park_terrace:'pgrass',park_bare:'pbare',plaza:'pplaza',residential:'residential',forest:'forest',wood:'forest',meadow:'grass',farmland:'grass',orchard:'grass',farmyard:'grass',grass:'grass'};
 for(const L of P.land){const t=areas[AK[L.k]];if(!t)continue;let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(const q of L.p){x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])}t.push({p:L.p,x0,x1,y0,y1})}
 const inAreas=(arr,x,y)=>{for(const a of arr)if(x>=a.x0&&x<=a.x1&&y>=a.y0&&y<=a.y1&&pip(x,y,a.p))return true;return false};
 const lakeAt=(x,y)=>{for(const l of lakes)if(x>=l.x0&&x<=l.x1&&y>=l.y0&&y<=l.y1&&pip(x,y,l.p))return l;return null};
 // ---- height with the pack's hollows for lakes already baked in; roads are cut slightly into the ground ----
 const ROAD_CUT=0.25;
 function terrainHeight(x,y){const lk=lakeAt(x,y);if(lk)return lk.lv;let h=gridAt(x,y);
  // fine relief (2-3 m) adds natural variation between lattice nodes; fades out on flat built-up land
  // no fine relief: the board's flight model uses the bare grid, so extra noise here (-2..+1.6 m) buried the drone wherever it was positive
  const ro=roadD(x,y);if(ro.d<4)h-=ROAD_CUT*(1-sstep(0,4,ro.d));
  return h}
 const slopeAt=(x,y)=>{const e=3,dx=(terrainHeight(x+e,y)-terrainHeight(x-e,y))/(2*e),dy=(terrainHeight(x,y+e)-terrainHeight(x,y-e))/(2*e);return Math.hypot(dx,dy)};
 const SEA=P.sea===undefined?null:P.sea;   // height of the sea surface above the pack's base, or null (no sea)
 function waterDistance(x,y){const l=lakeAt(x,y);if(l)return-1;if(SEA!==null&&gridAt(x,y)<=SEA+0.05)return-1;const r=riverD(x,y);return Math.min(r.d-1,40)}
 const roadDist=(x,y)=>roadD(x,y).d+3,    // callers compare against ROAD_HALF(=4): the real road width is already subtracted, so this equals "distance from the carriageway edge" + 3
       roadMask=(x,y)=>{const d=roadD(x,y).d;return 1-sstep(0,2,d)};
 const ROAD_HALF=4;
 const villageMask=(x,y)=>inAreas(areas.residential,x,y)?1:0;
 // ---- ground zones, same ids as the rule world: 0 water 1 road 2 village 3 bank 4 flower 5 snow 6 rock 7 forest 8 alpine 9 field 10 meadow ----
 const WD_CYBER=P.theme==='cyber';
 function zoneAt(x,y,h){if(h===undefined)h=terrainHeight(x,y);
  if(lakeAt(x,y))return 0;if(SEA!==null&&gridAt(x,y)<=SEA+0.05)return 0;if(SEA!==null&&gridAt(x,y)<SEA+1.6)return 3;   // shore: a 1.6 m high band above the sea is bank (sand / quay)
  const rv=riverD(x,y);if(rv.d<0)return 0;
  const sa=SG.length?siteAt(x,y):null;if(sa)return {track:15,field:16,dirt:13,market_street:17,plaza_tiles:14,plaza_band:18,garden:19,paving:14,court:20}[sa]||14;
  const ro=roadD(x,y);if(ro.d<0.3)return 1;
  if(villageMask(x,y))return 2;
  if(rv.d<4||(()=>{for(const l of lakes){if(x<l.x0-6||x>l.x1+6||y<l.y0-6||y>l.y1+6)continue;for(let i=0;i<l.p.length;i+=2)if(Math.hypot(x-l.p[i][0],y-l.p[i][1])<5)return true}return false})())return 3;
  if(inAreas(areas.pplaza,x,y))return 14;   // paved plaza (park crest, monument terrace)
  if(WD_CYBER)return slopeAt(x,y)>0.9?6:(Math.floor(x/18)+Math.floor(y/18))&1?9:10;   // cyber city: paving in a faint chequer, rock only on steep ground
  const sl=slopeAt(x,y);if(h>1050)return 5;if(sl>0.85)return 6;
  if(inAreas(areas.pwood,x,y))return 11;   // park wood: dense
  if(inAreas(areas.pbare,x,y))return 13;   // bare earth
  if(inAreas(areas.pgrass,x,y))return 12;  // park grass with planted young trees
  if(inAreas(areas.forest,x,y))return 7;
  if(sl<0.2&&inAreas(areas.grass,x,y))return 9;
  if(h>600)return fbm(x*0.004,y*0.004,2,71)>0.45?7:8;
  return sl<0.28?9:10}
 // ---- buildings from OSM ----
 const B=P.buildings.map(b=>({x:b[0],y:b[1],w:b[2],d:b[3],rot:b[4],lv:b[5],ty:b[6]===undefined?-1:b[6],top:b[7]})).filter(b=>{const c=Math.cos(b.rot),s=Math.sin(b.rot),hw=b.w/2+1,hd=b.d/2+1;
  for(const q of[[0,0],[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,-hd],[0,hd],[-hw,0],[hw,0]]){const x=b.x+q[0]*c-q[1]*s,y=b.y+q[0]*s+q[1]*c;if(lakeAt(x,y))return false;const rv=riverD(x,y);if(rv.d<2)return false;const ro=roadD(x,y);if(ro.d<0.5)return false}return true});
 const bg=new Map();B.forEach((b,i)=>{const k=Math.floor((b.x+half)/300)+':'+Math.floor((b.y+half)/300);let a=bg.get(k);if(!a){a=[];bg.set(k,a)}a.push(i)});
 const LMK=P.landmarks||[],houseAt=i=>{const b=B[i],lm=b.ty===5?LMK.find(l=>Math.hypot(l.x-b.x,l.y-b.y)<30+Math.max(b.w,b.d)/2):null;return{x:b.x,y:b.y,w:b.w,d:b.d,rot:b.rot,ty:b.ty,top:b.top,lmk:lm?lm.k:'',kind:b.w*b.d>150?1:(b.w*b.d<25?2:0),lv:lm?lm.lv:b.lv,wall:hash2(i,1,23),roof:hash2(i,1,29)}};
 // ---- zero-based API shape the renderer expects ----
 const vehicles=[];   // cars patrol the longest real roads
 const longRoads=roads.map((r,i)=>{let L=0;for(let k=0;k<r.p.length-1;k++)L+=Math.hypot(r.p[k+1][0]-r.p[k][0],r.p[k+1][1]-r.p[k][1]);return{i,L,w:r.w}}).filter(r=>r.w>=5).sort((a,b)=>b.L-a.L).slice(0,10);
 const VK=[0,1,2,3,0,4,2,0,1,0],VSP=[11,8,4.5,3,9,2.2,6,10,7,8];
 const roadLen=r=>{const a=[0];for(let k=0;k<r.p.length-1;k++)a.push(a[k]+Math.hypot(r.p[k+1][0]-r.p[k][0],r.p[k+1][1]-r.p[k][1]));return a};
 const RL=longRoads.map(lr=>({r:roads[lr.i],cum:roadLen(roads[lr.i])}));
 function vehicleAt(i,t){if(!RL.length)return{x:0,y:0,heading:0,speed:0,kind:0};const R=RL[i%RL.length],L=R.cum[R.cum.length-1],sp=VSP[i%VSP.length],dir=(i%2)?-1:1,ph=hash2(i,3,5);
  let s=(t*sp+ph*L*2)%(L*2);const fw=s<L,u=fw?s:L*2-s;let k=1;while(k<R.cum.length-1&&R.cum[k]<u)k++;const a=R.r.p[k-1],b=R.r.p[k],seg=R.cum[k]-R.cum[k-1]||1,f=(u-R.cum[k-1])/seg;
  const x=a[0]+(b[0]-a[0])*f,y=a[1]+(b[1]-a[1])*f;let hd=Math.atan2(b[1]-a[1],b[0]-a[0]);if(!fw)hd+=Math.PI;const off=1.6;return{x:x-Math.sin(hd)*off,y:y+Math.cos(hd)*off,heading:hd,speed:sp,kind:VK[i%VK.length]}}
 const water={};
 const riverPts=rivers.map(r=>r.p);
 const SG=(P.siteground||[]).map(g=>{const pts=g.p||g.outer;let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(const q of pts){x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);y0=Math.min(y0,q[1]);y1=Math.max(y1,q[1])}return{...g,x0,x1,y0,y1}});
 const siteAt=(x,y)=>{let r=null;for(const g of SG){if(x<g.x0||x>g.x1||y<g.y0||y>g.y1)continue;if(g.k==='track'){if(pip(x,y,g.outer)&&!pip(x,y,g.inner))r='track'}else if(pip(x,y,g.p))r=g.k}return r};
 const houseNear=(x,y,r)=>{const gx=Math.floor((x+half)/300),gy=Math.floor((y+half)/300);for(let i=-1;i<=1;i++)for(let j=-1;j<=1;j++){const a=bg.get((gx+i)+':'+(gy+j));if(a)for(const k of a){const b=B[k];if(Math.abs(b.x-x)<b.w/2+b.d/2+r&&Math.abs(b.y-y)<b.w/2+b.d/2+r)return true}}return false};
 return{real:true,rev:P.rev,props:P.props||[],sea:SEA,base:P.base||0,overSea:(x,y)=>SEA!==null&&gridAt(x,y)<=SEA+0.05,cyber:P.theme==='cyber',houseNear,siteAt,sites:P.sites||[],events:P.events||[],start:P.start||[0,0],lvplants:P.lvplants||[],inLamVien:(x,y)=>{const O=P.lamvien&&P.lamvien.outline;if(!O)return false;let c=false;for(let i=0,j=O.length-1;i<O.length;j=i++){const a=O[i],q=O[j];if((a[1]>y)!==(q[1]>y)&&x<(q[0]-a[0])*(y-a[1])/(q[1]-a[1])+a[0])c=!c}return c},name:P.name,credit:P.credit,half,terrainHeight,zoneAt,roadDist,roadMask,villageMask,slopeAt,waterDistance,hash2,fbm,vehicleAt,
  roads,rivers,lakes,buildings:B,houseAt,bld:bg,treerows:P.treerows||[],
  flowerHill:()=>0,valleyDist:(x,y)=>0,onHedge:()=>false,fieldCropAt:(x,y)=>Math.floor(hash2(Math.floor(x/60),Math.floor(y/60),83)*4),
  village:i=>({x:0,y:0,houses:0}),house:()=>({}),VILLAGES:0,pond:()=>({x:0,y:0,r:1}),PONDS:0,VEHICLES:Math.min(10,Math.max(0,RL.length*1)),PAD_R:22,ROAD_HALF,RIVER_HALF:4,PARCEL_X:60,PARCEL_Y:60,ROAD_LIMIT:1e9,
  riverY:x=>0,riverLevel:x=>0,pondLevel:i=>0,roadCurveY:x=>0,crossRoadX:(i,y)=>0,lakeAt,riverD,roadD,gridAt}}

let WD=WD0;   // the active world: the rule-based one by default, a real-map world after a city is chosen
let terrainRaw=WD.terrainHeight;
const HC=new Map();
function latH(x,y,C){const k=C*1e9+Math.round(x/C)*40000+Math.round(y/C);let v=HC.get(k);if(v===undefined){v=terrainRaw(x,y);if(HC.size>260000)HC.clear();HC.set(k,v)}return v}
const PH=new Map();
function terrainH(x,y){const k=Math.round(x*4)*200003+Math.round(y*4);let v=PH.get(k);if(v===undefined){v=terrainRaw(x,y);if(PH.size>300000)PH.clear();PH.set(k,v)}return v}
let cam={x:0,y:-6,z:3,yaw:0},gridOn=localStorage.getItem('grid')!=='0';
// world: x east, y north, z up. chase camera sits behind the drone along its heading.
const CAM_UP=3.6;   // camera height above the drone: raising it moves the drone lower on the screen (3.6 m -> about 70% down). Practice.h uses the same value.
const TILT=0.22,NEAR=0.3; // camera looks down by TILT rad
function toCam(p,c){const dx=p[0]-c.x,dy=p[1]-c.y,dz=p[2]-c.z,cs=Math.cos(-c.yaw),sn=Math.sin(-c.yaw);
 const rx=dx*cs-dy*sn,depth=dx*sn+dy*cs;   // depth = distance along the camera heading
 return[rx,dz*Math.cos(TILT)+depth*Math.sin(TILT),depth*Math.cos(TILT)-dz*Math.sin(TILT)]} // [right, up, forward]
const CYF=0.40;
function toScreen(q,W,H){const f=H*0.9;return[W/2+q[0]/q[2]*f,H*CYF-q[1]/q[2]*f,q[2]]}
function project(p,c,W,H){const q=toCam(p,c);return q[2]<NEAR?null:toScreen(q,W,H)}
function line3(a,b,c,W,H,col,w){let A=toCam(a,c),B=toCam(b,c);if(A[2]<NEAR&&B[2]<NEAR)return;
 if(A[2]<NEAR){const t=(NEAR-A[2])/(B[2]-A[2]);A=[A[0]+(B[0]-A[0])*t,A[1]+(B[1]-A[1])*t,NEAR]}
 else if(B[2]<NEAR){const t=(NEAR-B[2])/(A[2]-B[2]);B=[B[0]+(A[0]-B[0])*t,B[1]+(A[1]-B[1])*t,NEAR]}
 const a2=toScreen(A,W,H),b2=toScreen(B,W,H);g.strokeStyle=col;g.lineWidth=w;g.beginPath();g.moveTo(a2[0],a2[1]);g.lineTo(b2[0],b2[1]);g.stroke()}

// ---------- Ground colours: each ZONE has a narrow palette; variety inside a zone is only a small change of tone ----------
// zones: 0 water 1 road 2 village 3 bank 4 flower 5 snow 6 rock 7 forest 8 alpine 9 field 10 meadow
const ZCOL=[[58,110,150],[168,140,98],[142,138,86],[118,128,78],[110,152,76],[238,242,248],[122,116,108],[40,86,50],[96,140,70],[100,146,62],[92,134,64],[44,82,52],[122,132,78],[150,126,92],[176,170,160],[128,62,56],[104,128,74],[160,152,140],[150,138,104],[88,126,72],[70,112,108]];   // 11 park wood, 12 park grass (dry olive), 13 bare earth, 14 paved plaza
const CROP=[[92,134,64],[186,164,84],[106,148,66],[122,96,66]];   // meadow, wheat, green crop, ploughed (only used inside a field parcel)
const SKY=[143,183,214];
function shade(c,light,fadeMix){let r=c[0]*light,g=c[1]*light,b=c[2]*light;r+=(SKY[0]-r)*fadeMix;g+=(SKY[1]-g)*fadeMix;b+=(SKY[2]-b)*fadeMix;return`rgb(${r|0},${g|0},${b|0})`}
const styleCache=new Map();
function style(col,l,h){const k=(col[0]|0)*1e9+(col[1]|0)*1e6+(col[2]|0)*1e3+Math.round(l*20)*40+Math.round(h*40);let v=styleCache.get(k);if(!v){v=shade(col,Math.round(l*20)/20,Math.round(h*40)/40);if(styleCache.size>6000)styleCache.clear();styleCache.set(k,v)}return v}
// ---- Ground colour is a function of POSITION, never of the cell that happens to be drawn. ----
// It is defined on a fixed 9 m lattice (the finest cell). A coarse cell shows the AVERAGE of the lattice colours it covers, so moving between
// detail levels only blurs the image: the average of the same lattice samples can change smoothly but never jumps to another land use.
const LAT=9,LC=new Map();
const ZCY=[[16,40,70],[40,34,58],[46,38,66],[60,84,52],[70,104,56],[150,160,190],[84,78,96],[44,86,50],[56,96,56],[78,120,60],[68,108,54],[40,84,54],[70,104,60],[96,92,86],[120,116,124],[110,70,80],[64,104,64],[112,108,120],[100,96,118],[60,100,70],[54,96,92]];
function latColour(ix,iy){const k=ix*100003+iy;let v=LC.get(k);if(v)return v;
 const cx=(ix+0.5)*LAT,cy=(iy+0.5)*LAT,hm=(latH(ix*LAT,iy*LAT,LAT)+latH((ix+1)*LAT,iy*LAT,LAT)+latH((ix+1)*LAT,(iy+1)*LAT,LAT)+latH(ix*LAT,(iy+1)*LAT,LAT))/4,z=WD.zoneAt(cx,cy,hm);let col=(WD.cyber?ZCY:ZCOL)[z].slice();
 if(WD.cyber){const f=WD.fbm(cx*0.03,cy*0.03,2,5),m=0.86+f*0.3;col=[col[0]*m,col[1]*m,col[2]*m];
  if(z===0){const w1=WD.fbm(cx*0.018,cy*0.018,3,53),w2=WD.fbm(cx*0.06+9,cy*0.06-4,2,59);col=[14+20*w1+10*w2,58+42*w1+18*w2,102+36*w1+16*w2]}   // water: deep blue to shallow teal in patches
  if(z!==0&&z!==1&&z!==3){const pa=WD.fbm(cx*0.012,cy*0.012,3,23),pb=WD.fbm(cx*0.02+40,cy*0.02-17,2,31);   // grey / white patches (concrete, ash) and rust patches
   if(pa>0.58){const t=Math.min(1,(pa-0.58)/0.1),g=150+60*WD.fbm(cx*0.08,cy*0.08,2,37);col=[col[0]+(g-col[0])*t*0.9,col[1]+(g-col[1])*t*0.9,col[2]+(g+8-col[2])*t*0.9]}
   else if(pb>0.63){const t=Math.min(1,(pb-0.63)/0.08);col=[col[0]+(170-col[0])*t*0.7,col[1]+(92-col[1])*t*0.7,col[2]+(62-col[2])*t*0.7]}}
  // outside the city: desert. Past the pack's edge (|x| or |y| beyond 0.86 of the half size) the ground blends to sand with dunes (a low-frequency noise)
  const ed=Math.max(Math.abs(cx),Math.abs(cy))/WD.half,dt=Math.min(1,Math.max(0,(ed-0.86)/0.14));
  if(dt>0&&(z!==0||ed>1.0)){const du=WD.fbm(cx*0.006,cy*0.006,3,41),sand=[214+30*du,164+24*du,98+16*du];col=[col[0]+(sand[0]-col[0])*dt,col[1]+(sand[1]-col[1])*dt,col[2]+(sand[2]-col[2])*dt]}}
 else if(z===9){const crop=WD.fieldCropAt(cx,cy);col=CROP[crop].slice();
  if(crop===1||crop===2||crop===3){const rows=crop===3?2.6:3.4,along=WD.hash2(Math.floor(cx/WD.PARCEL_X),Math.floor(cy/WD.PARCEL_Y),5)<0.5,m=Math.floor((along?cx:cy)/rows)%2?0.93:1.05;col=[col[0]*m,col[1]*m,col[2]*m]}}
 else if(z===4){const f=WD.fbm(cx*0.08,cy*0.08,2,4);col=[104+f*34,150+f*26,72+f*16]}
 else if(z===2){const f=WD.fbm(cx*0.09,cy*0.09,2,6),t=f>0.52?0:1;col=t?[126,146,84]:[150,134,98]}
 else if(z===7){const f=WD.fbm(cx*0.05,cy*0.05,2,3);col=[col[0]*(0.88+f*0.3),col[1]*(0.9+f*0.28),col[2]*(0.88+f*0.24)]}
 else if(z===6){const f=WD.fbm(cx*0.02,cy*0.02,3,8),f2=WD.fbm(cx*0.11,cy*0.11,2,9),m1=0.78+f*0.4+(f2-0.5)*0.25;col=[col[0]*m1,col[1]*m1*0.99,col[2]*m1*0.97]}
 else if(z===5){const f=WD.fbm(cx*0.02,cy*0.02,2,8);col=[col[0]*(0.95+f*0.07),col[1]*(0.95+f*0.07),col[2]*(0.97+f*0.05)]}
 else if(z===10||z===8){const f=WD.fbm(cx*0.05,cy*0.05,2,3),m1=0.93+f*0.16;col=[col[0]*m1,col[1]*m1,col[2]*m1]}
 const sp=WD.start||[0,0],rr=Math.hypot(cx-sp[0],cy-sp[1]);if(rr<WD.PAD_R*1.6){const t=(WD.real?0.35:1)*(1-Math.min(1,Math.max(0,(rr-WD.PAD_R)/(WD.PAD_R*0.6))));col=[col[0]+(150-col[0])*t,col[1]+(150-col[1])*t,col[2]+(140-col[2])*t]}
 const j=0.97+0.06*WD.hash2(ix,iy,12);col=[col[0]*j,col[1]*j,col[2]*j];
 if(LC.size>300000)LC.clear();LC.set(k,col);return col}
const CC=new Map();
function cellInfo(x0,y0,C,hm){const k=C*1e9+Math.round(x0/C)*40000+Math.round(y0/C);let v=CC.get(k);if(v)return v;
 const i0=Math.floor(x0/LAT+1e-6),j0=Math.floor(y0/LAT+1e-6),n=Math.max(1,Math.round(C/LAT));let r=0,g2=0,b=0,cnt=0;
 // a coarse cell averages up to 6x6 evenly spread lattice samples (enough to be stable, cheap enough to build once)
 const m=Math.min(n,6);for(let a=0;a<m;a++)for(let c=0;c<m;c++){const col=latColour(i0+Math.floor((a+0.5)*n/m),j0+Math.floor((c+0.5)*n/m));r+=col[0];g2+=col[1];b+=col[2];cnt++}
 v={zone:0,col:[r/cnt,g2/cnt,b/cnt]};if(CC.size>120000)CC.clear();CC.set(k,v);return v}

// A strip is drawn as a polygon of real width along a curve, so a road is exactly as wide as it is in the physics: 8 m.
// ---- Features on the ground are emitted into the same depth buckets as the ground cells (see drawWorld): painter's order, nothing is tested by rays ----
const RIB=new Map();
// Horizontal edges are cached per feature; the heights are filled lazily per detail ring, on the surface that ring actually draws (+ a small lift).
function ribbonGeom(key,pts,half){let v=RIB.get(key);if(v)return v;const n=pts.length,L=new Float64Array(n*3),R=new Float64Array(n*3);
 for(let i=0;i<n;i++){const p0=pts[Math.max(0,i-1)],p1=pts[Math.min(n-1,i+1)];let dx=p1[0]-p0[0],dy=p1[1]-p0[1];const l=Math.hypot(dx,dy)||1;dx/=l;dy/=l;const nx=-dy*half,ny=dx*half;
  L[i*3]=pts[i][0]+nx;L[i*3+1]=pts[i][1]+ny;R[i*3]=pts[i][0]-nx;R[i*3+1]=pts[i][1]-ny}
 v={n,L,R,ring:[null,null,null,null]};if(RIB.size>600)RIB.clear();RIB.set(key,v);return v}
// A strip segment is cut into pieces no longer than about half a cell of its ring. Each piece is filed in the depth slot of ITS OWN position, so a ground cell that is nearer
// than that piece can never be drawn over the far end of a long segment (the cause of road pieces that blinked dark and light).
function ribSub(v,ri,k,lift){let r=v.ring[ri];if(!r)r=v.ring[ri]=[];let u=r[k];if(u)return u;
 const C=RINGS[ri].cell,ax=v.L[k*3],ay=v.L[k*3+1],bx=v.L[k*3+3],by=v.L[k*3+4],len=Math.hypot(bx-ax,by-ay),m=Math.max(1,Math.ceil(len/(C*0.5))),L=new Float64Array((m+1)*3),R=new Float64Array((m+1)*3),lf=lift+C*0.012;
 for(let t=0;t<=m;t++){const f=t/m,lx=v.L[k*3]+(v.L[k*3+3]-v.L[k*3])*f,ly=v.L[k*3+1]+(v.L[k*3+4]-v.L[k*3+1])*f,rx=v.R[k*3]+(v.R[k*3+3]-v.R[k*3])*f,ry=v.R[k*3+1]+(v.R[k*3+4]-v.R[k*3+1])*f;
  L[t*3]=lx;L[t*3+1]=ly;L[t*3+2]=drawnH(lx,ly,ri)+lf;R[t*3]=rx;R[t*3+1]=ry;R[t*3+2]=drawnH(rx,ry,ri)+lf}
 return r[k]={m,L,R}}
function ringOfPoint(x,y){const dist=Math.hypot(x-cellD[0],y-cellD[1]);let ri=0;while(ri<RINGS.length&&dist>RINGS[ri].rad)ri++;return ri}
function ribbonEmit(layer,key,pts,half,fill,lift){if(pts.length<2)return;const gm=ribbonGeom(key,pts,half),L0=gm.L,R0=gm.R;
 for(let k=0;k<gm.n-1;k++){const mx=(L0[k*3]+R0[k*3]+L0[k*3+3]+R0[k*3+3])/4,my=(L0[k*3+1]+R0[k*3+1]+L0[k*3+4]+R0[k*3+4])/4,ri=ringOfPoint(mx,my);if(ri>=RINGS.length)continue;
  const u=ribSub(gm,ri,k,lift);for(let t=0;t<u.m;t++){const sx=(u.L[t*3]+u.R[t*3]+u.L[t*3+3]+u.R[t*3+3])/4,sy=(u.L[t*3+1]+u.R[t*3+1]+u.L[t*3+4]+u.R[t*3+4])/4;emit(sx,sy,{t:5,layer,fill,L:u.L,R:u.R,k:t})}}}
const CL=new Map();
function centreLine(kind,a0,a1,step){const k=kind+':'+a0+':'+a1;let v=CL.get(k);if(v)return v;const pts=[];
 for(let a=a0;a<=a1;a+=step){let p;if(kind==='main')p=[a,WD.roadCurveY(0,a)];else if(kind==='river')p=[a,WD.riverY(a)];else p=[WD.crossRoadX(kind==='c1'?0:1,a),a];
  if(kind!=='river'&&WD.valleyDist(p[0],p[1])>WD.ROAD_LIMIT)continue;   // roads stay on the valley floor, they never climb the mountains
  pts.push(p)}
 if(CL.size>200)CL.clear();CL.set(k,pts);return pts}
function ribbonSegs(layer,key,pts,half,fill,lift){ribbonEmit(layer,key,pts,half,fill,lift)}

// ---- Real map: every OSM road/waterway segment becomes ribbon strips in the same depth buckets; lakes become polygons ----
const RRC=new Map();   // chopped, cached polylines: key = feature id, value = world-space strip geometry
function realRibbon(layer,key,pts,half,fill,lift){ribbonEmit(layer,key,pts,half,fill,lift)}
function densify(p,maxStep){const out=[];for(let k=0;k<p.length-1;k++){const ax=p[k][0],ay=p[k][1],bx=p[k+1][0],by=p[k+1][1],n=Math.max(1,Math.ceil(Math.hypot(bx-ax,by-ay)/maxStep));for(let i=0;i<n;i++)out.push([ax+(bx-ax)*i/n,ay+(by-ay)*i/n])}out.push(p[p.length-1]);return out}
function drawRealLinear(d,R){
 const dust=shade([176,150,108],1,0.05),verge=shade([112,138,74],0.95,0.06),asph=shade([128,126,120],1,0.05),water=shade([62,118,160],1,0.1),bank=shade([122,112,84],0.9,0.15);
 for(let ri=0;ri<WD.roads.length;ri++){const r=WD.roads[ri];let near=false;for(const q of r.p)if(Math.abs(q[0]-d[0])<R&&Math.abs(q[1]-d[1])<R){near=true;break}if(!near)continue;
  const key='R'+ri;let pts=RRC.get(key);if(!pts){pts=densify(r.p,14);RRC.set(key,pts)}
  const big=r.w>=7,half=Math.max(1.6,r.w*0.5);
  if(big){realRibbon(3,key+'v',pts,half+1.4,verge,0.015);realRibbon(4,key+'d',pts,half,asph,0.04);realRibbon(5,key+'u',pts,0.18,'rgba(250,250,240,0.55)',0.06)}   // centre line on main roads
  else{realRibbon(3,key+'v',pts,half+1.0,verge,0.015);realRibbon(4,key+'d',pts,half,dust,0.04)}}
 for(let ri=0;ri<WD.rivers.length;ri++){const r=WD.rivers[ri];const key='W'+ri;let pts=RRC.get(key);if(!pts){pts=densify(r.p,12);RRC.set(key,pts)}realRibbon(0,key+'b',pts,r.w*0.5+1.2,bank,0.02);realRibbon(1,key+'w',pts,r.w*0.5,water,0.04)}
 }
function drawLakeItem(li){const l=WD.lakes[li],water=shade([62,118,160],1,0.08),bank=shade([122,112,84],0.9,0.1),z=WD.terrainHeight((l.x0+l.x1)/2,(l.y0+l.y1)/2);
 const ring=(f,col,lift)=>{let ok=true;const cx=(l.x0+l.x1)/2,cy=(l.y0+l.y1)/2;const sc=l.p.map(q=>{const x=cx+(q[0]-cx)*f,y=cy+(q[1]-cy)*f,t=project([x,y,terrainH(x,y)+lift+0.4],cam,cv.width,cv.height);if(!t)ok=false;return t});if(!ok)return;g.fillStyle=col;g.beginPath();sc.forEach((q,k)=>k?g.lineTo(q[0],q[1]):g.moveTo(q[0],q[1]));g.closePath();g.fill()};
 ring(1.04,bank,0.03);ring(1.0,water,0.05)}
function drawLinear(d,R){if(WD.real){drawRealLinear(d,R);return}
 const STEP=12,gx=Math.floor(d[0]/60)*60,gy=Math.floor(d[1]/60)*60,x0=Math.floor((gx-R)/STEP)*STEP,x1=gx+R,y0=Math.floor((gy-R)/STEP)*STEP,y1=gy+R,cellK=gx+':'+gy;
 const dust=shade([176,150,108],1,0.05),verge=shade([112,138,74],0.95,0.06),bank=shade([122,112,84],0.9,0.15),water=shade([62,118,160],1,0.1);
 {const pts=centreLine('river',x0,x1,STEP);ribbonSegs(0,'rb'+cellK,pts,WD.RIVER_HALF+0.4,bank,0.02);ribbonSegs(1,'rw'+cellK,pts,WD.RIVER_HALF-0.2,water,0.04);ribbonSegs(2,'rs'+cellK,pts,1.4,'rgba(190,226,244,0.28)',0.06)}
 for(let i=0;i<WD.PONDS;i++){const p=WD.pond(i);if(Math.hypot(p.x-d[0],p.y-d[1])<=R+40)emit(p.x,p.y,{t:6,i})}
 for(const kind of['main','c1','c2']){const pts=kind==='main'?centreLine('main',x0,x1,STEP):centreLine(kind,y0,y1,STEP);if(pts.length<2)continue;
  ribbonSegs(3,kind+'v'+cellK,pts,WD.ROAD_HALF+1.6,verge,0.015);ribbonSegs(4,kind+'d'+cellK,pts,WD.ROAD_HALF,dust,0.04);ribbonSegs(5,kind+'u'+cellK,pts,0.45,'rgba(120,98,70,0.30)',0.06)}
 for(const b of BR)if(Math.hypot(b.x-d[0],b.y-d[1])<=R)emit(b.x,b.y,{t:7,b})}
const PR=new Map();function pondRing(i,r,lift){const k=i+':'+r+':'+lift;let v=PR.get(k);if(!v){const p=WD.pond(i);v=[];for(let n=0;n<24;n++){const a=n/24*Math.PI*2,x=p.x+Math.cos(a)*r,y=p.y+Math.sin(a)*r;v.push([x,y,terrainH(x,y)+lift])}PR.set(k,v)}return v}
const BR=[];function findBridges(){for(const kind of['c1','c2']){let best=null,bd=1e9;for(let y=-700;y<=700;y+=1){const x=WD.crossRoadX(kind==='c1'?0:1,y);if(WD.valleyDist(x,y)>WD.ROAD_LIMIT)continue;const dd=Math.abs(y-WD.riverY(x));if(dd<bd){bd=dd;best={x,y:WD.riverY(x),kind}}}if(best)BR.push(best)}}
findBridges();
function drawHedges(d,R){if(WD.real)return;const PX=WD.PARCEL_X,PY=WD.PARCEL_Y,gx=Math.floor((d[0]-R)/PX),gx1=Math.floor((d[0]+R)/PX),gy=Math.floor((d[1]-R)/PY),gy1=Math.floor((d[1]+R)/PY);
 for(let i=gx;i<=gx1+1;i++)for(let j=gy;j<=gy1+1;j++){const x=i*PX,y=j*PY;
  for(const e of [[x,y,x+PX,y],[x,y,x,y+PY]]){const ax=e[0],ay=e[1],bx=e[2],by=e[3],dist=Math.hypot((ax+bx)/2-d[0],(ay+by)/2-d[1]);if(dist>R+40||!hedgeOk(ax,ay,bx,by))continue;
   for(let t=0;t<4;t++){const x0=ax+(bx-ax)*t/4,y0=ay+(by-ay)*t/4,x1=ax+(bx-ax)*(t+1)/4,y1=ay+(by-ay)*(t+1)/4,mx=(x0+x1)/2,my=(y0+y1)/2,dd=Math.hypot(mx-d[0],my-d[1]);
    if(dd>R)continue;emit(mx,my,{t:8,x0,y0,x1,y1,band:dd<120?0:(dd<220?1:2)})}}}}
const OC=new Map();   // static scenery per cell: what stands in it is a pure function of the cell, so decide once
function cellKey(a,ix,iy){return a+':'+ix+':'+iy}
function memo(key,fn){let v=OC.get(key);if(v===undefined){v=fn();if(OC.size>200000)OC.clear();OC.set(key,v)}return v}
function treeCell(ix,iy,CELL,TREE){return memo(cellKey('t',ix,iy),()=>{const x=ix*CELL+WD.hash2(ix,iy,1)*CELL,y=iy*CELL+WD.hash2(ix,iy,2)*CELL;
  const z=WD.zoneAt(x,y),dn=TREE[z];if(WD.lvplants&&WD.lvplants.length&&WD.inLamVien&&WD.inLamVien(x,y))return null;   // the Lam vien has its own planting (lvplants)
  if(!dn){ if(z===3&&WD.hash2(ix,iy,41)<0.3){const zz=terrainH(x,y);return{t:0,x,y,z:zz,s:6+3*WD.hash2(ix,iy,4),v:WD.hash2(ix,iy,6),conifer:false,willow:true}}return null}
  let px=x,py=y;if(z===12){const SP=6;px=Math.round(x/SP)*SP+(WD.hash2(ix,iy,7)-0.5)*1.2;py=Math.round(y/SP)*SP+(WD.hash2(ix,iy,8)-0.5)*1.2;   // young park trees stand on a regular 6 m grid
   if(Math.hypot(px-x,py-y)>CELL*0.7)return null}
  const r=WD.hash2(ix,iy,3);if(r>dn[0]+dn[1])return null;if(WD.roadDist(px,py)<WD.ROAD_HALF+(WD.real?1.5:3)||WD.waterDistance(px,py)<3||Math.hypot(px,py)<WD.PAD_R+6)return null;
  if(WD.real&&WD.houseNear&&WD.houseNear(px,py,3))return null;
  const zz=terrainH(px,py);return{t:0,x:px,y:py,z:zz,s:(z===7||z===11?7+7*WD.hash2(ix,iy,4):(z===12?3.2+2.2*WD.hash2(ix,iy,4):5+4*WD.hash2(ix,iy,4))),v:WD.hash2(ix,iy,6),conifer:r>dn[0]||zz>110}})}
function rowTrees(bx,by,BS){const out=[];if(!WD.real||!WD.treerows)return out;const x0=bx*BS,y0=by*BS;
 for(let ri=0;ri<WD.treerows.length;ri++){const P=WD.treerows[ri];let acc=0;for(let k=0;k<P.length-1;k++){const ax=P[k][0],ay=P[k][1],cx=P[k+1][0],cy=P[k+1][1],L=Math.hypot(cx-ax,cy-ay);let t=(5-acc%5)%5;
   for(;t<L;t+=5){const x=ax+(cx-ax)*t/L,y=ay+(cy-ay)*t/L;if(x>=x0&&x<x0+BS&&y>=y0&&y<y0+BS)out.push({t:0,x,y,z:terrainH(x,y),s:6.5+1.5*WD.hash2(ri,Math.round(t),9),v:WD.hash2(ri,Math.round(t),6),conifer:false})}acc+=L}}
 return out}
function flowerCell(ix,iy,CELL){return memo(cellKey('f',ix,iy),()=>{const x=ix*CELL+WD.hash2(ix,iy,21)*CELL,y=iy*CELL+WD.hash2(ix,iy,22)*CELL,fh=WD.flowerHill(x,y);if(fh<0.3||WD.hash2(ix,iy,23)>fh*0.5)return null;
  return{t:3,x,y,z:terrainH(x,y),c:WD.hash2(Math.floor(x/22),Math.floor(y/22),24)*0.7+WD.hash2(ix,iy,25)*0.3}})}
function reedCell(ix,iy,CELL){return memo(cellKey('r',ix,iy),()=>{const x=ix*CELL+WD.hash2(ix,iy,31)*CELL,y=iy*CELL+WD.hash2(ix,iy,32)*CELL,wd=WD.waterDistance(x,y);if(wd<0.3||wd>3.5||WD.hash2(ix,iy,33)>0.55)return null;return{t:4,x,y,z:terrainH(x,y)}})}
function hedgeOk(ax,ay,bx,by){return memo('h:'+ax+':'+ay+':'+bx+':'+by,()=>{for(const t of[0,0.25,0.5,0.75,1]){const x=ax+(bx-ax)*t,y=ay+(by-ay)*t;if(WD.zoneAt(x,y,terrainH(x,y))!==9||WD.roadDist(x,y)<8||WD.waterDistance(x,y)<6)return false}return true})}
const RINGS=[{cell:9,rad:120},{cell:26,rad:400},{cell:80,rad:1300},{cell:250,rad:4200}];
let cellList=null,cellKeyLast='',cellD=[0,0];
function buildCells(d){ // candidate cells around d; the view test happens per frame, this list only changes when the camera moves a cell
 const list=[];for(let ri=0;ri<RINGS.length;ri++){const {cell,rad}=RINGS[ri],inner=ri?RINGS[ri-1].rad-cell*1.6:0,gx=Math.floor(d[0]/cell),gy=Math.floor(d[1]/cell),n=Math.ceil(rad/cell);
  for(let i=-n;i<=n;i++)for(let j=-n;j<=n;j++){const x0=(gx+i)*cell,y0=(gy+j)*cell,dist=Math.hypot(x0+cell/2-d[0],y0+cell/2-d[1]);if(dist>rad||dist<inner)continue;list.push({x0,y0,cell,ri,dist,cx:x0+cell/2,cy:y0+cell/2,hm:0,info:null,h00:0,h10:0,h11:0,h01:0,ready:false})}}
 return list}
const TREE={7:[0.12,0.70],8:[0.01,0.10],10:[0.012,0.004],2:[0.12,0.01],3:[0.0,0.0],9:[0.0,0.0],4:[0.02,0.0],11:[0.30,0.62],12:[0.07,0.0],13:[0.0,0.0],14:[0.0,0.0],15:[0,0],16:[0.0,0.0],17:[0,0],18:[0,0],19:[0.05,0.0],20:[0,0]};   // park wood is dense; park grass has the regularly planted young trees
const OB=new Map();
function objBlock(bx,by,BS){const k=bx+':'+by;let v=OB.get(k);if(v)return v;v={trees:[],flowers:[],reeds:[]};
 const x0=bx*BS,y0=by*BS;
 for(const o of rowTrees(bx,by,BS))v.trees.push(o);
 {const CELL=9,i0=Math.floor(x0/CELL),i1=Math.floor((x0+BS)/CELL),j0=Math.floor(y0/CELL),j1=Math.floor((y0+BS)/CELL);for(let i=i0;i<=i1;i++)for(let j=j0;j<=j1;j++){const o=treeCell(i,j,CELL,TREE);if(o&&o.x>=x0&&o.x<x0+BS&&o.y>=y0&&o.y<y0+BS)v.trees.push(o)}}
 {const CELL=3.2,i0=Math.floor(x0/CELL),i1=Math.floor((x0+BS)/CELL),j0=Math.floor(y0/CELL),j1=Math.floor((y0+BS)/CELL);const cx=x0+BS/2,cy=y0+BS/2;if(WD.flowerHill(cx,cy)>0.05||WD.flowerHill(x0,y0)>0.05||WD.flowerHill(x0+BS,y0+BS)>0.05||WD.flowerHill(x0+BS,y0)>0.05||WD.flowerHill(x0,y0+BS)>0.05)for(let i=i0;i<=i1;i++)for(let j=j0;j<=j1;j++){const o=flowerCell(i,j,CELL);if(o&&o.x>=x0&&o.x<x0+BS&&o.y>=y0&&o.y<y0+BS)v.flowers.push(o)}}
 {const CELL=4,i0=Math.floor(x0/CELL),i1=Math.floor((x0+BS)/CELL),j0=Math.floor(y0/CELL),j1=Math.floor((y0+BS)/CELL);const wdc=WD.waterDistance(x0+BS/2,y0+BS/2);if(wdc<BS*0.9)for(let i=i0;i<=i1;i++)for(let j=j0;j<=j1;j++){const o=reedCell(i,j,CELL);if(o&&o.x>=x0&&o.x<x0+BS&&o.y>=y0&&o.y<y0+BS)v.reeds.push(o)}}
 if(OB.size>4000)OB.clear();OB.set(k,v);return v}
// ---- Painter's order, shared by everything. Each detail ring has its own depth buckets (fine near the camera, coarse far away); buckets are drawn
// far to near, ring by ring from the coarsest. Inside one bucket the order is: ground cells, strips (river, road), ponds, bridges, hedges, then standing objects
// (trees, houses, vehicles, flowers...). A ground cell that is nearer than an object is drawn later and covers it, which is exactly what the drawn polygons hide.
const FP={cs:1,sn:0,CT:1,ST:0,fK:1,cx:0,cy:0};let curD=[0,0,0],OBF=null;
const RSTEP=RINGS.map(r=>r.cell/6),RNB=RINGS.map((r,i)=>Math.ceil((r.rad*2+r.cell*4)/(r.cell/6))+2),ROFF=[];let NBT=0;for(let ri=RINGS.length-1;ri>=0;ri--){ROFF[ri]=NBT;NBT+=RNB[ri]}
function slotOf(ri,dep){const i=Math.floor((RINGS[ri].rad+RINGS[ri].cell*2-dep)/RSTEP[ri]);return ROFF[ri]+Math.max(0,Math.min(RNB[ri]-1,i))}
function drawnH(x,y,ri){const C=RINGS[ri].cell,ix=Math.floor(x/C),iy=Math.floor(y/C),fx=x/C-ix,fy=y/C-iy,h00=latH(ix*C,iy*C,C),h10=latH((ix+1)*C,iy*C,C),h01=latH(ix*C,(iy+1)*C,C),h11=latH((ix+1)*C,(iy+1)*C,C);return h00+(h10-h00)*fx+(h01-h00)*fy+(h00-h10-h01+h11)*fx*fy}
// An item is filed under the SAME ring and the SAME grid cell that carries it on screen, in the depth slot of that cell's centre. Its cell is drawn first, every nearer
// cell later, so ground that is nearer than the item's own cell always covers it. Items that stand on the ground sit on the drawn surface, not on the exact terrain.
function emit(x,y,it){const dist=Math.hypot(x-cellD[0],y-cellD[1]);let ri=0;while(ri<RINGS.length&&dist>RINGS[ri].rad)ri++;if(ri>=RINGS.length)return;
 const C=RINGS[ri].cell,cx=(Math.floor(x/C)+0.5)*C,cy=(Math.floor(y/C)+0.5)*C,dep=(cx-cam.x)*FP.sn+(cy-cam.y)*FP.cs;if(dep<-C*2)return;
 it.ri=ri;if(it.t<=4&&it.t!==5){it.z=drawnH(it.x,it.y,ri);it.dz=toCam([it.x,it.y,it.z],cam)[2]}
 const s=slotOf(ri,dep);(OBF[s]||(OBF[s]=[])).push(it)}
function pr3(A,i){const dx=A[i]-cam.x,dy=A[i+1]-cam.y,dz=A[i+2]-cam.z,dep=dx*FP.sn+dy*FP.cs,D=dep*FP.CT-dz*FP.ST;if(D<NEAR)return null;return[FP.cx+(dx*FP.cs-dy*FP.sn)/D*FP.fK,FP.cy-(dz*FP.CT+dep*FP.ST)/D*FP.fK]}
function quadPath(it){const k=it.k*3,a=pr3(it.L,k),b=pr3(it.L,k+3),c=pr3(it.R,k+3),e=pr3(it.R,k);if(!a||!b||!c||!e)return false;g.moveTo(a[0],a[1]);g.lineTo(b[0],b[1]);g.lineTo(c[0],c[1]);g.lineTo(e[0],e[1]);g.closePath();return true}
function drawPondItem(i){const p=WD.pond(i),bank=shade([122,112,84],0.9,0.1),water=shade([62,118,160],1,0.08);
 for(const [r,col,lift] of [[p.r+3.5,bank,0.03],[p.r,water,0.05],[p.r*0.55,'rgba(170,214,236,0.22)',0.07]]){let ok=true;const sc=pondRing(i,r,lift).map(q=>{const t=project(q,cam,cv.width,cv.height);if(!t)ok=false;return t});if(!ok)continue;g.fillStyle=col;g.beginPath();sc.forEach((q,k)=>k?g.lineTo(q[0],q[1]):g.moveTo(q[0],q[1]));g.closePath();g.fill()}}
function drawBridgeItem(b){const x=b.x,y=b.y,deck=terrainH(x,y-WD.RIVER_HALF-8)+0.35,hw=WD.ROAD_HALF,hl=WD.RIVER_HALF+6.5;
 poly([[x-hw,y-hl,deck],[x+hw,y-hl,deck],[x+hw,y+hl,deck],[x-hw,y+hl,deck]],shade([130,102,70],1,0.08),0);
 for(const sd of[-1,1]){const p0=[x+sd*hw,y-hl,deck],p1=[x+sd*hw,y+hl,deck];poly([p0,p1,[p1[0],p1[1],deck+0.9],[p0[0],p0[1],deck+0.9]],shade([96,70,48],1,0.08),0)}}
function flush(items){let strips=null,ponds=null,bridges=null,hedges=null,objs=null;
 for(const it of items){switch(it.t){case 5:(strips||(strips=[])).push(it);break;case 6:(ponds||(ponds=[])).push(it);break;case 7:(bridges||(bridges=[])).push(it);break;case 8:(hedges||(hedges=[])).push(it);break;case 9:(ponds||(ponds=[])).push(it);break;default:(objs||(objs=[])).push(it)}}
 if(strips){strips.sort((a,b)=>a.layer-b.layer);let i=0;while(i<strips.length){const ly=strips[i].layer;g.fillStyle=strips[i].fill;g.beginPath();let any=false,j=i;while(j<strips.length&&strips[j].layer===ly){if(quadPath(strips[j]))any=true;j++}if(any)g.fill();i=j}}
 if(ponds)for(const it of ponds){if(it.li!==undefined)drawLakeItem(it.li);else drawPondItem(it.i)}
 if(bridges)for(const it of bridges)drawBridgeItem(it.b);
 if(hedges){const W=cv.width,H=cv.height,cols=[shade([56,92,48],0.9,0.05),shade([56,92,48],0.9,0.25),shade([56,92,48],0.9,0.45)];g.lineCap='round';
  for(let band=0;band<3;band++){let w=0,cnt=0;const seg=[];for(const it of hedges){if(it.band!==band)continue;const a=project([it.x0,it.y0,terrainH(it.x0,it.y0)+0.6],cam,W,H),b=project([it.x1,it.y1,terrainH(it.x1,it.y1)+0.6],cam,W,H);if(!a||!b)continue;seg.push(a,b);w+=Math.min(a[2],b[2]);cnt++}
   if(!cnt)continue;g.strokeStyle=cols[band];g.lineWidth=Math.max(1,Math.min(6,1.6*H*0.9/(w/cnt)*0.5));g.beginPath();for(let k=0;k<seg.length;k+=2){g.moveTo(seg[k][0],seg[k][1]);g.lineTo(seg[k+1][0],seg[k+1][1])}g.stroke()}}
 if(objs){objs.sort((a,b)=>b.dz-a.dz);const tsec=playT/1000;
  for(const o of objs){const dist=Math.hypot(o.x-curD[0],o.y-curD[1]);if(o.t===0&&o.s*cv.height*0.9/o.dz<3)continue;const haze=Math.pow(Math.min(1,dist/900),1.2)*0.7;
   if(o.t===0)drawTree(o,haze);else if(o.t===1)drawHouse(o.h,o.z,haze,o.ri);else if(o.t===3)drawFlower(o,haze);else if(o.t===4)drawReed(o,haze);else drawVehicle(o.v,o.z,haze,tsec,o.ri)}}}
function addObj(o){o.dz=toCam([o.x,o.y,o.z],cam)[2];if(o.dz<NEAR*2)return;emit(o.x,o.y,o)}
function collectObjects(d){const R=330,BS=64,bx0=Math.floor((d[0]-R)/BS),bx1=Math.floor((d[0]+R)/BS),by0=Math.floor((d[1]-R)/BS),by1=Math.floor((d[1]+R)/BS);
 for(let bx=bx0;bx<=bx1;bx++)for(let by=by0;by<=by1;by++){const blk=objBlock(bx,by,BS),dist=Math.hypot((bx+0.5)*BS-d[0],(by+0.5)*BS-d[1]);
  for(const o of blk.trees)if(Math.abs(o.x-d[0])<=R&&Math.abs(o.y-d[1])<=R)addObj(o);
  if(dist<170)for(const o of blk.flowers)addObj(o);
  if(dist<130)for(const o of blk.reeds)addObj(o)}
 if(WD.real){const gx0=Math.floor((d[0]-R-100+WD.half)/300),gx1=Math.floor((d[0]+R+100+WD.half)/300),gy0=Math.floor((d[1]-R-100+WD.half)/300),gy1=Math.floor((d[1]+R+100+WD.half)/300);
  for(let gx=gx0;gx<=gx1;gx++)for(let gy=gy0;gy<=gy1;gy++){const a=WD.bld.get(gx+':'+gy);if(a)for(const i of a){const h=WD.houseAt(i);if(Math.hypot(h.x-d[0],h.y-d[1])<R+60)addObj({t:1,h,z:terrainH(h.x,h.y),x:h.x,y:h.y})}}}
 for(let vi=0;vi<WD.VILLAGES;vi++){const v=WD.village(vi);if(Math.hypot(v.x-d[0],v.y-d[1])>R+120)continue;for(let k=0;k<v.houses;k++){const h=WD.house(vi,k);if(Math.hypot(h.x-d[0],h.y-d[1])<R+60)addObj({t:1,h,z:terrainH(h.x,h.y),x:h.x,y:h.y})}}
 const tsec=playT/1000;for(let i=0;i<WD.VEHICLES;i++){const v=WD.vehicleAt(i,tsec);if(Math.hypot(v.x-d[0],v.y-d[1])<900)addObj({t:2,v,x:v.x,y:v.y,z:terrainH(v.x,v.y)})}}
function drawWorld(d,now){
 const W=cv.width,H=cv.height;
 const key=Math.floor(d[0]/9)+':'+Math.floor(d[1]/9);if(key!==cellKeyLast||!cellList){cellKeyLast=key;cellList=buildCells(d);cellD=[d[0],d[1]]}
 const cs=Math.cos(-cam.yaw),sn=Math.sin(-cam.yaw),CT=Math.cos(TILT),ST=Math.sin(TILT),fK=H*0.9,cxs=W/2,cys=H*CYF,cx0=cam.x,cy0=cam.y,cz0=cam.z;
 FP.cs=cs;FP.sn=sn;FP.CT=CT;FP.ST=ST;FP.fK=fK;FP.cx=cxs;FP.cy=cys;curD=d;
 const buckets=new Array(NBT).fill(null);OBF=new Array(NBT).fill(null);
 const L=cellList;for(let n=0;n<L.length;n++){const q=L[n],dx=q.cx-cx0,dy=q.cy-cy0,dep=dx*sn+dy*cs,rx=dx*cs-dy*sn,C=q.cell;
  if(dep<-C*1.5)continue;if(Math.abs(rx)>dep*1.9+C*3&&dep<q.dist+1)continue;
  const sl=slotOf(q.ri,dep);q.next=buckets[sl];buckets[sl]=q;q.depth=dep}
 drawLinear(d,480);drawHedges(d,320);collectObjects(d);
 for(let b=0;b<NBT;b++){for(let q=buckets[b];q;q=q.next){const C=q.cell,x0=q.x0,y0=q.y0;
  if(!q.ready){q.h00=latH(x0,y0,C);q.h10=latH(x0+C,y0,C);q.h11=latH(x0+C,y0+C,C);q.h01=latH(x0,y0+C,C);q.hm=(q.h00+q.h10+q.h11+q.h01)/4;q.info=cellInfo(x0,y0,C,q.hm);
   const sx=(q.h10+q.h11-q.h00-q.h01)/(2*C),sy=(q.h01+q.h11-q.h00-q.h10)/(2*C);q.light=Math.max(0.55,Math.min(1.14,0.86+(-sx*0.9-sy*0.55)*1.1));q.hazeV=Math.pow(Math.min(1,q.dist/3800),1.35)*0.82;q.ready=true;q.style=null}
  let ax=x0-cx0,ay=y0-cy0,dp0=ax*sn+ay*cs,X0=ax*cs-ay*sn,Y0=(q.h00-cz0)*CT+dp0*ST,D0=dp0*CT-(q.h00-cz0)*ST;
  ax=x0+C-cx0;ay=y0-cy0;let dp1=ax*sn+ay*cs,X1=ax*cs-ay*sn,Y1=(q.h10-cz0)*CT+dp1*ST,D1=dp1*CT-(q.h10-cz0)*ST;
  ax=x0+C-cx0;ay=y0+C-cy0;let dp2=ax*sn+ay*cs,X2=ax*cs-ay*sn,Y2=(q.h11-cz0)*CT+dp2*ST,D2=dp2*CT-(q.h11-cz0)*ST;
  ax=x0-cx0;ay=y0+C-cy0;let dp3=ax*sn+ay*cs,X3=ax*cs-ay*sn,Y3=(q.h01-cz0)*CT+dp3*ST,D3=dp3*CT-(q.h01-cz0)*ST;
  if(D0<NEAR&&D1<NEAR&&D2<NEAR&&D3<NEAR)continue;
  if(D0<NEAR){const k=NEAR/Math.max(0.01,D0);X0*=k;Y0*=k;D0=NEAR}if(D1<NEAR){const k=NEAR/Math.max(0.01,D1);X1*=k;Y1*=k;D1=NEAR}if(D2<NEAR){const k=NEAR/Math.max(0.01,D2);X2*=k;Y2*=k;D2=NEAR}if(D3<NEAR){const k=NEAR/Math.max(0.01,D3);X3*=k;Y3*=k;D3=NEAR}
  const p0x=cxs+X0/D0*fK,p0y=cys-Y0/D0*fK,p1x=cxs+X1/D1*fK,p1y=cys-Y1/D1*fK,p2x=cxs+X2/D2*fK,p2y=cys-Y2/D2*fK,p3x=cxs+X3/D3*fK,p3y=cys-Y3/D3*fK;
  const mnx=Math.min(p0x,p1x,p2x,p3x),mxx=Math.max(p0x,p1x,p2x,p3x),mny=Math.min(p0y,p1y,p2y,p3y),mxy=Math.max(p0y,p1y,p2y,p3y);
  if(mxx<-4||mnx>W+4||mxy<-4||mny>H+4||(mxx-mnx)*(mxy-mny)<0.6||mxx-mnx>W*6)continue;
  let fs=q.style;if(fs===null){fs=q.style=style(q.info.col,q.light,q.hazeV)}
  g.fillStyle=fs;g.beginPath();g.moveTo(p0x,p0y);g.lineTo(p1x,p1y);g.lineTo(p2x,p2y);g.lineTo(p3x,p3y);g.closePath();g.fill();if(q.ri>0){g.strokeStyle=fs;g.lineWidth=1;g.stroke()}}
  const it=OBF[b];if(it)flush(it)}}
const FCOL=[[226,86,116],[244,214,86],[246,246,250],[160,112,214],[240,140,60]];
function drawFlower(o,haze){const p=project([o.x,o.y,o.z+0.18],cam,cv.width,cv.height);if(!p)return;const r=Math.max(1,0.16*cv.height*0.9/p[2]),col=FCOL[Math.floor(o.c*3)%3+0];g.fillStyle=shade(col,1.0,haze);g.beginPath();g.arc(p[0],p[1],r,0,7);g.fill();if(r>2.2){g.fillStyle=shade([250,220,90],1,haze);g.beginPath();g.arc(p[0],p[1],r*0.35,0,7);g.fill()}}
function drawReed(o,haze){const a=project([o.x,o.y,o.z],cam,cv.width,cv.height),b=project([o.x,o.y,o.z+1.5],cam,cv.width,cv.height);if(!a||!b)return;g.strokeStyle=shade([120,134,70],1,haze);g.lineWidth=Math.max(1,0.07*cv.height*0.9/a[2]);g.beginPath();g.moveTo(a[0],a[1]);g.lineTo(b[0],b[1]);g.stroke()}
function poly(pts,fill,haze){const sc=pts.map(p=>project(p,cam,cv.width,cv.height));if(sc.some(p=>!p))return;g.fillStyle=fill;g.beginPath();sc.forEach((p,k)=>k?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1]));g.closePath();g.fill()}
// A face of a convex solid is drawn only if its outward side looks at the camera. The normal is oriented away from the solid's centre, so vertex order does not matter.
function polyC(pts,fill,ctr){const a=pts[0],b=pts[1],c=pts[2];let nx=(b[1]-a[1])*(c[2]-a[2])-(b[2]-a[2])*(c[1]-a[1]),ny=(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]),nz=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
 let mx=0,my=0,mz=0;for(const p of pts){mx+=p[0];my+=p[1];mz+=p[2]}mx/=pts.length;my/=pts.length;mz/=pts.length;
 if(nx*(mx-ctr[0])+ny*(my-ctr[1])+nz*(mz-ctr[2])<0){nx=-nx;ny=-ny;nz=-nz}
 if(nx*(cam.x-mx)+ny*(cam.y-my)+nz*(cam.z-mz)<=0)return;poly(pts,fill,0)}
let BBX=1,BBY=0;const bbp=(x,y,w,z)=>[x+w*BBX,y+w*BBY,z];   // points on a plane that always faces the camera
function drawTree(o,haze){const {x,y,z,s,v,conifer,willow}=o,trunk=[90,62,40],leaf=conifer?[38+v*14,88+v*20,52]:(willow?[112+v*30,140+v*20,72]:[70+v*40,118+v*30,48]);BBX=Math.cos(cam.yaw);BBY=Math.sin(cam.yaw);
 poly([bbp(x,y,-0.25,z),bbp(x,y,0.25,z),bbp(x,y,0.25,z+s*0.32),bbp(x,y,-0.25,z+s*0.32)],shade(trunk,0.9,haze),haze);
 if(conifer){for(let k=0;k<3;k++){const zb=z+s*(0.22+k*0.24),w=s*(0.30-k*0.07),zt=zb+s*0.38;poly([bbp(x,y,-w,zb),bbp(x,y,w,zb),[x,y,zt]],shade(leaf,0.8+k*0.1,haze),haze)}}
 else{const c=project([x,y,z+s*0.62],cam,cv.width,cv.height);if(c){const r=Math.max(1.5,s*0.33*cv.height*0.9/c[2]);g.fillStyle=shade(leaf,0.95,haze);g.beginPath();g.ellipse(c[0],c[1],r,r*0.9,0,0,7);g.fill();g.fillStyle=shade(leaf,1.15,haze);g.beginPath();g.ellipse(c[0]-r*0.2,c[1]-r*0.25,r*0.6,r*0.5,0,0,7);g.fill()}}}
const WALLS=[[196,176,140],[170,130,96],[208,200,184],[150,120,90]],ROOFS=[[132,62,48],[96,70,56],[120,84,58],[74,78,70]];
function drawHouse(h,z0,haze,ri){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,wall=WALLS[Math.floor(h.wall*4)%4],roof=ROOFS[Math.floor(h.roof*4)%4],wh=(h.lv>1?h.lv*3.0:(h.kind===1?5.5:(h.kind===2?2.6:3.6))),rh=h.kind===1?3.4:(h.kind===2?1.4:2.4);
 let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd]])z=Math.min(z,drawnH(h.x+q[0]*c-q[1]*s,h.y+q[0]*s+q[1]*c,ri===undefined?0:ri));   // stand on the lowest corner of the drawn ground
 const P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,z+w],ctr=P(0,0,wh*0.5+rh*0.3);
 const A=P(-hw,-hd,-1.2),B=P(hw,-hd,-1.2),C=P(hw,hd,-1.2),D=P(-hw,hd,-1.2),A2=P(-hw,-hd,wh),B2=P(hw,-hd,wh),C2=P(hw,hd,wh),D2=P(-hw,hd,wh),R1=P(-hw,0,wh+rh),R2=P(hw,0,wh+rh);   // walls reach 1.2 m below the base: no gap on a slope
 polyC([A,B,B2,A2],shade(wall,0.78,haze),ctr);polyC([B,C,C2,B2],shade(wall,0.62,haze),ctr);polyC([C,D,D2,C2],shade(wall,0.74,haze),ctr);polyC([D,A,A2,D2],shade(wall,0.88,haze),ctr);
 polyC([A2,B2,R2,R1],shade(roof,0.95,haze),ctr);polyC([D2,C2,R2,R1],shade(roof,0.72,haze),ctr);polyC([A2,D2,R1],shade(wall,0.8,haze),ctr);polyC([B2,C2,R2],shade(wall,0.66,haze),ctr);
 if(h.kind===0){const dp=P(-hw*0.25,-hd-0.04,0),dq=P(hw*0.05,-hd-0.04,0),dr=P(hw*0.05,-hd-0.04,2.1),ds=P(-hw*0.25,-hd-0.04,2.1);polyC([dp,dq,dr,ds],shade([70,48,34],0.9,haze),ctr)}}
const VCOL=[[190,70,60],[70,110,150],[70,140,70],[150,110,60],[210,200,60]];
function drawVehicle(v,z,haze,tsec){const k=v.kind,L=[4.2,7.5,3.8,3.6,1.8][k],Wd=[1.8,2.4,2.0,1.6,0.6][k],Ht=[1.5,3.0,2.4,1.2,1.1][k],c=Math.cos(v.heading),s=Math.sin(v.heading),col=VCOL[k];
 const gz=terrainH(v.x,v.y),P=(u,w,h)=>{const x=v.x+u*c-w*s,y=v.y+u*s+w*c;return[x,y,gz+(terrainH(x,y)-gz)*0.35+h]};   // follows the road gently: a car is a rigid body
 const boxes=[];const body=(u0,u1,h0,h1,colr)=>boxes.push({u0,u1,h0,h1,colr,ctr:P((u0+u1)/2,0,(h0+h1)/2)});
 if(k===0){body(-L/2,L/2,0.35,Ht*0.62,col);body(-L*0.22,L*0.22,Ht*0.62,Ht,[150,190,210])}
 else if(k===1){body(-L/2,-L*0.12,0.5,Ht,[210,206,196]);body(-L*0.12,L/2,0.4,Ht*0.78,col);body(L*0.28,L/2,Ht*0.78,Ht*0.92,[150,190,210])}
 else if(k===2){body(-L/2,L*0.2,0.5,Ht*0.55,col);body(-L*0.1,L*0.2,Ht*0.55,Ht,[150,190,210])}
 else if(k===3){body(-L/2,L/2,0.4,Ht,col);body(-L/2,L/2,Ht,Ht+0.45,[198,170,92])}
 else body(-L/2,L/2,0.3,Ht,col);
 const lat=(cam.x-v.x)*(-s)+(cam.y-v.y)*c,fwd=(cam.x-v.x)*c+(cam.y-v.y)*s;   // which side / end of the vehicle the camera is on
 const wheels=[];for(const side of[-1,1]){wheels.push([-L*0.3,side,k===2?0.9:0.38]);wheels.push([L*0.3,side,k===2?0.55:0.38])}
 const drawWheel=w=>{const p=project(P(w[0],w[1]*Wd/2,w[2]),cam,cv.width,cv.height);if(p){const rr=Math.max(1,w[2]*cv.height*0.9/p[2]);g.fillStyle=shade([30,30,32],1,haze);g.beginPath();g.arc(p[0],p[1],rr,0,7);g.fill()}};
 for(const w of wheels)if(w[1]*lat<=0)drawWheel(w);                                   // wheels on the far side: drawn first, the body then covers them
 boxes.sort((a,b)=>((b.ctr[0]-cam.x)**2+(b.ctr[1]-cam.y)**2+(b.ctr[2]-cam.z)**2)-((a.ctr[0]-cam.x)**2+(a.ctr[1]-cam.y)**2+(a.ctr[2]-cam.z)**2));
 for(const b of boxes){const a=[P(b.u0,-Wd/2,b.h0),P(b.u1,-Wd/2,b.h0),P(b.u1,Wd/2,b.h0),P(b.u0,Wd/2,b.h0)],t=[P(b.u0,-Wd/2,b.h1),P(b.u1,-Wd/2,b.h1),P(b.u1,Wd/2,b.h1),P(b.u0,Wd/2,b.h1)];
  polyC([a[0],a[1],t[1],t[0]],shade(b.colr,0.85,haze),b.ctr);polyC([a[1],a[2],t[2],t[1]],shade(b.colr,0.62,haze),b.ctr);polyC([a[2],a[3],t[3],t[2]],shade(b.colr,0.7,haze),b.ctr);polyC([a[3],a[0],t[0],t[3]],shade(b.colr,0.9,haze),b.ctr);polyC(t,shade(b.colr,1.08,haze),b.ctr)}
 for(const w of wheels)if(w[1]*lat>0)drawWheel(w);                                    // near-side wheels on top of the body
 if((k===0||k===1)&&fwd>0){const hl=project(P(L/2,Wd*0.3,0.7),cam,cv.width,cv.height),hr=project(P(L/2,-Wd*0.3,0.7),cam,cv.width,cv.height);g.fillStyle='rgba(255,240,170,0.95)';for(const p of[hl,hr])if(p){g.beginPath();g.arc(p[0],p[1],Math.max(1,0.14*cv.height*0.9/p[2]),0,7);g.fill()}}   // headlights only when the front faces us
 const sp=v.speed;if(sp>2){for(let i=0;i<4;i++){const age=((tsec*1.7+i*0.25)%1),back=L/2+1+age*7,p=project([v.x-Math.cos(v.heading)*back+Math.sin(v.heading)*(i-1.5)*0.5,v.y-Math.sin(v.heading)*back-Math.cos(v.heading)*(i-1.5)*0.5,z+0.5+age*1.6],cam,cv.width,cv.height);if(p){g.fillStyle=`rgba(196,176,140,${0.22*(1-age)*(1-haze)})`;g.beginPath();g.arc(p[0],p[1],Math.max(1,(1.2+age*2.2)*cv.height*0.9/p[2]),0,7);g.fill()}}}}

// GL-BEGIN (generated by tools/embed_gl.py from tools/gl/*.js; edit those files)
// ---- Night City LED billboards: 8 pictures of 64x32 pixels drawn from code (original pixel art), baked into 32x16 colour blocks (AD_PIX). A billboard is a grid of those blocks on a tower face,
// drawn emissive at night. No texture is used. ----
const AD_W=64,AD_H=32,AD_N=8;
function adDraw(g,i){const rnd=(n)=>{let x=(i*7919+n*104729)>>>0;x=Math.imul(x^(x>>>15),2246822519)>>>0;return((x^(x>>>13))>>>0)/4294967295};
 const pal=[['#ff2d95','#1a0033','#22e5ff'],['#ffd23f','#2a0a4a','#ff4fd8'],['#2cffb0','#001f3a','#ff9f1c'],['#8a5cff','#12002b','#ffee58'],['#ff5252','#10101e','#4dd0e1'],['#22e5ff','#240046','#ff2d95'],['#ffa726','#1b0033','#7cff6b'],['#e040fb','#001a33','#fff176']][i];
 const [A,B,C]=pal;g.fillStyle=B;g.fillRect(0,0,AD_W,AD_H);
 const px=(x,y,w=1,h=1,c=A)=>{g.fillStyle=c;g.fillRect(x|0,y|0,w,h)};
 for(let y=0;y<AD_H;y+=2)px(0,y,AD_W,1,'#00000033');   // scan lines
 if(i===0){for(let k=0;k<7;k++)px(6+k*8,22-((k*5)%9),5,10+(k*5)%9,k&1?A:C);px(4,26,56,2,'#ffffff');}                          // bar chart: "stocks to the moon"
 else if(i===1){px(18,6,28,20,A);px(22,11,5,5,B);px(37,11,5,5,B);px(24,20,16,2,B);px(22,18,3,2,B);px(39,18,3,2,B);}              // big smiley
 else if(i===2){for(let k=0;k<6;k++)px(4+k*10,4+Math.sin(k)*3+8,8,8,k&1?A:C);px(4,24,56,3,C);}                                  // noodle bowl dots
 else if(i===3){px(8,4,48,3,A);px(8,10,34,3,C);px(8,16,44,3,A);px(8,22,22,3,C);}                                                // text lines (news ticker)
 else if(i===4){px(24,4,16,16,A);px(20,8,24,10,A);px(26,10,4,4,B);px(34,10,4,4,B);px(28,16,8,2,B);px(12,22,40,4,C);}              // robot head
 else if(i===5){for(let k=0;k<64;k++)px(k,16+Math.sin(k*0.35)*9,1,2,A);for(let k=0;k<64;k+=3)px(k,16+Math.sin(k*0.35+2)*7,1,2,C);}   // sound wave
 else if(i===6){px(10,6,44,20,A);px(14,10,36,12,B);for(let k=0;k<5;k++)px(16+k*7,12,5,8,k%2?C:A);}                                 // 'cassette'
 else{for(let k=0;k<14;k++)px((rnd(k)*60)|0,(rnd(k+40)*28)|0,3,3,k&1?A:C);px(20,12,24,8,A);px(22,14,20,4,B);}                    // glitch
 for(let k=0;k<4;k++)px((rnd(k+90)*64)|0,(rnd(k+97)*32)|0,(rnd(k+3)*20+8)|0,1,'#ffffff55')}   // glitch streaks
const AD_PIX=[];
function adBake(){for(let i=0;i<AD_N;i++){const t=document.createElement('canvas');t.width=AD_W;t.height=AD_H;const g=t.getContext('2d');adDraw(g,i);const d=g.getImageData(0,0,AD_W,AD_H).data,out=[];
  for(let j=0;j<16;j++)for(let x=0;x<32;x++){let r=0,gg=0,b=0;for(let a=0;a<2;a++)for(let c=0;c<2;c++){const k=((j*2+a)*AD_W+x*2+c)*4;r+=d[k];gg+=d[k+1];b+=d[k+2]}out.push([r>>2,gg>>2,b>>2])}AD_PIX[i]=out}}
adBake();
// Optional: your own pictures. Put ads/0.png .. ads/7.png next to the page (any size, they are shrunk to 64x32, then to the 32x16 blocks the billboards use). They replace the built-in ones
// and the world is rebuilt once they have loaded.
function adLoadUser(){let left=0;for(let i=0;i<AD_N;i++){const im=new Image();left++;im.onload=()=>{const t=document.createElement('canvas');t.width=AD_W;t.height=AD_H;const g=t.getContext('2d');g.imageSmoothingEnabled=true;g.imageSmoothingQuality='low';g.drawImage(im,0,0,AD_W,AD_H);
   const d=g.getImageData(0,0,AD_W,AD_H).data,out=[];for(let j=0;j<16;j++)for(let x=0;x<32;x++){let r=0,gg=0,b=0;for(let a=0;a<2;a++)for(let c=0;c<2;c++){const k=((j*2+a)*AD_W+x*2+c)*4;r+=d[k];gg+=d[k+1];b+=d[k+2]}out.push([r>>2,gg>>2,b>>2])}
   AD_PIX[i]=out;if(typeof glBuildWorld==='function'&&WD&&WD.cyber)glBuildWorld()};im.onerror=()=>{};im.src='ads/'+i+'.png'}}

// ---- Day / night: 30 real minutes = one game day. The clock is the page's own (it restarts at 08:00 when the page opens). Everything the renderer needs for the
// time of day lives in DAYC: sky gradient (top / middle / horizon), the sun colour x intensity that multiplies every lit surface, and `night` (0 day .. 1 night) for stars and windows.
const DAY_MS=30*60*1000,T0=8/24;let DAY_OFF=0;   // DAY_OFF: hours added by the +3h button
let DAY_MODE=localStorage.getItem('daymode')||'auto';   // 'auto' = the 30 min clock, 'day' = fixed noon, 'night' = fixed midnight
const DAYC={top:[.1,.23,.36],mid:[.43,.63,.78],low:[.56,.72,.84],light:[1,1,1],night:0,hour:8,sun:[0.5,-0.3,0.8],shAmt:1};
// key times (hour) -> colours; linear blend between neighbours, wrapping at 24
const DAYK=[ // hour, skyTop, skyMid, horizon, sunColour*intensity
 [0, [.01,.02,.07],[.03,.05,.14],[.07,.08,.20],[.42,.48,.72]],
 [4.5,[.02,.03,.10],[.06,.08,.20],[.12,.12,.28],[.44,.50,.74]],
 [5.8,[.10,.14,.30],[.55,.38,.42],[.95,.55,.35],[.80,.55,.45]],
 [7.5,[.12,.27,.45],[.45,.65,.82],[.80,.78,.72],[1.0,.92,.82]],
 [12, [.10,.23,.36],[.43,.63,.78],[.56,.72,.84],[1,1,1]],
 [16.5,[.11,.24,.38],[.45,.62,.76],[.66,.72,.78],[1.0,.95,.88]],
 [18.3,[.15,.17,.36],[.68,.42,.40],[1.0,.55,.28],[1.0,.66,.40]],
 [19.5,[.05,.06,.18],[.22,.17,.32],[.42,.25,.36],[.55,.48,.66]],
 [21, [.02,.03,.10],[.05,.07,.18],[.10,.11,.25],[.42,.48,.72]],
 [24, [.01,.02,.07],[.03,.05,.14],[.07,.08,.20],[.42,.48,.72]]];
function dayUpdate(now){const h=DAY_MODE==='day'?10:DAY_MODE==='night'?0:((((now%DAY_MS)/DAY_MS)+T0)*24+DAY_OFF)%24;DAYC.hour=h;
 let i=0;while(i<DAYK.length-2&&h>=DAYK[i+1][0])i++;const A=DAYK[i],B=DAYK[i+1],t=(h-A[0])/(B[0]-A[0]),k=t*t*(3-2*t);
 for(let n=0;n<3;n++){DAYC.top[n]=A[1][n]+(B[1][n]-A[1][n])*k;DAYC.mid[n]=A[2][n]+(B[2][n]-A[2][n])*k;DAYC.low[n]=A[3][n]+(B[3][n]-A[3][n])*k;DAYC.light[n]=A[4][n]+(B[4][n]-A[4][n])*k}
 const sun=Math.max(0,Math.min(1,(DAYC.light[0]+DAYC.light[1]+DAYC.light[2])/3));DAYC.night=Math.max(0,Math.min(1,(0.74-sun)/0.2));
 // Sun direction (unit vector TOWARDS the sun, x east, y north, z up). Daytime: rises in the east at 6, due south at noon, sets in the west at 18; elevation up to 68 deg, never below 20 deg
 // (a lower sun would throw shadows kilometres long). At night the light is the moon: a fixed direction, and the shadows are faint.
 {const t=Math.min(1,Math.max(0,(h-6)/12)),el=Math.max(0.35,Math.sin(t*Math.PI)*1.19),ce=Math.cos(el),dx=Math.cos(Math.PI*t)*ce,dy=-Math.sin(Math.PI*t)*ce*0.8-0.2*ce,dz=Math.sin(el),
   mx=-0.45,my=0.55,mz=0.7,k=DAYC.night,x=dx+(mx-dx)*k,y=dy+(my-dy)*k,z=dz+(mz-dz)*k,l=Math.hypot(x,y,z);DAYC.sun=[x/l,y/l,z/l];DAYC.shAmt=1+(0.3-1)*k}}
const DAY_LABEL={auto:'Giờ: tự động',day:'Giờ: ban ngày',night:'Giờ: ban đêm'};
function dayCycle(){DAY_MODE=DAY_MODE==='auto'?'day':DAY_MODE==='day'?'night':'auto';localStorage.setItem('daymode',DAY_MODE)}
const dayText=()=>{const h=Math.floor(DAYC.hour),m=Math.floor((DAYC.hour-h)*60);return(h<10?'0':'')+h+':'+(m<10?'0':'')+m};

// ---- Timed events. A map file may carry  "events":[{type, id, start, end, x, y, ...}]  ("days":[[1,9],[10,9]] = every year on 9 Jan and 9 Oct, whole day, local time \"tz\" (default +7); or start/end as UTC ISO strings, e.g. "2027-03-14T17:00:00Z"; an event with neither is a TEST event and only shows when forced with the menu button or ?event=<id>).
// The page decides which are active from the clock; the firmware is not involved, so an event is added or removed just by changing the map and pressing "Update maps".
// Event types are drawn here. To add a type: write a  EVT_<type>(ob, glow, ev)  below and register it in EVT_DRAW.
// ob = solid mesh (lit by the sun), glow = emissive mesh (bright at night). Both are the world's own meshes, so events cost nothing extra to draw.
//
// Clock: the phone / computer clock if it looks sane (after 2024), otherwise the board's NTP time sent in every packet ("ut"), otherwise no event is active.
let BOARD_UT=0,BOARD_UT_AT=0;   // last "ut" from the board (UTC seconds) and when it arrived (performance.now)
function evtNowMs(){const d=Date.now();if(d>1704067200000)return d;   // phone clock is after 2024-01-01: believe it
 if(BOARD_UT>1700000000)return BOARD_UT*1000+(performance.now()-BOARD_UT_AT);return 0}
function evtActive(ev){const t=evtNowMs();if(EVT_FORCE===ev.id)return true;if(EVT_FORCE==='off')return false;if(!t)return false;
 // yearly schedule: ev.days = [[month,day],...] in the local time of ev.tz (hours from UTC, default 7 = Vietnam). The event is on from 00:00 to 24:00 of each listed day, every year.
 if(ev.days&&ev.days.length){const d=new Date(t+(ev.tz===undefined?7:ev.tz)*3600000),m=d.getUTCMonth()+1,day=d.getUTCDate();for(const q of ev.days)if(q[0]===m&&q[1]===day)return true;if(!ev.start&&!ev.end)return false}
 if(!ev.start&&!ev.end)return false;   // no schedule = a test event: only the "Sự kiện" button turns it on
 if(ev.start&&t<Date.parse(ev.start))return false;if(ev.end&&t>Date.parse(ev.end))return false;return true}
function evtList(){return (WD&&WD.events)||[]}
// DEV MODE: the "Sự kiện" button (and the ?event=<id> link) exist only for the developer. Open the page once with ?dev=1 to switch them on in this browser (it is remembered); ?dev=0 switches them off.
// A normal user never sees either, so an event can only run by its calendar.
const EVT_DEV=(()=>{const q=new URLSearchParams(location.search).get('dev');if(q==='1')localStorage.setItem('evtdev','1');else if(q==='0')localStorage.removeItem('evtdev');return localStorage.getItem('evtdev')==='1'})();
document.addEventListener('DOMContentLoaded',()=>{const b=document.getElementById('ev');if(b)b.style.display=EVT_DEV?'':'none'});
if(typeof document!=='undefined'&&document.readyState!=='loading'){const b=document.getElementById('ev');if(b)b.style.display=EVT_DEV?'':'none'}
let EVT_FORCE=(()=>{if(!EVT_DEV)return null;return new URLSearchParams(location.search).get('event')||localStorage.getItem('evtforce')||null})();   // ?event=<id> shows one event now, ?event=off hides all (for trying them out)
// the menu button: schedule -> force the first event on now -> all off -> schedule (a way to preview an event before its date)
function evtCycle(){const l=evtList();if(EVT_FORCE===null)EVT_FORCE=l.length?l[0].id:'off';else if(EVT_FORCE!=='off')EVT_FORCE='off';else EVT_FORCE=null;if(EVT_FORCE)localStorage.setItem('evtforce',EVT_FORCE);else localStorage.removeItem('evtforce');
 $('ev').textContent='Sự kiện: '+(EVT_FORCE===null?'theo lịch':EVT_FORCE==='off'?'tắt hết':'bật thử')}
function evtSig(){return evtList().map(e=>e.id+(evtActive(e)?'1':'0')).join('|')}   // changes when an event starts or ends: the world is rebuilt then
function glEvents(ob,glow,inT){for(const ev of evtList()){if(!evtActive(ev))continue;if(!inT||inT(ev.x,ev.y)){const f=EVT_DRAW[ev.type];if(f)f(ob,glow,ev)}
  if(ev.scatter){const f=EVT_SCATTER[ev.type];if(f)f(ob,glow,ev,inT)}}}   // scatter: decorations spread over the buildings and trees round the event (each tile draws its own share)


// ---- pixel text: 5x7 capitals + Vietnamese marks. evtText(text, cb) calls cb(x0,x1,y0,y1) once per horizontal run of lit pixels (units: 1 pixel, y=0 is the baseline, marks go to y=7..9 and y=-1) and returns the width in pixels.
const EVF_SRC={A:'01110,10001,10001,11111,10001,10001,10001',B:'11110,10001,10001,11110,10001,10001,11110',C:'01110,10001,10000,10000,10000,10001,01110',D:'11110,10001,10001,10001,10001,10001,11110',
 E:'11111,10000,10000,11110,10000,10000,11111',F:'11111,10000,10000,11110,10000,10000,10000',G:'01110,10001,10000,10111,10001,10001,01111',H:'10001,10001,10001,11111,10001,10001,10001',I:'01110,00100,00100,00100,00100,00100,01110',
 J:'00111,00010,00010,00010,00010,10010,01100',K:'10001,10010,10100,11000,10100,10010,10001',L:'10000,10000,10000,10000,10000,10000,11111',M:'10001,11011,10101,10101,10001,10001,10001',N:'10001,11001,10101,10011,10001,10001,10001',
 O:'01110,10001,10001,10001,10001,10001,01110',P:'11110,10001,10001,11110,10000,10000,10000',Q:'01110,10001,10001,10001,10101,10010,01101',R:'11110,10001,10001,11110,10100,10010,10001',S:'01111,10000,10000,01110,00001,00001,11110',
 T:'11111,00100,00100,00100,00100,00100,00100',U:'10001,10001,10001,10001,10001,10001,01110',V:'10001,10001,10001,10001,10001,01010,00100',W:'10001,10001,10001,10101,10101,11011,10001',X:'10001,10001,01010,00100,01010,10001,10001',
 Y:'10001,10001,01010,00100,00100,00100,00100',Z:'11111,00001,00010,00100,01000,10000,11111','!':'00100,00100,00100,00100,00100,00000,00100','0':'01110,10001,10011,10101,11001,10001,01110','1':'00100,01100,00100,00100,00100,00100,01110',
 '2':'01110,10001,00001,00110,01000,10000,11111','3':'11110,00001,00001,01110,00001,00001,11110','4':'00010,00110,01010,10010,11111,00010,00010','5':'11111,10000,11110,00001,00001,10001,01110','6':'01110,10000,10000,11110,10001,10001,01110',
 '7':'11111,00001,00010,00100,01000,01000,01000','8':'01110,10001,10001,01110,10001,10001,01110','9':'01110,10001,10001,01111,00001,00001,01110',' ':'00000,00000,00000,00000,00000,00000,00000'};
const EVF={};for(const k in EVF_SRC)EVF[k]=EVF_SRC[k].split(',').map(r=>parseInt(r,2));EVF['Đ']=EVF.D.map((r,i)=>i===3?31:r);
const EVM={'\u0300':[[1,8],[2,7]],'\u0301':[[2,7],[3,8]],'\u0309':[[2,8],[3,8],[3,7]],'\u0303':[[1,7],[2,8],[3,7],[4,8]],'\u0302':[[1,7],[2,8],[3,7]],'\u0306':[[1,8],[2,7],[3,8]],'\u0323':[[2,-1]],'\u031B':[[5,6],[5,5]]};
function evtText(text,cb){const chars=[...text.toUpperCase().normalize('NFC')];let n=0;
 for(const ch of chars){const x0=n*6;n++;const d=ch==='Đ'?'Đ':ch.normalize('NFD'),base=d[0],g=EVF[base]||EVF[' '],marks=[...d.slice(1)];
  for(let r=0;r<7;r++){const bits=g[r],y=6-r;let x=0;while(x<5){if(bits&(16>>x)){let e=x;while(e<5&&(bits&(16>>e)))e++;cb(x0+x,x0+e,y,y+1);x=e}else x++}}
  const shape=marks.some(m=>m==='\u0302'||m==='\u0306');
  for(const m of marks){const pts=EVM[m];if(!pts)continue;const up=shape&&(m==='\u0300'||m==='\u0301'||m==='\u0309'||m==='\u0303');for(const [px,py] of pts)cb(x0+px+(up?1:0),x0+px+(up?1:0)+1,py+(up?1:0),py+(up?1:0)+1)}}
 return Math.max(1,n*6-1)}
function evtTextW(text){return Math.max(1,[...text].length*6-1)}
// A banner cloth with text on a vertical plane. P(u,v,w)->world; the cloth spans u in [-W/2,W/2], hangs from w=top down 12*p; v is the plane's offset; dir=+1 reads left-to-right along +u (seen from -v), -1 the other way.
// Letters are 0.1 m in front of the cloth on the viewer's side. g has quad(a,b,c,d,col).
function evtBanner(g,P,W,top,p,text,cloth,ink,vCloth,dir){const Hc=12*p,bot=top-Hc;g.quad(P(-W/2,vCloth,bot),P(W/2,vCloth,bot),P(W/2,vCloth,top),P(-W/2,vCloth,top),cloth);
 const tw=evtTextW(text)*p,vL=vCloth-0.1*dir;   // dir=+1: viewer at -v, letters toward -v
 evtText(text,(x0,x1,y0,y1)=>{const a=dir>0?-tw/2+x0*p:tw/2-x0*p,b=dir>0?-tw/2+x1*p:tw/2-x1*p,w0=bot+0.5*p+(y0+1)*p,w1=bot+0.5*p+(y1+1)*p;g.quad(P(a,vL,w0),P(b,vL,w0),P(b,vL,w1),P(a,vL,w1),ink)})}
// ---- birthday: a round table with a cake (candles light up at night), a ring of balloons on poles, a banner arch with pennants, ground confetti, and string lights between four posts.
// ev: x,y (centre, flat ground), scale (1 = 22 m across), accent (optional colour index)
const BDAY_COL=[[255,70,120],[255,200,50],[70,200,255],[130,230,110],[190,110,255],[255,140,60]];
function EVT_birthday(ob,glow0,ev){const both={tri:(a,b,c,k)=>{ob.tri(a,b,c,k);glow0.tri(a,b,c,k)},quad:(a,b,c,d,k)=>{ob.quad(a,b,c,d,k);glow0.quad(a,b,c,d,k)},box:(P,k)=>{ob.box(P,k);glow0.box(P,k)}},glow=both;   // banner, flames, bulbs and confetti are drawn in the solid mesh too, so they show by day; at night the emissive copy lights them
 const x=ev.x,y=ev.y,S=ev.scale||1,K=ev.cake||3.2,KS=S*K,z=glMeshH(x,y),R=Math.max(11*S,3.0*KS+3),rnd=(i)=>{const h=Math.sin((x+i*17.3)*12.9898+(y-i*3.1)*78.233)*43758.5453;return h-Math.floor(h)};
 // party floor: a flat cream disc with a coloured rim
 const seg=28;for(let k=0;k<seg;k++){const a0=k/seg*6.2832,a1=(k+1)/seg*6.2832,P=(r,a)=>[x+Math.cos(a)*r,y+Math.sin(a)*r,glMeshH(x+Math.cos(a)*r,y+Math.sin(a)*r)+0.18];
  ob.tri([x,y,z+0.18],P(R,a0),P(R,a1),[236,224,200]);ob.quad(P(R-0.9,a0),P(R,a0),P(R,a1),P(R-0.9,a1),BDAY_COL[k%BDAY_COL.length])}
 // table + 3-tier cake, K times a normal cake so it is as big as a building (K=3.2: 18 m tall, 14 m across at the bottom)
 const zt=z+0.2;glCyl(ob,x,y,zt,zt+1.1*K,2.4*KS,[150,92,56],20);glCyl(ob,x,y,zt+1.1*K,zt+1.25*K,3.0*KS,[250,246,240],20);
 const tiers=[[2.2,1.6,[255,150,190]],[1.6,1.5,[255,230,150]],[1.0,1.3,[190,230,255]]];let zc=zt+1.25*K;
 for(const [r,h,c] of tiers){glCyl(ob,x,y,zc,zc+h*K,r*KS,c,20);glCyl(ob,x,y,zc+(h-0.2)*K,zc+h*K,(r+0.12)*KS,[255,255,255],20);zc+=h*K}
 // candles: 10 round the top tier, each a stick with an emissive flame
 for(let k=0;k<10;k++){const a=k/10*6.2832,cx=x+Math.cos(a)*0.62*KS,cy=y+Math.sin(a)*0.62*KS,w=0.05*K;glBox3(ob,cx-w,cy-w,zc,cx+w,cy+w,zc+0.55*K,BDAY_COL[k%BDAY_COL.length]);
  const fl=0.5+0.5*Math.sin(k*1.9);glBox3(glow,cx-0.06*K,cy-0.06*K,zc+0.55*K,cx+0.06*K,cy+0.06*K,zc+0.78*K,[255,Math.floor(190+60*fl),70])}
 // balloons: 12 poles round the floor, a balloon (octahedron) on a string above each
 for(let k=0;k<12;k++){const a=k/12*6.2832+0.2,bx=x+Math.cos(a)*(R-1.2),by=y+Math.sin(a)*(R-1.2),bz=glMeshH(bx,by),hh=5.5+rnd(k)*3.5,c=BDAY_COL[k%BDAY_COL.length];
  glBox3(ob,bx-0.04,by-0.04,bz,bx+0.04,by+0.04,bz+hh,[230,230,235]);const r=1.0+rnd(k+9)*0.35,zb=bz+hh+r;   // the balloon: 8 triangles, the lower half darker
  const t=[bx,by,zb+r*1.15],bm=[bx,by,zb-r*1.1],p=[[bx+r,by,zb],[bx,by+r,zb],[bx-r,by,zb],[bx,by-r,zb]];
  for(let i=0;i<4;i++){const u=p[i],v=p[(i+1)&3];ob.tri(t,u,v,c);ob.tri(bm,v,u,gsc(c,0.72))}
  for(let i=0;i<4;i++){const u=p[i],v=p[(i+1)&3];glow0.tri(t,u,v,c);glow0.tri(bm,v,u,gsc(c,0.72))}}   // the whole balloon is also in the emissive mesh (drawn only at night, same colours): it glows
 // banner arch: two posts at the "front" (south) of the floor and a strip between them with a pennant string
 const ax0=x-R*0.9,ax1=x+R*0.9,ay=y-R-3.5,az0=glMeshH(ax0,ay),az1=glMeshH(ax1,ay),ah=10.5;   // the arch stands 3.5 m clear of the floor edge and 10 m tall, so it frames the cake instead of hiding it
 glBox3(ob,ax0-0.2,ay-0.2,az0,ax0+0.2,ay+0.2,az0+ah,[200,200,210]);glBox3(ob,ax1-0.2,ay-0.2,az1,ax1+0.2,ay+0.2,az1+ah,[200,200,210]);
 const txt=(ev.text||'CHÚC MỪNG SINH NHẬT!').toUpperCase(),Wb=ax1-ax0,pb=Math.min(0.26,Wb*0.94/evtTextW(txt)),topb=Math.min(az0,az1)+ah-0.5,zb=topb-12*pb,Pb=(u,v,w)=>[(ax0+ax1)/2+u,ay+v,w];
 evtBanner(glow,Pb,Wb,topb,pb,txt,[235,60,110],[255,255,255],0,1);evtBanner(glow,Pb,Wb,topb,pb,txt,[235,60,110],[255,255,255],0,-1);   // front (south) and back (north) both read correctly
 for(let k=0;k<20;k++){const u=ax0+(ax1-ax0)*(k+0.5)/20,sag=Math.sin((k+0.5)/20*3.1416)*1.2,zp=zb-0.2-sag;ob.tri([u-0.5,ay,zp],[u+0.5,ay,zp],[u,ay,zp-1.0],BDAY_COL[(k*2)%BDAY_COL.length])}
 // string lights: four posts at the corners, a sagging line of 24 warm bulbs along each side (emissive)
 const C=[[R*0.75,R*0.75],[-R*0.75,R*0.75],[-R*0.75,-R*0.75],[R*0.75,-R*0.75]],post=C.map(([dx,dy])=>{const px=x+dx,py=y+dy,pz=glMeshH(px,py);glBox3(ob,px-0.1,py-0.1,pz,px+0.1,py+0.1,pz+6.2,[90,70,60]);return[px,py,pz+6.0]});
 for(let i=0;i<4;i++){const A=post[i],B=post[(i+1)&3];for(let k=0;k<24;k++){const t=(k+0.5)/24,sag=Math.sin(t*3.1416)*1.5,px=A[0]+(B[0]-A[0])*t,py=A[1]+(B[1]-A[1])*t,pz=A[2]+(B[2]-A[2])*t-sag;
   glBox3(glow,px-0.12,py-0.12,pz-0.12,px+0.12,py+0.12,pz+0.12,[255,214+(k&3)*10,140]);}}
 // confetti: small coloured flat squares on the floor
 for(let k=0;k<90;k++){const a=rnd(k+31)*6.2832,r=Math.sqrt(rnd(k+57))*(R-1.5),cx=x+Math.cos(a)*r,cy=y+Math.sin(a)*r,cz=glMeshH(cx,cy)+0.22,s=0.22,c=BDAY_COL[k%BDAY_COL.length],q=rnd(k+77)*3;
  glow.quad([cx-s,cy-s*0.6,cz],[cx+s,cy-s*0.6+q*0.02,cz],[cx+s,cy+s*0.6,cz],[cx-s,cy+s*0.6,cz],gsc(c,0.8))}}
const EVT_DRAW={birthday:EVT_birthday};

// a cylinder (n sides), used by the cake and table
function glCyl(g,x,y,z0,z1,r,col,n){const top=gsc(col,1.12);for(let k=0;k<n;k++){const a0=k/n*6.2832,a1=(k+1)/n*6.2832,c0=Math.cos(a0),s0=Math.sin(a0),c1=Math.cos(a1),s1=Math.sin(a1);
 g.quad([x+c0*r,y+s0*r,z0],[x+c1*r,y+s1*r,z0],[x+c1*r,y+s1*r,z1],[x+c0*r,y+s0*r,z1],col);g.tri([x,y,z1],[x+c0*r,y+s0*r,z1],[x+c1*r,y+s1*r,z1],top)}}

// ---- "HAPPY BIRTHDAY" greeting on the screen, shown while a birthday event is active and the camera is within 450 m of it. It is HTML, so it needs no font in the 3D scene.
function evtGreeting(d){let el=document.getElementById('evg');if(!el){el=document.createElement('div');el.id='evg';el.style.cssText='position:fixed;left:50%;top:15%;transform:translateX(-50%);z-index:30;pointer-events:none;font:700 clamp(18px,4.4vw,38px) system-ui;color:#fff;text-shadow:0 0 12px #ff5a8c,0 2px 4px #000;text-align:center;display:none;white-space:pre-line';document.body.appendChild(el)}
 let msg='';for(const ev of evtList())if(ev.type==='birthday'&&evtActive(ev)&&Math.hypot(ev.x-d[0],ev.y-d[1])<450){msg=ev.greeting||ev.text||'CHÚC MỪNG SINH NHẬT!';break}
 if(el.textContent!==msg){el.textContent=msg;el.style.display=msg?'block':'none'}}

// ---- scattered decoration: ev.scatter = {radius (m round ev.x,y), houses (0..1 share of buildings), trees (0..1 share of trees)}.
// Which building or tree gets one is decided by a hash of its position, so it is the same on every visit and in every tile.
const evH=(x,y,k)=>{const h=Math.sin(x*12.9898+y*78.233+k*37.719)*43758.5453;return h-Math.floor(h)};
function evtRoofH(h){return h.lv>1?h.lv*3.0:(h.kind===1?5.5:(h.kind===2?2.6:3.6))}   // eave height of glHouse (walls up to here, then the roof)
function EVT_birthday_scatter(ob,glow0,ev,inT){const sc=ev.scatter,R=sc.radius||500,both={tri:(a,b,c,k)=>{ob.tri(a,b,c,k);glow0.tri(a,b,c,k)},quad:(a,b,c,d,k)=>{ob.quad(a,b,c,d,k);glow0.quad(a,b,c,d,k)}};
 const nh=WD.cyber?1e9:(typeof glParams==='function'?glParams().nh:1e9);
 // houses: a string of pennants along the front eave and a cluster of 3 balloons on a pole at one roof corner
 if(sc.houses>0)for(let i=0;i<WD.buildings.length;i++){const b=WD.buildings[i];if(inT&&!inT(b.x,b.y))continue;if(Math.abs(b.x)>=nh||Math.abs(b.y)>=nh)continue;if(Math.hypot(b.x-ev.x,b.y-ev.y)>R)continue;if(evH(b.x,b.y,5)>sc.houses)continue;
  const h=WD.houseAt(i);if(h.w<4||h.d<4)continue;const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,wh=evtRoofH(h);let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(h.x+q[0]*c-q[1]*s,h.y+q[0]*s+q[1]*c));
  const P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,z+w],n=Math.max(3,Math.floor(h.w/1.3)),r0=evH(b.x,b.y,11);
  if(h.w>=7&&h.lv>=1&&evH(b.x,b.y,21)<(sc.banners===undefined?0.5:sc.banners)){const wishes=ev.wishes||['SINH NHẬT VUI VẺ!','CHÚC MỪNG SINH NHẬT','HAPPY BIRTHDAY!','TUỔI MỚI RỰC RỠ!'],t=wishes[Math.floor(evH(b.x,b.y,23)*wishes.length)],Wb=Math.min(h.w-1.2,evtTextW(t)*0.3),pp=Wb/evtTextW(t),topw=Math.max(3.0,wh-0.6),vv=-hd-0.1,cl=BDAY_COL[Math.floor(evH(b.x,b.y,27)*BDAY_COL.length)];
   evtBanner(both,P,Wb,topw,pp,t,[Math.min(255,cl[0]*1.0+30),Math.min(255,cl[1]*1.0+30),Math.min(255,cl[2]*1.0+30)],[30,20,40],vv-0.2,1);
   for(const e of[-1,1]){ob.quad(P(e*Wb/2-0.07,vv-0.02,topw),P(e*Wb/2+0.07,vv-0.02,topw),P(e*Wb/2+0.07,vv-0.02,topw+0.5),P(e*Wb/2-0.07,vv-0.02,topw+0.5),[70,60,60])}}
  for(let k=0;k<n;k++){const u0=-hw+h.w*k/n,u1=-hw+h.w*(k+1)/n,um=(u0+u1)/2,sag=Math.sin((k+0.5)/n*3.1416)*0.5,w0=wh-0.15-sag,col=BDAY_COL[(k+Math.floor(r0*6))%BDAY_COL.length];both.tri(P(u0,-hd-0.1,w0),P(u1,-hd-0.1,w0),P(um,-hd-0.1,w0-1.4),col)}
  const cu=(r0<0.5?1:-1)*hw*0.8,cv=hd*0.8,px=P(cu,cv,wh),pole=3.2+r0*1.5;ob.tri(P(cu-0.05,cv,wh),P(cu+0.05,cv,wh),P(cu,cv,wh+pole),[225,225,230]);ob.tri(P(cu,cv-0.05,wh),P(cu,cv+0.05,wh),P(cu,cv,wh+pole),[225,225,230]);
  for(let k=0;k<3;k++){const a=k*2.1+r0*6,bx=cu+Math.cos(a)*0.85,bv=cv+Math.sin(a)*0.85,bz=wh+pole+0.7+k*0.55,rr=0.8,col=BDAY_COL[(k*2+Math.floor(r0*6))%BDAY_COL.length],t=P(bx,bv,bz+rr*1.15),bt=P(bx,bv,bz-rr*1.1),m=[P(bx+rr,bv,bz),P(bx,bv+rr,bz),P(bx-rr,bv,bz),P(bx,bv-rr,bz)];
   for(let q=0;q<4;q++){ob.tri(t,m[q],m[(q+1)&3],col);ob.tri(bt,m[(q+1)&3],m[q],gsc(col,0.72));glow0.tri(t,m[q],m[(q+1)&3],col);glow0.tri(bt,m[(q+1)&3],m[q],gsc(col,0.72))}}}
 // trees: 4 small coloured lights hung in the canopy (solid by day, emissive at night)
 if(sc.trees>0||sc.gifts>0){const BS=64,x0=inT&&inT.x0!==undefined?inT.x0:ev.x-R,x1=inT&&inT.x1!==undefined?inT.x1:ev.x+R,y0=inT&&inT.y0!==undefined?inT.y0:ev.y-R,y1=inT&&inT.y1!==undefined?inT.y1:ev.y+R;
  for(let bx=Math.floor(Math.max(x0,ev.x-R)/BS);bx<=Math.floor(Math.min(x1,ev.x+R)/BS);bx++)for(let by=Math.floor(Math.max(y0,ev.y-R)/BS);by<=Math.floor(Math.min(y1,ev.y+R)/BS);by++){const blk=objBlock(bx,by,BS);
   for(const o of blk.trees){if(inT&&!inT(o.x,o.y))continue;if(Math.abs(o.x)>=nh||Math.abs(o.y)>=nh)continue;if(Math.hypot(o.x-ev.x,o.y-ev.y)>R)continue;const withLights=evH(o.x,o.y,9)<=sc.trees,withGift=evH(o.x,o.y,31)<(sc.gifts===undefined?0.12:sc.gifts);if(!withLights&&!withGift)continue;
    const z=glMeshH(o.x,o.y),rr=o.s*0.36,zc=z+o.s*(o.conifer?0.45:0.62),q0=evH(o.x,o.y,13)*6.28;
    if(withGift){const ng=1+Math.floor(evH(o.x,o.y,33)*3);for(let g=0;g<ng;g++){const a=q0+g*2.3,gx=o.x+Math.cos(a)*(0.9+g*0.35),gy=o.y+Math.sin(a)*(0.9+g*0.35),gz=glMeshH(gx,gy),sz=0.38+evH(gx,gy,35)*0.3,c1=BDAY_COL[Math.floor(evH(gx,gy,37)*BDAY_COL.length)],c2=BDAY_COL[(Math.floor(evH(gx,gy,37)*BDAY_COL.length)+3)%BDAY_COL.length];
      glBox3(ob,gx-sz,gy-sz,gz,gx+sz,gy+sz,gz+sz*1.5,c1);glBox3(ob,gx-sz*0.2,gy-sz-0.01,gz,gx+sz*0.2,gy+sz+0.01,gz+sz*1.5+0.01,c2);glBox3(ob,gx-sz-0.01,gy-sz*0.2,gz,gx+sz+0.01,gy+sz*0.2,gz+sz*1.5+0.01,c2);   // box with a ribbon cross
      glBox3(ob,gx-sz*0.5,gy-sz*0.12,gz+sz*1.5,gx+sz*0.5,gy+sz*0.12,gz+sz*1.5+sz*0.35,c2);glBox3(ob,gx-sz*0.12,gy-sz*0.5,gz+sz*1.5,gx+sz*0.12,gy+sz*0.5,gz+sz*1.5+sz*0.35,c2)}}   // the bow
    if(withLights)for(let k=0;k<4;k++){const a=q0+k*1.57,lx=o.x+Math.cos(a)*rr*(0.8+0.2*(k&1)),ly=o.y+Math.sin(a)*rr*(0.8+0.2*(k&1)),lz=zc+(k&1?0.35:-0.3)*o.s*0.3,e=0.3,col=BDAY_COL[(k+Math.floor(q0))%BDAY_COL.length];
     both.tri([lx-e,ly,lz-e],[lx+e,ly,lz-e],[lx,ly+e*0.5,lz+e],col);both.tri([lx,ly-e*0.5,lz-e],[lx,ly+e*0.5,lz-e],[lx,ly,lz+e],gsc(col,0.8))}}}}}
const EVT_SCATTER={birthday:EVT_birthday_scatter};

// ---- event clock: real time, or a fixed second with ?evt_fix=<seconds> (to look at one moment of an animation) ----
const EVT_T_FIX=(()=>{const v=new URLSearchParams(location.search).get('evt_fix');return v===null?null:+v})();
const evHash=(i,k)=>{const h=Math.sin(i*12.9898+k*78.233)*43758.5453;return h-Math.floor(h)};
function evtT(now){return EVT_T_FIX!==null?EVT_T_FIX:now/1000}
function evtTower(h){return (WD.sites||[]).find(s=>s.kind==='tower'&&Math.hypot(s.x-h.x,s.y-h.y)<3)}
// a tower named in an active event's "hearts" list: its windows are not lit statically (the heart below lights them)
let EVT_NOLIT=false;
function evtHeartSite(b){for(const ev of evtList()){if(!evtActive(ev))continue;for(const h of (ev.hearts||[]).concat(ev.texts||[]))if(Math.hypot(h.x-b.x,h.y-b.y)<3)return h}return null}

// ---- LIT FACADES (night, dynamic emissive mesh, both long faces of a tower; its own windows are switched off so only these lights show).
// ev.hearts: [{x,y}]  a heart-shaped RIPPLE: a heart outline one window thick is born in the middle, spreads outwards like a wave and fades; only ONE ring is visible at a time: it lives `life` s (default 4), fades out, and the next is born in the middle (`period` defaults to `life`).
// ev.texts:  [{x,y,text,color}]  the letters, one lit pixel per lamp (5x7 font, same as the banners).
// The heart lights the tower's REAL windows (a 1-window-thick outline on the window grid); the letters are finer pixels fitted to the facade.
function glEvDynamic(g,now,pg){const t=evtT(now);for(const ev of evtList()){if(!evtActive(ev))continue;
  if(ev.lakes)evtLakes(g,ev,t,pg);
  for(const h of ev.hearts||[]){const b=evtTower(h);if(b&&Math.hypot(cam.x-b.x,cam.y-b.y)<1100)evtHeart(g,b,t,h)}
  for(const h of ev.texts||[]){const b=evtTower(h);if(b&&Math.hypot(cam.x-b.x,cam.y-b.y)<1100)evtLitText(g,b,t,h)}}}
function evtFacade(b){const c=Math.cos(b.rot),s=Math.sin(b.rot),hw=b.w/2,hd=b.d/2,fl=Math.max(3,b.lv),H=fl*3.4;let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(b.x+q[0]*c-q[1]*s,b.y+q[0]*s+q[1]*c));
 return{hw,hd,H,P:(u,v,w)=>[b.x+u*c-v*s,b.y+u*s+v*c,z+w]}}
// a lit pixel on both long faces: u across, w up, size sz (m)
function evtPixel(g,F,u,w,sz,col){const h=sz/2;for(const v of[-F.hd-0.12,F.hd+0.12])g.quad(F.P(u-h,v,w-h),F.P(u+h,v,w-h),F.P(u+h,v,w+h),F.P(u-h,v,w+h),col)}
// A window of the tower's real grid, lit on both long faces. Columns i = 0..n-1 across, floors r = 0..rows-1 up; the grid is the one glSiteBuilding draws (n=floor((w-2)/3.2), rows=lv-1, 3.4 m per floor).
function evtGrid(b){const F=evtFacade(b),rows=Math.max(3,b.lv)-1,u0=-F.hw+1,u1=F.hw-1,n=Math.max(2,Math.floor((u1-u0)/3.2));return{F,rows,u0,u1,n}}
function evtWin(g,G,i,r,col,back){const uu=G.u0+((back?G.n-1-i:i)+0.5)*(G.u1-G.u0)/G.n,w0=1.2+r*3.4,v=back?G.F.hd+0.12:-G.F.hd-0.12;
 g.quad(G.F.P(uu-0.7,v,w0),G.F.P(uu+0.7,v,w0),G.F.P(uu+0.7,v,w0+1.7),G.F.P(uu-0.7,v,w0+1.7),col)}   // the back face is mirrored so a letter reads correctly from behind too
// The heart is a hand-made 13 x 11 pattern (the outline below, '#'). Its 28 outline cells are walked in order (EVT_HEART_LOOP, [column,row from the top]); the loop is stretched to the size of the ring and
// the points are joined by straight diagonal lines, so the edge runs along diagonals like the pattern instead of stair-steps, and the inside is filled (solid heart). The right half is the mirror of the left, so the heart is always symmetric.
const EVT_HEART_LOOP=[[2,0],[3,0],[4,1],[5,2],[6,3],[7,2],[8,1],[9,0],[10,0],[11,1],[12,2],[12,3],[12,4],[11,5],[10,6],[9,7],[8,8],[7,9],[6,10],[5,9],[4,8],[3,7],[2,6],[1,5],[0,4],[0,3],[0,2],[1,1]];
function evtLine(a,b){let [x0,y0]=a;const[x1,y1]=b,pts=[],dx=Math.abs(x1-x0),dy=Math.abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1;let e=dx-dy;for(;;){pts.push([x0,y0]);if(x0===x1&&y0===y1)break;const e2=2*e;if(e2>-dy){e-=dy;x0+=sx}if(e2<dx){e+=dx;y0+=sy}}return pts}
function evtHeart(g,b,t,h){const G=evtGrid(b),n=G.n,rows=G.rows,life=h.life||4,per=h.period||life;
 // ONE ring at a time: a dot in the middle grows to the size where the heart fills the facade, then fades; the next is born when it is gone.
 const j=Math.floor(t/per),age=t-j*per;if(age>life)return;const u=age/life,k=0.06+0.94*(1-Math.pow(1-u,1.7)),al=Math.min(1,age*4)*(u<0.55?1:Math.pow(1-(u-0.55)/0.45,1.3));if(al<0.07)return;
 const half=Math.max(1,Math.round(n/2*k)),hG=Math.max(1,Math.round(Math.min(rows,n*11/13)*k)),y0=Math.floor((rows-hG)/2),col=[Math.floor(255*al),Math.floor(70*al),Math.floor(125*al)];
 const pts=EVT_HEART_LOOP.map(([c,r])=>{const d=Math.abs(6-c)/6*(half-0.5),X=n/2+(c<6?-1:c>6?1:0)*d;return[Math.round(X-0.5),Math.round(y0+(hG-1)-r*(hG-1)/10)]});   // window i is centred at i+0.5, the axis of the facade is at n/2
 const lit=new Set();for(let i=0;i<pts.length;i++)for(const [x,y] of evtLine(pts[i],pts[(i+1)%pts.length]))lit.add(y*64+x);
 for(const key of Array.from(lit)){const y=Math.floor(key/64),x=key%64;lit.add(y*64+(n-1-x))}   // mirror about the axis: exactly symmetric whatever the rounding did
 // SOLID: flood the outside from the border of the facade (4-neighbour); the diagonal outline is 8-connected so it blocks that flood. Whatever the flood does not reach is inside the heart and lights too.
 const seen=new Set(),st=[];const K=(i,r)=>(r+1)*64+i+1;for(let r=-1;r<=rows;r++)for(let i=-1;i<=n;i++)if(r===-1||r===rows||i===-1||i===n){seen.add(K(i,r));st.push([i,r])}
 while(st.length){const [i,r]=st.pop();for(const [di,dr] of[[1,0],[-1,0],[0,1],[0,-1]]){const ii=i+di,rr=r+dr;if(ii<-1||ii>n||rr<-1||rr>rows||seen.has(K(ii,rr))||(ii>=0&&ii<n&&rr>=0&&rr<rows&&lit.has(rr*64+ii)))continue;seen.add(K(ii,rr));st.push([ii,rr])}}
 for(let r=0;r<rows;r++)for(let i=0;i<n;i++){if(!lit.has(r*64+i)&&seen.has(K(i,r)))continue;for(const back of[false,true])evtWin(g,G,i,r,col,back)}}
// LETTERS: each lit window is one pixel of the letter. 5-wide font if the facade has the columns (3 letters + 2 gaps = 17), else a 4-wide font (3 letters + 2 gaps = 14).
const EVF4={K:'1001,1010,1100,1100,1010,1001,1001',M:'1001,1111,1111,1001,1001,1001,1001',C:'0110,1001,1000,1000,1000,1001,0110',P:'1110,1001,1001,1110,1000,1000,1000',T:'1111,0110,0110,0110,0110,0110,0110',D:'1110,1001,1001,1001,1001,1001,1110'};
function evtLitText(g,b,t,x){const G=evtGrid(b),n=G.n,rows=G.rows,txt=(x.text||'KMC').toUpperCase(),base=x.color||[255,200,90],chars=[...txt];
 const wide=chars.length*6-1<=n,gw=wide?5:4,total=chars.length*(gw+1)-1,i0=Math.floor((n-total)/2),r0=Math.floor((rows-7)/2);
 chars.forEach((ch,ci)=>{const rowsBits=wide?(EVF[ch]||EVF[' ']).map(v=>v.toString(2).padStart(5,'0')):(EVF4[ch]||'0000,0000,0000,0000,0000,0000,0000').split(',');
  for(let r=0;r<7;r++)for(let c=0;c<gw;c++){if(rowsBits[r][c]!=='1')continue;const i=i0+ci*(gw+1)+c,rr=r0+(6-r);if(i<0||i>=n||rr<0||rr>=rows)continue;
   const sh=0.86+0.14*Math.sin(t*3+i*0.9+rr*1.7),col=[Math.min(255,base[0]*sh),Math.min(255,base[1]*sh),Math.min(255,base[2]*sh)];for(const back of[false,true])evtWin(g,G,i,rr,col,back)}})}

// ---- FIREWORKS: `salvo` rockets per period (default 3), all inside the burst area `spread` (a disc of 40 m radius = about a quarter of the square), each with its own offset in time so they do not all fire together.
// ---- FIREWORKS (2D canvas, drawn over the 3D scene). ev.fireworks = {x,y (centre of the square the bursts happen over), spread (m round it, default 40), above (m above the roof of the tallest "hearts" tower, default 12), period (s between bursts, default 1.25)}.
// A rocket climbs from the square, then 44 sparks fly out with drag and a little gravity. Everything is a function of time, nothing is stored. The bursts are over the SQUARE, only their height follows the two towers.
function evtFwTop(ev){let top=-1e9;for(const h of ev.hearts||[]){const b=evtTower(h);if(b){const fl=Math.max(3,b.lv);top=Math.max(top,terrainH(b.x,b.y)+fl*3.4+(fl>=9?4:0))}}return top>-1e8?top:terrainH(ev.x,ev.y)+45}
function evtFireworks(now,W,H,gx){gx=gx||g;const evs=evtList().filter(e=>e.fireworks&&evtActive(e));if(!evs.length)return;const t=evtT(now);gx.save();gx.globalCompositeOperation='lighter';gx.lineCap='round';
 for(const ev of evs){if(Math.hypot(cam.x-(ev.fireworks.x===undefined?ev.x:ev.fireworks.x),cam.y-(ev.fireworks.y===undefined?ev.y:ev.fireworks.y))>1300)continue;const fw=ev.fireworks,fx0=fw.x===undefined?ev.x:fw.x,fy0=fw.y===undefined?ev.y:fw.y,zc=evtFwTop(ev)+(fw.above===undefined?12:fw.above),spread=fw.spread||40,P=fw.period||1.25,salvo=fw.salvo||3,dayK=0.35+0.65*DAYC.night;
  for(let n0=Math.floor(t/P)-3;n0<=Math.floor(t/P);n0++)for(let m=0;m<salvo;m++){const i=n0*8+m,a=t-n0*P-m*(P/salvo)*1.0-evHash(i,77)*0.35;if(a<0||a>4.4)continue;
   const r=k=>{const h=Math.sin((i*13.17+k*7.31+ev.x)*12.9898+(ev.y+k)*78.233)*43758.5453;return h-Math.floor(h)};
   const ang=r(1)*6.2832,rad=Math.sqrt(r(2))*spread,bx=fx0+Math.cos(ang)*rad,by=fy0+Math.sin(ang)*rad,g0=terrainH(bx,by),hue=Math.floor(r(3)*360),zb2=zc+(r(5)-0.5)*7;   // each burst a little higher or lower than the others (+-3.5 m)
   if(a<0.8){const f=q=>1-(1-q)*(1-q),c=project([bx,by,g0+(zb2-g0)*f(a/0.8)],cam,W,H),c2=project([bx,by,g0+(zb2-g0)*f(Math.max(0,a-0.12)/0.8)],cam,W,H);   // the rocket and its short tail
    if(c&&c2){gx.strokeStyle=`rgba(255,230,170,${0.85*dayK})`;gx.lineWidth=Math.max(1.5,0.25*0.9*H/c[2]);gx.beginPath();gx.moveTo(c2[0],c2[1]);gx.lineTo(c[0],c[1]);gx.stroke()}continue}
   const tau=a-0.8,life=Math.max(0,1-tau/3.4),cc=project([bx,by,zb2],cam,W,H);
   if(tau<0.3&&cc){const rr=Math.max(16,4.5*0.9*H/cc[2]*(0.4+tau*3)),gr=gx.createRadialGradient(cc[0],cc[1],0,cc[0],cc[1],rr);gr.addColorStop(0,`rgba(255,255,255,${(1-tau/0.3)*dayK})`);gr.addColorStop(1,`hsla(${hue},100%,60%,0)`);gx.fillStyle=gr;gx.beginPath();gx.arc(cc[0],cc[1],rr,0,7);gx.fill()}   // the flash of the burst
   for(let k=0;k<44;k++){const u=(k+0.5)/44,zd=1-2*u,an=k*2.39996+r(4)*6.28,rr=Math.sqrt(1-zd*zd),dx=rr*Math.cos(an),dy=rr*Math.sin(an),sp=16+12*r(10+k),pos=tt=>{const d1=(1-Math.exp(-0.9*tt))/0.9*sp;return[bx+dx*d1,by+dy*d1,zb2+zd*d1-1.4*tt*tt]};
    const s1=project(pos(tau),cam,W,H),s0=project(pos(Math.max(0,tau-0.09)),cam,W,H);if(!s1||!s0)continue;
    const al=life*life*(0.65+0.35*Math.sin(tau*38+k*1.7))*dayK;gx.strokeStyle=k%3===0?`rgba(255,250,235,${al})`:`hsla(${(hue+(k%2)*35)%360},100%,${62+10*(k%3)}%,${al})`;gx.lineWidth=Math.max(2.2,0.34*0.9*H/s1[2]);gx.beginPath();gx.moveTo(s0[0],s0[1]);gx.lineTo(s1[0],s1[1]);gx.stroke()}}}
 gx.restore()}

// firework sound: called once per burst at the moment it goes off. level 0..1 falls with the distance from the camera (full inside 60 m, a quarter at 600 m, silent past 1400 m).
let EVT_BANG_SEEN=new Map(),EVT_BANG_LAST=0,EVT_NOISE=null;
function evtBangLevel(bx,by,bz){const d=Math.hypot(cam.x-bx,cam.y-by,(cam.z||0)-bz);return d>1400?0:Math.max(0,Math.min(1,60/Math.max(60,d)))*(d>600?0.5:1)}
function evtBang(level){if(level<0.04)return;const lv=Math.round(level*100);
 if(typeof soundWeb!=='undefined'&&soundWeb){if(!AC)sndInit();if(!AC)return;if(AC.state==='suspended')AC.resume();const t=AC.currentTime,vol=Math.pow(Math.max(0,Math.min(1,((typeof S!=='undefined'&&S&&S.sv)||60)/100)),2);
  if(!EVT_NOISE){EVT_NOISE=AC.createBuffer(1,AC.sampleRate*1.4,AC.sampleRate);const c=EVT_NOISE.getChannelData(0);for(let i=0;i<c.length;i++)c[i]=Math.random()*2-1}
  const out=AC.createGain();out.gain.value=0.9*level*vol;out.connect(AC.destination);
  const o=AC.createOscillator();o.type='sine';o.frequency.setValueAtTime(140,t);o.frequency.exponentialRampToValueAtTime(40,t+0.5);const og=AC.createGain();og.gain.setValueAtTime(1,t);og.gain.exponentialRampToValueAtTime(0.001,t+0.6);o.connect(og);og.connect(out);o.start(t);o.stop(t+0.65);   // the thump
  const n=AC.createBufferSource();n.buffer=EVT_NOISE;const f=AC.createBiquadFilter();f.type='bandpass';f.frequency.setValueAtTime(2600,t);f.frequency.exponentialRampToValueAtTime(500,t+0.5);f.Q.value=0.6;const ng=AC.createGain();ng.gain.setValueAtTime(1.1,t);ng.gain.exponentialRampToValueAtTime(0.001,t+0.7);n.connect(f);f.connect(ng);ng.connect(out);n.start(t);n.stop(t+0.8);   // the crack
  for(let k=0;k<9;k++){const tt=t+0.25+Math.random()*1.1,p=AC.createBufferSource();p.buffer=EVT_NOISE;const pf=AC.createBiquadFilter();pf.type='highpass';pf.frequency.value=3500+Math.random()*2500;const pg=AC.createGain();pg.gain.setValueAtTime(0.0001,tt);pg.gain.linearRampToValueAtTime(0.35*Math.random()+0.1,tt+0.004);pg.gain.exponentialRampToValueAtTime(0.0005,tt+0.06);p.connect(pf);pf.connect(pg);pg.connect(out);p.start(tt,Math.random()*0.8);p.stop(tt+0.08)}   // the crackle tail
 }else if(ws&&ws.readyState===1)ws.send('bang:'+lv)}
// look at the bursts that went off since the last frame and play one bang each (the sound is delayed by the distance at 340 m/s like real thunder, capped at 2 s)
function evtBangScan(now){if(EVT_T_FIX!==null)return;const evs=evtList().filter(e=>e.fireworks&&evtActive(e));if(!evs.length)return;const t=evtT(now),nowMs=performance.now();
 for(const ev of evs){const fw=ev.fireworks,fx0=fw.x===undefined?ev.x:fw.x,fy0=fw.y===undefined?ev.y:fw.y,zc=evtFwTop(ev)+(fw.above===undefined?12:fw.above),spread=fw.spread||40,P=fw.period||1.25,salvo=fw.salvo||3;
  for(let n0=Math.floor(t/P)-2;n0<=Math.floor(t/P);n0++)for(let m=0;m<salvo;m++){const i=n0*8+m,a=t-n0*P-m*(P/salvo)-evHash(i,77)*0.35;if(a<0.8||a>1.6)continue;const key=ev.id+':'+i;if(EVT_BANG_SEEN.has(key))continue;EVT_BANG_SEEN.set(key,nowMs);
   const r=k=>{const h=Math.sin((i*13.17+k*7.31+ev.x)*12.9898+(ev.y+k)*78.233)*43758.5453;return h-Math.floor(h)},ang=r(1)*6.2832,rad=Math.sqrt(r(2))*spread,bx=fx0+Math.cos(ang)*rad,by=fy0+Math.sin(ang)*rad,zz=zc+(r(5)-0.5)*7,lv=evtBangLevel(bx,by,zz);
   if(lv>0.04&&nowMs-EVT_BANG_LAST>60){EVT_BANG_LAST=nowMs;const dl=Math.min(2000,Math.hypot(cam.x-bx,cam.y-by)/340*1000)-(a-0.8)*1000;setTimeout(()=>evtBang(lv),Math.max(0,dl))}}}
 if(EVT_BANG_SEEN.size>60)for(const [k,v] of EVT_BANG_SEEN)if(nowMs-v>8000)EVT_BANG_SEEN.delete(k)}

// ---- LAKE LIGHTS: ev.lakes = [{lake:<index in the map's lakes list>, boats:N, lanterns:M, height:m}]. Little paper boats glow on the water, sky lanterns (den troi) rise slowly above it; `height` = how far a lantern climbs above the lake (default 28 m, well below the fireworks).
// Both are placed deterministically inside the lake polygon (never near the shore), move a little with the time, and are drawn in the same dynamic emissive mesh as the facades (night only).
// The positions of one lake are worked out once and kept (EVT_LAKE_CACHE); a boat or lantern is only a few triangles.
const EVT_LAKE_CACHE=new Map();
function evtLakePoints(lk,idx,nBoat,nLan){const key=idx+':'+nBoat+':'+nLan;let c=EVT_LAKE_CACHE.get(key);if(c&&c.wd===WD)return c;
 const pts=[];let tries=0;const rnd=(k)=>{const h=Math.sin((idx*131+k)*12.9898)*43758.5453;return h-Math.floor(h)};
 const shore=(x,y)=>{let b=1e9;const P=lk.p;for(let i=0;i<P.length;i++){const a=P[i],q=P[(i+1)%P.length],dx=q[0]-a[0],dy=q[1]-a[1],L=dx*dx+dy*dy,t=L?Math.max(0,Math.min(1,((x-a[0])*dx+(y-a[1])*dy)/L)):0;b=Math.min(b,Math.hypot(x-(a[0]+t*dx),y-(a[1]+t*dy)))}return b};
 const want=nBoat+nLan;for(let k=0;pts.length<want&&tries<20000;k++,tries++){const x=lk.x0+rnd(k*2+1)*(lk.x1-lk.x0),y=lk.y0+rnd(k*2+2)*(lk.y1-lk.y0);if(WD.lakeAt(x,y)!==lk)continue;if(shore(x,y)<18)continue;
  let far=true;for(const q of pts)if(Math.hypot(q[0]-x,q[1]-y)<13){far=false;break}if(far)pts.push([x,y,rnd(k*7+3)])}
 c={wd:WD,boats:pts.slice(0,nBoat),lanterns:pts.slice(nBoat)};EVT_LAKE_CACHE.set(key,c);return c}
// a paper boat: a flat hull (long thin boat shape, upturned ends), a folded sail and a small warm light inside. Everything glows.
function evtBoat(g,x,y,z,yaw,t,ph,col){const c=Math.cos(yaw),s=Math.sin(yaw),P=(u,v,w)=>[x+u*c-v*s,y+u*s+v*c,z+w],bob=0.12*Math.sin(t*1.3+ph*9),L=3.6,Wd=1.4,hull=[Math.min(255,col[0]*0.9+30),Math.min(255,col[1]*0.9+30),Math.min(255,col[2]*0.9+30)],inner=[255,220,140];
 const w0=bob+0.1,up=1.5+bob;   // the keel is at the water line, the two ends sit higher
 g.quad(P(-L,-Wd*0.2,w0+up),P(-L*0.4,-Wd,w0),P(L*0.4,-Wd,w0),P(L,-Wd*0.2,w0+up),hull);g.quad(P(-L,Wd*0.2,w0+up),P(-L*0.4,Wd,w0),P(L*0.4,Wd,w0),P(L,Wd*0.2,w0+up),gsc(hull,0.8));   // two hull sides
 g.quad(P(-L*0.4,-Wd,w0),P(L*0.4,-Wd,w0),P(L*0.4,Wd,w0),P(-L*0.4,Wd,w0),gsc(hull,0.7));   // the bottom
 g.tri(P(-L*0.9,0,w0+up*0.7),P(L*0.9,0,w0+up*0.7),P(0,0,w0+3.8),gsc(hull,1.1));g.tri(P(L*0.9,0,w0+up*0.7),P(-L*0.9,0,w0+up*0.7),P(0,0,w0+3.8),gsc(hull,1.1));   // the sail, seen from both sides
 const f=0.7+0.3*Math.sin(t*5+ph*20),h=0.4;g.quad(P(-h,-h,w0+0.7),P(h,-h,w0+0.7),P(h,h,w0+0.7),P(-h,h,w0+0.7),[Math.min(255,inner[0]*f),Math.min(255,inner[1]*f),Math.min(255,inner[2]*f)])}
// a SKY LANTERN (den troi / Khong Minh): a tapered paper bag, wider at the top, glowing warm orange, with a small flame under the open bottom. It rises slowly from the water and drifts with the wind,
// fading in near the water and out near the top, then starts again. u = progress 0..1 of one climb; H = how high it climbs above the lake (m).
function evtSkyLantern(g,x,y,z0,H,t,ph,col){const P=70+ph*50,u=((t/P)+ph)%1,k=Math.min(1,0.45+u/0.08*0.55,(1-u)/0.2);if(k<=0.02)return;   // a lantern is already warm when it leaves the water (>=45% light), then fades out at the top
 const X=x+u*22+Math.sin(t*0.35+ph*9)*1.2,Y=y+u*9+Math.cos(t*0.29+ph*7)*1.2,Z=z0+4+u*H+Math.sin(t*0.9+ph*5)*0.25;   // wind: 22 m east and 9 m north over one climb
 const hb=0.75,ht=1.25,h=3.2,sp=0.07*Math.sin(t*1.7+ph*11),pan=[col,[Math.min(255,col[0]*0.8+20),Math.min(255,col[1]*0.75+15),Math.min(255,col[2]*0.7+5)]],
  bk=(c,f)=>[c[0]*f*k,c[1]*f*k,c[2]*f*k];
 const B=[[X-hb,Y-hb,Z],[X+hb,Y-hb,Z],[X+hb,Y+hb,Z],[X-hb,Y+hb,Z]],T=[[X-ht,Y-ht,Z+h],[X+ht,Y-ht,Z+h],[X+ht,Y+ht,Z+h],[X-ht,Y+ht,Z+h]];
 for(let i=0;i<4;i++){const j=(i+1)&3,c=bk(pan[i&1],0.95+0.1*(i&1));g.quad(B[i],B[j],T[j],T[i],c);g.quad(B[j],B[i],T[i],T[j],c)}   // four paper sides (both faces)
 g.quad(T[0],T[1],T[2],T[3],bk(pan[0],0.8));g.quad(T[3],T[2],T[1],T[0],bk(pan[0],0.8));   // the closed top
 for(let i=0;i<4;i++){const j=(i+1)&3,mx=(B[i][0]+B[j][0])/2,my=(B[i][1]+B[j][1])/2,tx=(T[i][0]+T[j][0])/2,ty=(T[i][1]+T[j][1])/2;g.tri([mx,my,Z+0.3],[tx*0.35+mx*0.65,ty*0.35+my*0.65,Z+h*0.55],[mx*0.55+X*0.45,my*0.55+Y*0.45,Z+0.3],bk([255,226,150],0.9))}   // the lit inside shows as a bright patch on each side
 const f=0.8+0.2*Math.sin(t*9+ph*30)+sp,fw=0.22,fh=0.8*f;g.tri([X-fw,Y,Z-0.1],[X+fw,Y,Z-0.1],[X,Y,Z+fh],bk([255,250,210],1));g.tri([X,Y-fw,Z-0.1],[X,Y+fw,Z-0.1],[X,Y,Z+fh],bk([255,250,210],1))}   // the flame
const LANT_COL=[[255,150,45],[255,170,60],[255,135,40],[255,185,80],[250,120,55]];
const LAKE_COL=[[255,120,160],[255,190,80],[120,200,255],[190,140,255],[130,235,160]];
// GLOW (additive, drawn with the same pass as the street-lamp pools): a disc fanned from the centre: bright in the middle, black at the rim, so it blends into the water instead of showing an edge.
function evtGlowDisc(pg,x,y,z,r,col,n){const c0=col,c1=[0,0,0];for(let k=0;k<n;k++){const a0=k/n*6.2832,a1=(k+1)/n*6.2832,A=[x+Math.cos(a0)*r,y+Math.sin(a0)*r,z],B=[x+Math.cos(a1)*r,y+Math.sin(a1)*r,z];
  // a triangle with 3 different vertex colours is not possible in this mesh (one colour per triangle), so the disc is drawn as 3 rings, each darker towards the rim
  }
 for(let ring=0;ring<3;ring++){const r0=ring/3*r,r1=(ring+1)/3*r,f=Math.pow(1-(ring+0.5)/3,1.6),cc=[col[0]*f,col[1]*f,col[2]*f];
  for(let k=0;k<n;k++){const a0=k/n*6.2832,a1=(k+1)/n*6.2832,P=(rr,a)=>[x+Math.cos(a)*rr,y+Math.sin(a)*rr,z];if(ring===0)pg.tri([x,y,z],P(r1,a0),P(r1,a1),cc);else pg.quad(P(r0,a0),P(r1,a0),P(r1,a1),P(r0,a1),cc)}}}
function evtLakes(g,ev,t,pg){for(const L of ev.lakes||[]){const lk=WD.lakes[L.lake];if(!lk)continue;const nB=L.boats===undefined?8:L.boats,nL=L.lanterns===undefined?14:L.lanterns,pts=evtLakePoints(lk,L.lake,nB,nL),H=L.height===undefined?28:L.height;
  if(Math.hypot(cam.x-(lk.x0+lk.x1)/2,cam.y-(lk.y0+lk.y1)/2)>(lk.x1-lk.x0+lk.y1-lk.y0)/2+900)continue;
  pts.boats.forEach((q,i)=>{const x=q[0]+Math.sin(t*0.07+q[2]*9)*3,y=q[1]+Math.cos(t*0.06+q[2]*7)*3;evtBoat(g,x,y,lk.lv,q[2]*6.28+Math.sin(t*0.1+q[2]*4)*0.3,t,q[2],LAKE_COL[i%LAKE_COL.length]);if(pg){const cc=LAKE_COL[i%LAKE_COL.length],f=0.55+0.15*Math.sin(t*5+q[2]*20);evtGlowDisc(pg,x,y,lk.lv+0.12,10,[cc[0]*0.7*f,cc[1]*0.7*f,cc[2]*0.7*f],14)}});   // a coloured pool of light round each boat
  pts.lanterns.forEach((q,i)=>{evtSkyLantern(g,q[0],q[1],lk.lv,H,t,q[2],LANT_COL[i%LANT_COL.length]);if(pg){const P=70+q[2]*50,u=((t/P)+q[2])%1,k=Math.min(1,0.45+u/0.08*0.55,(1-u)/0.2);if(k>0.05){const X=q[0]+u*22,Y=q[1]+u*9,Z=lk.lv+4+u*H,hh=Math.max(0,1-(Z-lk.lv)/(H+14)),f=0.5*k*hh;   // a warm pool on the water straight below a lantern: smaller and fainter the higher it climbs
    evtGlowDisc(pg,X,Y,lk.lv+0.12,8+14*hh,[255*0.55*f,175*0.55*f,70*0.55*f],14);
    // the halo round the lantern in the air (the look of the approved picture): two flat discs of 8 sides facing the camera, the inner bright, the outer twice as wide and half as bright. Hard polygon edges on purpose.
    const ca=Math.atan2(cam.y-Y,cam.x-X),R=3.2,hz=Z+1.6,ux=-Math.sin(ca),uy=Math.cos(ca),hf=0.28*k;for(let r2=0;r2<2;r2++){const rr=R*(1+r2*0.9),ff=hf*(r2?0.45:1),cc2=[255*ff,170*ff,60*ff];for(let a=0;a<8;a++){const a0=a/8*6.2832,a1=(a+1)/8*6.2832,P=(ang)=>[X+ux*Math.cos(ang)*rr,Y+uy*Math.cos(ang)*rr,hz+Math.sin(ang)*rr];pg.tri([X,Y,hz],P(a0),P(a1),cc2)}}}}})}}

// ---- Lam vien planting: the map carries P.lvplants = [[x,y,kind,size,tint],...] (kind 0 round tree, 1 conifer, 2 flower). Drawn with the world's own meshes, one plant = a few triangles.
// A flower is two crossed upright planes (an X): a thin stem and a coloured head on each plane. tint's integer part picks the colour (0 purple, 1 pink, 2 yellow, 3 white, 4 orange).
const LV_PET=[[150,92,230],[255,120,170],[255,214,60],[250,250,246],[255,140,50]],LV_PET2=[[110,62,190],[236,80,130],[240,170,30],[222,222,226],[230,100,30]];
const LV_CROWN=[[70,128,56],[84,142,60],[62,118,60],[96,150,66]],LV_PURPLE=[[150,112,200],[170,130,214],[136,98,188]];
// kind 0: a round-crowned tree in a green that varies from tree to tree. kind 4: the same shape with a lilac crown (a flowering tree like the ones in the plan). Never a conifer.
function glLvTree(g,o){const x=o[0],y=o[1],z=glMeshH(x,y),s=o[3],v=o[4],purple=o[2]===4,cr=purple?LV_PURPLE[Math.floor(v*3)%3]:LV_CROWN[Math.floor(v*4)%4],tr=[92,64,42],w=0.2+0.012*s,r=s*0.36,zc=z+s*0.6;
 g.quad([x-w,y,z-0.2],[x+w,y,z-0.2],[x+w,y,z+s*0.34],[x-w,y,z+s*0.34],tr);g.quad([x,y-w,z-0.2],[x,y+w,z-0.2],[x,y+w,z+s*0.34],[x,y-w,z+s*0.34],tr);
 const t=[x,y,zc+r*0.95],b=[x,y,zc-r*0.7],m=[[x+r,y,zc],[x,y+r,zc],[x-r,y,zc],[x,y-r,zc]];for(let k=0;k<4;k++){g.tri(t,m[k],m[(k+1)%4],gsc(cr,k%2?1.08:0.94));g.tri(b,m[(k+1)%4],m[k],gsc(cr,k%2?0.78:0.68))}}
// kind 1: a slim conifer of 3 stacked cones, in a deep green; the round trees and these alternate in the stands, which gives the park its look.
const LV_PINE=[[34,92,54],[40,100,58],[30,84,50]];
function glLvPine(g,o){const x=o[0],y=o[1],z=glMeshH(x,y),s=o[3],cr=LV_PINE[Math.floor(o[4]*3)%3],tr=[92,64,42],w=0.18+0.01*s;
 g.quad([x-w,y,z-0.2],[x+w,y,z-0.2],[x+w,y,z+s*0.22],[x-w,y,z+s*0.22],tr);g.quad([x,y-w,z-0.2],[x,y+w,z-0.2],[x,y+w,z+s*0.22],[x,y-w,z+s*0.22],tr);
 for(let k=0;k<3;k++){const zb=z+s*(0.18+k*0.24),r=s*(0.28-k*0.07),zt=zb+s*0.4,a=[x+r,y,zb],b=[x,y+r,zb],c=[x-r,y,zb],d=[x,y-r,zb],t=[x,y,zt],col=gsc(cr,0.85+k*0.1);g.tri(a,b,t,col);g.tri(b,c,t,gsc(col,0.82));g.tri(c,d,t,col);g.tri(d,a,t,gsc(col,0.82))}}
function glLvPlant(g,o){const kind=o[2];if(kind===1){glLvPine(g,o);return}if(kind===0||kind===4){glLvTree(g,o);return}
 // A flower = TWO upright planes crossed in an X (8 triangles; the old 3D flower had 17). Each plane: a thin green stem quad and, on top of it, a wider flower-head quad in the petal colour. Both are double-sided (culling is off).
 const x=o[0],y=o[1],z=glMeshH(x,y),s=o[3],ci=Math.floor(o[4])%5,fr=o[4]-Math.floor(o[4]),H=0.5*s+0.3,hw=0.17*s+0.08,hh=0.22*s+0.1,st=0.025,sc=[64,124,54],pc=LV_PET[ci],pd=LV_PET2[ci],a=fr*3.1416;
 for(let k=0;k<2;k++){const ang=a+k*1.5708,cx=Math.cos(ang),cy=Math.sin(ang),c=k?pd:pc;
  g.quad([x-cx*st,y-cy*st,z],[x+cx*st,y+cy*st,z],[x+cx*st,y+cy*st,z+H],[x-cx*st,y-cy*st,z+H],sc);   // stem
  g.quad([x-cx*hw*0.6,y-cy*hw*0.6,z+H-hh*0.2],[x+cx*hw*0.6,y+cy*hw*0.6,z+H-hh*0.2],[x+cx*hw,y+cy*hw,z+H+hh],[x-cx*hw,y-cy*hw,z+H+hh],c)}}   // the head: a trapezoid, narrow at the stem and wide at the top
// The planting is split in two meshes: the TREES (a few hundred triangles each in total) go with the world, the FLOWERS (the bulk) are only built for the part of the park near the drone and rebuilt when the drone moves
// more than 120 m from where they were built, and the farther ones are thinned out (LV_FL). Far flowers are too small to see: nothing is lost, and the park costs nothing when the drone is elsewhere on the map.
let LV_FL=null,LV_FL_AT=[1e9,1e9];const LV_FL_R=160;
function glLvPlants(g,inT){const L=WD.lvplants;if(!L||!L.length)return;for(const o of L){if(o[2]===2)continue;if(inT&&!inT(o[0],o[1]))continue;glLvPlant(g,o)}}   // trees only
function glLvFlowersUpdate(d){const L=WD.lvplants;if(!L||!L.length)return;if(Math.hypot(d[0]-LV_FL_AT[0],d[1]-LV_FL_AT[1])<120&&LV_FL)return;
 LV_FL_AT=[d[0],d[1]];const g=new Geo(4000);let n=0;for(const o of L){if(o[2]!==2)continue;const dx=o[0]-d[0],dy=o[1]-d[1],q=dx*dx+dy*dy;if(q>LV_FL_R*LV_FL_R)continue;
  // thinning with distance: all flowers within 60 m, then a growing share of them (a hash of the flower's position decides, so the same ones stay)
  if(q>3600){const keep=1-(Math.sqrt(q)-60)/(LV_FL_R-60)*0.85,h=Math.sin(o[0]*12.9898+o[1]*78.233)*43758.5453;if(h-Math.floor(h)>keep)continue}
  glLvPlant(g,o);n++}
 LV_FL=glUpload(g,false,LV_FL);LV_FL.cnt=n}
function glLvFlowersDraw(){if(LV_FL&&LV_FL.n)glDraw(LV_FL)}
function glLvReset(){if(LV_FL){glFree(LV_FL);LV_FL=null}LV_FL_AT=[1e9,1e9]}

// Night City has 4584 vehicle lanes, most of them 3 m apart and parallel: drawn as separate strips they pile up into a 200k-triangle mess. glLaneDup(pts) is true when most of a lane lies within
// 5 m of a lane that was already drawn in this build (a 6 m grid remembers where strips have been), so it is skipped. The first lane of a street wins.
const LANE_SEEN=new Map();let LANE_WD=null;
function glLaneDup(pts){if(LANE_WD!==WD){LANE_SEEN.clear();LANE_WD=WD}let hit=0;for(const q of pts){const i=Math.floor(q[0]/6),j=Math.floor(q[1]/6);let f=false;for(let a=-1;a<=1&&!f;a++)for(let b=-1;b<=1;b++)if(LANE_SEEN.has((i+a)*100003+j+b)){f=true;break}if(f)hit++}
 if(hit>pts.length*0.6)return true;for(const q of pts)LANE_SEEN.set(Math.floor(q[0]/6)*100003+Math.floor(q[1]/6),1);return false}

// Roads indexed once per world by a bounding box, so building a tile looks at the few roads that touch it instead of testing all of them.
let RB_WD=null,RB=[];
function glRoadsNear(x0,y0,x1,y1){if(RB_WD!==WD){RB_WD=WD;RB=WD.roads.map(r=>{let a=1e9,b=1e9,c=-1e9,d=-1e9;for(const q of r.p){if(q[0]<a)a=q[0];if(q[0]>c)c=q[0];if(q[1]<b)b=q[1];if(q[1]>d)d=q[1]}return{r,a,b,c,d}})}
 const out=[];for(const e of RB)if(e.c>=x0&&e.a<=x1&&e.d>=y0&&e.b<=y1)out.push(e.r);return out}

// ---- Night City scenery on the open ground (positions come from the pack: tools/pack_nightcity.py puts them clear of roads, buildings and water).
// 0 holo tree: dark trunk, a stack of three glowing neon cones.  1 gate: two pylons and a big neon ring you can fly through.  2 landing pad: a round pad with a glowing H and rim.
// 3 radio mast: a thin lattice tower with blinking-red tip (steady glow).  4 monolith: a tall dark slab with one glowing stripe.  Few triangles each (tree 24, gate ~90, pad ~50, mast ~40, monolith ~20). ----
const PCOL=[[255,40,160],[20,235,255],[180,60,255],[255,150,40],[90,255,150]];
function glProps(ob,glow,inT){if(!WD.props||!WD.props.length)return;
 for(const p of WD.props){const kind=p[0],x=p[1],y=p[2],s=p[3];if(inT&&!inT(x,y))continue;const z=glMeshH(x,y),c=PCOL[Math.floor(s*5)%5],c2=PCOL[(Math.floor(s*5)+2)%5];
  if(kind===0){const h=3.2+s*2.6,w=0.18;glBox3(ob,x-w,y-w,z-0.2,x+w,y+w,z+h*0.45,[44,38,60]);
   for(let k=0;k<3;k++){const zb=z+h*(0.30+k*0.22),r=1.9-k*0.5,zt=zb+h*0.34,col=k===1?c2:c,a=[x+r,y,zb],b=[x,y+r,zb],d=[x-r,y,zb],e=[x,y-r,zb],t=[x,y,zt];glow.tri(a,b,t,col);glow.tri(b,d,t,gsc(col,0.8));glow.tri(d,e,t,col);glow.tri(e,a,t,gsc(col,0.8))}}
  else if(kind===1){const R=11+s*5,H=R+6,w=0.9,seg=22;glBox3(ob,x-R-w,y-w,z-0.5,x-R+w,y+w,z+H,[40,34,64]);glBox3(ob,x+R-w,y-w,z-0.5,x+R+w,y+w,z+H,[40,34,64]);   // pylons (the ring is in the x-z plane)
   const th=0.7,zc=z+H;for(let k=0;k<seg;k++){const a0=k/seg*6.2832,a1=(k+1)/seg*6.2832,x0=x+Math.cos(a0)*R,z0=zc+Math.sin(a0)*R*0.62,x1=x+Math.cos(a1)*R,z1=zc+Math.sin(a1)*R*0.62,o=Math.cos(a0)*R,o1=Math.cos(a1)*R;
    const col=k%2?c:c2;glow.quad([x0,y-th,z0],[x1,y-th,z1],[x1,y+th,z1],[x0,y+th,z0],col)}
   glBox3(ob,x-R-w*1.5,y-w*1.5,z+H-0.2,x-R+w*1.5,y+w*1.5,z+H+1.2,[70,60,100]);glBox3(ob,x+R-w*1.5,y-w*1.5,z+H-0.2,x+R+w*1.5,y+w*1.5,z+H+1.2,[70,60,100])}
  else if(kind===2){const R=7+s*2,seg=18;let zz=z;for(const [dx,dy] of[[R,0],[-R,0],[0,R],[0,-R]])zz=Math.max(zz,glMeshH(x+dx,y+dy));zz+=0.25;
   for(let k=0;k<seg;k++){const a0=k/seg*6.2832,a1=(k+1)/seg*6.2832,P=(r,a)=>[x+Math.cos(a)*r,y+Math.sin(a)*r,zz];ob.tri([x,y,zz],P(R,a0),P(R,a1),[54,50,78]);glow.quad(P(R-0.5,a0),P(R,a0),P(R,a1),P(R-0.5,a1),c)}
   const hw=R*0.42,hh=R*0.55,t=0.55,zz2=zz+0.06;glow.quad([x-hw,y-hh,zz2],[x-hw+t,y-hh,zz2],[x-hw+t,y+hh,zz2],[x-hw,y+hh,zz2],c2);glow.quad([x+hw-t,y-hh,zz2],[x+hw,y-hh,zz2],[x+hw,y+hh,zz2],[x+hw-t,y+hh,zz2],c2);glow.quad([x-hw,y-t/2,zz2],[x+hw,y-t/2,zz2],[x+hw,y+t/2,zz2],[x-hw,y+t/2,zz2],c2)}
  else if(kind===3){const H=34+s*30,w=0.5;for(let k=0;k<4;k++){const f=1-k*0.18,hh=H/4,z0=z+k*hh,z1=z0+hh,w0=w*(2.2-k*0.4),w1=w*(2.2-(k+1)*0.4);
    for(const [sx,sy] of[[1,1],[-1,1],[-1,-1],[1,-1]])ob.quad([x+sx*w0,y+sy*w0,z0],[x+sx*w0*0.9,y+sy*w0*0.9,z0],[x+sx*w1*0.9,y+sy*w1*0.9,z1],[x+sx*w1,y+sy*w1,z1],[58,54,84]);
    for(const [ax,ay,bx,by] of[[1,1,-1,1],[-1,1,-1,-1],[-1,-1,1,-1],[1,-1,1,1]])ob.tri([x+ax*w0,y+ay*w0,z0],[x+bx*w0,y+by*w0,z0],[x+(ax+bx)/2*w1,y+(ay+by)/2*w1,z1],[44,40,70])}
   glBox3(glow,x-0.5,y-0.5,z+H,x+0.5,y+0.5,z+H+1.4,[255,40,40])}
  else{const H=14+s*22,w=1.6+s*1.2;glBox3(ob,x-w,y-w*0.5,z-0.5,x+w,y+w*0.5,z+H,[34,30,52]);glow.quad([x-w*0.5,y-w*0.5-0.05,z+H*0.15],[x+w*0.5,y-w*0.5-0.05,z+H*0.15],[x+w*0.5,y-w*0.5-0.05,z+H*0.9],[x-w*0.5,y-w*0.5-0.05,z+H*0.9],c);glBox3(glow,x-w,y-w*0.5,z+H,x+w,y+w*0.5,z+H+0.25,c2)}}}

// ---- Shadow map. One 2048 x 2048 depth image of the scene seen from the sun, orthographic, covering a 480 m square (SH_R = 240 m each way) ahead of the drone. Everything outside fades to "no shadow".
// It is re-rendered only now and then (the sun barely moves; the box is snapped to texels so shadows do not crawl), so the per-frame cost is one texture lookup per pixel. ----
const SH_N=2048,SH_R=240,SH_D=900;
const v3x=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],v3n=a=>{const l=Math.hypot(a[0],a[1],a[2])||1;return[a[0]/l,a[1]/l,a[2]/l]},v3d=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
function glShadowMake(gl,unit){const t=gl.createTexture();gl.activeTexture(unit);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.DEPTH_COMPONENT24,SH_N,SH_N,0,gl.DEPTH_COMPONENT,gl.UNSIGNED_INT,null);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_FUNC,gl.LEQUAL);
 const fb=gl.createFramebuffer();gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,gl.TEXTURE_2D,t,0);gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);
 const ok=gl.checkFramebufferStatus(gl.FRAMEBUFFER)===gl.FRAMEBUFFER_COMPLETE;gl.bindFramebuffer(gl.FRAMEBUFFER,null);return{tex:t,fb,ok}}
function glShadowInit(){const gl=GLV.gl;GLV.sh={ok:false,tex:null,fb:null,M:new Float32Array(16),c:[1e9,1e9],sun:[0,0,1],t:0,dirty:true,queue:null};const S=GLV.sh;
 try{const A=glShadowMake(gl,gl.TEXTURE1),B=glShadowMake(gl,gl.TEXTURE1);gl.activeTexture(gl.TEXTURE0);S.show=A;S.build=B;S.ok=A.ok&&B.ok;S.tex=A.tex}
 catch(e){S.ok=false;console.log('shadow map unavailable',e)}
 if(!S.tex){const t=gl.createTexture();gl.activeTexture(gl.TEXTURE1);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.DEPTH_COMPONENT24,1,1,0,gl.DEPTH_COMPONENT,gl.UNSIGNED_INT,null);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);S.tex=t;gl.activeTexture(gl.TEXTURE0)}}
let FPS_EMA=60,FPS_LAST=0,SH_PAUSE=false;
function glFpsTick(now){if(FPS_LAST){const dt=now-FPS_LAST;if(dt>0&&dt<1000)FPS_EMA+= (1000/dt-FPS_EMA)*0.05}FPS_LAST=now;if(FPS_EMA<28)SH_PAUSE=true;else if(FPS_EMA>45)SH_PAUSE=false}   // the shadow rebuild is skipped while the frame rate is low
function glShadowUpdate(d,now){const gl=GLV.gl;if(!GLV.sh)glShadowInit();const S=GLV.sh;if(!S.ok)return;glFpsTick(now);if(SH_PAUSE&&!S.queue)return;
 const sun=DAYC.sun,hd=cam.yaw+Math.PI/2,cw=[d[0]+Math.cos(hd)*70,d[1]+Math.sin(hd)*70,d[2]];
 // The map is rebuilt in SLICES, not all at once: a full redraw of every tile in 900 m in one frame was the stutter. Now:
 //  - when the sun turned a little or the view moved 35 m, the light matrix is recomputed and a rebuild is STARTED: it clears the depth image once and queues the pieces to draw
 //  - then ONE piece (the far ground, or one 400 m tile) is drawn per frame, nearest first, so a whole map takes 5..12 frames instead of one very long frame
 const moved=Math.hypot(cw[0]-S.c[0],cw[1]-S.c[1])>35,turned=v3d(sun,S.sun)<Math.cos(0.0105);
 if((moved||turned||(S.dirty&&now-S.t>250))&&!S.queue){   // start a rebuild only when the last one is finished
  S.t=now;S.dirty=false;S.sun=sun.slice();S.c=[cw[0],cw[1]];
  const f=[-sun[0],-sun[1],-sun[2]],r=v3n(v3x(f,Math.abs(f[2])>0.95?[1,0,0]:[0,0,1])),u=v3x(r,f),ts=2*SH_R/SH_N;
  const cx=Math.round(v3d(r,cw)/ts)*ts,cy=Math.round(v3d(u,cw)/ts)*ts,cz=v3d(f,cw),M=S.nextM||(S.nextM=new Float32Array(16));
  M[0]=r[0]/SH_R;M[1]=u[0]/SH_R;M[2]=f[0]/SH_D;M[3]=0;M[4]=r[1]/SH_R;M[5]=u[1]/SH_R;M[6]=f[1]/SH_D;M[7]=0;M[8]=r[2]/SH_R;M[9]=u[2]/SH_R;M[10]=f[2]/SH_D;M[11]=0;M[12]=-cx/SH_R;M[13]=-cy/SH_R;M[14]=-cz/SH_D;M[15]=1;
  const q=[];if(glBig()){if(TILE_FAR)q.push([0,TILE_FAR]);const T2=[];for(const T of TILES.values()){const dd=Math.hypot((T.i+0.5)*TILE-cw[0],(T.j+0.5)*TILE-cw[1]);if(dd<(WD.cyber?420:700))T2.push([dd,T])}T2.sort((a,b)=>a[0]-b[0]);for(const [dd,T] of T2){q.push([dd,T.ground]);q.push([dd,T.objs])}}
  else{q.push([0,GLV.far]);q.push([1,GLV.near]);q.push([2,GLV.objs])}
  S.queue=q;S.qi=0;S.fresh=true}
 if(!S.queue)return;
 // draw a slice: one mesh per frame, except the first slice of a rebuild which also clears the image. The matrix used for the lookups in the main pass only changes when the rebuild is DONE
 // (S.M) so the picture never mixes two different light matrices.
 const n=Math.min(S.queue.length-S.qi,glBig()?2:3);
 gl.bindFramebuffer(gl.FRAMEBUFFER,S.build.fb);gl.viewport(0,0,SH_N,SH_N);gl.disable(gl.BLEND);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.depthMask(true);
 if(S.fresh){gl.clear(gl.DEPTH_BUFFER_BIT);S.fresh=false}
 gl.colorMask(false,false,false,false);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(1.5,3);gl.useProgram(GLV.dp.p);gl.uniformMatrix4fv(GLV.dp.U.uLP,false,S.nextM);
 for(let k=0;k<n;k++)glDraw(S.queue[S.qi+k][1]);S.qi+=n;
 gl.disable(gl.POLYGON_OFFSET_FILL);gl.colorMask(true,true,true,true);gl.bindFramebuffer(gl.FRAMEBUFFER,null);
 if(S.qi>=S.queue.length){const t=S.show;S.show=S.build;S.build=t;S.tex=S.show.tex;S.M.set(S.nextM);S.queue=null;S.ready=true}}   // swap: the finished image is shown, the old one is rebuilt next time   // finished: from the next frame the main pass looks shadows up with the new matrix

// ===== WebGL renderer (depth buffer). Every surface is a triangle with a depth test, so draw order can never be wrong. =====
// Source lives in tools/gl/*.js; tools/embed_gl.py splices it into GamePage.h between the GL markers. The 2D canvas stays as an overlay (drone) and as a fallback.
var GLV=null,GLWHY='';
const GPAL=`const vec3 PAL[16]=vec3[16](vec3(22,40,74),vec3(52,96,150),vec3(110,164,206),vec3(178,214,234),vec3(30,58,38),vec3(54,98,56),vec3(92,142,66),vec3(150,184,92),vec3(98,72,48),vec3(166,136,96),vec3(212,186,120),vec3(78,78,86),vec3(148,146,142),vec3(150,62,50),vec3(70,118,170),vec3(238,236,226));
uniform int uRetro;
// 16-colour palette + 4x4 ordered (Bayer) dither: the look of old 16-colour graphics. Nearest colour by a luma-weighted distance.
vec3 retro(vec3 c){int x=int(mod(gl_FragCoord.x,4.)),y=int(mod(gl_FragCoord.y,4.));
 float b[16]=float[16](0.,8.,2.,10.,12.,4.,14.,6.,3.,11.,1.,9.,15.,7.,13.,5.);c+=(b[y*4+x]/16.-0.47)*0.075;
 vec3 best=PAL[0];float bd=1e9;for(int i=0;i<16;i++){vec3 p=PAL[i]/255.;vec3 d=(c-p)*vec3(0.9,1.2,0.6);float e=dot(d,d);if(e<bd){bd=e;best=p;}}return best;}`;
const GLS={
vs:`#version 300 es
precision highp float;
layout(location=0) in vec3 aPos;layout(location=1) in vec4 aCol;   // aCol.a: 1 = a cyber building wall (gets the lit-window grid), 0 = everything else
uniform vec3 uCam;uniform vec4 uRot;uniform vec4 uProj;
out vec3 vW;out vec3 vCol;out float vFl;
void main(){vec3 d=aPos-uCam;float rx=d.x*uRot.x-d.y*uRot.y,dep=d.x*uRot.y+d.y*uRot.x,q1=d.z*uRot.z+dep*uRot.w,q2=dep*uRot.z-d.z*uRot.w;
 gl_Position=vec4(uProj.x*rx,1.8*q1+uProj.y*q2,uProj.z*q2+uProj.w,q2);vW=aPos;vCol=aCol.rgb;vFl=aCol.a;}`,
fs:`#version 300 es
precision highp float;
precision mediump sampler2D;
in vec3 vW;in vec3 vCol;in float vFl;out vec4 o;
uniform vec3 uCam;uniform int uMode;uniform sampler2D uTex;uniform vec4 uBox;uniform vec3 uSky;uniform vec3 uLight;uniform float uNight;uniform float uNeon;
uniform highp sampler2DShadow uSh;uniform mat4 uLP;uniform vec3 uSun;uniform float uShAmt,uShTs,uShOn;
`+GPAL+`
void main(){vec3 n=normalize(cross(dFdx(vW),dFdy(vW)));if(dot(n,uCam-vW)<0.)n=-n;
 float dist=length(vW-uCam),l,fog;vec3 c;float nf=1.-smoothstep(120.,1100.,dist);nf*=nf;   // nf: how much night light survives at this distance
 if(uMode==0){vec2 t=(vW.xy-uBox.xy)*uBox.zw,sz=vec2(textureSize(uTex,0)),cell=floor(t*sz);vec3 cs=texelFetch(uTex,ivec2(cell),0).rgb,cm=textureLod(uTex,t,log2(max(1.,length(fwidth(t*sz))*1.5))).rgb;c=mix(cs,cm,smoothstep(0.7,2.5,length(fwidth(t*sz))));
  if(uNeon>0.){vec2 fc=fract(t*sz);float hf=fc.x>=fc.y?0.:1.;vec2 cl=floor(vW.xy/9.);float hh=sin(cl.x*12.9898+cl.y*78.233+hf*37.719)*43758.5453;float wt=(c.b>c.r*1.7&&c.b>c.g*1.15)?1.:0.;c*=mix(0.82+0.36*fract(hh),0.7+0.6*fract(hh),wt);}}else c=vCol;
 if(uMode==2){l=0.5+0.6*max(0.,dot(n,uSun))+0.12*n.z;fog=pow(min(1.,dist/900.),1.2)*0.7;}
 else{l=clamp(0.86+(n.x*0.9+n.y*0.55)/max(n.z,0.25)*1.1,0.55,1.14);fog=pow(min(1.,dist/3800.),1.35)*0.82;}
 if(uShOn>0.5&&uMode<3){   // SHADOW: is this point hidden from the sun? The shadow map is an orthographic depth image seen from the sun (see glShadowUpdate)
  float ndl=dot(n,uSun);vec3 sp=vW+n*uShTs*1.8;vec4 q=uLP*vec4(sp,1.);vec3 s3=q.xyz*0.5+0.5;
  float edge=1.-smoothstep(0.78,0.97,max(abs(q.x),abs(q.y)));   // fade the shadow out towards the edge of the map (no hard cut)
  float bias=(0.15+0.55*(1.-clamp(ndl,0.,1.)))/1800.;   // metres / depth range (1800 m)
  float vis=texture(uSh,vec3(s3.xy,s3.z-bias))*smoothstep(-0.02,0.14,ndl);   // faces turned away from the sun are in shade
  float sh=mix(1.,vis,edge);l*=mix(1.-0.55*uShAmt,1.,sh);}
 if(uMode==6){   // sea surface: vCol.r = depth of the bed below this point (0 = at the shore, 1 = 40 m deep)
  float dep=vCol.r;vec3 shallow=vec3(.20,.62,.78),deepc=vec3(.03,.14,.30);if(uNeon>0.){shallow=vec3(.12,.42,.62);deepc=vec3(.02,.06,.20);}
  vec3 wc0=mix(shallow,deepc,smoothstep(0.,.35,dep));float rip0=0.5+0.5*sin(vW.x*0.09+vW.y*0.07+vW.z)*sin(vW.x*0.05-vW.y*0.11);wc0=mix(wc0*uLight,uSky,fog*0.8)+vec3(.03,.06,.1)*rip0*uLight.g;
  if(uNight>0.)wc0=mix(wc0,wc0*0.55+vec3(0.,.02,.05),uNight);
  o=vec4(wc0,clamp(smoothstep(0.,.05,dep)*(0.55+0.4*smoothstep(0.,.3,dep)),0.,0.95));return;}
 if(uMode==60){   // (old flat version, unused): sky colour tint by distance + a slow ripple; deeper water = more opaque. The bed is not known here, so opacity grows with the viewing distance.
  float rip=0.5+0.5*sin(vW.x*0.09+vW.y*0.07+vW.z)*sin(vW.x*0.05-vW.y*0.11);vec3 wc=mix(c*uLight*0.9,uSky,fog*0.8)+vec3(.03,.06,.1)*rip*uLight.g;
  if(uNight>0.)wc=mix(wc,wc*0.55+vec3(.0,.02,.05),uNight);
  o=vec4(wc,clamp(0.7+0.2*rip+fog*0.2,0.,0.92));return;}
 if(uMode==5){o=vec4(c*uNight*(1.-fog),1.);return;}   // lamp light on the ground: added to the colour below (blend ONE,ONE), fades with distance
 if(uMode==3||uMode==4){float gain=uMode==4?2.1:(1.35+0.4*uNeon);vec3 em=min(c*gain,vec3(1.))*mix(1.,nf,0.92);o=vec4(mix(uSky,em,clamp(uNight*1.4,0.,1.)),1.);if(uRetro==1)o.rgb=retro(o.rgb);return;}   // emissive: lamps, signs, neon
 // Night keeps a floor of light (uLight never goes black: moon / city glow) so the map stays readable; windows, street lamps and neon are added on top.
 vec3 lit=c*l*uLight;
 if(uNight>0.){
  vec3 sd=floor(vec3((vW.x+vW.y)*0.55,(vW.x-vW.y)*0.55,vW.z/3.4));float hsh=fract(sin(dot(sd,vec3(12.9898,78.233,37.719)))*43758.5453),h2=fract(hsh*57.31);
  float side=1.-smoothstep(0.35,0.7,abs(n.z));
  if(false){   // (the shader no longer paints a window grid on cyber towers: their windows are real quads, lit by emissive quads, see glCyberTower0) cyber BUILDINGS only (not trees, hedges, lamps, props). Other maps light their real windows from emissive quads. Lit windows are a grid on the wall: a window is 2.6 m wide, a floor is 3.4 m. The wall's own axis is the face's horizontal direction
   // (the cross product of the normal with up), so a wall at any angle has a straight grid - the old (x+y, x-y) grid was only right for walls at 45 degrees.
   vec2 ax=normalize(vec2(-n.y,n.x));float u=dot(vW.xy,ax);float fl=vW.z/3.4;vec2 gc=vec2(floor(u/2.6),floor(fl));
   float cell=fract(sin(dot(vec3(gc,floor(dot(vW.xy,vec2(.17,.31)))),vec3(12.9898,78.233,37.719)))*43758.5453),c2=fract(cell*57.31);
   // fade to the AVERAGE light when a window is smaller than ~2 pixels: far away the pattern would only flicker (that was the TV static). fwidth gives the size of one pixel in world units.
   float px=max(fwidth(u),fwidth(fl)*3.4);float sharp=1.-smoothstep(0.6,1.6,px);   // 1 near, 0 far
   float inW=smoothstep(0.12,0.2,fract(u/2.6))*(1.-smoothstep(0.78,0.86,fract(u/2.6)))*smoothstep(0.22,0.3,fract(fl))*(1.-smoothstep(0.66,0.74,fract(fl)));   // the window itself, soft edges
   float on=step(0.62,cell);vec3 wcol=vec3(1.,.82,.5)*(0.62+0.38*c2);   // warm window light, same on every map
   float avg=0.38*0.42;   // fraction of lit windows x fraction of the wall a window covers
   if(side>0.5)lit+=wcol*(on*inW*sharp+avg*(1.-sharp))*uNight*nf;
   if(uNeon>0.&&side>0.5){float nb=step(0.988,c2)*smoothstep(0.1,0.2,fract(fl))*(1.-smoothstep(0.8,0.9,fract(fl)));vec3 nc=mix(vec3(1.,.1,.6),vec3(.05,.95,1.),step(0.5,fract(cell*13.7)));lit+=nc*(nb*sharp+0.02*(1.-sharp))*0.9*uNight*nf;}}   // rare neon bands
  }
 fog=mix(fog,min(1.,fog*1.35+0.1*(1.-nf)),uNight*step(1.5,float(uMode)+0.5)*float(uMode==2));
 vec3 col=mix(lit,uSky,fog);   // c is 0..1 (RGBA8 texture and normalised byte attribute)
 if(uRetro==1)col=retro(col);o=vec4(col,1.);}`,
dvs:`#version 300 es
layout(location=0) in vec3 aPos;uniform mat4 uLP;void main(){gl_Position=uLP*vec4(aPos,1.);}`,
dfs:`#version 300 es
precision lowp float;out vec4 o;void main(){o=vec4(0.);}`,
svs:`#version 300 es
void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0.999,1.);}`,
sfs:`#version 300 es
precision highp float;uniform vec2 uHz;uniform vec3 uSkyTop;uniform vec3 uSkyMid;uniform vec3 uSkyLow;uniform float uNight;out vec4 o;
`+GPAL+`
uniform vec3 uView;   // x: camera yaw (rad), y: pixels per radian, z: screen centre x
void main(){float y=uHz.x-gl_FragCoord.y,t=clamp(y/uHz.y,0.,1.);vec3 a=uSkyTop,b=uSkyMid,c=uSkyLow;
 vec3 col=t<0.7?mix(a,b,t/0.7):mix(b,c,(t-0.7)/0.3);
 if(uNight>0.){float az=uView.x+atan((gl_FragCoord.x-uView.z)/uView.y),el=(uHz.y-y)/uView.y;   // direction of this pixel in the world: stars stay put when the camera turns
  vec2 g=floor(vec2(az*uView.y/3.,el*uView.y/3.));float h=fract(sin(dot(g,vec2(12.9898,78.233)))*43758.5453);if(h>0.9965&&t<0.8)col+=vec3(.9)*uNight*(0.5+0.5*fract(h*97.));}if(uRetro==1)col=retro(col);o=vec4(col,1.);}`};
function glProg(gl,vs,fs){const mk=(t,s)=>{const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(x));return x};
 const p=gl.createProgram();gl.attachShader(p,mk(gl.VERTEX_SHADER,vs));gl.attachShader(p,mk(gl.FRAGMENT_SHADER,fs));gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));
 const U={};const n=gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);for(let i=0;i<n;i++){const nm=gl.getActiveUniform(p,i).name;U[nm]=gl.getUniformLocation(p,nm)}return{p,U}}
function glInit(){let gl=null;try{gl=$('gl').getContext('webgl2',{antialias:!/Mobi|Android|iPhone|iPad/i.test(navigator.userAgent),alpha:false,powerPreference:'high-performance'})   /* no MSAA on phones: on a tile GPU it costs memory bandwidth on every pixel */}catch(e){}
 if(!gl){GLWHY='trình duyệt không cấp WebGL2 (tăng tốc phần cứng tắt hoặc GPU bị chặn)';return false}
 try{const dbg=gl.getExtension('WEBGL_debug_renderer_info');GLWHY='GPU: '+(dbg?gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL):'?').slice(0,60);GLV={ok:true,gl,main:glProg(gl,GLS.vs,GLS.fs),sky:glProg(gl,GLS.svs,GLS.sfs),dp:glProg(gl,GLS.dvs,GLS.dfs),terrNear:null,terrFar:null,tex:null,houses:null,bridges:null,veg:new Map(),vehGeo:new Geo(2048),vehMesh:null,box:null,hg:new Map()};
  GLV.emptyVao=gl.createVertexArray();const ext=gl.getExtension('EXT_texture_filter_anisotropic');GLV.aniso=ext?Math.min(8,gl.getParameter(ext.MAX_TEXTURE_MAX_ANISOTROPY_EXT)):0;GLV.anisoExt=ext;glResize();return true}
 catch(e){console.log('GL init failed',e);GLWHY='lỗi shader/GPU: '+String(e.message).split('\n')[0].slice(0,90);GLV=null;return false}}
// Retro look: render at a low fixed height, let the browser scale it up with hard pixels (CSS image-rendering), and cut colours to the 16-colour palette in the shader.
let RETRO=localStorage.getItem('retro')==='1';const RETRO_H=270;
function glResize(){if(!GLV||!GLV.gl)return;const c=GLV.gl.canvas;if(RETRO){c.height=RETRO_H;c.width=Math.max(2,Math.round(RETRO_H*cv.width/cv.height))}else{c.width=cv.width;c.height=cv.height}c.style.imageRendering=RETRO?'pixelated':'auto'}
function setRetro(on){RETRO=on;localStorage.setItem('retro',on?'1':'0');glResize();$('rt').textContent='Màu: '+(on?'retro 16':'đầy đủ')}
// ---- geometry builder: interleaved 16-byte vertices (3 float position, 3 byte colour, 1 pad) ----
function Geo(cap){this.n=0;this.cap=Math.max(16,Math.ceil(cap||4096));   // always a whole number of vertices (a fractional size breaks the typed array)
 this.buf=new ArrayBuffer(this.cap*16);this.f=new Float32Array(this.buf);this.u=new Uint8ClampedArray(this.buf)}
Geo.prototype.v=function(x,y,z,c){if(this.n>=this.cap){const nb=new ArrayBuffer(Math.ceil(this.cap)*32);new Uint8Array(nb).set(new Uint8Array(this.buf));this.buf=nb;this.f=new Float32Array(nb);this.u=new Uint8ClampedArray(nb);this.cap*=2}
 const i=this.n++,j=i*4,k=i*16+12;this.f[j]=x;this.f[j+1]=y;this.f[j+2]=z;this.u[k]=c[0];this.u[k+1]=c[1];this.u[k+2]=c[2];this.u[k+3]=this.flag||0};
Geo.prototype.tri=function(a,b,c,col){this.v(a[0],a[1],a[2],col);this.v(b[0],b[1],b[2],col);this.v(c[0],c[1],c[2],col)};
Geo.prototype.quad=function(a,b,c,d,col){this.tri(a,b,c,col);this.tri(a,c,d,col)};
Geo.prototype.box=function(P,col){this.quad(P[0],P[1],P[5],P[4],col);this.quad(P[1],P[2],P[6],P[5],col);this.quad(P[2],P[3],P[7],P[6],col);this.quad(P[3],P[0],P[4],P[7],col);this.quad(P[4],P[5],P[6],P[7],col)};
function glUpload(geo,dynamic,into){const gl=GLV.gl;let m=into;if(!m){m={vao:gl.createVertexArray(),vb:gl.createBuffer(),n:0};gl.bindVertexArray(m.vao);gl.bindBuffer(gl.ARRAY_BUFFER,m.vb);
  gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,16,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,4,gl.UNSIGNED_BYTE,true,16,12)}
 gl.bindVertexArray(m.vao);gl.bindBuffer(gl.ARRAY_BUFFER,m.vb);gl.bufferData(gl.ARRAY_BUFFER,new Uint8Array(geo.buf,0,geo.n*16),dynamic?gl.DYNAMIC_DRAW:gl.STATIC_DRAW);m.n=geo.n;gl.bindVertexArray(null);return m}
function glFree(m){if(m&&GLV){GLV.gl.deleteVertexArray(m.vao);GLV.gl.deleteBuffer(m.vb)}}
function glDraw(m){if(!m||!m.n)return;const gl=GLV.gl;gl.bindVertexArray(m.vao);gl.drawArrays(gl.TRIANGLES,0,m.n)}

// ---- Terrain: static triangle meshes, built once per world. Near mesh = fine cells around the origin, far mesh = coarse ring out to the mountains. ----
// Small worlds (rural map, 1 km packs) are built once. A big real map (more than ~1.6 km across) is built in 400 m TILES around the drone and freed when far away.
const TILE=400;
function glBig(){return WD.real&&(WD.half>1500||WD.cyber)}   // Night City (2.8 km) is built in 400 m tiles around the drone: the old single mesh only covered +-720 m, so the buildings beyond were never drawn   // 1.4 km packs are small enough to build in one go
// nh must be a whole number of cells, or the vertex grid has a fractional size and every index is off
function glParams(){if(!WD.real)return{nh:720,nc:9,F:3200,fc:40};const nc=WD.half>600?9:5,want=glBig()?WD.half:(WD.half>600?Math.min(WD.half,720):Math.ceil(WD.half/40)*40);return{nh:Math.ceil(want/nc)*nc,nc,F:2600,fc:40}}
const gcol=(x,y)=>latColour(Math.floor(x/9),Math.floor(y/9));
// Faceted ground: the cyber map tints each of the two triangles of a 9 m cell by its own amount (0.82 .. 1.18), so the triangles read even on level ground, like the slopes of the Lai Chau map.
const gfac=(col,x,y,half)=>{if(!WD.cyber)return col;if(col[2]>col[0]*1.7&&col[2]>col[1]*1.15)return col;   // WATER keeps its own flat colour: no per-triangle tint
 const h=Math.sin((Math.floor(x/9)*12.9898+Math.floor(y/9)*78.233+half*37.719))*43758.5453,f=h-Math.floor(h),k=0.82+0.36*f;return[col[0]*k,col[1]*k,col[2]*k]};
// height of the DRAWN surface: bilinear on the same 9 m lattice the tiles use (triangle split matches the mesh)
function glMeshH(x,y){if(glBig()){const c=9,gx=x/c,gy=y/c,i=Math.floor(gx),j=Math.floor(gy),fx=gx-i,fy=gy-j,h00=gridH(i,j),h10=gridH(i+1,j),h01=gridH(i,j+1),h11=gridH(i+1,j+1);return fx>=fy?h00+(h10-h00)*fx+(h11-h10)*fy:h00+(h11-h01)*fx+(h01-h00)*fy}
 const T=GLV.T;if(!T)return terrainH(x,y);const nh=T.nh,c=T.nc,M=T.M;if(x<=-nh||x>=nh||y<=-nh||y>=nh)return terrainH(x,y);
 const gx=(x+nh)/c,gy=(y+nh)/c,i=Math.floor(gx),j=Math.floor(gy),fx=gx-i,fy=gy-j,H=T.H,h00=H[j*M+i],h10=H[j*M+i+1],h01=H[(j+1)*M+i],h11=H[(j+1)*M+i+1];
 return fx>=fy?h00+(h10-h00)*fx+(h11-h10)*fy:h00+(h11-h01)*fx+(h01-h00)*fy}
const GH=new Map();function gridH(i,j){const k=i*100003+j;let v=GH.get(k);if(v===undefined){v=terrainH(i*9,j*9);if(GH.size>600000)GH.clear();GH.set(k,v)}return v}
function glBuildTerrain(){if(glBig()){GLV.T=null;GH.clear();return}
 const P=glParams(),nh=P.nh,c=P.nc,M=2*nh/c+1,H=new Float32Array(M*M),geo=new Geo(M*M*6);
 for(let j=0;j<M;j++)for(let i=0;i<M;i++)H[j*M+i]=terrainH(-nh+i*c,-nh+j*c);
 GLV.T={nh,nc:c,M,H};
 for(let j=0;j<M-1;j++)for(let i=0;i<M-1;i++){const x0=-nh+i*c,y0=-nh+j*c,col=gcol(x0+c/2,y0+c/2),a=[x0,y0,H[j*M+i]],b=[x0+c,y0,H[j*M+i+1]],d=[x0+c,y0+c,H[(j+1)*M+i+1]],e=[x0,y0+c,H[(j+1)*M+i]];geo.tri(a,b,d,gfac(col,x0,y0,0));geo.tri(a,d,e,gfac(col,x0,y0,1))}
 // skirt under the outer edge of the near mesh: hides the hairline between the two resolutions
 const sk=(ax,ay,az,bx,by,bz,col,dp)=>geo.quad([ax,ay,az],[bx,by,bz],[bx,by,bz-dp],[ax,ay,az-dp],col);
 for(let k=0;k<M-1;k++){const t=-nh+k*c,u=t+c;let col=gcol(t+c/2,-nh+c/2);sk(t,-nh,H[k],u,-nh,H[k+1],col,60);col=gcol(t+c/2,nh-c/2);sk(t,nh,H[(M-1)*M+k],u,nh,H[(M-1)*M+k+1],col,60);
  col=gcol(-nh+c/2,t+c/2);sk(-nh,t,H[k*M],-nh,u,H[(k+1)*M],col,60);col=gcol(nh-c/2,t+c/2);sk(nh,t,H[k*M+M-1],nh,u,H[(k+1)*M+M-1],col,60)}
 GLV.near=glUpload(geo,false);
 const F=P.F,fc=P.fc,n=Math.round(2*F/fc),g2=new Geo(n*n*6),hh=new Map(),fh=(i,j)=>{const k=i*10007+j;let v=hh.get(k);if(v===undefined){v=terrainH(-F+i*fc,-F+j*fc);hh.set(k,v)}return v};
 for(let j=0;j<n;j++)for(let i=0;i<n;i++){const x0=-F+i*fc,y0=-F+j*fc;if(x0>=-nh&&x0+fc<=nh&&y0>=-nh&&y0+fc<=nh)continue;const col=gcol(x0+fc/2,y0+fc/2),a=[x0,y0,fh(i,j)],b=[x0+fc,y0,fh(i+1,j)],d=[x0+fc,y0+fc,fh(i+1,j+1)],e=[x0,y0+fc,fh(i,j+1)];g2.tri(a,b,d,col);g2.tri(a,d,e,col)}
 for(let k=0;k<n;k++){const t=-F+k*fc,u=t+fc;let col=gcol(t+fc/2,-F+fc/2);sk(t,-F,fh(k,0),u,-F,fh(k+1,0),col,400);col=gcol(t+fc/2,F-fc/2);sk(t,F,fh(k,n),u,F,fh(k+1,n),col,400);col=gcol(-F+fc/2,t+fc/2);sk(-F,t,fh(0,k),-F,u,fh(0,k+1),col,400);col=gcol(F-fc/2,t+fc/2);sk(F,t,fh(n,k),F,u,fh(n,k+1),col,400)}
 GLV.far=glUpload(g2,false)}
function glRibbon(geo,pts,half,lift,col,hf){const Z=hf||((x,y)=>glMeshH(x,y));if(pts.length<2)return;const n=pts.length;let pl=null,pr=null;
 for(let i=0;i<n;i++){const p0=pts[Math.max(0,i-1)],p1=pts[Math.min(n-1,i+1)];let dx=p1[0]-p0[0],dy=p1[1]-p0[1];const l=Math.hypot(dx,dy)||1;dx/=l;dy/=l;const nx=-dy*half,ny=dx*half,lx=pts[i][0]+nx,ly=pts[i][1]+ny,rx=pts[i][0]-nx,ry=pts[i][1]-ny,L=[lx,ly,Z(lx,ly)+lift],R=[rx,ry,Z(rx,ry)+lift];
  if(pl)geo.quad(pl,L,R,pr,col);pl=L;pr=R}}
function glRuns(fn,a0,a1,step){const runs=[];let cur=[];for(let a=a0;a<=a1;a+=step){const p=fn(a);if(p){cur.push(p)}else if(cur.length){runs.push(cur);cur=[]}}if(cur.length)runs.push(cur);return runs}
// The sea (maps with a `sea` level): a flat quad at the water surface covering the whole pack and far beyond it, drawn after the terrain with alpha blending.
function glSeaMesh(){return null;   // no translucent sea: water is a flat blue block of ground (see zoneAt), like a lake of the Lai Chau map
 if(WD.sea==null)return null;const cy=!!WD.cyber,R=WD.half+54,C=9,N=Math.ceil(2*R/C),z=WD.sea+0.05,g=new Geo(N*N*6+64);   // C = 9 m: the same lattice as the ground mesh, so the waterline is the same line
 // vertex colour: r = how deep the sea bed is below the surface (0..255 = 0..40 m), g,b = unused. The shader turns that into transparency: shallow = clear and light, deep = opaque and dark.
 const dep=(x,y)=>{const d=Math.max(0,z-glMeshH(x,y));return[Math.min(255,Math.round(d/40*255)),0,0]};   // depth of the DRAWN ground under the surface
 for(let j=0;j<N;j++)for(let i=0;i<N;i++){const x0=-R+i*C,y0=-R+j*C,a=[x0,y0,z],b=[x0+C,y0,z],c2=[x0+C,y0+C,z],d=[x0,y0+C,z];
  const ca=dep(x0,y0),cb=dep(x0+C,y0),cc=dep(x0+C,y0+C),cd=dep(x0,y0+C);g.v(a[0],a[1],a[2],ca);g.v(b[0],b[1],b[2],cb);g.v(c2[0],c2[1],c2[2],cc);g.v(a[0],a[1],a[2],ca);g.v(c2[0],c2[1],c2[2],cc);g.v(d[0],d[1],d[2],cd)}
 const F=Math.max(WD.half+2500,6000),far=[0,255,0];   // beyond the pack: one big quad of deep water around it (four strips, so the middle is not covered twice)
 for(const [x0,y0,x1,y1] of[[-F,-F,F,-R],[-F,R,F,F],[-F,-R,-R,R],[R,-R,F,R]])g.quad([x0,y0,z],[x1,y0,z],[x1,y1,z],[x0,y1,z],[255,0,0]);
 return glUpload(g,false)}
function glLinear(geo){const cy=!!WD.cyber,dust=cy?[96,30,38]:[176,150,108],verge=cy?[200,40,48]:[112,138,74],asph=cy?[66,24,34]:[128,126,120],water=[62,118,160],bank=[122,112,84];
 const over=(x,y)=>WD.overSea(x,y);   // is the ground at the water level here?
 if(WD.real){for(const r of WD.roads){const pts=densify(r.p,3.5).filter(q=>!WD.lakeAt(q[0],q[1])&&!over(q[0],q[1])),big=r.w>=7,half=Math.max(1.6,r.w*0.5);   // no road under water (long-line segments are cut at the shore)
   if(pts.length<2)continue;
   glRibbon(geo,pts,half+(big?1.4:1.0),0.10,verge);glRibbon(geo,pts,half,0.18,big?asph:dust);if(big)glRibbon(geo,pts,0.18,0.26,cy?[255,90,90]:[236,236,226])}
  for(const r of WD.rivers){const pts=densify(r.p,3.5);glRibbon(geo,pts,r.w*0.5+1.2,0.08,bank);glRibbon(geo,pts,r.w*0.5,0.16,water)}return}
 const ok=p=>WD.valleyDist(p[0],p[1])<=WD.ROAD_LIMIT,S=3,L=glParams().nh+60;
 for(const kind of['main','c1','c2']){const fn=a=>{const p=kind==='main'?[a,WD.roadCurveY(0,a)]:[WD.crossRoadX(kind==='c1'?0:1,a),a];return ok(p)?p:null};
  for(const pts of glRuns(fn,-L,L,S)){glRibbon(geo,pts,WD.ROAD_HALF+1.6,0.10,verge);glRibbon(geo,pts,WD.ROAD_HALF,0.18,dust);glRibbon(geo,pts,0.45,0.26,[150,126,92])}}
 for(const pts of glRuns(a=>[a,WD.riverY(a)],-L,L,S)){glRibbon(geo,pts,WD.RIVER_HALF+0.4,0.08,bank);glRibbon(geo,pts,WD.RIVER_HALF+1.5,0.12,water,(x,y)=>WD.riverLevel(x))}   // flat water at the true level: the mesh covers whatever is above it
 for(let i=0;i<WD.PONDS;i++){const p=WD.pond(i),lv=WD.pondLevel(i)+0.12,c=[p.x,p.y,lv],R=p.r+2;for(let k=0;k<28;k++){const a0=k/28*Math.PI*2,a1=(k+1)/28*Math.PI*2;geo.tri(c,[p.x+Math.cos(a0)*R,p.y+Math.sin(a0)*R,lv],[p.x+Math.cos(a1)*R,p.y+Math.sin(a1)*R,lv],water)}}}
// hedges between field parcels (rural world): low green walls
function glHedges(geo){if(WD.real)return;const PX=WD.PARCEL_X,PY=WD.PARCEL_Y,nh=glParams().nh,col=[56,92,48];
 for(let i=Math.floor(-nh/PX);i<=Math.ceil(nh/PX);i++)for(let j=Math.floor(-nh/PY);j<=Math.ceil(nh/PY);j++){const x=i*PX,y=j*PY;
  for(const e of[[x,y,x+PX,y],[x,y,x,y+PY]]){const ax=e[0],ay=e[1],bx=e[2],by=e[3];if(!hedgeOk(ax,ay,bx,by))continue;
   for(let t=0;t<4;t++){const x0=ax+(bx-ax)*t/4,y0=ay+(by-ay)*t/4,x1=ax+(bx-ax)*(t+1)/4,y1=ay+(by-ay)*(t+1)/4,l=Math.hypot(x1-x0,y1-y0),nx=-(y1-y0)/l*0.7,ny=(x1-x0)/l*0.7,
     pt=(px,py,up)=>[px,py,glMeshH(px,py)+(up?1.1:-0.15)];
     const B=[pt(x0+nx,y0+ny,0),pt(x1+nx,y1+ny,0),pt(x1-nx,y1-ny,0),pt(x0-nx,y0-ny,0)],T=[pt(x0+nx,y0+ny,1),pt(x1+nx,y1+ny,1),pt(x1-nx,y1-ny,1),pt(x0-nx,y0-ny,1)];geo.box([...B,...T],col)}}}}

// ---- Standing objects: houses, trees, flowers, reeds, bridges are static meshes built once per world; vehicles are rebuilt every frame (few of them). ----
const GWALL=[[196,176,140],[170,130,96],[208,200,184],[150,120,90]],GROOF=[[132,62,48],[96,70,56],[120,84,58],[74,78,70]],GFC=[[226,86,116],[244,214,86],[246,246,250],[160,112,214],[240,140,60]];
const gsc=(c,k)=>[c[0]*k,c[1]*k,c[2]*k];
// Window colours for the daytime: sky-blue glass, teal, green shutters, warm yellow curtains, red and pink blinds. One colour per window, chosen by a hash of where it is.
const GWIN=[[96,140,176],[70,122,150],[120,168,190],[88,150,120],[196,176,96],[186,98,86],[170,120,150],[64,92,140],[150,190,200],[214,150,70]];
const gwin=(x,y,z)=>{const h=Math.sin(x*12.9898+y*78.233+z*37.719)*43758.5453;return GWIN[Math.floor((h-Math.floor(h))*GWIN.length)]};
// ---- Building types (tools/classify_city.py): 0 house 1 row/tube house 2 shophouse 3 large hall 4 outbuilding 5 public building 6 stilt house; -1 = no type (rule-based villages) ----
const GPUB={civic:[[218,210,190],[150,80,60]],museum:[[214,196,160],[140,76,56]],school:[[226,214,150],[150,70,52]],court:[[212,208,196],[110,90,76]],post:[[206,190,150],[150,70,52]],hotel:[[220,200,170],[130,80,60]]};
const GROW=[[222,210,186],[206,176,150],[196,206,196],[226,196,160],[210,214,222]];   // tube-house facades: cream, salmon, pale green, ochre, pale blue
// Cyberpunk towers (map theme 'cyber'): dark glass and steel, a wider podium, a stepped glass crown. Heights come from the pack (h.top, metres); the box footprint is the physics box.
const GCY=[[38,30,64],[28,40,70],[62,30,58],[30,60,74],[50,36,80],[30,38,68],[70,36,62]],GCYG=[[90,170,230],[190,110,230],[80,220,210]];
const GLOW_BUDGET={lite:false};   // set by the tile builder: when a tile holds many tall towers, their glass bands are made 3x sparser
// A lit window: an emissive warm quad 5 cm in front of a real window, on ~55% of them. WLG is the emissive mesh the tile builder is filling (drawn only at night, always bright).
let WLG=null;
function glWinLit(P,u0,u1,v,w0,w1,sg){if(!WLG||EVT_NOLIT)return;const a=P(u0,v,w0),hs=Math.sin(a[0]*12.9898+a[1]*78.233+a[2]*37.719)*43758.5453,f=hs-Math.floor(hs);if(f>0.55)return;
 const vv=v+sg*0.05,k=0.72+0.28*((f*7.3)%1),col=[Math.floor(255*k),Math.floor(205*k),Math.floor(120*k)];WLG.quad(P(u0,vv,w0),P(u1,vv,w0),P(u1,vv,w1),P(u0,vv,w1),col)}
function glCyberTower(geo,h,ad){geo.flag=255;try{glCyberTower0(geo,h,ad)}finally{geo.flag=0}}
const WIN_NEAR=260;let WIN_REF=[1e9,1e9];   // WIN_REF: where the drone is when a tile is built (set by glTileUpdate)
function glCyberTower0(geo,h,ad){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2;let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(h.x+q[0]*c-q[1]*s,h.y+q[0]*s+q[1]*c));
 const P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,z+w],T=Math.max(6,h.top||h.lv*3.2),k=Math.floor(h.wall*5)%5,wall=GCY[k],edge=[wall[0]*0.55,wall[1]*0.55,wall[2]*0.55];
 const box=(u0,u1,v0,v1,w0,w1,col,roof)=>{const A=P(u0,v0,w0),B=P(u1,v0,w0),C=P(u1,v1,w0),D=P(u0,v1,w0),A2=P(u0,v0,w1),B2=P(u1,v0,w1),C2=P(u1,v1,w1),D2=P(u0,v1,w1);
  geo.quad(A,B,B2,A2,col);geo.quad(B,C,C2,B2,gsc(col,0.8));geo.quad(C,D,D2,C2,gsc(col,0.95));geo.quad(D,A,A2,D2,gsc(col,0.85));geo.quad(A2,B2,C2,D2,roof||edge)};
 const pod=Math.min(T*0.12,9);if(T<=60)box(-hw*1.06,hw*1.06,-hd*1.06,hd*1.06,-1.5,pod,gsc(wall,1.25),edge);                  // podium
 const t1=T*(T>200?0.72:1);box(-hw,hw,-hd,hd,pod-0.2,t1,wall,T>90?edge:[wall[0]*0.7,wall[1]*0.7,wall[2]*0.7]);       // shaft
 if(T>200){box(-hw*0.72,hw*0.72,-hd*0.72,hd*0.72,t1,T*0.9,gsc(wall,1.1),edge);box(-hw*0.4,hw*0.4,-hd*0.4,hd*0.4,T*0.9,T,gsc(wall,1.3),edge)}else if(T>90){box(-hw*0.7,hw*0.7,-hd*0.7,hd*0.7,t1,T,gsc(wall,1.15),edge)}  // stepped crown
 // glass bands on all four faces: horizontal strips every 3.4 m, painted slightly off the wall (they carry the window glow at night through the shader)
 if(ad&&T>50&&Math.max(h.w,h.d)>11&&WD.hash2(Math.floor(h.x),Math.floor(h.y),67)<0.4){glBillboard(geo,ad,h,Math.floor(WD.hash2(Math.floor(h.x),Math.floor(h.y),73)*4),t1,pod);if(h.d>20&&WD.hash2(Math.floor(h.x),Math.floor(h.y),79)<0.4)glBillboard(geo,ad,h,Math.floor(WD.hash2(Math.floor(h.x),Math.floor(h.y),73)*4)+2,t1,pod)}
 const g=GCYG[k%3],rows=GLOW_BUDGET.lite?Math.min(6,Math.floor((t1-pod)/22)):Math.min(14,Math.floor((t1-pod)/10));const bandH=GLOW_BUDGET.lite?22:10;for(let r=0;r<rows;r++){const w0=pod+1.0+r*bandH,w1=w0+3.6; /* one band per 2 floors (6.8 m), at most 24 bands: a 300 m tower used to get 60 bands */for(const [u0,v0,u1,v1,nu,nv] of[[-hw,-hd,hw,-hd,0,-1],[hw,-hd,hw,hd,1,0],[hw,hd,-hw,hd,0,1],[-hw,hd,-hw,-hd,-1,0]]){
   const o=0.06;geo.quad(P(u0*0.92+nu*o,v0*0.92+nv*o+(nv?nv*o:0),w0),P(u1*0.92+nu*o,v1*0.92+nv*o,w0),P(u1*0.92+nu*o,v1*0.92+nv*o,w1),P(u0*0.92+nu*o,v0*0.92+nv*o,w1),g)}}
 // REAL WINDOWS, like the Lai Chau houses: every 3.4 m up the shaft and every 3.2 m across each face, a window 1.4 m wide and 1.7 m tall, drawn dark (glass) in the solid mesh.
 // The ones that are lit at night (about 4 in 10, decided by a hash of the window) get a warm emissive quad on the very same spot (glWinLit), so a light is always inside a window.
 // `step` thins the rows on the tallest towers: one floor in 2 above 120 m, one in 3 above 220 m, so a 300 m tower does not need 90 floors of windows.
 // Cost control: windows are only built for a tower within WIN_NEAR (260 m) of the drone when its tile is built, on the lower 60 m only (above that the windows are too small to see and the shader-free emissive bands carry the look),
 // and one floor in 2 (one in 3 on towers over 120 m). A tile is rebuilt when the drone comes near, so the windows appear as the drone approaches.
 const nearWin=Math.hypot(h.x-(WIN_REF[0]),h.y-(WIN_REF[1]))<WIN_NEAR,wTop=Math.min(t1-0.5,pod+60),stepF=(T>120?3:2),faces=[[-hw,-hd,hw,-hd,0,-1],[hw,-hd,hw,hd,1,0],[hw,hd,-hw,hd,0,1],[-hw,hd,-hw,-hd,-1,0]],glassC=[[40,58,78],[46,60,74],[38,52,70],[52,66,84]];
 for(let fi=0;fi<4;fi++){const [u0,v0,u1,v1,nu,nv]=faces[fi],L=Math.hypot(u1-u0,v1-v0),ncol=Math.max(1,Math.floor((L-1.6)/3.2)),ex=(u1-u0)/L,ey=(v1-v0)/L,off=0.05;
  if(nearWin)for(let fl=0;fl*3.4*stepF+pod+1.0+1.7<wTop;fl++){const w0=pod+1.0+fl*3.4*stepF;for(let ci=0;ci<ncol;ci++){const t=(ci+0.5)*L/ncol,cx=u0+ex*t+nu*off,cy=v0+ey*t+nv*off,hwd=0.7,a=[cx-ex*hwd,cy-ey*hwd],b=[cx+ex*hwd,cy+ey*hwd];
   const gcl=glassC[(fl+ci+fi)&3];geo.quad(P(a[0],a[1],w0),P(b[0],b[1],w0),P(b[0],b[1],w0+1.7),P(a[0],a[1],w0+1.7),gcl);
   if(WLG&&!EVT_NOLIT){const hs=Math.sin((Math.floor(h.x)*12.9898+Math.floor(h.y)*78.233+fi*37.719+fl*4.131+ci*9.17))*43758.5453,f=hs-Math.floor(hs);if(f<0.4){const k2=0.7+0.3*((f*9.3)%1),o2=0.03,wa=[cx+nu*o2-ex*hwd,cy+nv*o2-ey*hwd],wb=[cx+nu*o2+ex*hwd,cy+nv*o2+ey*hwd];
    WLG.quad(P(wa[0],wa[1],w0),P(wb[0],wb[1],w0),P(wb[0],wb[1],w0+1.7),P(wa[0],wa[1],w0+1.7),[Math.floor(255*k2),Math.floor(210*k2),Math.floor(125*k2)])}}}}}}
function glHouse(geo,h,ad){if(WD.cyber){glCyberTower(geo,h,ad);return}const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,ty=h.ty===undefined?-1:h.ty;
 let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(h.x+q[0]*c-q[1]*s,h.y+q[0]*s+q[1]*c));
 const P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,z+w],wall=GWALL[Math.floor(h.wall*4)%4],roof=GROOF[Math.floor(h.roof*4)%4];
 const prism=(w0,wh,rh,wc,rc,ridgeAlongU)=>{const A=P(-hw,-hd,w0),B=P(hw,-hd,w0),C=P(hw,hd,w0),D=P(-hw,hd,w0),A2=P(-hw,-hd,wh),B2=P(hw,-hd,wh),C2=P(hw,hd,wh),D2=P(-hw,hd,wh);
  geo.quad(A,B,B2,A2,wc);geo.quad(B,C,C2,B2,gsc(wc,0.85));geo.quad(C,D,D2,C2,wc);geo.quad(D,A,A2,D2,gsc(wc,0.9));
  if(rh<=0.05){geo.quad(A2,B2,C2,D2,rc);return}
  if(ridgeAlongU){const R1=P(-hw,0,wh+rh),R2=P(hw,0,wh+rh);geo.quad(A2,B2,R2,R1,rc);geo.quad(D2,C2,R2,R1,gsc(rc,0.8));geo.tri(A2,D2,R1,wc);geo.tri(B2,C2,R2,gsc(wc,0.85))}
  else{const R1=P(0,-hd,wh+rh),R2=P(0,hd,wh+rh);geo.quad(B2,C2,R2,R1,rc);geo.quad(A2,D2,R2,R1,gsc(rc,0.8));geo.tri(A2,B2,R1,wc);geo.tri(D2,C2,R2,gsc(wc,0.85))}};
 const door=(u0,u1,hh,col)=>{const dd=-hd-0.05;geo.quad(P(u0,dd,0),P(u1,dd,0),P(u1,dd,hh),P(u0,dd,hh),col)};
 const windows=(rows,wh,col)=>{const n=Math.max(1,Math.floor(h.w/3.2)),dd=-hd-0.05;for(let r=0;r<rows;r++)for(let k=0;k<n;k++){const u=-hw+(k+0.5)*h.w/n,z0=1.1+r*3.0;{const w=P(u,dd,z0),cc=col&&WD.cyber?col:gwin(w[0],w[1],w[2]);geo.quad(P(u-0.55,dd,z0),P(u+0.55,dd,z0),P(u+0.55,dd,z0+1.1),P(u-0.55,dd,z0+1.1),cc);glWinLit(P,u-0.55,u+0.55,dd,z0,z0+1.1,-1)}}};
 // ridge runs along the long side
 const alongU=h.w>=h.d;
 if(ty===5){const pub=GPUB[h.lmk]||GPUB.civic,fl=Math.max(1,h.lv||2),wh=fl*3.4;prism(-1.5,wh,fl>=3?0.6:1.6,pub[0],pub[1],alongU);
  const gl=[96,126,150];const n=Math.max(2,Math.floor(h.w/3));for(let r=0;r<fl;r++)for(let k=0;k<n;k++){const u=-hw+(k+0.5)*h.w/n,z0=1.0+r*3.4,dd=-hd-0.05;{const w=P(u,dd,z0);geo.quad(P(u-0.7,dd,z0),P(u+0.7,dd,z0),P(u+0.7,dd,z0+1.5),P(u-0.7,dd,z0+1.5),gwin(w[0],w[1],w[2]));glWinLit(P,u-0.7,u+0.7,dd,z0,z0+1.5,-1)}}
  geo.quad(P(-1.4,-hd-0.05,0),P(1.4,-hd-0.05,0),P(1.4,-hd-0.05,2.6),P(-1.4,-hd-0.05,2.6),[70,50,40]);return}
 if(ty===6){   // stilt house: raised floor on posts, steep roof with a gable end, open or boarded space below
  const sh=1.7,wh=2.5,rh=2.3,post=[96,70,48];for(const u of[-hw+0.4,0,hw-0.4])for(const v of[-hd+0.4,hd-0.4]){const q=0.16;geo.box([P(u-q,v-q,-1.5),P(u+q,v-q,-1.5),P(u+q,v+q,-1.5),P(u-q,v+q,-1.5),P(u-q,v-q,sh),P(u+q,v-q,sh),P(u+q,v+q,sh),P(u-q,v+q,sh)],post)}
  geo.quad(P(-hw,-hd,sh),P(hw,-hd,sh),P(hw,hd,sh),P(-hw,hd,sh),[120,92,62]);
  const A=P(-hw,-hd,sh),B=P(hw,-hd,sh),C=P(hw,hd,sh),D=P(-hw,hd,sh),A2=P(-hw,-hd,sh+wh),B2=P(hw,-hd,sh+wh),C2=P(hw,hd,sh+wh),D2=P(-hw,hd,sh+wh),R1=P(-hw*1.08,0,sh+wh+rh),R2=P(hw*1.08,0,sh+wh+rh);
  const wl=[150,112,76];geo.quad(A,B,B2,A2,wl);geo.quad(B,C,C2,B2,gsc(wl,0.85));geo.quad(C,D,D2,C2,wl);geo.quad(D,A,A2,D2,gsc(wl,0.9));
  const rc=[104,92,80];geo.quad(P(-hw*1.1,-hd*1.25,sh+wh-0.2),P(hw*1.1,-hd*1.25,sh+wh-0.2),R2,R1,rc);geo.quad(P(-hw*1.1,hd*1.25,sh+wh-0.2),P(hw*1.1,hd*1.25,sh+wh-0.2),R2,R1,gsc(rc,0.8));
  geo.tri(P(-hw*1.1,-hd*1.25,sh+wh-0.2),P(-hw*1.1,hd*1.25,sh+wh-0.2),R1,wl);geo.tri(P(hw*1.1,-hd*1.25,sh+wh-0.2),P(hw*1.1,hd*1.25,sh+wh-0.2),R2,wl);
  geo.quad(P(hw*0.6,-hd-0.04,sh),P(hw*0.6+1.0,-hd-0.04,sh),P(hw*0.6+1.0,-hd-0.9,-0.1),P(hw*0.6,-hd-0.9,-0.1),[110,84,58]);return}   // the stair
 if(ty===1){   // row (tube) house: 2-4 storeys, flat or very low roof, a coloured facade to the street and a balcony band
  const fl=h.lv>1?h.lv:(2+Math.floor(h.wall*3)),wh=fl*3.1,col=GROW[Math.floor(h.wall*5)%5];prism(-1.5,wh,0.7,col,[132,88,64],alongU);
  windows(fl,wh,[88,112,134]);door(-0.8,0.8,2.3,[90,62,44]);geo.quad(P(-hw,-hd-0.35,3.0),P(hw,-hd-0.35,3.0),P(hw,-hd-0.35,3.15),P(-hw,-hd-0.35,3.15),[190,186,178]);return}
 if(ty===2){   // shophouse on the main street: 2-3 storeys, an awning over a wide shop opening
  const fl=h.lv>1?h.lv:(2+Math.floor(h.wall*2)),wh=fl*3.2,col=GROW[Math.floor(h.wall*5+1)%5];prism(-1.5,wh,fl>=3?0.6:1.4,col,roof,alongU);windows(fl-1,wh,[88,112,134]);
  geo.quad(P(-hw*0.8,-hd-0.05,0),P(hw*0.8,-hd-0.05,0),P(hw*0.8,-hd-0.05,2.6),P(-hw*0.8,-hd-0.05,2.6),[60,76,90]);geo.quad(P(-hw*0.85,-hd-0.05,2.7),P(hw*0.85,-hd-0.05,2.7),P(hw*0.85,-hd-1.2,2.4),P(-hw*0.85,-hd-1.2,2.4),[180,70,56]);return}
 if(ty===3){const wh=Math.min(8,3.5+h.w*h.d/900),col=[196,198,196];prism(-1.5,wh,1.6,col,[104,112,120],alongU);return}   // large hall / warehouse: pale walls, low grey roof
 if(ty===4){prism(-1.0,2.5,0.9,[188,168,134],[110,96,84],alongU);return}   // shed
 // rule-based villages and untyped buildings keep the earlier look
 const wh=(h.lv>1?h.lv*3.0:(h.kind===1?5.5:(h.kind===2?2.6:3.6))),rh=h.kind===1?3.4:(h.kind===2?1.4:2.4);prism(-1.5,wh,rh,wall,roof,true);{const fl2=Math.max(1,Math.round(wh/3.0)),n=Math.max(1,Math.floor(h.w/3.4)),dd=-hd-0.05;for(let r=0;r<fl2;r++)for(let k=0;k<n;k++){const u=-hw+(k+0.5)*h.w/n,z0=0.9+r*3.0;if(r===0&&Math.abs(u+hw*0.25)<1.4&&h.kind===0)continue;const w=P(u,dd,z0),c=gwin(w[0],w[1],w[2]);geo.quad(P(u-0.5,dd,z0),P(u+0.5,dd,z0),P(u+0.5,dd,z0+1.1),P(u-0.5,dd,z0+1.1),c);glWinLit(P,u-0.5,u+0.5,dd,z0,z0+1.1,-1);geo.quad(P(u-0.78,dd,z0-0.05),P(u-0.5,dd,z0-0.05),P(u-0.5,dd,z0+1.15),P(u-0.78,dd,z0+1.15),gsc(c,0.7));geo.quad(P(u+0.5,dd,z0-0.05),P(u+0.78,dd,z0-0.05),P(u+0.78,dd,z0+1.15),P(u+0.5,dd,z0+1.15),gsc(c,0.7))}}if(h.kind===0)door(-hw*0.25,hw*0.05,2.1,[70,48,34])}
// ---- Hand placed buildings of the SITES (stadium stands + hall, government towers, solar-roof halls, school blocks, gymnasium); read from the reference screenshots ----
function glSiteBuilding(geo,b){const c=Math.cos(b.rot),s=Math.sin(b.rot),hw=b.w/2,hd=b.d/2,k=b.kind;
 let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(b.x+q[0]*c-q[1]*s,b.y+q[0]*s+q[1]*c));
 const P=(u,v,w)=>[b.x+u*c-v*s,b.y+u*s+v*c,z+w];
 const box=(u0,u1,v0,v1,w0,w1,col,roof)=>{const A=P(u0,v0,w0),B=P(u1,v0,w0),C=P(u1,v1,w0),D=P(u0,v1,w0),A2=P(u0,v0,w1),B2=P(u1,v0,w1),C2=P(u1,v1,w1),D2=P(u0,v1,w1);
  geo.quad(A,B,B2,A2,col);geo.quad(B,C,C2,B2,gsc(col,0.82));geo.quad(C,D,D2,C2,gsc(col,0.95));geo.quad(D,A,A2,D2,gsc(col,0.88));geo.quad(A2,B2,C2,D2,roof||gsc(col,1.08))};
 const windows=(rows,col,u0,u1,v,hh)=>{const n=Math.max(2,Math.floor((u1-u0)/3.2));for(let r=0;r<rows;r++)for(let i=0;i<n;i++){const u=u0+(i+0.5)*(u1-u0)/n,w0=1.2+r*hh;{const w=P(u,v,w0),cc=gwin(w[0],w[1],w[2]);geo.quad(P(u-0.7,v,w0),P(u+0.7,v,w0),P(u+0.7,v,w0+hh*0.5),P(u-0.7,v,w0+hh*0.5),cc);glWinLit(P,u-0.7,u+0.7,v,w0,w0+hh*0.5,v<0?-1:1)}}};
 if(k==='tower'){const fl=Math.max(3,b.lv),H=fl*3.4,glass=[86,112,138],wall=[198,200,204];   // a government block: pale concrete frame with bands of glass
  box(-hw,hw,-hd,hd,-1.5,H,wall,[120,124,130]);EVT_NOLIT=!!evtHeartSite(b);windows(fl-1,glass,-hw+1,hw-1,-hd-0.05,3.4);windows(fl-1,glass,-hw+1,hw-1,hd+0.05,3.4);EVT_NOLIT=false;
  if(fl>=9)box(-hw*0.5,hw*0.5,-hd*0.5,hd*0.5,H,H+4,[150,154,160]);return}
 if(k==='hall'){   // low long hall; if it is 'solar' (wide and long) the roof is dark blue panels
  const solar=b.w>=60;box(-hw,hw,-hd,hd,-1.5,6.5,[196,198,196],solar?[40,64,104]:[110,118,126]);
  if(solar)for(let i=0;i<8;i++){const u=-hw+(i+0.5)*b.w/8;geo.quad(P(u-b.w/20,-hd+0.4,6.6),P(u+b.w/20,-hd+0.4,6.6),P(u+b.w/20,hd-0.4,6.6),P(u-b.w/20,hd-0.4,6.6),[52,80,128])}return}
 if(k==='stand'){const steps=6;for(let i=0;i<steps;i++)box(-hw,hw,-hd+i*hd*2/steps/1.6,hd,-1.0,0.7+i*0.9,i%2?[150,148,142]:[168,164,156]);box(-hw,hw,hd-1.2,hd,0.7,5.2,[132,128,124],[120,66,56]);return}   // tiered concrete seats with a back wall
 if(k==='gym'){box(-hw,hw,-hd,hd,-1.5,11,[226,228,230],[236,238,240]);box(-hw-0.6,hw+0.6,-hd-0.6,hd+0.6,10.5,11.2,[190,194,198]);return}   // white flat-roofed gymnasium
 if(k==='school'){const fl=Math.max(3,b.lv),H=fl*3.5;box(-hw,hw,-hd,hd,-1.5,H,[88,92,98],[70,74,80]);windows(fl,[170,190,205],-hw+1,hw-1,-hd-0.05,3.5);box(-hw,hw,-hd,hd,H,H+1.2,[168,70,58]);return}   // dark main teaching block with a red roof rim
 // classroom wing / old house: pitched red roof
 const wh=Math.max(3,b.lv)*3.0,rh=2.6,A=P(-hw,-hd,-1.5),B=P(hw,-hd,-1.5),C=P(hw,hd,-1.5),D=P(-hw,hd,-1.5),A2=P(-hw,-hd,wh),B2=P(hw,-hd,wh),C2=P(hw,hd,wh),D2=P(-hw,hd,wh),R1=P(-hw,0,wh+rh),R2=P(hw,0,wh+rh),wc=[214,196,160];
 geo.quad(A,B,B2,A2,wc);geo.quad(B,C,C2,B2,gsc(wc,0.85));geo.quad(C,D,D2,C2,wc);geo.quad(D,A,A2,D2,gsc(wc,0.9));geo.quad(A2,B2,R2,R1,[160,58,48]);geo.quad(D2,C2,R2,R1,[132,48,40]);geo.tri(A2,D2,R1,wc);geo.tri(B2,C2,R2,gsc(wc,0.85))}
function glTree(geo,o){const {x,y,s,v,conifer,willow}=o,z=glMeshH(x,y),leaf=conifer?[38+v*14,88+v*20,52]:(willow?[112+v*30,140+v*20,72]:[70+v*40,118+v*30,48]),tr=[90,62,40],w=0.22;
 geo.box([[x-w,y-w,z-0.3],[x+w,y-w,z-0.3],[x+w,y+w,z-0.3],[x-w,y+w,z-0.3],[x-w,y-w,z+s*0.32],[x+w,y-w,z+s*0.32],[x+w,y+w,z+s*0.32],[x-w,y+w,z+s*0.32]],tr);
 const cone=(zb,r,zt,col)=>{const a=[x+r,y,zb],b=[x,y+r,zb],c=[x-r,y,zb],d=[x,y-r,zb],t=[x,y,zt];geo.tri(a,b,t,col);geo.tri(b,c,t,gsc(col,0.85));geo.tri(c,d,t,col);geo.tri(d,a,t,gsc(col,0.85))};
 if(conifer){for(let k=0;k<3;k++)cone(z+s*(0.22+k*0.24),s*(0.30-k*0.07),z+s*(0.22+k*0.24)+s*0.38,gsc(leaf,0.8+k*0.1))}
 else{const r=s*0.34,zc=z+s*0.62,t=[x,y,zc+r*0.95],bt=[x,y,zc-r*0.8],m=[[x+r,y,zc],[x,y+r,zc],[x-r,y,zc],[x,y-r,zc]];for(let k=0;k<4;k++){geo.tri(t,m[k],m[(k+1)%4],gsc(leaf,k%2?1.05:0.9));geo.tri(bt,m[k],m[(k+1)%4],gsc(leaf,k%2?0.8:0.7))}}}
function glFlower(geo,o){const z=glMeshH(o.x,o.y)+0.16,r=0.16,col=GFC[Math.floor(o.c*3)%3];geo.quad([o.x-r,o.y,z],[o.x,o.y-r,z],[o.x+r,o.y,z],[o.x,o.y+r,z],col)}
function glReed(geo,o){const z=glMeshH(o.x,o.y),w=0.05,c=[120,134,70];geo.box([[o.x-w,o.y-w,z],[o.x+w,o.y-w,z],[o.x+w,o.y+w,z],[o.x-w,o.y+w,z],[o.x-w,o.y-w,z+1.5],[o.x+w,o.y-w,z+1.5],[o.x+w,o.y+w,z+1.5],[o.x-w,o.y+w,z+1.5]],c)}
function glBridge(geo,b){const x=b.x,y=b.y,hw=WD.ROAD_HALF,hl=WD.RIVER_HALF+6.5,deck=Math.max(glMeshH(x,y-hl),glMeshH(x,y+hl))+0.35;
 geo.quad([x-hw,y-hl,deck],[x+hw,y-hl,deck],[x+hw,y+hl,deck],[x-hw,y+hl,deck],[130,102,70]);geo.quad([x-hw,y-hl,deck-0.4],[x+hw,y-hl,deck-0.4],[x+hw,y+hl,deck-0.4],[x-hw,y+hl,deck-0.4],[96,70,48]);
 for(const sd of[-1,1]){const xx=x+sd*hw;geo.quad([xx,y-hl,deck],[xx,y+hl,deck],[xx,y+hl,deck+0.9],[xx,y-hl,deck+0.9],[96,70,48])}}
// ---- Night lights. Emissive meshes are drawn in uMode 3 (always lit; the shader ramps them with uNight). Lamps stand along the roads, porch lights on houses, neon signs on the cyber map. ----
const GLAMP=[255,214,140],GNEON=[[255,40,160],[20,235,255],[180,60,255],[255,120,30]];
// Bridge decks. A real bridge is several parallel lanes: drawing each lane as its own ribbon gave a pile of stripes. Instead every over-water lane point is dropped into a 4 m grid of deck
// cells (x,y -> mean height); each cell becomes one flat square, with a thin edge where there is no neighbour (the rail) and a pier below every ~10th cell that has open water under it.
function glBridges(ob,inT){if(WD.sea==null)return;const cy=!!WD.cyber,C=4,deck=cy?[74,62,108]:[124,120,112],rail=cy?[150,84,176]:[150,146,138],pier=cy?[40,36,64]:[100,96,90],over=(x,y)=>WD.overSea(x,y);
 const cells=new Map(),key=(i,j)=>i*100003+j;
 for(const r of (inT?glRoadsNear(inT.x0,inT.y0,inT.x1,inT.y1):WD.roads)){if(!r.z)continue;const pts=densify(r.p,1.5);for(let n=0;n<pts.length;n++){const q=pts[n];if(inT&&!inT(q[0],q[1]))continue;if(!over(q[0],q[1]))continue;
   const k=Math.min(r.p.length-1.001,n/Math.max(1,pts.length-1)*(r.p.length-1)),i0=Math.floor(k),f=k-i0,z=r.z[i0]*(1-f)+r.z[i0+1]*f,hw=Math.max(3,r.w*0.5);
   for(let dx=-hw;dx<=hw;dx+=C/2)for(let dy=-hw;dy<=hw;dy+=C/2){const ci=Math.floor((q[0]+dx)/C),cj=Math.floor((q[1]+dy)/C),kk=key(ci,cj),c=cells.get(kk);if(c){c.s+=z;c.n++}else cells.set(kk,{i:ci,j:cj,s:z,n:1})}}}
 for(const c of cells.values()){c.z=c.s/c.n}
 // flyovers: a cell near a much higher cell is dropped if it is the lower one (it is the road UNDER the flyover; that road is drawn on the ground)
 {const drop=[];for(const c of cells.values())for(const [a,b] of[[1,0],[-1,0],[0,1],[0,-1]]){const o=cells.get(key(c.i+a,c.j+b));if(o&&o.z-c.z>6){drop.push(key(c.i,c.j));break}}for(const k of drop)cells.delete(k)}
 for(let pass=0;pass<2;pass++){const add=[];const seen=new Set();for(const c of cells.values())for(let di=-1;di<=1;di++)for(let dj=-1;dj<=1;dj++){const ci=c.i+di,cj=c.j+dj,kk=key(ci,cj);if(cells.has(kk)||seen.has(kk))continue;seen.add(kk);
   let s2=0,n2=0;for(const [a,b] of[[1,0],[-1,0],[0,1],[0,-1]]){const o=cells.get(key(ci+a,cj+b));if(o){s2+=o.z;n2++}}if(n2>=2)add.push({i:ci,j:cj,z:s2/n2,s:0,n:1})}
  for(const c of add)cells.set(key(c.i,c.j),c)}   // close the pin-holes between lane points
 const vz=new Map(),vh=(i,j)=>{const k=key(i,j);let v=vz.get(k);if(v!==undefined)return v;let s2=0,n2=0;for(const [a,b] of[[0,0],[-1,0],[0,-1],[-1,-1]]){const o=cells.get(key(i+a,j+b));if(o){s2+=o.z;n2++}}v=n2?s2/n2:0;{const zs=[];for(const [a2,b2] of[[0,0],[-1,0],[0,-1],[-1,-1]]){const o=cells.get(key(i+a2,j+b2));if(o)zs.push(o.z)}if(zs.length){zs.sort((p,q)=>p-q);const med=zs[zs.length>>1];v=Math.max(med-3,Math.min(med+3,v))}}vz.set(k,v);return v};
 let nc=0;for(const c of cells.values()){const x0=c.i*C,y0=c.j*C,za=vh(c.i,c.j),zb=vh(c.i+1,c.j),zd=vh(c.i+1,c.j+1),ze=vh(c.i,c.j+1),a=[x0,y0,za],b=[x0+C,y0,zb],d=[x0+C,y0+C,zd],e=[x0,y0+C,ze];
  {const tone=(h)=>{const q=Math.sin(c.i*12.9898+c.j*78.233+h*37.719)*43758.5453,k=0.9+0.2*(q-Math.floor(q));return[deck[0]*k,deck[1]*k,deck[2]*k]};ob.tri(a,b,d,tone(0));ob.tri(a,d,e,tone(1))}
  const nb=[[0,-1,a,b],[1,0,b,d],[0,1,d,e],[-1,0,e,a]];for(const [di,dj,p0,p1] of nb){if(cells.has(key(c.i+di,c.j+dj)))continue;   // free edge: a low rail on top and a skirt under it
   ob.quad([p0[0],p0[1],p0[2]],[p1[0],p1[1],p1[2]],[p1[0],p1[1],p1[2]+0.8],[p0[0],p0[1],p0[2]+0.8],rail);ob.quad([p0[0],p0[1],p0[2]-0.9],[p1[0],p1[1],p1[2]-0.9],[p1[0],p1[1],p1[2]],[p0[0],p0[1],p0[2]],gsc(deck,0.65))}
  if((++nc%14)===0){const px=x0+C/2,py=y0+C/2,gz=glMeshH(px,py),w=1.1;if(gz<(za+zd)/2-4)glBox3(ob,px-w,py-w,gz-1,px+w,py+w,(za+zd)/2-0.9,pier)}}}
function glBox3(geo,x0,y0,z0,x1,y1,z1,col){geo.box([[x0,y0,z0],[x1,y0,z0],[x1,y1,z0],[x0,y1,z0],[x0,y0,z1],[x1,y0,z1],[x1,y1,z1],[x0,y1,z1]],col)}
// A street lamp: a grey pole, an arm that reaches over the road, and the lamp head. The pole and arm are ordinary geometry (`ob`, lit like any object, visible by day);
// the lamp head is emissive (`glow`, drawn in uMode 3) and only shines at night. dirx,diry = unit vector from the pole towards the road.
// A LED billboard on one face of a tower (cyber map). A panel is 2:1, up to 28 m wide, hung 20..50% up the shaft, on the face that looks at the nearest street.
// The picture quad uses the vertex COLOUR to carry its panel: r = picture index, g = 1 (marks a billboard); the shader works the u,v out from the panel's world position
// (uAdBox = x0,y0,x1,y1 of the panel is NOT needed: each vertex also stores u,v in `b`/`a` via a second Geo channel -> too heavy), so instead each panel is drawn as a 8x4 GRID of
// small quads (one per picture pixel block of 8x8 px) whose flat colour is the picture's average there. That is 32 quads per panel and needs no texture at all.
function glBillboard(ob,ad,h,faceIdx,T,pod){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,glMeshH(h.x,h.y)+w];
 // edge (u0,v0)->(u1,v1) with its outward normal (nu,nv). Looking at the face from outside, "right" is (nv,-nu): a runs along that direction so the picture is not mirrored.
 const faces=[[-hw,-hd,hw,-hd,0,-1],[hw,-hd,hw,hd,1,0],[hw,hd,-hw,hd,0,1],[-hw,hd,-hw,-hd,-1,0]],f=faces[((faceIdx%4)+4)%4],len=Math.hypot(f[2]-f[0],f[3]-f[1]);
 const w=Math.min(len*0.88,70),hh=w/2,w0=pod+(T-pod)*(0.12+0.28*WD.hash2(Math.floor(h.x),Math.floor(h.y),71)),mu=(f[0]+f[2])/2,mv=(f[1]+f[3])/2,ru=f[5],rv=-f[4];   // (ru,rv) = unit "right" for a viewer outside
 if(w<10||w0+hh>T*0.95)return;
 const o=0.55,p=(a,z,off)=>P(mu+ru*a+f[4]*off,mv+rv*a+f[5]*off,z),fr=0.6;   // o: the picture stands 0.55 m proud of the wall, in front of the glass bands (which are at 0.06 m)
 ob.quad(p(-w/2-fr,w0-fr,o*0.5),p(w/2+fr,w0-fr,o*0.5),p(w/2+fr,w0+hh+fr,o*0.5),p(-w/2-fr,w0+hh+fr,o*0.5),[16,14,28]);   // dark frame slab
 const id=Math.floor(WD.hash2(Math.floor(h.x*3),Math.floor(h.y*3),89)*AD_N)%AD_N,img=AD_PIX[id],GX=16,GY=8,SK=2;   // SK: take every 2nd block in x and y (8x4 = 32 quads per panel)   // 16 x 8 blocks (every 2x2 of the 32x16 baked picture are averaged): a quarter of the triangles of the old 32x16 grid
 for(let j=0;j<GY;j+=SK)for(let i=0;i<GX;i+=SK){const q0=img[(j*2)*32+i*2],q1=img[(j*2)*32+i*2+1],q2=img[(j*2+1)*32+i*2],q3=img[(j*2+1)*32+i*2+1],col=[(q0[0]+q1[0]+q2[0]+q3[0])>>2,(q0[1]+q1[1]+q2[1]+q3[1])>>2,(q0[2]+q1[2]+q2[2]+q3[2])>>2];if(col[0]+col[1]+col[2]<24)continue;   // dark blocks stay the frame colour: fewer triangles
  const a0=-w/2+w*i/GX,a1=-w/2+w*(i+SK)/GX,z1=w0+hh*(1-j/GY),z0=w0+hh*(1-(j+SK)/GY);ad.quad(p(a0,z0,o),p(a1,z0,o),p(a1,z1,o),p(a0,z1,o),col)}}
function glStreetLamp(ob,glow,pool,x,y,dirx,diry,k){const z=glMeshH(x,y),H=7,w=0.14,pole=[70,72,80],arm=1.6,ax=x+dirx*arm,ay=y+diry*arm,hw=0.3;
 glBox3(ob,x-w,y-w,z-0.2,x+w,y+w,z+H,pole);                                                                 // pole
 glBox3(ob,x-w,y-w,z+H-0.1,x-w+dirx*arm+w*2*Math.abs(diry),y-w+diry*arm+w*2*Math.abs(dirx),z+H+0.12,pole);   // arm over the road
 glBox3(ob,ax-hw-0.08,ay-hw-0.08,z+H-0.1,ax+hw+0.08,ay+hw+0.08,z+H+0.14,pole);                              // housing (not lit)
 glBox3(glow,ax-0.1,ay-0.1,z+H-0.16,ax+0.1,ay+0.1,z+H-0.08,GLAMP);                                            // a tiny soft-yellow bulb under the housing
 // The light on the ground: soft yellow, ADDED to whatever is below (road, verge, grass), so it lights the road itself. It sits 0.5 m above the terrain: above the road ribbons (0.10 .. 0.26 m),
 // below the drone. 3 rings, bright in the middle, fading to nothing at the edge.
 const R=10,rings=[[0,0.45,[64,50,22]],[0.45,1,[22,17,8]]];
 for(const [r0,r1,col] of rings){for(let i=0;i<10;i++){const a0=i/10*6.2832,a1=(i+1)/10*6.2832,P=(r,a)=>{const px=ax+Math.cos(a)*r*R,py=ay+Math.sin(a)*r*R;return[px,py,glMeshH(px,py)+0.5]};
   if(r0===0)pool.tri(P(0,0),P(r1,a0),P(r1,a1),col);else pool.quad(P(r0,a0),P(r1,a0),P(r1,a1),P(r0,a1),col)}}}
const GLAMPS=new Map();let GLAMPS_WD=null;
function glLampFree(x,y){if(GLAMPS_WD!==WD){GLAMPS.clear();GLAMPS_WD=WD}const cx=Math.floor(x/20),cy=Math.floor(y/20);for(let i=-2;i<=2;i++)for(let j=-2;j<=2;j++){const a=GLAMPS.get((cx+i)*100003+cy+j);if(a)for(const q of a)if(Math.hypot(q[0]-x,q[1]-y)<(WD.cyber?34:20))return false}
 const k=cx*100003+cy;let a=GLAMPS.get(k);if(!a){a=[];GLAMPS.set(k,a)}a.push([x,y]);return true}
function glRoadLamps(ob,glow,pool,inT){GLAMPS.clear();   // one build = one memory (a rebuilt tile must place its lamps again)   // every ~28 m along each road, alternating sides; only where the road is wide enough to be a street
 const P=glParams(),nh=P.nh,cyber=!!WD.cyber;let n=0;
 for(const r of WD.roads||[]){const pts=r.p;if(!pts||pts.length<2||(r.w||6)<5)continue;let acc=14;
  for(let i=0;i<pts.length-1;i++){const ax=pts[i][0],ay=pts[i][1],bx=pts[i+1][0],by=pts[i+1][1],L=Math.hypot(bx-ax,by-ay);if(L<0.5)continue;const dx=(bx-ax)/L,dy=(by-ay)/L;
   for(let t=acc;t<L;t+=28){const x=ax+dx*t,y=ay+dy*t,side=(n++&1)?1:-1,off=(r.w||6)*0.5+1.0,px=x-dy*off*side,py=y+dx*off*side;
    if(inT?!inT(px,py):(Math.abs(px)>=nh||Math.abs(py)>=nh))continue;if(WD.lakeAt&&WD.lakeAt(px,py))continue;if(!glLampFree(px,py))continue;
    glStreetLamp(ob,glow,pool,px,py,dy*side,-dx*side,WD.hash2(Math.floor(px),Math.floor(py),53))}
   acc=((acc-L)%28+28)%28;if(acc===0)acc=28}}}
function glHouseLights(geo,h){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,glMeshH(h.x,h.y)+w],cyber=!!WD.cyber,fl=Math.max(1,h.lv||2),hh=fl*3.1;
 const k=WD.hash2(Math.floor(h.x),Math.floor(h.y),41);
 geo.quad(P(-0.5,-hd-0.12,2.3),P(0.5,-hd-0.12,2.3),P(0.5,-hd-0.12,2.9),P(-0.5,-hd-0.12,2.9),cyber?GNEON[Math.floor(k*4)]:GLAMP);   // porch light by the door
 if(cyber&&hh>=12){const col=GNEON[Math.floor(k*4)];   // tall towers: a neon band round the top and a vertical sign on the street face
  for(const [u0,v0,u1,v1] of[[-hw,-hd,hw,-hd],[hw,-hd,hw,hd],[hw,hd,-hw,hd],[-hw,hd,-hw,-hd]]){const a=P(u0,v0,hh-1.4),b=P(u1,v1,hh-1.4),a2=P(u0,v0,hh-0.8),b2=P(u1,v1,hh-0.8);geo.quad(a,b,b2,a2,col)}
  if(h.w>10)geo.quad(P(-hw*0.25,-hd-0.2,hh*0.35),P(hw*0.25,-hd-0.2,hh*0.35),P(hw*0.25,-hd-0.2,hh*0.8),P(-hw*0.25,-hd-0.2,hh*0.8),GNEON[(Math.floor(k*4)+1)&3])}}
function glBuildObjects(){const P=glParams(),nh=P.nh,BS=64,geo=new Geo(60000);
 for(let bx=Math.floor(-nh/BS);bx<=Math.floor(nh/BS);bx++)for(let by=Math.floor(-nh/BS);by<=Math.floor(nh/BS);by++){const blk=objBlock(bx,by,BS);
  for(const o of blk.trees)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glTree(geo,o);for(const o of blk.flowers)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glFlower(geo,o);for(const o of blk.reeds)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glReed(geo,o)}
 const adG=new Geo(20000);if(GLV.ads){glFree(GLV.ads);GLV.ads=null}
 const wlg=new Geo(8000);WLG=wlg;
 if(WD.real){for(let i=0;i<WD.buildings.length;i++){const h=WD.houseAt(i);if(Math.abs(h.x)<nh&&Math.abs(h.y)<nh)glHouse(geo,h,adG)}
  for(const b of WD.sites||[])if(Math.abs(b.x)<nh&&Math.abs(b.y)<nh)glSiteBuilding(geo,b);glLvPlants(geo,null)}
 else{for(let vi=0;vi<WD.VILLAGES;vi++){const v=WD.village(vi);for(let k=0;k<v.houses;k++)glHouse(geo,WD.house(vi,k))}for(const b of BR)glBridge(geo,b)}
 WLG=null;glHedges(geo);glBridges(geo,null);
 const lg=new Geo(60000),pg=new Geo(60000);glProps(geo,lg,null);glEvents(geo,lg,null);if(GLV.lamps){glFree(GLV.lamps);GLV.lamps=null}if(GLV.pools){glFree(GLV.pools);GLV.pools=null}glRoadLamps(geo,lg,pg);
 if(WD.real)for(let i=0;i<WD.buildings.length;i++){const h=WD.houseAt(i);if(Math.abs(h.x)<nh&&Math.abs(h.y)<nh&&(WD.cyber||WD.hash2(i,3,17)<0.7))glHouseLights(lg,h)}
 else for(let vi=0;vi<WD.VILLAGES;vi++){const v=WD.village(vi);for(let k=0;k<v.houses;k++){const h=WD.house(vi,k);if(h.w)glHouseLights(lg,h)}}
 if(GLV.wins){glFree(GLV.wins);GLV.wins=null}GLV.wins=wlg.n?glUpload(wlg,false):null;
 GLV.objs=glUpload(geo,false);GLV.lamps=glUpload(lg,false);GLV.pools=glUpload(pg,false);GLV.ads=WD.cyber?glUpload(adG,false):null}
// ---- vehicles (dynamic): rigid boxes that follow the mesh ----
const GVC=[[190,70,60],[70,110,150],[70,140,70],[150,110,60],[210,200,60]];
function glVehicle(geo,v){const k=v.kind,L=[4.2,7.5,3.8,3.6,1.8][k],Wd=[1.8,2.4,2.0,1.6,0.6][k],Ht=[1.5,3.0,2.4,1.2,1.1][k],c=Math.cos(v.heading),s=Math.sin(v.heading),col=GVC[k],gz=glMeshH(v.x,v.y);
 const P=(u,w,h)=>{const x=v.x+u*c-w*s,y=v.y+u*s+w*c;return[x,y,gz+(glMeshH(x,y)-gz)*0.35+h]};
 const body=(u0,u1,h0,h1,colr)=>geo.box([P(u0,-Wd/2,h0),P(u1,-Wd/2,h0),P(u1,Wd/2,h0),P(u0,Wd/2,h0),P(u0,-Wd/2,h1),P(u1,-Wd/2,h1),P(u1,Wd/2,h1),P(u0,Wd/2,h1)],colr),glass=[150,190,210];
 if(k===0){body(-L/2,L/2,0.35,Ht*0.62,col);body(-L*0.22,L*0.22,Ht*0.62,Ht,glass)}else if(k===1){body(-L/2,-L*0.12,0.5,Ht,[210,206,196]);body(-L*0.12,L/2,0.4,Ht*0.78,col);body(L*0.28,L/2,Ht*0.78,Ht*0.92,glass)}
 else if(k===2){body(-L/2,L*0.2,0.5,Ht*0.55,col);body(-L*0.1,L*0.2,Ht*0.55,Ht,glass)}else if(k===3){body(-L/2,L/2,0.4,Ht,col);body(-L/2,L/2,Ht,Ht+0.45,[198,170,92])}else body(-L/2,L/2,0.3,Ht,col);
 for(const side of[-1,1])for(const u of[-L*0.3,L*0.3]){const r=k===2?0.7:0.38,w=0.12,y0=side*(Wd/2+0.02);geo.box([P(u-r,y0-w,0),P(u+r,y0-w,0),P(u+r,y0+w,0),P(u-r,y0+w,0),P(u-r,y0-w,2*r),P(u+r,y0-w,2*r),P(u+r,y0+w,2*r),P(u-r,y0+w,2*r)],[30,30,32])}}

// ---- Per-frame: sky, terrain textured by the position-based colour atlas, static meshes, vehicles. One depth test decides every pixel. ----
// The ground colour atlas: one texel per 9 m lattice cell over the near area, drawn from the same latColour() as before, so colours stay stable.
function glBuildAtlas(){if(glBig()){GLV.atlas=null;return}const gl=GLV.gl,P=glParams(),nh=P.nh,N=Math.round(2*nh/9),data=new Uint8Array(N*N*4);
 for(let j=0;j<N;j++)for(let i=0;i<N;i++){const c=latColour(Math.floor(-nh/9)+i,Math.floor(-nh/9)+j),k=(j*N+i)*4;data[k]=c[0];data[k+1]=c[1];data[k+2]=c[2];data[k+3]=255}
 // Road cells take the colour of their non-road neighbours: the road itself is a real strip drawn on top, so square road-coloured cells would only make stair-stepped edges.
 {const x0=Math.floor(-nh/9),zr=new Uint8Array(N*N);for(let j=0;j<N;j++)for(let i=0;i<N;i++){const cx=(x0+i+0.5)*9,cy=(x0+j+0.5)*9;zr[j*N+i]=WD.zoneAt(cx,cy)===1?1:0}
  for(let j=0;j<N;j++)for(let i=0;i<N;i++){if(!zr[j*N+i])continue;let r=0,g=0,b=0,c=0;for(let R=1;R<=3&&!c;R++)for(let dj=-R;dj<=R;dj++)for(let di=-R;di<=R;di++){const ii=i+di,jj=j+dj;if(ii<0||jj<0||ii>=N||jj>=N||zr[jj*N+ii])continue;const k=(jj*N+ii)*4;r+=data[k];g+=data[k+1];b+=data[k+2];c++}
   if(c){const k=(j*N+i)*4;data[k]=r/c;data[k+1]=g/c;data[k+2]=b/c}}}
 if(GLV.tex)gl.deleteTexture(GLV.tex);const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,N,N,0,gl.RGBA,gl.UNSIGNED_BYTE,data);gl.generateMipmap(gl.TEXTURE_2D);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
 if(GLV.anisoExt)gl.texParameterf(gl.TEXTURE_2D,GLV.anisoExt.TEXTURE_MAX_ANISOTROPY_EXT,GLV.aniso);GLV.tex=t;GLV.atlas={x0:Math.floor(-nh/9)*9,y0:Math.floor(-nh/9)*9,N}}
function glBuildWorld(){if(!GLV)return;glLvReset();if(GLV.sh)GLV.sh.dirty=true;glClearTiles();for(const m of['near','far','objs','lin','lamps','ads','pools','sea'])if(GLV[m]){glFree(GLV[m]);GLV[m]=null}
 glBuildTerrain();GLV.sea=glSeaMesh();if(glBig()){glBuildFar();return}glBuildAtlas();const lg=new Geo(60000);glLinear(lg);GLV.lin=glUpload(lg,false);glBuildObjects()}
let EVT_SIG=null;
function glRender(d,now,W0,H0){dayUpdate(now);{const sg=evtSig();if(EVT_SIG!==null&&sg!==EVT_SIG){EVT_SIG=sg;glBuildWorld()}else EVT_SIG=sg}evtGreeting(d);if(!GLV||!(GLV.near||TILE_FAR))return false;if(glBig())glTileUpdate(d);const gl=GLV.gl,U=GLV.main.U,W=gl.canvas.width,H=gl.canvas.height;glShadowUpdate(d,now);gl.viewport(0,0,W,H);gl.clearColor(DAYC.low[0],DAYC.low[1],DAYC.low[2],1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.enable(gl.CULL_FACE);gl.disable(gl.CULL_FACE);
 const sky=GLV.sky;gl.depthMask(false);gl.useProgram(sky.p);const hz=H*CYF-H*0.9*Math.tan(TILT);gl.bindVertexArray(GLV.emptyVao);gl.uniform1i(sky.U.uRetro,RETRO?1:0);gl.uniform2f(sky.U.uHz,H,Math.max(1,hz));gl.uniform3fv(sky.U.uSkyTop,DAYC.top);gl.uniform3fv(sky.U.uSkyMid,DAYC.mid);gl.uniform3fv(sky.U.uSkyLow,DAYC.low);gl.uniform1f(sky.U.uNight,DAYC.night);gl.uniform3f(sky.U.uView,-cam.yaw,0.9*H,W/2);gl.drawArrays(gl.TRIANGLES,0,3);gl.depthMask(true);
 gl.useProgram(GLV.main.p);const cs=Math.cos(-cam.yaw),sn=Math.sin(-cam.yaw),CT=Math.cos(TILT),ST=Math.sin(TILT),f=0.9;   // same camera as the 2D renderer
 gl.uniform3f(U.uCam,cam.x,cam.y,cam.z);{const S=GLV.sh;gl.uniformMatrix4fv(U.uLP,false,S?S.M:new Float32Array(16));gl.uniform3fv(U.uSun,DAYC.sun);gl.uniform1f(U.uShAmt,DAYC.shAmt);gl.uniform1f(U.uShTs,2*SH_R/SH_N);gl.uniform1f(U.uShOn,S&&S.ok&&S.ready&&!(SH_PAUSE&&FPS_EMA<22)?1:0);gl.activeTexture(gl.TEXTURE1);gl.bindTexture(gl.TEXTURE_2D,S?S.tex:null);gl.uniform1i(U.uSh,1);gl.activeTexture(gl.TEXTURE0)}gl.uniform4f(U.uRot,cs,sn,CT,ST);
 // screen y = H*CYF - q1/q2*f*H  ->  clip y = (-2*f*q1 ... ) expressed with uProj: x: 2*f*H/W ; clip.y = -2*f*q1/ (1) + (1-2*CYF)*q2
 const aspectX=2*f*H/W,Yoff=1-2*CYF,nr=0.3,fr=14000;   // clip.x = aspectX*rx ; clip.y = 1.8*q1 + Yoff*q2 (see the vertex shader)
 gl.uniform4f(U.uProj,aspectX,Yoff,(fr+nr)/(fr-nr),-2*fr*nr/(fr-nr));gl.uniform3fv(U.uSky,DAYC.low);gl.uniform3fv(U.uLight,DAYC.light);gl.uniform1f(U.uNight,DAYC.night);gl.uniform1f(U.uNeon,WD.cyber?1:0);gl.uniform1i(U.uRetro,RETRO?1:0);
 const a=GLV.atlas;if(a){gl.uniform4f(U.uBox,a.x0,a.y0,1/(a.N*9),1/(a.N*9));gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,GLV.tex);gl.uniform1i(U.uTex,0)}
 let VIS=null;if(glBig()){const hd=cam.yaw+Math.PI/2,fx=Math.cos(hd),fy=Math.sin(hd),cosL=Math.cos(1.05);   // half view angle used for the cull: 60 deg (the real one is ~50 deg wide)
  VIS=[];for(const T of TILES.values()){let ok=false;const cx0=T.i*TILE,cy0=T.j*TILE;for(const [ax,ay] of[[0,0],[TILE,0],[0,TILE],[TILE,TILE],[TILE/2,TILE/2]]){const dx=cx0+ax-cam.x,dy=cy0+ay-cam.y,l=Math.hypot(dx,dy);if(l<180||(dx*fx+dy*fy)/l>cosL){ok=true;break}}if(ok){T.dd=Math.hypot(cx0+TILE/2-cam.x,cy0+TILE/2-cam.y);VIS.push(T)}}VIS.sort((a,b)=>a.dd-b.dd)}   // nearest first: the depth test then rejects the pixels of far tiles that a near tile already covers
 if(glBig()){gl.uniform1i(U.uMode,1);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(2,2);glDraw(TILE_FAR);gl.polygonOffset(1,1);for(const T of VIS)glDraw(T.ground);
  gl.polygonOffset(-1,-1);for(const T of VIS)glDraw(T.lin);gl.disable(gl.POLYGON_OFFSET_FILL);gl.uniform1i(U.uMode,2);for(const T of VIS)glDraw(T.objs);gl.uniform1i(U.uMode,2);if(DAYC.night>0.02){gl.uniform1i(U.uMode,3);for(const T of VIS){if(T.lamps)glDraw(T.lamps);if(T.wins)glDraw(T.wins)}gl.uniform1i(U.uMode,4);for(const T of VIS)if(T.ads)glDraw(T.ads);gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);gl.uniform1i(U.uMode,5);for(const T of VIS)if(T.pools)glDraw(T.pools);gl.depthMask(true);gl.disable(gl.BLEND);}else if(true){gl.uniform1i(U.uMode,2);for(const T of VIS)if(T.ads)glDraw(T.ads)}}
 else{gl.uniform1i(U.uMode,1);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(2,2);glDraw(GLV.far);
 gl.uniform1i(U.uMode,0);gl.polygonOffset(1,1);glDraw(GLV.near);
 gl.uniform1i(U.uMode,1);gl.polygonOffset(-1,-1);glDraw(GLV.lin);gl.disable(gl.POLYGON_OFFSET_FILL);
 gl.uniform1i(U.uMode,2);glDraw(GLV.objs);glLvFlowersUpdate(d);glLvFlowersDraw();if(DAYC.night>0.02){gl.uniform1i(U.uMode,3);if(GLV.lamps)glDraw(GLV.lamps);if(GLV.wins)glDraw(GLV.wins);if(GLV.ads){gl.uniform1i(U.uMode,4);glDraw(GLV.ads)}gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);gl.uniform1i(U.uMode,5);if(GLV.pools)glDraw(GLV.pools);gl.depthMask(true);gl.disable(gl.BLEND);}else if(GLV.ads){gl.uniform1i(U.uMode,2);glDraw(GLV.ads)}}
 if(GLV.sea){gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);gl.uniform1i(U.uMode,6);glDraw(GLV.sea);gl.depthMask(true);gl.disable(gl.BLEND)}
 if(DAYC.night>0.02&&typeof glEvDynamic==='function'){const g3=GLV.evGeo||(GLV.evGeo=new Geo(4000)),g4=GLV.evGlow||(GLV.evGlow=new Geo(4000));g3.n=0;g4.n=0;glEvDynamic(g3,now,g4);if(g3.n){GLV.evMesh=glUpload(g3,true,GLV.evMesh);gl.uniform1i(U.uMode,3);glDraw(GLV.evMesh)}
  if(g4.n){GLV.evGlowMesh=glUpload(g4,true,GLV.evGlowMesh);gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);gl.uniform1i(U.uMode,5);glDraw(GLV.evGlowMesh);gl.depthMask(true);gl.disable(gl.BLEND)}}   // the heart of lit windows (night)
 const g2=GLV.vehGeo;g2.n=0;const ts=playT/1000;for(let i=0;i<WD.VEHICLES;i++)glVehicle(g2,WD.vehicleAt(i,ts));if(PX&&typeof glSaucer==='function')for(let i=0;i<3;i++)if(PX.T[i])glSaucer(g2,PX.T[i],i,now);GLV.vehMesh=glUpload(g2,true,GLV.vehMesh);glDraw(GLV.vehMesh);
 return true}

// ---- Tiled world for big real maps (more than ~1.6 km across). The map is cut into 400 m tiles. A tile is built the first time the drone is within ~1.3 km,
// kept while within ~1.9 km, then freed. Each tile has its own ground mesh (9 m cells, with a 1-cell skirt), roads, buildings and trees. Far away, one coarse mesh (40 m cells) covers everything. ----
const TILES=new Map();let TILE_FAR=null,tileQueue=[],tileLast='';
function tileKey(i,j){return i+','+j}
function glBuildTile(i,j){const x0=i*TILE,y0=j*TILE,c=9,n=Math.round(TILE/c),geo=new Geo(n*n*6+n*24);
 const H=(a,b)=>glMeshH(x0+a*c,y0+b*c);
 // Flat water is one block, like a lake of the Lai Chau map: a run of neighbouring water cells in a row (all corners at the water level) is drawn as ONE rectangle, not as 2 triangles per 9 m cell.
 const isW=col=>col[2]>col[0]*1.7&&col[2]>col[1]*1.15,flat=(a,b)=>{const h=H(a,b);return Math.abs(H(a+1,b)-h)<0.02&&Math.abs(H(a,b+1)-h)<0.02&&Math.abs(H(a+1,b+1)-h)<0.02},cols=[];
 for(let b=0;b<n;b++){cols.push([]);for(let a=0;a<n;a++)cols[b].push(gcol(x0+a*c+c/2,y0+b*c+c/2))}
 for(let b=0;b<n;b++){let a=0;while(a<n){const X=x0+a*c,Y=y0+b*c,col=cols[b][a];
   if(isW(col)&&flat(a,b)){let e=a+1;while(e<n&&isW(cols[b][e])&&flat(e,b)&&Math.abs(H(e,b)-H(a,b))<0.02)e++;const z=H(a,b);geo.quad([X,Y,z],[x0+e*c,Y,z],[x0+e*c,Y+c,z],[X,Y+c,z],col);a=e;continue}   // one rectangle for the whole run
   const p=[X,Y,H(a,b)],q=[X+c,Y,H(a+1,b)],r=[X+c,Y+c,H(a+1,b+1)],t=[X,Y+c,H(a,b+1)];geo.tri(p,q,r,gfac(col,X,Y,0));geo.tri(p,r,t,gfac(col,X,Y,1));a++}}
 const sk=(ax,ay,az,bx,by,bz,col)=>geo.quad([ax,ay,az],[bx,by,bz],[bx,by,bz-14],[ax,ay,az-14],col);   // skirt: hides hairlines between neighbouring tiles
 for(let k=0;k<n;k++){const X=x0+k*c;sk(X,y0,H(k,0),X+c,y0,H(k+1,0),gcol(X+c/2,y0+c/2));sk(X,y0+TILE,H(k,n),X+c,y0+TILE,H(k+1,n),gcol(X+c/2,y0+TILE-c/2));
  const Y=y0+k*c;sk(x0,Y,H(0,k),x0,Y+c,H(0,k+1),gcol(x0+c/2,Y+c/2));sk(x0+TILE,Y,H(n,k),x0+TILE,Y+c,H(n,k+1),gcol(x0+TILE-c/2,Y+c/2))}
 const T={i,j,ground:glUpload(geo,false)};
 // linear features and objects that fall inside this tile
 const lin=new Geo(8000),inT=(x,y)=>x>=x0&&x<x0+TILE&&y>=y0&&y<y0+TILE;inT.x0=x0-30;inT.y0=y0-30;inT.x1=x0+TILE+30;inT.y1=y0+TILE+30;
 const cy=!!WD.cyber,dust=cy?[96,30,38]:[176,150,108],verge=cy?[200,40,48]:[112,138,74],asph=cy?[66,24,34]:[128,126,120],water=[62,118,160],bank=[122,112,84];
 for(const r of glRoadsNear(x0-40,y0-40,x0+TILE+40,y0+TILE+40)){
  const pts=densify(r.p,cy?6:3.5).filter(q=>inT(q[0],q[1])&&!WD.lakeAt(q[0],q[1])&&!(cy&&WD.overSea&&WD.overSea(q[0],q[1])));if(pts.length<2)continue;if(cy&&glLaneDup(pts))continue;const big=r.w>=7,half=Math.max(r.park?0.8:1.6,r.w*0.5);
  glRibbon(lin,pts,half+(big?1.4:(r.park?0.4:1.0)),0.10,verge);glRibbon(lin,pts,half,0.18,big?asph:dust);if(big)glRibbon(lin,pts,0.18,0.26,cy?[255,90,90]:[236,236,226])}
 for(const r of WD.rivers){const pts=densify(r.p,3.5).filter(q=>inT(q[0],q[1]));if(pts.length<2)continue;glRibbon(lin,pts,r.w*0.5+1.2,0.08,bank);glRibbon(lin,pts,r.w*0.5,0.16,water)}
 T.lin=glUpload(lin,false);
 const ob=new Geo(20000),adG=new Geo(4000),BS=64;
 for(let bx=Math.floor(x0/BS);bx<Math.ceil((x0+TILE)/BS);bx++)for(let by=Math.floor(y0/BS);by<Math.ceil((y0+TILE)/BS);by++){const blk=objBlock(bx,by,BS);
  for(const o of blk.trees)if(inT(o.x,o.y))glTree(ob,o);for(const o of blk.flowers)if(inT(o.x,o.y))glFlower(ob,o);for(const o of blk.reeds)if(inT(o.x,o.y))glReed(ob,o)}
 {let nb=0,tall=0;for(let k=0;k<WD.buildings.length;k++){const b=WD.buildings[k];if(inT(b.x,b.y)){nb++;if((b.top||0)>140)tall++}}GLOW_BUDGET.lite=!!WD.cyber&&(nb>26||tall>14)}   // a busy tile (many / very tall towers): lighter towers
 const wlg=new Geo(6000);WLG=wlg;for(let k=0;k<WD.buildings.length;k++){const b=WD.buildings[k];if(inT(b.x,b.y))glHouse(ob,WD.houseAt(k),adG)}
 WLG=null;GLOW_BUDGET.lite=false;
 for(const b of WD.sites||[])if(inT(b.x,b.y))glSiteBuilding(ob,b);glLvPlants(ob,inT);
 glBridges(ob,inT);
 const lg=new Geo(8000),pg=new Geo(16000);glProps(ob,lg,inT);glEvents(ob,lg,inT);glRoadLamps(ob,lg,pg,inT);if(WD.cyber||WD.hash2(i,j,19)<2)for(let k=0;k<WD.buildings.length;k++){const b=WD.buildings[k];if(inT(b.x,b.y)&&(WD.cyber||WD.hash2(k,3,17)<0.7)){const h=WD.houseAt(k);if(h.w>=6&&(h.lv||1)>=2)glHouseLights(lg,h)}}
 if(GLV.sh)GLV.sh.dirty=true;for(let k=0;k<lg.n;k++){adG.v(lg.f[k*4],lg.f[k*4+1],lg.f[k*4+2],[lg.u[k*16+12],lg.u[k*16+13],lg.u[k*16+14]])}   // the lamp heads, signs and neon join the billboard mesh: one emissive mesh per tile instead of two
 T.lamps=null;T.wins=wlg.n?glUpload(wlg,false):null;T.pools=pg.n?glUpload(pg,false):null;T.ads=adG.n?glUpload(adG,false):null;T.objs=glUpload(ob,false);TILES.set(tileKey(i,j),T);return T}
function glFreeTile(T){glFree(T.ground);glFree(T.lin);glFree(T.objs);if(T.lamps)glFree(T.lamps);if(T.wins)glFree(T.wins);if(T.ads)glFree(T.ads);if(T.pools)glFree(T.pools)}
// one tile per frame at most, nearest first, so the frame never stalls for long
function glTileUpdate(d){WIN_REF=[d[0],d[1]];const ci=Math.floor(d[0]/TILE),cj=Math.floor(d[1]/TILE),R=3,wanted=[];
 for(let i=ci-R;i<=ci+R;i++)for(let j=cj-R;j<=cj+R;j++){const dx=(i+0.5)*TILE-d[0],dy=(j+0.5)*TILE-d[1],dd=Math.hypot(dx,dy);if(dd>(WD.cyber?800:1300))continue;if(Math.abs((i+0.5)*TILE)>WD.half+TILE||Math.abs((j+0.5)*TILE)>WD.half+TILE)continue;wanted.push([dd,i,j])}
 wanted.sort((a,b)=>a[0]-b[0]);for(const [dd,i,j] of wanted)if(!TILES.has(tileKey(i,j))){glBuildTile(i,j);break}
 for(const [k,T] of TILES){const dd=Math.hypot((T.i+0.5)*TILE-d[0],(T.j+0.5)*TILE-d[1]);if(dd>(WD.cyber?1200:1900)){glFreeTile(T);TILES.delete(k)}}}
function glBuildFar(){if(TILE_FAR){glFree(TILE_FAR);TILE_FAR=null}const F=WD.cyber?WD.half+3000:WD.half+300,fc=WD.cyber?60:40,n=Math.round(2*F/fc),g=new Geo(n*n*6),hh=new Map(),fh=(i,j)=>{const k=i*10007+j;let v=hh.get(k);if(v===undefined){v=terrainH(-F+i*fc,-F+j*fc);hh.set(k,v)}return v};
 for(let j=0;j<n;j++)for(let i=0;i<n;i++){const x0=-F+i*fc,y0=-F+j*fc,col=gcol(x0+fc/2,y0+fc/2),a=[x0,y0,fh(i,j)-2],b=[x0+fc,y0,fh(i+1,j)-2],d=[x0+fc,y0+fc,fh(i+1,j+1)-2],e=[x0,y0+fc,fh(i,j+1)-2];g.tri(a,b,d,col);g.tri(a,d,e,col)}   // 2 m lower than the tiles so the tiles always win
 TILE_FAR=glUpload(g,false)}
function glClearTiles(){for(const T of TILES.values())glFreeTile(T);TILES.clear();tileLast='';if(TILE_FAR){glFree(TILE_FAR);TILE_FAR=null}}

// ---- Target practice: what the page DRAWS. The board decides everything (targets, tags, lock, lives); the page only shows it and reports its camera. ----
// Layout of the board's "x" field (see Practice.h pack()):  {l lives, r reload s, li lock index, lt lock time 0..3, lk locked, ev/es last event + counter, tg tags,
//   T:[[state,hits,x,y,z,vx,vy,vz,yaw,burstTimer] x3], M:[[i,x,y,z,vx,vy,vz]...], P:[[i,x,y,z,stopped]...]}
const PRX={BOX_AZ:0.19,BOX_EL:0.14,BOX_UP:0.07,LOCK_T:3,T_HITS:4,TRAIL:30};   // the lock box is a window of ANGLES around where the drone's nose points (same numbers as Practice.h)
let PX=null,pxAt=0,pxSeq=-1,pxFlash=0,pxMsg='',pxMsgAt=0;const pxTrail=[[],[],[]],pxPrev=[null,null,null],pxBurstAt=[0,0,0],pxTagAt=[0,0,0];
function pxIngest(m){if(!m.x)return;PX=m.x;pxAt=performance.now();
 for(let i=0;i<3;i++){const t=PX.T[i];if(!t)continue;const st=t[0];if(st===1||st===0){const tr=pxTrail[i],p=[t[2],t[3],t[4],pxAt];if(!tr.length||pxAt-tr[tr.length-1][3]>100){tr.push(p);if(tr.length>PRX.TRAIL)tr.shift()}}else pxTrail[i].length=0;
  if(PX.T[i][1]!==(pxPrev[i]===null?0:pxPrev[i])){if(PX.T[i][1]>0&&PX.T[i][0]!==2)pxTagAt[i]=pxAt;pxPrev[i]=PX.T[i][1]}
  if(st===2&&pxBurstAt[i]===0)pxBurstAt[i]=pxAt;if(st!==2)pxBurstAt[i]=0}
 if(PX.es!==pxSeq){pxSeq=PX.es;if(PX.ev===4){pxFlash=pxAt}else if(PX.ev===2){pxMsg='TRÚNG';pxMsgAt=pxAt}else if(PX.ev===3){pxMsg='HẾT LƯỢT';pxMsgAt=pxAt}else if(PX.ev===5){pxMsg='ĐÃ KHÓA';pxMsgAt=pxAt}}}
// extrapolate a board position by its velocity since the packet arrived (packets come ~20 per second)
const pxPos=(a,i0)=>{const e=Math.min(0.12,(performance.now()-pxAt)/1000);return[a[i0]+a[i0+3]*e,a[i0+1]+a[i0+4]*e,a[i0+2]+a[i0+5]*e]};
// ---- enemy saucer as REAL 3D (WebGL): a lens-shaped hull, dome, glowing rim lights. It is drawn in the same pass as the other vehicles, so the depth test hides it behind
// buildings and shows its true size/distance. Radius 2.3 m (a bit larger than the 1.4 m hit sphere). The 2D version below is only the fallback when WebGL is off.
function glSaucer(g,t,i,now){const st=t[0];if(st===3||st===2)return;const e=Math.min(0.12,(performance.now()-pxAt)/1000),x=t[2]+t[5]*e,y=t[3]+t[6]*e,z=t[4]+t[7]*e,R=2.3;
 const tagA=Math.max(0,1-(performance.now()-pxTagAt[i])/350),b=st===1?[196,60,170]:[150,60,200],hull=[Math.min(255,b[0]+tagA*90),Math.min(255,b[1]+tagA*160),Math.min(255,b[2]+tagA*50)],under=[60,28,86],dome=[170,205,255];
 const spin=now*0.0025,N=14,ring=(r,h,k)=>[x+Math.cos(spin+k/N*6.2832)*r,y+Math.sin(spin+k/N*6.2832)*r,z+h];
 // profile rings (radius, height): belly -> rim -> shoulder -> dome base -> dome top
 const prof=[[0.0,-0.55*0.5,under],[0.55,-0.42*0.5,under],[1.0,0.0,hull],[0.62,0.34*0.5,hull],[0.34,0.46*0.5,dome],[0.0,0.9*0.5,dome]];
 for(let a=0;a<prof.length-1;a++){const p0=prof[a],p1=prof[a+1];for(let k=0;k<N;k++){const A=ring(p0[0]*R,p0[1]*R,k),B=ring(p0[0]*R,p0[1]*R,k+1),C=ring(p1[0]*R,p1[1]*R,k+1),D=ring(p1[0]*R,p1[1]*R,k),col=p1[2];
  if(p0[0]===0){g.tri([x,y,z+p0[1]*R],C,D,col)}else if(p1[0]===0){g.tri(A,B,[x,y,z+p1[1]*R],col)}else g.quad(A,B,C,D,col)}}
 const pulse=0.5+0.5*Math.sin(now*0.01+i);   // rim lights: 6 small bright blocks, they are the saucer's only emissive part (drawn by the same mesh, so they just look bright)
 for(let k=0;k<6;k++){const an=spin*1.3+k/6*6.2832,lx=x+Math.cos(an)*R*1.0,ly=y+Math.sin(an)*R*1.0,lz=z+0.02*R,s=0.14*R,c=[255,255,Math.floor(210+45*pulse)];
  g.quad([lx-s,ly-s,lz+s],[lx+s,ly-s,lz+s],[lx+s,ly+s,lz+s],[lx-s,ly+s,lz+s],c);g.quad([lx-s,ly-s,lz-s],[lx-s,ly+s,lz-s],[lx+s,ly+s,lz-s],[lx+s,ly-s,lz-s],c)}}
// pips (hits so far) and the lock frame: drawn on the 2D canvas over the 3D saucer, at the saucer's screen position
function pxTagOverlay(t,i,c,R){for(let k=0;k<PRX.T_HITS;k++){g.fillStyle=k<t[1]?'#ff5f7e':'rgba(255,255,255,0.35)';g.beginPath();g.arc(c[0]+(k-1.5)*R*0.38,c[1]-R*0.95,Math.max(1.6,R*0.1),0,7);g.fill()}
 const sh=(pxLock(i)===1)?'#7CFF8A':(pxLock(i)===2?'#ffd166':null);if(sh){g.strokeStyle=sh;g.lineWidth=2*RS;g.beginPath();g.rect(c[0]-R*1.4,c[1]-R*0.9,R*2.8,R*1.8);g.stroke()}}
function pxDrawTag(t,i,W,H){const e=Math.min(0.12,(performance.now()-pxAt)/1000),c=project([t[2]+t[5]*e,t[3]+t[6]*e,t[4]+t[7]*e],cam,W,H);if(!c)return;const sc=0.9*H/c[2],R=Math.max(9*RS,2.3*sc);pxTagOverlay(t,i,c,R)}
// ---- target model: a flat saucer-like drone, clearly different from the player's: magenta body, a ring of white lights, no arms ----
function pxDrawTarget(t,i,now,W,H,hz){const st=t[0];if(st===3)return;if(GLV&&st!==2){pxDrawTag(t,i,W,H);return}const pos=[t[2]+t[5]*Math.min(0.12,(performance.now()-pxAt)/1000),t[3]+t[6]*Math.min(0.12,(performance.now()-pxAt)/1000),t[4]+t[7]*Math.min(0.12,(performance.now()-pxAt)/1000)];
 const c=project(pos,cam,W,H);if(!c)return;const sc=0.9*H/c[2],R=Math.max(9*RS,2.3*sc);   // drawn about 1.6x larger than its hit sphere and never smaller than ~9 px, so it can still be found at 250 m
 if(st===2){   // fake burst: expanding rings and sparks, no debris, nothing is harmed
  const a=Math.min(1,(performance.now()-pxBurstAt[i])/1600);for(let k=0;k<3;k++){const r=R*(0.8+a*(3+k*1.8)),al=(1-a)*0.7;g.strokeStyle=`rgba(255,${180-k*50},${60+k*40},${al})`;g.lineWidth=(3-k)*RS;g.beginPath();g.arc(c[0],c[1],r,0,7);g.stroke()}
  for(let k=0;k<14;k++){const an=k/14*6.283+a,rr=R*(1+a*5.2);g.fillStyle=`rgba(255,${200-k*6},90,${(1-a)*0.9})`;g.beginPath();g.arc(c[0]+Math.cos(an)*rr,c[1]+Math.sin(an)*rr*0.8,Math.max(1.5,R*0.12*(1-a)),0,7);g.fill()}return}
 const tagA=Math.max(0,1-(performance.now()-pxTagAt[i])/350),body=st===1?[196,60,170]:[150,60,200];
 // body: a lens (two stacked ellipses), a glowing core, and 6 white lights around the rim; a dome on top
 g.fillStyle=`rgb(${Math.min(255,body[0]+tagA*90)|0},${Math.min(255,body[1]+tagA*160)|0},${Math.min(255,body[2]+tagA*50)|0})`;g.beginPath();g.ellipse(c[0],c[1]+R*0.12,R*1.15,R*0.42,0,0,7);g.fill();
 g.fillStyle='rgb(60,28,86)';g.beginPath();g.ellipse(c[0],c[1]+R*0.28,R*1.05,R*0.26,0,0,Math.PI);g.fill();
 g.fillStyle='rgba(200,220,255,0.85)';g.beginPath();g.ellipse(c[0],c[1]-R*0.12,R*0.5,R*0.3,0,Math.PI,0);g.fill();
 const pulse=0.5+0.5*Math.sin(now*0.01+i);for(let k=0;k<6;k++){const an=k/6*6.283+now*0.003,lx=c[0]+Math.cos(an)*R*1.05,ly=c[1]+R*0.1+Math.sin(an)*R*0.38;g.fillStyle=`rgba(255,255,255,${0.5+0.5*pulse})`;g.beginPath();g.arc(lx,ly,Math.max(1.2,R*0.07),0,7);g.fill()}
 pxTagOverlay(t,i,c,R)}
const pxLock=i=>PX&&PX.li===i?(PX.lk?1:2):0;
// ---- enemy ring: PX.P is the orbs, grouped by RING_N (5) in the order the board fired them. Each orb is a glowing energy ball; a thin ring links the orbs of one ring so the circle reads at a glance. ----
function pxDrawPuffs(now,W,H){if(!PX||!PX.P.length)return;const N=5,orbs=PX.P,rings=[];
 for(let i=0;i<orbs.length;i++){const k=Math.floor(i/N);(rings[k]=rings[k]||[]).push(orbs[i])}
 for(const ring of rings){
  const pts=ring.map(p=>project([p[0],p[1],p[2]],cam,W,H));
  if(ring.length===N&&pts.every(Boolean)){g.save();g.lineWidth=Math.max(1,0.0035*H);g.strokeStyle='rgba(255,120,60,0.55)';g.beginPath();pts.forEach((c,i)=>i?g.lineTo(c[0],c[1]):g.moveTo(c[0],c[1]));g.closePath();g.stroke();g.restore()}
  for(let i=0;i<ring.length;i++){const c=pts[i];if(!c)continue;const r=Math.max(3,1.4*0.9*H/c[2]);
   const gr=g.createRadialGradient(c[0],c[1],r*0.05,c[0],c[1],r*1.5);gr.addColorStop(0,'rgba(255,255,230,1)');gr.addColorStop(0.35,'rgba(255,190,70,0.95)');gr.addColorStop(0.7,'rgba(255,90,40,0.55)');gr.addColorStop(1,'rgba(255,60,20,0)');
   g.fillStyle=gr;g.beginPath();g.arc(c[0],c[1],r*1.5,0,7);g.fill()}}}
// ---- tag rounds: a bright dart with a short tail ----
function pxDrawRounds(W,H){if(!PX)return;for(const m of PX.M){const e=Math.min(0.12,(performance.now()-pxAt)/1000),p=[m[1]+m[4]*e,m[2]+m[5]*e,m[3]+m[6]*e],c=project(p,cam,W,H);if(!c)continue;const tail=project([p[0]-m[4]*0.12,p[1]-m[5]*0.12,p[2]-m[6]*0.12],cam,W,H);if(tail){g.strokeStyle='rgba(120,220,255,0.7)';g.lineWidth=3*RS;g.beginPath();g.moveTo(tail[0],tail[1]);g.lineTo(c[0],c[1]);g.stroke()}g.fillStyle='#e8fbff';g.beginPath();g.arc(c[0],c[1],Math.max(2,0.25*0.9*H/c[2]),0,7);g.fill()}}
// ---- screen: lock box [ ], reticle <{+}>, lives, reload ----
function pxDrawHud(now,W,H,d,ang){if(!PX)return;
 // The box is fixed to the DRONE: its four corners are points 60 m ahead at nose heading +- BOX_AZ and nose elevation +- BOX_EL (nose elevation = -pitch + BOX_UP), seen through the chase camera.
 // Range the box is drawn at: the distance of the target that is in the box (or being locked), otherwise 80 m. The chase camera sits behind and above the drone, so a box drawn at one
 // range and a target at another would disagree a little on screen; drawing the box at the target's own range makes "inside the brackets" mean "inside the lock window".
 let R0=80;if(PX.li>=0&&PX.T[PX.li]){const t=PX.T[PX.li];R0=Math.max(20,Math.min(400,Math.hypot(t[2]-d[0],t[3]-d[1],t[4]-d[2])))}
 const cp=(az,el)=>project([d[0]+Math.cos(az)*Math.cos(el)*R0,d[1]+Math.sin(az)*Math.cos(el)*R0,d[2]+Math.sin(el)*R0],cam,W,H),az0=ang[2],el0=-ang[1]+PRX.BOX_UP;
 const q=[cp(az0-PRX.BOX_AZ,el0+PRX.BOX_EL),cp(az0+PRX.BOX_AZ,el0+PRX.BOX_EL),cp(az0+PRX.BOX_AZ,el0-PRX.BOX_EL),cp(az0-PRX.BOX_AZ,el0-PRX.BOX_EL)],centre=cp(az0,el0);
 if(q.some(p=>!p)||!centre)return;
 const locked=PX.lk===1,prog=PX.li>=0&&!locked?Math.min(1,PX.lt/PRX.LOCK_T):(locked?1:0),col=locked?'#7CFF8A':(PX.li>=0?'#ffd166':'rgba(255,255,255,0.85)');
 const lerp=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t],ARM=0.28;
 // brackets [ ]: the left pair runs q0->q3 (top-left to bottom-left), the right pair q1->q2; each has short arms along the top and bottom edges
 const inRange=PX.li>=0;   // brackets, leader and progress bar only while a target is inside the aim window
 if(inRange){g.strokeStyle=col;g.lineWidth=2.4*RS;g.lineCap='square';g.beginPath();
 for(const [t0,t1,u0,u1] of [[q[0],q[3],q[1],q[0]],[q[1],q[2],q[0],q[1]]]){   // side edge t0->t1; arms go along the top edge (from t0 towards u1) and the bottom edge
  const topArm=lerp(t0,t0===q[0]?q[1]:q[0],ARM),botArm=lerp(t1,t1===q[3]?q[2]:q[3],ARM);g.moveTo(topArm[0],topArm[1]);g.lineTo(t0[0],t0[1]);g.lineTo(t1[0],t1[1]);g.lineTo(botArm[0],botArm[1])}
 g.stroke()}
 // leader line from the drone's nose to the centre of the box: this is where an unguided round goes
 if(inRange){const nz=project([d[0]+Math.cos(az0)*Math.cos(-ang[1])*1.6,d[1]+Math.sin(az0)*Math.cos(-ang[1])*1.6,d[2]+Math.sin(-ang[1])*1.6],cam,W,H);
  if(nz){g.save();g.setLineDash([5*RS,6*RS]);g.strokeStyle=locked?'rgba(124,255,138,0.7)':'rgba(255,255,255,0.45)';g.lineWidth=1.6*RS;g.beginPath();g.moveTo(nz[0],nz[1]);g.lineTo(centre[0],centre[1]);g.stroke();g.restore();
   g.fillStyle=g.strokeStyle;g.beginPath();g.arc(nz[0],nz[1],2.6*RS,0,7);g.fill()}}
 const cx=centre[0],cyy=centre[1],hw=Math.hypot(q[1][0]-q[0][0],q[1][1]-q[0][1])/2,hh=Math.hypot(q[3][0]-q[0][0],q[3][1]-q[0][1])/2,hs=Math.max(14*RS,0.03*H);
 // reticle <{+}> follows the target's PAST path: for the 3 s of locking it slides from where the target was 3 s ago up to where it is now, then turns green
 if(PX.li>=0){const t=PX.T[PX.li],tr=pxTrail[PX.li];if(t&&tr.length){const back=(1-prog)*(PRX.LOCK_T-0.2),idx=Math.max(0,tr.length-1-Math.floor(back/0.1)),pp=locked?pxPos(t,2):[tr[idx][0],tr[idx][1],tr[idx][2]],c=project(pp,cam,W,H);
   if(c){const s=Math.max(14*RS,0.045*H);g.strokeStyle=locked?'#7CFF8A':'#ffd166';g.lineWidth=2.2*RS;g.lineCap='round';
    g.beginPath();g.moveTo(c[0]-s*1.35,c[1]);g.lineTo(c[0]-s*0.75,c[1]-s*0.55);g.moveTo(c[0]-s*1.35,c[1]);g.lineTo(c[0]-s*0.75,c[1]+s*0.55);   // <
    g.moveTo(c[0]+s*1.35,c[1]);g.lineTo(c[0]+s*0.75,c[1]-s*0.55);g.moveTo(c[0]+s*1.35,c[1]);g.lineTo(c[0]+s*0.75,c[1]+s*0.55);                   // >
    g.moveTo(c[0]-s*0.4,c[1]-s*0.7);g.quadraticCurveTo(c[0]-s*0.85,c[1],c[0]-s*0.4,c[1]+s*0.7);g.moveTo(c[0]+s*0.4,c[1]-s*0.7);g.quadraticCurveTo(c[0]+s*0.85,c[1],c[0]+s*0.4,c[1]+s*0.7);   // { }
    g.moveTo(c[0]-s*0.28,c[1]);g.lineTo(c[0]+s*0.28,c[1]);g.moveTo(c[0],c[1]-s*0.28);g.lineTo(c[0],c[1]+s*0.28);g.stroke()}}}   // +
 // lock progress bar under the box
 if(inRange){const bx0=(q[3][0]+q[2][0])/2-hw,by0=(q[3][1]+q[2][1])/2+8*RS;g.fillStyle='rgba(0,0,0,0.35)';g.fillRect(bx0,by0,2*hw,5*RS);if(prog>0){g.fillStyle=locked?'#7CFF8A':'#ffd166';g.fillRect(bx0,by0,2*hw*prog,5*RS)}}
 // fixed aim point: a small dot in the middle of the box, where an unguided round goes
 g.strokeStyle=locked?'#7CFF8A':'rgba(255,255,255,0.9)';g.lineWidth=1.6*RS;g.lineCap='butt';{const a=Math.max(5*RS,hw*0.09);g.beginPath();g.moveTo(cx-a,cyy);g.lineTo(cx+a,cyy);g.moveTo(cx,cyy-a);g.lineTo(cx,cyy+a);g.stroke();g.beginPath();g.arc(cx,cyy,a*0.45,0,7);g.stroke()}
 // lives: hearts at the top centre; the last one beats; a brief pink flash on the screen edges when one is lost
 const n=PX.l,pulse=1+0.14*Math.sin(now*0.012*(n<=1?1.8:1));
 for(let k=0;k<3;k++){const x=W/2+(k-1)*hs*2.2,y=hs*1.6,on=k<n,sc=on?(n<=1?pulse:1):0.85;g.save();g.translate(x,y);g.scale(sc,sc);g.fillStyle=on?'#ff4d6d':'rgba(255,255,255,0.22)';g.beginPath();g.moveTo(0,hs*0.5);g.bezierCurveTo(-hs*1.1,-hs*0.3,-hs*0.5,-hs*1,0,-hs*0.4);g.bezierCurveTo(hs*0.5,-hs*1,hs*1.1,-hs*0.3,0,hs*0.5);g.fill();g.restore()}
 const since=performance.now()-pxFlash;if(since<700){const a=(1-since/700)*0.5,gr=g.createRadialGradient(W/2,H/2,Math.min(W,H)*0.35,W/2,H/2,Math.max(W,H)*0.75);gr.addColorStop(0,'rgba(255,60,90,0)');gr.addColorStop(1,`rgba(255,60,90,${a})`);g.fillStyle=gr;g.fillRect(0,0,W,H)}
 // reload ring next to the box
 const rl=PX.r;if(rl>0){g.strokeStyle='rgba(255,255,255,0.5)';g.lineWidth=3*RS;g.beginPath();g.arc(cx+hw+hs*1.4,cyy,hs*0.55,-Math.PI/2,-Math.PI/2+6.283*(1-rl/2));g.stroke()}else{g.fillStyle='rgba(120,220,255,0.9)';g.beginPath();g.arc(cx+hw+hs*1.4,cyy,hs*0.35,0,7);g.fill()}
 // short message for an event
 if(performance.now()-pxMsgAt<900){g.font=`bold ${Math.max(16*RS,0.035*H)|0}px system-ui`;g.textAlign='center';g.fillStyle=`rgba(255,255,255,${1-(performance.now()-pxMsgAt)/900})`;g.fillText(pxMsg,W/2,H*0.30)}
 if(PX.l<=0){g.font=`bold ${Math.max(22*RS,0.06*H)|0}px system-ui`;g.textAlign='center';g.fillStyle='#ff4d6d';g.fillText('HẾT MẠNG',W/2,H*0.45)}}
function pxReportCam(){if(typeof ws!=='undefined'&&ws&&ws.readyState===1&&performance.now()-pxLastCam>100){pxLastCam=performance.now();ws.send('cam:'+cam.x.toFixed(2)+','+cam.y.toFixed(2)+','+cam.z.toFixed(2)+','+cam.yaw.toFixed(4))}}
let pxLastCam=0;

// GL-END
function clearWorldCaches(){HC.clear();PH.clear();LC.clear();CC.clear();OC.clear();OB.clear();RIB.clear();CL.clear();PR.clear();cellList=null;cellKeyLast='';styleCache.clear()}
function ldShow(txt,pct){const w=$('ldw');if(!w)return;w.style.display='block';$('ldt').textContent=txt;$('ldb').style.width=pct+'%';$('ldp').textContent=Math.round(pct)+'%'}
function ldHide(){const w=$('ldw');if(w)w.style.display='none'}
const tick=()=>new Promise(r=>setTimeout(r,0));   // let the page repaint between steps, so the bar moves
async function loadCity(slug){try{ldShow('Đang tải bản đồ '+(MAPNAME[slug]||slug)+'…',1);
  const r=await fetch('/city/'+slug+'.json?v='+Date.now());if(!r.ok)throw new Error('HTTP '+r.status);
  // the board sends the file gzipped and the browser unzips it: Content-Length is the compressed size, but the stream we read is the decompressed one, so scale by an estimate (x4) and clamp
  let P;const len=+r.headers.get('Content-Length')||0;
  if(r.body&&r.body.getReader){const rd=r.body.getReader(),parts=[];let got=0;for(;;){const {done,value}=await rd.read();if(done)break;parts.push(value);got+=value.length;ldShow('Đang tải bản đồ '+(MAPNAME[slug]||slug)+'… '+Math.round(got/1024)+' KB',Math.min(58,len?got/(len*4)*58:Math.min(58,got/40000)))}
   const buf=new Uint8Array(got);let o=0;for(const p of parts){buf.set(p,o);o+=p.length}ldShow('Đang đọc dữ liệu…',62);await tick();P=JSON.parse(new TextDecoder().decode(buf))}
  else P=await r.json();
  ldShow('Đang dựng thế giới…',68);await tick();const W=makeRealWorld(P);ldShow('Đang dựng địa hình…',78);await tick();setWorld(W);
  // build the tiles around the start before the first frame, so the world is not empty when the bar closes
  if(GLV&&glBig()){const st=W.start||[0,0];for(let k=0;k<40;k++){glTileUpdate([st[0],st[1],0]);ldShow('Đang dựng khu vực quanh điểm xuất phát…',78+k/40*21);if(k%4===3)await tick()}}
  ldShow('Xong',100);setTimeout(ldHide,350);return true}catch(e){ldHide();$('hud').textContent='Không tải được bản đồ: '+e.message;return false}}
function setWorld(w){{const cap=w&&w.cyber?0.65e6:1.1e6;if(cap!==PIXCAP){PIXCAP=cap;resize()}}$('cred').textContent=w.real?w.credit+(w.rev?' · bản đồ '+w.rev+' · '+w.buildings.length+' tòa nhà':''):'';WD=w;terrainRaw=w.terrainHeight;clearWorldCaches();BR.length=0;if(!w.real)findBridges();if(GLV)glBuildWorld()}
let lastT=0,playT=0;function frame(now){{const dn=$('dn');if(dn){const t=DAY_LABEL[DAY_MODE]+(DAY_MODE==='auto'?' '+dayText():'');if(dn.textContent!==t)dn.textContent=t}}const dtc=Math.min(0.1,(now-lastT)/1000||0.016);lastT=now;const W=cv.width,H=cv.height;g.clearRect(0,0,W,H);
 if(!GLV){const sky=g.createLinearGradient(0,0,0,H*CYF-H*0.9*Math.tan(TILT));{const c=a=>'rgb('+a.map(v=>Math.round(v*255)).join(',')+')';dayUpdate(now);sky.addColorStop(0,c(DAYC.top));sky.addColorStop(0.7,c(DAYC.mid));sky.addColorStop(1,c(DAYC.low))}g.fillStyle=sky;g.fillRect(0,0,W,H);
 const hz0=H*CYF-H*0.9*Math.tan(TILT);g.fillStyle='#7a9a7a';g.fillRect(0,Math.max(0,hz0),W,H)}
 const R=IP.sample(now);if(R)playT=R.tt;
 // While this page waits for the board to confirm a map switch, the packets still describe the OTHER map (drone at its old height, often under the new ground): keep drawing the last good frame and do not move the camera.
 const waiting=mapWant!==null&&S&&S.cy!==mapWant;
 if(S&&R&&waiting){   // new map is drawn, camera parked above its start point, no drone yet
  const st=WD.start||[0,0],gz=terrainH(st[0],st[1]),k=1-Math.exp(-dtc*4);cam.x+=(st[0]-cam.x)*k;cam.y+=(st[1]-8-cam.y)*k;cam.z+=((gz+22)-cam.z)*k;  if(!(GLV&&glRender([st[0],st[1],gz],now,W,H)))drawWorld([st[0],st[1],gz],now)}
 else if(S&&R){const d=R.p,ang=R.a;
  const target={x:d[0]-Math.cos(ang[2])*6,y:d[1]-Math.sin(ang[2])*6,z:Math.max(d[2]+CAM_UP,terrainH(d[0]-Math.cos(ang[2])*6,d[1]-Math.sin(ang[2])*6)+1.2),yaw:ang[2]-Math.PI/2};
  const k=1-Math.exp(-dtc*4.5);cam.x+=(target.x-cam.x)*k;cam.y+=(target.y-cam.y)*k;cam.z+=(target.z-cam.z)*k;let dy=target.yaw-cam.yaw;while(dy>Math.PI)dy-=2*Math.PI;while(dy<-Math.PI)dy+=2*Math.PI;cam.yaw+=dy*k;
  // ---- Countryside. All of it is computed from the world functions: nothing is stored, nothing flickers. ----
  if(!(GLV&&glRender(d,now,W,H)))drawWorld(d,now);
  // sparse landmarks on the terrain so speed and height read clearly: posts every 60 m
  if(false){const ST=60,px=Math.floor(d[0]/ST)*ST,py=Math.floor(d[1]/ST)*ST;for(let i=-2;i<=3;i++)for(let j=-2;j<=3;j++){const x=px+i*ST,y=py+j*ST;if(Math.hypot(x,y)<14)continue;const z=terrainH(x,y),a=project([x,y,z],cam,W,H),b=project([x,y,z+7],cam,W,H);if(!a||!b)continue;const k=Math.max(0,1-Math.hypot(x-d[0],y-d[1])/(ST*3));g.strokeStyle=`rgba(255,209,102,${0.6*k})`;g.lineWidth=2*RS;g.beginPath();g.moveTo(a[0],a[1]);g.lineTo(b[0],b[1]);g.stroke()}}
  // landing pad
  {const PS=WD.start||[0,0];for(const [a,b] of [[[-1.5,-1.5],[1.5,-1.5]],[[1.5,-1.5],[1.5,1.5]],[[1.5,1.5],[-1.5,1.5]],[[-1.5,1.5],[-1.5,-1.5]]])line3([PS[0]+a[0],PS[1]+a[1],terrainH(PS[0]+a[0],PS[1]+a[1])+0.02],[PS[0]+b[0],PS[1]+b[1],terrainH(PS[0]+b[0],PS[1]+b[1])+0.02],cam,W,H,'#e8c060',3*RS)}
  // Drone geometry. The body axes expressed in the world: the propeller discs lie in the body x-y plane, so a circle built from
  // these two axes is already tilted exactly like the drone and perspective turns it into the right ellipse.
  const cr=Math.cos(ang[0]),sr=Math.sin(ang[0]),cp=Math.cos(ang[1]),sp=Math.sin(ang[1]),cy=Math.cos(ang[2]),sy=Math.sin(ang[2]);
  function rot(v){let x=v[0],y=v[1],z=v[2];let y1=y*cr-z*sr,z1=y*sr+z*cr;y=y1;z=z1;let x2=x*cp+z*sp,z2=-x*sp+z*cp;x=x2;z=z2;return[x*cy-y*sy,x*sy+y*cy,z]}
  const bx=rot([1,0,0]),by=rot([0,1,0]),bz=rot([0,0,1]),add=(a,b,k=1)=>[a[0]+b[0]*k,a[1]+b[1]*k,a[2]+b[2]*k];
  const toWorld=v=>add(d,rot(v));
  const arm=0.28,PR=0.13,motors=[[arm,arm,0.01],[arm,-arm,0.01],[-arm,-arm,0.01],[-arm,arm,0.01]],M=motors.map(toWorld),C=toWorld([0,0,0]),front=toWorld([arm*1.5,0,0.02]);
  const disc=(c,n)=>{const pts=[];for(let k=0;k<n;k++){const a=k/n*Math.PI*2;pts.push(add(add(c,bx,Math.cos(a)*PR),by,Math.sin(a)*PR))}return pts};
  // Shadow of the frame: every point slides along the light direction onto the terrain below it. It fades and softens with height.
  const gH=(x,y)=>GLV&&GLV.T?glMeshH(x,y):terrainH(x,y),LX=0.35,LY=0.22,ground=p=>{let x=p[0],y=p[1],z=p[2];for(let it=0;it<3;it++){const h=gH(x,y);x=p[0]+LX*(p[2]-h);y=p[1]+LY*(p[2]-h)}return[x,y,gH(x,y)+0.05]};
  const clear=Math.max(0,d[2]-terrainH(d[0],d[1])),sAlpha=0.42*Math.max(0.12,1-clear/30);
  g.lineCap='round';
  { const gC=ground(C),gM=M.map(ground);g.strokeStyle=`rgba(0,0,0,${sAlpha})`;g.lineWidth=Math.max(2,4*RS*(1-Math.min(0.6,clear/40)));
    for(const m of gM)line3(gC,m,cam,W,H,g.strokeStyle,g.lineWidth);
    g.fillStyle=`rgba(0,0,0,${sAlpha*0.55})`;
    for(const m of M){const poly=disc(m,14).map(ground).map(p=>project(p,cam,W,H));if(poly.some(p=>!p))continue;g.beginPath();poly.forEach((p,k)=>k?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1]));g.closePath();g.fill()}
    const sh=project(gC,cam,W,H);if(sh){const r=Math.max(2,0.09*H*0.9/sh[2]);g.fillStyle=`rgba(0,0,0,${sAlpha*0.9})`;g.beginPath();g.ellipse(sh[0],sh[1],r*1.5,r*0.6,0,0,7);g.fill()}}
  // ---- Drone model: a carbon-black X-frame quadcopter with a faceted fuselage, ducted rotors, a gimbal camera and glowing navigation lights.
  // Everything is a convex solid made of faces; a face is drawn only when it looks at the camera, and solids are painted far to near.
  const camPos=[cam.x,cam.y,cam.z],dist2=p=>{const dx=p[0]-camPos[0],dy=p[1]-camPos[1],dz=p[2]-camPos[2];return dx*dx+dy*dy+dz*dz};
  const L=(c,v)=>add(c,v,1);   // local point: body centre + body-frame vector (already rotated by toWorld below)
  const DS=1.4,wp=(u,v,w)=>toWorld([u*DS,v*DS,w*DS]);   // body frame point -> world; the model is drawn 1.4x larger than the physical frame so it reads at chase-camera distance
  function face(pts,col,ctr){const sc=pts.map(p=>project(p,cam,W,H));if(sc.some(p=>!p))return;
   const a=pts[0],b2=pts[1],c2=pts[2];let nx=(b2[1]-a[1])*(c2[2]-a[2])-(b2[2]-a[2])*(c2[1]-a[1]),ny=(b2[2]-a[2])*(c2[0]-a[0])-(b2[0]-a[0])*(c2[2]-a[2]),nz=(b2[0]-a[0])*(c2[1]-a[1])-(b2[1]-a[1])*(c2[0]-a[0]);
   let mx=0,my=0,mz=0;for(const p of pts){mx+=p[0];my+=p[1];mz+=p[2]}mx/=pts.length;my/=pts.length;mz/=pts.length;
   if(nx*(mx-ctr[0])+ny*(my-ctr[1])+nz*(mz-ctr[2])<0){nx=-nx;ny=-ny;nz=-nz}
   if(nx*(camPos[0]-mx)+ny*(camPos[1]-my)+nz*(camPos[2]-mz)<=0)return;
   // light from above and slightly to one side: brighter faces that point up
   const nl=Math.hypot(nx,ny,nz)||1,lit=0.42+0.58*Math.max(0,(nx*0.35+ny*0.2+nz*0.9)/nl);
   g.fillStyle=`rgb(${(col[0]*lit)|0},${(col[1]*lit)|0},${(col[2]*lit)|0})`;g.beginPath();sc.forEach((p,k)=>k?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1]));g.closePath();g.fill()}
  // a box from two opposite corners in the body frame (axis aligned in the body), as a list of 6 quads
  function boxFaces(u0,u1,v0,v1,w0,w1){const P=[wp(u0,v0,w0),wp(u1,v0,w0),wp(u1,v1,w0),wp(u0,v1,w0),wp(u0,v0,w1),wp(u1,v0,w1),wp(u1,v1,w1),wp(u0,v1,w1)];
   return{ctr:wp((u0+u1)/2,(v0+v1)/2,(w0+w1)/2),f:[[P[0],P[1],P[2],P[3]],[P[4],P[5],P[6],P[7]],[P[0],P[1],P[5],P[4]],[P[1],P[2],P[6],P[5]],[P[2],P[3],P[7],P[6]],[P[3],P[0],P[4],P[7]]]}}
  // CYBERPUNK: a matte-black arrowhead hull with armour plates and tail fins, neon cyan edge lines, yellow hazard stripes on the arms, a red scanning eye, magenta tail lights,
  // glowing rotor rings (front cyan, rear magenta) and a cyan under-glow. All solids are convex; prism() extrudes a convex outline.
  const BLK=[18,20,26],GUN=[40,44,58],PLATE=[64,70,90],HZ=[255,214,0],CYN='0,240,255',MAG='255,43,214',solids=[];
  const add1=(box,col)=>solids.push({box,col,d:dist2(box.ctr)});
  const prism=(poly,w0,w1,col)=>{const n=poly.length,lo=poly.map(q=>wp(q[0],q[1],w0)),hi=poly.map(q=>wp(q[0],q[1],w1));let cu=0,cv=0;for(const q of poly){cu+=q[0];cv+=q[1]}
   const ctr=wp(cu/n,cv/n,(w0+w1)/2),f=[lo,hi];for(let k=0;k<n;k++){const j=(k+1)%n;f.push([lo[k],lo[j],hi[j],hi[k]])}solids.push({box:{ctr,f},col,d:dist2(ctr)})};
  const pulse=0.55+0.45*Math.sin(now*0.006),flick=0.7+0.3*Math.sin(now*0.031)*Math.sin(now*0.0113);
  // under-glow: a cyan pool of light below the hull, drawn first so the body covers it
  { const gc0=project(wp(0,0,-0.09),cam,W,H),gc1=project(wp(0.34,0,-0.09),cam,W,H);if(gc0&&gc1){const r=Math.hypot(gc1[0]-gc0[0],gc1[1]-gc0[1])*1.15,gr=g.createRadialGradient(gc0[0],gc0[1],0,gc0[0],gc0[1],r);
    gr.addColorStop(0,`rgba(${CYN},${0.5*flick*(0.7+0.3*S.e)})`);gr.addColorStop(1,`rgba(${CYN},0)`);g.fillStyle=gr;g.beginPath();g.arc(gc0[0],gc0[1],r,0,7);g.fill()}}
  // hull: arrowhead outline, canopy, battery cell under the belly
  prism([[0.32,0],[0.12,0.10],[-0.10,0.12],[-0.20,0.06],[-0.20,-0.06],[-0.10,-0.12],[0.12,-0.10]],-0.03,0.03,GUN);
  prism([[0.20,0],[0.08,0.055],[-0.08,0.06],[-0.14,0.03],[-0.14,-0.03],[-0.08,-0.06],[0.08,-0.055]],0.03,0.07,BLK);
  prism([[0.10,0.05],[-0.12,0.06],[-0.12,-0.06],[0.10,-0.05]],-0.07,-0.03,[26,28,36]);
  // armour plates on both flanks, and two tail fins
  for(const sd of[-1,1]){add1(boxFaces(-0.14,0.10,sd>0?0.105:-0.155,sd>0?0.155:-0.105,-0.035,0.03),PLATE);add1(boxFaces(-0.25,-0.13,sd>0?0.044:-0.058,sd>0?0.058:-0.044,0.03,0.13),GUN)}
  add1(boxFaces(0.15,0.24,-0.03,0.03,-0.09,-0.03),BLK);   // gimbal / sensor pod under the nose
  // arms: thick angular bars with an octagonal motor pod at the end
  const A=0.30,armEnds=[[A,A],[A,-A],[-A,-A],[-A,A]];
  for(let i=0;i<4;i++){const [ex,ey]=armEnds[i],l=Math.hypot(ex,ey),ux=ex/l,uy=ey/l,nx2=-uy*0.026,ny2=ux*0.026,s0=0.08;
   const P=[wp(ux*s0+nx2,uy*s0+ny2,-0.016),wp(ex+nx2,ey+ny2,-0.016),wp(ex-nx2,ey-ny2,-0.016),wp(ux*s0-nx2,uy*s0-ny2,-0.016),wp(ux*s0+nx2,uy*s0+ny2,0.02),wp(ex+nx2,ey+ny2,0.02),wp(ex-nx2,ey-ny2,0.02),wp(ux*s0-nx2,uy*s0-ny2,0.02)];
   const ctr=wp(ex/2,ey/2,0);solids.push({box:{ctr,f:[[P[0],P[1],P[2],P[3]],[P[4],P[5],P[6],P[7]],[P[0],P[1],P[5],P[4]],[P[1],P[2],P[6],P[5]],[P[2],P[3],P[7],P[6]],[P[3],P[0],P[4],P[7]]]},col:GUN,d:dist2(ctr)});
   const oct=[];for(let k=0;k<8;k++){const a=k/8*Math.PI*2+Math.PI/8;oct.push([ex+Math.cos(a)*0.052,ey+Math.sin(a)*0.052])}prism(oct,-0.04,0.045,PLATE)}
  solids.sort((a,b)=>b.d-a.d);for(const sd of solids)for(const f of sd.box.f)face(f,sd.col,sd.box.ctr);
  // neon: hull edge lines (cyan), canopy edges, a yellow chevron on the back, hazard stripes on the arms
  {const e=(a,b,w,col)=>line3(wp(...a),wp(...b),cam,W,H,col,w),gc=`rgba(${CYN},${0.6+0.35*pulse})`,hz=`rgba(255,214,0,0.9)`;
   const hull=[[0.32,0],[0.12,0.10],[-0.10,0.12],[-0.20,0.06],[-0.20,-0.06],[-0.10,-0.12],[0.12,-0.10]];
   for(let k=0;k<hull.length;k++){const q=hull[k],r=hull[(k+1)%hull.length];e([q[0],q[1],0.031],[r[0],r[1],0.031],1.6*RS,gc)}
   const can=[[0.20,0],[0.08,0.055],[-0.08,0.06],[-0.14,0.03]];for(let k=0;k<3;k++){e([can[k][0],can[k][1],0.071],[can[k+1][0],can[k+1][1],0.071],1.2*RS,`rgba(${MAG},0.85)`);e([can[k][0],-can[k][1],0.071],[can[k+1][0],-can[k+1][1],0.071],1.2*RS,`rgba(${MAG},0.85)`)}
   e([0.0,0.045,0.0715],[0.09,0,0.0715],1.8*RS,hz);e([0.0,-0.045,0.0715],[0.09,0,0.0715],1.8*RS,hz);e([-0.07,0.045,0.0715],[0.02,0,0.0715],1.8*RS,hz);e([-0.07,-0.045,0.0715],[0.02,0,0.0715],1.8*RS,hz);
   for(const [ex,ey] of armEnds){const l=Math.hypot(ex,ey);e([ex/l*0.12,ey/l*0.12,0.0205],[ex*0.85,ey*0.85,0.0205],2.2*RS,hz)}
   for(const sd of[-1,1]){const tip=project(wp(-0.25,sd*0.051,0.13),cam,W,H);if(tip){const r=Math.max(1.6,0.014*H*0.9/tip[2]*2);g.fillStyle=`rgba(${MAG},${0.6+0.4*pulse})`;g.beginPath();g.arc(tip[0],tip[1],r,0,7);g.fill()}}
   // the red eye: a glowing slit at the nose that flickers
   const eye=project(wp(0.285,0,0.0),cam,W,H),eye2=project(wp(0.30,0,0.0),cam,W,H);if(eye){const r=Math.max(2,0.02*H*0.9/eye[2]*2),gr=g.createRadialGradient(eye[0],eye[1],0,eye[0],eye[1],r*3);gr.addColorStop(0,`rgba(255,40,70,${0.95*flick})`);gr.addColorStop(1,'rgba(255,40,70,0)');g.fillStyle=gr;g.beginPath();g.arc(eye[0],eye[1],r*3,0,7);g.fill()}
   const lens=project(wp(0.215,0,-0.095),cam,W,H);if(lens){g.fillStyle=`rgba(${CYN},${0.7+0.3*pulse})`;g.beginPath();g.arc(lens[0],lens[1],Math.max(1.4,0.012*H*0.9/lens[2]*2),0,7);g.fill()}}
  // rotors: neon rings (front cyan, rear magenta), a wide soft halo behind a thin bright rim, two slim blades that blur into a disc at high throttle
  const PR2=0.17*1.4,disc2=(c,n,rr)=>{const pts=[];for(let k=0;k<n;k++){const a=k/n*Math.PI*2;pts.push(add(add(c,bx,Math.cos(a)*rr),by,Math.sin(a)*rr))}return pts};
  const spin=now*0.06*(0.25+S.e*1.7),order=[0,1,2,3].sort((a,b)=>dist2(wp(armEnds[b][0],armEnds[b][1],0.04))-dist2(wp(armEnds[a][0],armEnds[a][1],0.04)));
  for(const i of order){const m=wp(armEnds[i][0],armEnds[i][1],0.045),front=i<2,col=front?CYN:MAG;
   const ring=disc2(m,28,PR2).map(q=>project(q,cam,W,H));if(!ring.some(q=>!q)){g.fillStyle=`rgba(${col},${0.05+0.16*S.e})`;g.beginPath();ring.forEach((q,k)=>k?g.lineTo(q[0],q[1]):g.moveTo(q[0],q[1]));g.closePath();g.fill();
    g.strokeStyle=`rgba(${col},0.2)`;g.lineWidth=5*RS;g.stroke();g.strokeStyle=`rgba(${col},${0.7+0.3*pulse})`;g.lineWidth=1.5*RS;g.stroke()}
   for(let b=0;b<2;b++){const a=spin+i*1.1+b*Math.PI/2,t1=add(add(m,bx,Math.cos(a)*PR2*0.96),by,Math.sin(a)*PR2*0.96),t2=add(add(m,bx,-Math.cos(a)*PR2*0.96),by,-Math.sin(a)*PR2*0.96);line3(t2,t1,cam,W,H,`rgba(${col},${0.9-0.55*S.e})`,(1.3+0.6*(1-S.e))*RS)}
   const hub=project(m,cam,W,H);if(hub){g.fillStyle=front?'#bff9ff':'#ffc2f3';g.beginPath();g.arc(hub[0],hub[1],Math.max(1.6,0.011*H*0.9/hub[2]*3),0,7);g.fill()}}
  if(typeof evtFireworks==='function'){evtFireworks(now,W,H);evtBangScan(now)}
  if(PX&&!waiting){const items=[];for(let i=0;i<3;i++){const t=PX.T[i];if(t&&t[0]!==3){const c=project([t[2],t[3],t[4]],cam,W,H);if(c)items.push([c[2],()=>pxDrawTarget(t,i,now,W,H)])}}items.sort((a,b)=>b[0]-a[0]);for(const it of items)it[1]();pxDrawPuffs(now,W,H);pxDrawRounds(W,H);pxDrawHud(now,W,H,d,ang);pxReportCam()}
  if(S.c){const q=project(C,cam,W,H);if(q){g.fillStyle='rgba(255,80,80,0.8)';g.beginPath();g.arc(q[0],q[1],Math.max(6,0.16*H*0.9/q[2]),0,7);g.fill()}}   // crash flash
  $('hud').textContent=`độ cao ${(S.p[2]-terrainH(S.p[0],S.p[1])).toFixed(1)} m (so với đất) · tốc độ ${Math.hypot(S.v[0],S.v[1],S.v[2]).toFixed(1)} m/s · ga ${(S.t*100).toFixed(0)}%\nroll ${S.b[0].toFixed(0)}° pitch ${S.b[1].toFixed(0)}° yaw ${S.b[2].toFixed(0)}°\nIMU ${S.r} Hz · WS ${hz.toFixed(0)} Hz ${S.cal?'':'· giữ yên để hiệu chỉnh'}\nĐồ họa: ${GLV?'WebGL · '+GLWHY:'canvas 2D (dự phòng) · '+GLWHY}`;
  // The board is the authority on which map is active, but only when it CHANGES by itself (another phone switched it). While this page waits for its own request
  // to be applied (mapWant), the packets still carry the old map and must be ignored; otherwise they flip the page straight back.
  if(S.cy!==undefined){if(mapWant!==null){if(S.cy===mapWant){mapWant=null;cityShown=S.cy}}
   else if(S.cy!==cityShown){cityShown=S.cy;if(S.cy<0&&WD.real){setWorld(WD0);$('mw').textContent=MAPTXT()}else if(S.cy>=0&&!WD.real&&!cityLoading){cityLoading=true;loadCity(MAPS[S.cy]||'lai_chau').then(ok=>{cityLoading=false;mapSlug=MAPS[S.cy]||'lai_chau';$('mw').textContent=MAPTXT()})}}}
  sndUpdate(S);
  $('fill').style.height=(S.t*100)+'%';$('fill').style.background=S.t>(S.hv||0.5)?'#e93':'#4c8';$('hov').style.bottom=((S.hv||0.5)*100)+'%';$('hovt').style.bottom='calc(10px + '+((S.hv||0.5)*46)+'vh)';$('msg').style.display=S.c?'block':'none'}
 requestAnimationFrame(frame)}
if(glInit()){glBuildWorld();if(RETRO)setRetro(true)}
requestAnimationFrame(frame);
</script></body></html>)GAMEPAGE";
