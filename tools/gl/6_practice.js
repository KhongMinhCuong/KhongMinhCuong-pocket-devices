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
