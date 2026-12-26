// ---- Day / night: 30 real minutes = one game day. The clock is the page's own (it restarts at 08:00 when the page opens). Everything the renderer needs for the
// time of day lives in DAYC: sky gradient (top / middle / horizon), the sun colour x intensity that multiplies every lit surface, and `night` (0 day .. 1 night) for stars and windows.
const DAY_MS=30*60*1000,T0=8/24;let DAY_OFF=0;   // DAY_OFF: hours added by the +3h button
let DAY_MODE=localStorage.getItem('daymode')||'auto';   // 'auto' = the 30 min clock, 'day' = fixed noon, 'night' = fixed midnight
const DAYC={top:[.1,.23,.36],mid:[.43,.63,.78],low:[.56,.72,.84],light:[1,1,1],night:0,hour:8};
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
function dayUpdate(now){const h=DAY_MODE==='day'?12:DAY_MODE==='night'?0:((((now%DAY_MS)/DAY_MS)+T0)*24+DAY_OFF)%24;DAYC.hour=h;
 let i=0;while(i<DAYK.length-2&&h>=DAYK[i+1][0])i++;const A=DAYK[i],B=DAYK[i+1],t=(h-A[0])/(B[0]-A[0]),k=t*t*(3-2*t);
 for(let n=0;n<3;n++){DAYC.top[n]=A[1][n]+(B[1][n]-A[1][n])*k;DAYC.mid[n]=A[2][n]+(B[2][n]-A[2][n])*k;DAYC.low[n]=A[3][n]+(B[3][n]-A[3][n])*k;DAYC.light[n]=A[4][n]+(B[4][n]-A[4][n])*k}
 const sun=Math.max(0,Math.min(1,(DAYC.light[0]+DAYC.light[1]+DAYC.light[2])/3));DAYC.night=Math.max(0,Math.min(1,(0.74-sun)/0.2))}
const DAY_LABEL={auto:'Giờ: tự động',day:'Giờ: ban ngày',night:'Giờ: ban đêm'};
function dayCycle(){DAY_MODE=DAY_MODE==='auto'?'day':DAY_MODE==='day'?'night':'auto';localStorage.setItem('daymode',DAY_MODE)}
const dayText=()=>{const h=Math.floor(DAYC.hour),m=Math.floor((DAYC.hour-h)*60);return(h<10?'0':'')+h+':'+(m<10?'0':'')+m};
