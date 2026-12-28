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
