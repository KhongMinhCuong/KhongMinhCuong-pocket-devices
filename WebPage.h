#pragma once
const char WEB_PAGE[] PROGMEM = R"REEFPAGE(<!doctype html>
<html lang="vi">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#c0c0c0">
<title>Bể cá bỏ túi</title>
<style>
:root{color-scheme:light;--face:#c0c0c0;--light:#fff;--shadow:#808080;--dark:#404040;--blue:#000080;--text:#111}
*{box-sizing:border-box}body{margin:0;background:#7f8585;color:var(--text);font:12px/1.5 Tahoma,"MS Sans Serif",Arial,"PingFang SC",sans-serif}main{max-width:460px;margin:20px auto;padding:3px;background:var(--face);border:2px solid;border-color:#fff #404040 #404040 #fff;box-shadow:1px 1px 0 #000}header{height:29px;display:flex;align-items:center;justify-content:space-between;padding:3px 5px;background:var(--blue);color:white}.title{display:flex;gap:6px;align-items:center}.title svg{width:20px;height:18px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:square}.title h1{font:bold 13px/1 Tahoma,Arial,"PingFang SC",sans-serif;margin:0}.status{font:10px/1.3 Tahoma,Arial,sans-serif;white-space:nowrap;color:#fff}.status:before{content:"■";font-size:7px;margin-right:4px;color:#b8ffb8}.status.off:before{color:#c0c0c0}p{margin:0}.client{padding:9px}.menuline{display:flex;justify-content:space-between;font-size:11px;padding:3px 1px 8px;border-bottom:1px solid #808080;box-shadow:0 1px 0 #fff;margin-bottom:9px}.menuline span:last-child{color:#444}.aquarium{padding:2px;background:#000;border:2px solid;border-color:#404040 #fff #fff #404040}.frame{display:none}canvas{display:block;width:100%;height:auto;aspect-ratio:1;background:#000;image-rendering:pixelated}.tank-top{display:flex;justify-content:space-between;font:11px/1.4 Tahoma,Arial,sans-serif;padding:1px 0 6px}#tankLabel{color:#333}.tank-note{font-size:11px;text-align:center;padding:6px 0 10px}.ownership{display:grid;grid-template-columns:1fr 26px 1fr;align-items:center;margin-bottom:11px}.ownership>div{display:flex;align-items:center;justify-content:center;gap:12px;padding:6px;background:#dfdfdf;border:1px solid;border-color:#808080 #fff #fff #808080}.ownership .label{font-size:11px}.number{font:bold 15px/1 "Courier New",monospace;font-variant-numeric:tabular-nums}.bridge{width:23px;height:12px;fill:none;stroke:#333;stroke-width:1;justify-self:center}.edge{display:flex;gap:8px;align-items:center;justify-content:space-between}.edge-copy{font-size:11px;line-height:1.5;max-width:70%;color:#222}button{font:12px Tahoma,"MS Sans Serif",Arial,"PingFang SC",sans-serif;cursor:pointer;touch-action:manipulation;color:#000}button:focus-visible,summary:focus-visible{outline:1px dotted #000;outline-offset:-4px}button:disabled{color:#808080;text-shadow:1px 1px white;cursor:default}.quiet,.link{padding:5px 10px;background:var(--face);border:2px solid;border-color:#fff #404040 #404040 #fff;min-height:29px;white-space:nowrap;box-shadow:1px 1px 0 #000}.quiet:active,.link:active{border-color:#404040 #fff #fff #404040;box-shadow:none;transform:translate(1px,1px)}.feedback{min-height:24px;margin:10px 0 8px;padding:3px 6px;background:#dfdfdf;border:1px solid;border-color:#808080 #fff #fff #808080;font-size:11px;color:#333}.feedback:empty:before{content:"Sẵn sàng"}details{border:1px solid #808080;padding:0;margin-top:8px;box-shadow:inset 1px 1px 0 #fff}summary{cursor:pointer;list-style:none;font-size:11px;padding:6px 8px;display:flex;align-items:center;justify-content:space-between}summary::-webkit-details-marker{display:none}summary:after{content:"+";width:15px;height:15px;font:14px/13px "Courier New",monospace;text-align:center;border:1px solid;border-color:#fff #404040 #404040 #fff}details[open]>summary:after{content:"−"}.detail-body{padding:3px 8px 9px;font-size:11px;line-height:1.8}.detail-actions{display:flex;gap:8px;margin:10px 0}.fish-list{padding:0 8px}.fish-card{display:grid;grid-template-columns:82px 1fr auto;gap:6px;align-items:center;border-top:1px solid #a0a0a0;padding:7px 0}.ascii{font:13px "Courier New",monospace!important;white-space:pre;color:#222!important}.fish-name{font-size:11px}.fish-location{font-size:10px;color:#444}.instructions{font-size:11px;line-height:1.8}.instructions .link{margin-top:7px}footer{margin-top:10px;padding:3px 7px;font-size:10px;color:#333;border:1px solid;border-color:#808080 #fff #fff #808080;display:flex;justify-content:space-between}@media(max-width:480px){body{background:var(--face)}main{margin:0;min-height:100dvh;max-width:none;box-shadow:none}.client{padding:8px}header{height:31px}.menuline{padding-bottom:7px}}@media(prefers-reduced-motion:reduce){*{scroll-behavior:auto}}
</style>
<main>
<header><div class="title"><svg viewBox="0 0 44 30" aria-hidden="true"><path d="M5 15c6-9 17-9 25-1l8-5-1 13-8-6C20 24 11 22 5 15Z"/><path d="M6 16c6-7 16-8 22-2M16 9l4-5 5 5M18 21l4 4"/><circle cx="11" cy="13" r=".8"/></svg><h1>Bể cá bỏ túi</h1></div><span class="status off" id="connection">Đang kết nối</span></header>
<div class="client"><div class="menuline"><span>Thủy cung mini</span><span>Kết nối nội bộ</span></div>
<section aria-label="Hoạt cảnh bể cá"><div class="tank-top"><span id="tankLabel">Phía điện thoại</span><span id="tankCount">—</span></div><div class="aquarium"><svg class="frame" viewBox="0 0 400 400" preserveAspectRatio="none" aria-hidden="true"><path d="M3 5Q190 1 397 4L396 397Q207 400 4 396Z"/><path d="M1 9L5 399 399 395 397 1 7 3"/></svg><canvas id="ocean" role="img" tabindex="0" aria-label="Bể cá, chạm con vật để quay đầu, chạm chỗ trống để cho ăn"></canvas></div><p class="tank-note" id="tankNote">Chạm con vật: quay đầu · Chạm chỗ trống: cho ăn</p></section>
<section class="ownership" aria-label="Vị trí các con vật"><div><span class="label">Để bàn</span><span class="number" id="deskCount">—</span></div><svg class="bridge" viewBox="0 0 40 14" aria-hidden="true"><path d="m5 4-3 3 3 3M2 7q17-2 35 0m-3-3 3 3-3 3"/></svg><div><span class="label">Điện thoại</span><span class="number" id="phoneCount">—</span></div></section>
<section class="edge"><p class="edge-copy" id="proximityLabel">Đang xác định khoảng cách…</p><button class="quiet" id="autoToggle">Tự động qua màn hình</button></section>
<section class="edge"><p class="edge-copy">Chế độ qua lại giữa hai bể</p><select id="modeSel"><option value="free">Bơi tự do</option><option value="none">Không sang bể kia</option><option value="manual">Chỉ chuyển thủ công</option></select></section>
<p class="feedback" id="feedback" role="status" aria-live="polite">Đang kết nối bể cá…</p>
<details><summary>Các con vật</summary><div class="fish-list" id="fishList"></div></details>
<details><summary>Loài khác: thêm, bớt, chuyển</summary><div class="fish-list" id="speciesList"></div></details>
<details><summary>Khoảng cách và kết nối</summary><div class="detail-body"><p>Đặt điện thoại bên phải màn hình để bàn. Khi đủ gần, cạnh nối giữa hai màn hình sẽ mở. Chỉ con nào bơi tới mép mới đi qua.</p><p>Khoảng cách được ước lượng qua sóng Wi-Fi, không phải cảm biến chạm chính xác. Bạn có thể ghi nhớ vị trí muốn mở cạnh nối.</p><div class="detail-actions"><button class="link" id="calibrateNear">Ghi nhớ khoảng cách này</button><button class="link" id="resetNear">Trở lại tự động</button></div><div class="instructions">Cần kết nối Wi-Fi PocketReef để dùng. Khi mất kết nối, các con vật trên trang này vẫn ở lại điện thoại; nếu đóng hoặc tải lại trang thì phải kết nối lại.<br><button class="link" id="retry">Kết nối lại</button></div></div></details>
<details><summary>Đồng hồ và Wi-Fi nhà</summary><div class="detail-body"><p>Nhấn nút PLUS một lần trên board để hiện giờ trong 3 giây. Cần nối Wi-Fi nhà (chỉ 2,4 GHz) để lấy giờ.</p><p>Thành phố: <select id="citySel"></select></p><p>Tên Wi-Fi: <input id="staSsid" maxlength="32" autocomplete="off"></p><p>Mật khẩu: <input id="staPass" type="password" maxlength="63" autocomplete="off"></p><div class="detail-actions"><button class="link" id="staSave">Lưu Wi-Fi</button></div><p id="clockStatus"></p><p>Khi board nối Wi-Fi nhà, hotspot PocketReef có thể đổi kênh và điện thoại sẽ rớt kết nối vài giây. Mật khẩu Wi-Fi được lưu trong bộ nhớ board.</p></div></details>
<footer><span>Chạm con vật hoặc mặt nước</span><span>240 × 240</span></footer>
</div>
</main>
<script>
// Classic Adafruit_GFX 5x7 glyph subset, identical to the device font.
const REEF_GLYPHS={" ":[0,0,0,0,0],".":[0,0,96,96,0],"-":[8,8,8,8,8],"_":[64,64,64,64,64],"(":[0,28,34,65,0],")":[0,65,34,28,0],"~":[2,1,2,4,2],"Y":[3,4,120,4,3],"o":[56,68,68,68,56],"<":[0,8,20,34,65],">":[0,65,34,20,8],"S":[70,73,73,73,49],"x":[68,40,16,40,68],"+":[8,8,62,8,8],"*":[42,28,127,28,42],"^":[4,2,1,2,4],"{":[0,8,54,65,0],"}":[0,65,54,8,0],"|":[0,0,127,0,0],"O":[62,65,65,65,62],"'":[0,5,3,0,0]};

class SnapshotOrder {
 constructor(){this.boot=null;this.last=-1;this.retired=new Set();}
 accept(snapshot){const boot=snapshot.boot??'legacy',seq=snapshot.seq??snapshot.serverMs??0;
  if(this.retired.has(boot))return {accepted:false,reset:false};
  const reset=this.boot!==boot;if(reset){if(this.boot!==null)this.retired.add(this.boot);this.boot=boot;this.last=-1;}
  if(seq<this.last)return {accepted:false,reset:false};this.last=seq;return {accepted:true,reset};
 }
}
// The two canvases clip complementary parts of this single body coordinate.
class SeamView {
  constructor(){this.state=null;this.offset=0;this.initialized=false;this.freezeProgress=null;}
  apply(value,serverMs,localNow){
    if(Number.isFinite(serverMs)){const offset=serverMs/1000-localNow;this.offset=this.initialized?this.offset*.8+offset*.2:offset;this.initialized=true;}
    this.state=value?.fish?value:null;this.freezeProgress=null;
  }
  active(){return this.state&&['offer','running','rollback'].includes(this.state.phase);}
  origin(){return -(this.state?.lead||0)/(this.state?.width||1);}
  progress(localNow){const s=this.state;if(!s)return 0;if(this.freezeProgress!==null)return this.freezeProgress;if(s.phase==='done')return 1;
    const elapsed=(localNow+this.offset)*1000-s.started,origin=this.origin();
    if(s.phase==='running')return Math.max(origin,Math.min(1,origin+elapsed/s.duration*(1-origin)));
    if(s.phase==='offer'&&s.lead>0)return Math.max(origin,Math.min(-8/s.width,origin+elapsed/s.duration*(1-origin)));
    if(s.phase==='rollback'){const t=Math.max(0,Math.min(1,elapsed/(s.rollbackDuration||500))),e=t*t*(3-2*t);return s.rollbackFrom+(origin-s.rollbackFrom)*e;}
    return origin;
  }
  pose(localNow,phone=true){const s=this.state,u=this.progress(localNow),w=s.width;
    const left=s.toPhone?(phone?-w+u*w:240-w+u*w):(phone?-u*w:240-u*w);
    return {x:left+(s.fish==='crab'?1:!phone&&s.fish==='octopus'?18:0),y:s.height,dir:s.phase==='rollback'?(s.toPhone?-1:1):s.toPhone?1:-1,vx:0,vy:0,seamControlled:true,entering:false,crossed:false};
  }
}
SeamView.SnapshotOrder=SnapshotOrder;
if(typeof module!=='undefined')module.exports=SeamView;

class NearApproach {
  constructor(){this.threshold=null;this.disarm();this.filtered=null;}
  disarm(){this.near=false;this.far=null;this.nearSince=null;this.leaveSince=null;this.samples=[];this.lastValid=0;this.reason='learning';this.closeLevel=-55;}
  update(raw,now){
    if(!Number.isFinite(raw)||raw>10||raw< -110){this.reason='no-signal';return this.near;}
    this.lastValid=now;this.samples.push(raw);if(this.samples.length>5)this.samples.shift();
    const sorted=this.samples.slice().sort((a,b)=>a-b),median=sorted[Math.floor(sorted.length/2)];
    this.filtered=this.filtered===null?median:this.filtered*.65+median*.35;
    this.far=this.far===null?this.filtered:Math.min(this.far,this.filtered);
    // Saturated close-range RSSI (including zero) must not set an unrealistically
    // strict exit threshold. Hand/orientation changes can vary many dB nearby.
    const enter=this.threshold===null?Math.min(-45,this.far+8):Math.min(-45,this.threshold);
    const leave=this.closeLevel;
    if(this.near){
      if(this.filtered<leave){if(this.leaveSince===null)this.leaveSince=now;if(now-this.leaveSince>=1000){this.near=false;this.nearSince=null;this.leaveSince=null;this.reason='far';}}
      else{this.leaveSince=null;this.reason='near';}
    }else if(this.filtered>=enter){
      if(this.nearSince===null)this.nearSince=now;
      if(now-this.nearSince>=1400){this.near=true;this.closeLevel=Math.min(-55,Math.min(-45,this.filtered)-8);this.leaveSince=null;this.reason='near';}
    }else{this.nearSince=null;this.reason='far';}
    return this.near;
  }
  fresh(now){return this.lastValid>0&&now-this.lastValid<ReefLink.FRESH_MS;}
}
// A missed heartbeat is not evidence that the phone moved away. Bound the
// grace period to the device lease; valid weak RSSI still closes independently.
class ReefLink {
  static FRESH_MS=6000;
  static REQUEST_MS=1800;
  constructor(){this.lastGood=null;this.failures=0;}
  received(now){this.lastGood=now;this.failures=0;}
  failed(){this.failures++;}
  live(now){return this.lastGood!==null&&now-this.lastGood<ReefLink.FRESH_MS;}
  status(now){return !this.live(now)?'offline':this.failures||now-this.lastGood>1200?'retrying':'connected';}
}
if(typeof module!=='undefined')module.exports=NearApproach;
if(typeof module!=='undefined')module.exports.ReefLink=ReefLink;

// Same 240x240 motion model as updateSwimmers/updateBottom on the ST7789.
class MobileWander {
  constructor(random=Math.random){this.random=random;this.positions={};this.food=[];this.feeding=null;this.eaten={};this.consumed=[];this.effects=[];this.foodId=0;this.seamEnabled=false;this.renderOffset=0;}
  pick(a,b){return a+Math.floor(this.random()*(b-a))}
  hit(list,x,y,h){return [...list].reverse().find(f=>{const p=this.positions[f.id];if(!p||p.crossed||p.seamControlled||p.seamWaiting)return false;const b=this.bounds(f,p,h);return x>=b.left-4&&x<=b.right+4&&y>=b.top-4&&y<=b.bottom+4;});}
  turn(id,t){const p=this.positions[id];if(!p||p.crossed||p.seamControlled||p.seamWaiting)return false;p.dir=-p.dir;p.edgeExit=false;p.entering=false;p.next=t+6;p.turnUntil=t+1.5;return true;}
  mouth(f,p,t,h){
    t+=this.renderOffset||0;
    if(f.id==='large'||f.id==='small'){const size=f.id==='large'?2:1,phase=f.id==='large'?.1:4.8;return{x:p.x+(p.dir>0?this.span(f)-2*size:0),y:p.y*h+Math.sin(t*.7+phase)*5+Math.sin(t*1.4+phase*1.3)*1.5+Math.sin(t*4+phase)*.4+3*size};}
    return{x:p.x+(f.id==='crab'?17:18),y:p.y*h+(f.id==='crab'?4:5)};
  }
  pickup(f,p,t,h){const mouth=this.mouth(f,p,t,h);if(f.id==='crab'||f.id==='octopus')return{x:p.x+(p.dir>0?34:2),y:mouth.y};return mouth;}
  feed(x,y,list,t,w,h){
    x=Math.max(14,Math.min(w-14,x));y=Math.max(16,Math.min(h-35,y));
    this.feeding={x,y,until:t+45};this.eaten={};
    for(let i=0;i<12;i++)this.food.push({id:++this.foodId,x:x+(this.random()-.5)*18,y:y+(this.random()-.5)*16,vx:(this.random()-.5)*22,sink:4+this.random()*7,phase:this.random()*6.28,age:0});
    this.food=this.food.slice(-48);
    for(const f of list){const p=this.positions[f.id];if(p&&!p.crossed){p.target=null;p.next=0;}}
  }
  particles(list,dt,t,w,h){
    const alive=[];
    for(const q of this.food){q.age+=dt;
      if(q.swallow){const f=list.find(f=>f.id===q.swallow),p=f&&this.positions[f.id];
        if(!p||p.crossed){q.swallow=null;q.claim=null;}
        else{const mouth=this.mouth(f,p,t,h),blend=1-Math.exp(-dt*22);q.x+=(mouth.x-q.x)*blend;q.y+=(mouth.y-q.y)*blend;
          if(t>=q.goneAt){this.eaten[f.id]=(this.eaten[f.id]||0)+1;this.consumed.push({id:q.id,by:f.id,t});p.biteUntil=t+.17;p.chewing=false;p.cooldown=t+.65+this.random()*.4;p.target=null;this.effects.push({x:mouth.x,y:mouth.y,t,dir:p.dir});continue;}}
      }
      if(!q.swallow){q.vx*=Math.exp(-dt*.75);q.x+= (q.vx+Math.sin(t*.65+q.phase)*2.5)*dt;q.y=Math.min(h-15,q.y+q.sink*dt);q.x=Math.max(8,Math.min(w-8,q.x));}
      if(q.age<45)alive.push(q);
    }
    this.food=alive;this.effects=this.effects.filter(e=>t-e.t<.45);
    if(!this.food.length)this.feeding=null;
  }
  targets(list,t,w,h){
    for(const q of this.food)q.claim=q.swallow||null;
    const eligible=list.filter(f=>{const p=this.positions[f.id];return p&&!p.crossed&&!p.seamControlled&&!p.seamWaiting&&!p.entering&&!p.edgeExit&&t>=(p.detourUntil||0);});
    const unfed=list.filter(f=>!this.eaten[f.id]&&!this.positions[f.id]?.crossed).length;this.waitingFor=unfed;
    for(const f of eligible.sort((a,b)=>(this.eaten[a.id]||0)-(this.eaten[b.id]||0))){const p=this.positions[f.id];
      if(t<(p.cooldown||0))continue;
      if(this.eaten[f.id]&&this.food.filter(q=>!q.swallow&&!q.claim).length<=unfed)continue;
      let q=this.food.find(q=>q.id===p.target&&!q.swallow&&!q.claim);
      if(q&&t-(p.targetAt||0)>6)q=null;
      if(!q){const free=this.food.filter(q=>!q.swallow&&!q.claim);if(this.eaten[f.id]&&free.length<=unfed)continue;const mouth=this.mouth(f,p,t,h);free.sort((a,b)=>Math.hypot(a.x-mouth.x,a.y-mouth.y)-Math.hypot(b.x-mouth.x,b.y-mouth.y));q=free[0];if(q){p.target=q.id;p.targetAt=t;p.targetDir=q.x<this.span(f)+12?-1:q.x>w-this.span(f)-12?1:q.x>p.x+this.span(f)/2?1:-1;}}
      if(q){q.claim=f.id;p.feedGoal=q;}else p.target=null;
    }
  }
  span(f){return f.id==='large'?84:f.id==='small'?42:f.id==='octopus'?36:38}
  enter(f,w,h){this.positions[f.id]={x:-this.span(f)-6,y:f.id==='crab'?220/240:Math.max(.1,Math.min(.8,f.entryY||.5)),dir:1,entering:true,vx:f.id==='crab'?20:17,vy:0,next:0,crossed:false};}
  cancel(id){const p=this.positions[id];if(!p)return;p.crossed=false;p.seamWaiting=false;p.seamPreparing=false;p.seamControlled=false;p.edgeExit=false;p.entering=true;p.dir=1;p.next=0;}
  bounds(f,p,h,x=p.x,y=p.y){return {left:x+(f.id==='crab'?-1:0),right:x+this.span(f)-(f.id==='crab'?1:0),top:f.id==='crab'?y*h:y*h+(f.id==='octopus'?-17:-10),bottom:f.id==='crab'?y*h+15:y*h+(f.id==='large'?27:f.id==='small'?19:17)};}
  room(f,p,x,y,list,w,h){const a=this.bounds(f,p,h,x,y);if(a.right<0||a.left>=w)return true;const reserve=this.seamReservation;if(reserve&&reserve.id!==f.id&&a.left<reserve.right+6&&a.right+6>reserve.left&&a.top<reserve.bottom+6&&a.bottom+6>reserve.top)return false;for(const other of list){if(other.id===f.id)continue;const q=this.positions[other.id];if(!q||q.crossed)continue;const b=this.bounds(other,q,h);if(b.right<0||b.left>=w)continue;if(a.left<b.right+6&&a.right+6>b.left&&a.top<b.bottom+6&&a.bottom+6>b.top)return false;}return true;}
  step(list,dt,t,w,h,open,pendingId=null){
    const current=new Set(list.map(f=>f.id));for(const id of Object.keys(this.positions))if(!current.has(id))delete this.positions[id];
    for(const f of list)if(!this.positions[f.id])this.enter(f,w,h);
    const desired={};
    this.particles(list,dt,t,w,h);
    const feeding=!!this.feeding&&this.food.length>0;
    for(const p of Object.values(this.positions)){p.feedGoal=null;p.feedDx=null;p.chewing=false;}
    // Departure wins over feeding, including on the frame an animal touches the edge.
    for(const f of list){const p=this.positions[f.id];if(!open)p.edgeExit=false;else if(!p.entering&&p.dir<0&&this.bounds(f,p,h,p.x-p.vx*dt).left<=0)p.edgeExit=true;}
    if(feeding)this.targets(list,t,w,h);
    for(const f of list){const p=this.positions[f.id];if(p.seamControlled||p.seamWaiting)continue;
      if(p.crossed){if(!open&&pendingId!==f.id)this.cancel(f.id);continue;}
      // Once a resident reaches the shared edge heading out, finish that exit.
      // Feeding and a scheduled random turn cannot pull a half-departed body back.
      if(!open)p.edgeExit=false;
      else if(!p.entering&&p.dir<0&&this.bounds(f,p,h,p.x-p.vx*dt).left<=0)p.edgeExit=true;
      const crab=f.id==='crab',oct=f.id==='octopus',speed=crab?20:f.id==='large'?17:f.id==='small'?15:13;
      if(!p.next||t>=p.next){
        // Pick a cruising heading only once per long leg. Never chase an X target
        // or reverse because avoidance temporarily blocked horizontal movement.
        if(!p.edgeExit&&!feeding&&!p.entering&&(p.next&&p.x>8&&p.x+this.span(f)<w-8)&&this.pick(0,3)===0)p.dir=-p.dir;
        p.vx=crab?this.pick(18,29):speed*(.85+this.pick(0,31)/100);
        let y=this.pick(oct?28:24,oct?203:183);if(f.id==='large')y=y*.4+145*.6;if(f.id==='small')y=y*.4+70*.6;
        p.ty=y/h;p.next=t+(crab?this.pick(3500,8000):this.pick(4500,10000))/1000;
      }
      desired[f.id]=crab?Math.max(-20,Math.min(20,(220-p.y*h)*.8)):Math.max(-8,Math.min(8,(p.ty-p.y)*h*.35));
      p.dining=false;
      const q=p.feedGoal;
      if(q&&!p.entering&&!p.edgeExit){
        if(t>=(p.turnUntil||0))p.dir=p.targetDir;
        const mouth=this.pickup(f,p,t,h),dx=q.x+Math.sin(q.phase)*.5-mouth.x,dy=q.y-mouth.y;
        p.feedDx=Math.max(-35,Math.min(35,dx*1.55));desired[f.id]=Math.max(-25,Math.min(25,dy*1.4));p.next=t+2;
        if(Math.hypot(dx,dy)<8&&t>=(p.cooldown||0)&&!q.swallow){q.swallow=f.id;q.goneAt=t+.14;p.chewing=true;p.biteUntil=t+.14;p.cooldown=t+.5;p.feedDx*=.25;}
      }
      if(feeding&&!p.feedGoal&&!p.edgeExit&&this.eaten[f.id]&&this.waitingFor&&this.food.length<=this.waitingFor+1){const fx=this.food.reduce((sum,q)=>sum+q.x,0)/this.food.length;p.feedDx=(p.x+this.span(f)/2>fx?1:-1)*22;desired[f.id]=crab?Math.max(-15,Math.min(15,(220-p.y*h)*.8)):-18;}
      if(feeding&&!p.edgeExit&&t<(p.detourUntil||0)){p.feedDx=p.detourDir*16;desired[f.id]=-22;p.dir=p.detourDir;}

    }
    for(let i=0;i<list.length;i++)for(let j=i+1;j<list.length;j++){
      const f=list[i],g=list[j],p=this.positions[f.id],q=this.positions[g.id];if(p.seamControlled||q.seamControlled||p.seamWaiting||q.seamWaiting)continue;
      if((!feeding&&(f.id==='crab'||g.id==='crab'))||p.crossed||q.crossed)continue;
      const a=this.bounds(f,p,h),b=this.bounds(g,q,h),delta=q.y*h+(g.id==='octopus'?0:8.5)-p.y*h-(f.id==='octopus'?0:8.5);
      const separation=feeding?(a.bottom-a.top+b.bottom-b.top)/2+8:57;
      if(a.left<b.right+52&&a.right+52>b.left&&Math.abs(delta)<separation){const push=(separation-Math.abs(delta))*.6,sign=delta>=0?1:-1;desired[f.id]-=sign*push;desired[g.id]+=sign*push;}
    }
    const events=[];
    // The hardware updates its bottom creature first.
    for(const f of [...list].sort((a,b)=>(b.id==='crab')-(a.id==='crab'))){const p=this.positions[f.id];if(p.seamControlled)continue;if(p.seamWaiting){if(open)events.push(f.id);else this.cancel(f.id);continue;}if(p.crossed){if(open)events.push(f.id);continue;}
      const crab=f.id==='crab';p.vy+=((Math.max(feeding?-25:-20,Math.min(feeding?25:20,desired[f.id]||0)))-p.vy)*(1-Math.exp(-dt*2));
      const normalMax=crab?220:f.id==='octopus'?202:182,limit=feeding?(crab?220:f.id==='large'?208:216):Math.max(normalMax,p.y*h);
      const y=Math.max(f.id==='octopus'?28:24,Math.min(limit,p.y*h+p.vy*dt))/h;
      let blocked=false;if(this.room(f,p,p.x,y,list,w,h))p.y=y;else{blocked=Math.abs(y-p.y)>.0001;p.vy=0;}
      if(p.edgeExit){p.dir=-1;p.dining=false;}
      const velocity=p.feedDx!==null&&!p.edgeExit?p.feedDx:p.dir*p.vx;
      let x=p.x+velocity*dt;
      if(this.seamEnabled&&!feeding&&!p.entering&&open&&p.dir<0&&this.bounds(f,p,h,x).left<=48){p.seamPreparing=true;events.push(f.id);}
      if(this.seamEnabled&&!p.entering&&open&&p.dir<0&&this.bounds(f,p,h,x).left<=1){p.x=f.id==='crab'?1:0;p.seamWaiting=true;p.edgeExit=true;events.push(f.id);continue;}
      if(!p.entering&&open&&p.dir<0&&this.bounds(f,p,h,x).right<=0){p.x=x;p.crossed=true;events.push(f.id);continue;}
      // Just as on hardware, fully leave and re-enter from the opposite edge.
      // A closed portal changes no ownership and never creates a wall turn.
      if(p.dir>0&&x>w+6)x=crab?-44:-this.span(f)-5;
      if(p.dir<0&&x<-(crab?44:this.span(f)+5))x=w+6;
      if(this.room(f,p,x,p.y,list,w,h))p.x=x;else if(Math.abs(x-p.x)>.01)blocked=true;
      if(feeding&&p.feedGoal&&!p.edgeExit){p.blockFor=blocked?(p.blockFor||0)+dt:Math.max(0,(p.blockFor||0)-dt*.5);if(p.blockFor>.7&&t>=(p.detourUntil||0)){p.detourUntil=t+1.6;p.detourDir=p.x+this.span(f)/2>this.feeding.x?1:-1;p.target=null;p.blockFor=0;}}
      if(p.entering&&p.x>=12){p.entering=false;}
    }
    return events;
  }
}
if(typeof module!=='undefined')module.exports=MobileWander;

(()=>{
const $=id=>document.getElementById(id),store={get(k){try{return localStorage.getItem(k)}catch{return null}},set(k,v){try{localStorage.setItem(k,v)}catch{}},remove(k){try{localStorage.removeItem(k)}catch{}}};
let client=store.get('reef-client');if(!client){client='p-'+Math.random().toString(36).slice(2)+Date.now().toString(36);store.set('reef-client',client)}
let state=null;try{state=JSON.parse(store.get('reef-state')||'null')}catch{}if(state&&!state.creatures)state=null;
let online=false,refreshing=false,busy=false,autoEnabled=store.get('reef-auto')!=='off',portalAck=false,portalEpoch=0,portalAckAt=0,lastCrossState=false,authoritative=false;
const near=new NearApproach(),link=new ReefLink(),motion=new MobileWander(),seamView=new SeamView(),snapshots=new SnapshotOrder(),positions=motion.positions,names={large:'Cá lớn',small:'Cá nhỏ',octopus:'Mực nhỏ',crab:'Cua nhỏ'};
const canvas=$('ocean'),ctx=canvas.getContext('2d');let width=240,height=240,previous=0;
const savedThreshold=store.get('reef-near-threshold');if(savedThreshold!==null&&Number.isFinite(Number(savedThreshold)))near.threshold=Number(savedThreshold);
motion.seamEnabled=true;let seamSending=false,seamRetry=0,lastPoll=0;
const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches,spriteScale=1;
const animals=()=>state?.creatures||[],span=f=>motion.span(f);
function pending(){try{return JSON.parse(store.get('reef-seam-pending')||'null')}catch{return null}}
function canCross(){return (state?.mode??0)===0&&link.live(Date.now())&&autoEnabled&&near.near&&near.fresh(Date.now())&&portalAck&&Date.now()-portalAckAt<ReefLink.FRESH_MS&&!document.hidden}
function say(s){$('feedback').textContent=s}
async function api(path,options={}){const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),ReefLink.REQUEST_MS);try{const clockStart=performance.now()/1000;const response=await fetch(path,{...options,cache:'no-store',signal:controller.signal});const result=await response.json();result._clockLocal=(clockStart+performance.now()/1000)/2;if(!response.ok)throw Object.assign(new Error(result.error||'Thao tác chưa được xác nhận'),{status:response.status,state:result});return result}finally{clearTimeout(timer)}}
function apply(next,sample=true){
 const verdict=snapshots.accept(next);if(!verdict.accepted)return;
 if(verdict.reset){authoritative=false;seamView.initialized=false;portalEpoch=0;portalAck=false;}
 if(next.portalEpoch>=portalEpoch){portalEpoch=next.portalEpoch;portalAck=next.portalOpen===true;portalAckAt=Date.now();}
 if(sample)near.update(next.rssi,Date.now());
 if(authoritative&&state&&next.revision<state.revision)return;
 authoritative=true;
 const before=animals();state=next;seamView.apply(next.seam,next.serverMs,next._clockLocal??performance.now()/1000);motion.renderOffset=seamView.offset;
 for(const f of animals())if(f.owner==='phone'&&before.find(old=>old.id===f.id)?.owner!=='phone'){motion.enter(f,width,height);Object.assign(positions[f.id],{x:f.id==='crab'?1:0,y:f.entryY||.5});}
 store.set('reef-state',JSON.stringify(next));link.received(Date.now());online=true;if(['Đang kết nối bể cá…','Kết nối hơi chậm, đang thử lại…','Mất kết nối, đã ngừng qua màn hình. Con nào đã sang thì ở lại bên đó.'].includes($('feedback').textContent))say('');render();
}
function render(){const a=animals(),desk=a.filter(f=>f.owner==='tank').length,phone=a.filter(f=>f.owner==='phone').length;
 $('deskCount').textContent=state?desk:'—';$('phoneCount').textContent=state?phone:'—';$('tankCount').textContent=state?`${phone} con vật${seamView.active()&&seamView.state.toPhone?(seamView.progress(performance.now()/1000)<0?' · 1 con đang tới gần':' · 1 con đang vào'):''}`:'';
 $('tankLabel').textContent='Phía điện thoại';$('connection').textContent=link.status(Date.now())==='retrying'?'Đang thử lại':online?'Đã kết nối':state?'Ngoại tuyến':'Chưa kết nối';$('connection').className='status'+(online?'':' off');
 $('tankNote').textContent='Chạm con vật: quay đầu · Chạm chỗ trống: cho ăn';$('autoToggle').textContent=autoEnabled?'Tạm dừng qua lại':'Bật qua lại';
 const crossing=seamView.active()?seamView.state:null;
 $('proximityLabel').textContent=!online?'Mất kết nối, tạm dừng qua lại cho tới khi nối lại':crossing?(crossing.phase==='rollback'?'Đang quay về bể cũ':seamView.progress(performance.now()/1000)<0?'Đang tới gần cạnh nối…':'Đang đi qua cạnh nối…'):!autoEnabled?'Lối đi tạm dừng, con nào ở yên bể đó':near.filtered===null?'Đang đọc tín hiệu khoảng cách…':canCross()?'Lối đi đã mở: con nào chạm mép sẽ bơi qua':near.near?'Đang xác nhận kết nối, tạm chưa qua được':'Lối đi đóng: tín hiệu chưa đủ gần hoặc chưa ổn định';
 const listSig=JSON.stringify([a.map(f=>f.owner),state?.mode,seamView.active()?[seamView.state.fish,seamView.state.toPhone]:0]);$('modeSel').value=['free','none','manual'][state?.mode??0];
 if(listSig!==window.__listSig){window.__listSig=listSig;$('fishList').replaceChildren(...a.map(f=>{const card=document.createElement('div');card.className='fish-card';const icon=document.createElement('div');icon.className='ascii';icon.style.color=f.color;icon.style.fontSize=f.scale===2?'20px':'14px';icon.textContent=f.id==='crab'?'Y(oo)Y':f.id==='octopus'?'(~~~)':'><(((o>';const name=document.createElement('div');name.className='fish-name';name.textContent=names[f.id];const where=document.createElement('div');where.className='fish-location';where.textContent=seamView.active()&&seamView.state.fish===f.id?(seamView.state.toPhone?'Đang sang điện thoại':'Đang về để bàn'):f.owner==='tank'?'Ở bể để bàn':f.owner==='phone'?'Ở điện thoại này':'Ở điện thoại khác';if(state?.mode!==1&&f.owner!=='other'&&!seamView.active()){const btn=document.createElement('button');btn.className='link';btn.textContent=f.owner==='tank'?'Chuyển sang điện thoại':'Chuyển về bể bàn';btn.onclick=()=>transfer(f.id,f.owner==='tank'?'phone':'tank');where.append(document.createElement('br'),btn)}card.append(icon,name,where);return card}));}
}
async function transfer(id,to){if(busy)return;busy=true;try{const op='man-'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2);apply(await api('/api/transfer',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({client,fish:id,op,to})}),false);say(to==='phone'?`${names[id]} đã sang điện thoại.`:`${names[id]} đã về bể để bàn.`)}catch(e){if(e.state?.creatures)apply(e.state,false);say(e.message)}finally{busy=false}}
$('modeSel').onchange=async()=>{try{closePortal();apply(await api('/api/mode',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({client,mode:$('modeSel').value})}),false);say('Đã đổi chế độ.')}catch(e){say(e.message)}};
const SPECIES=[{id:'minnow',name:'Cá nhỏ (đàn)',ic:'><o>',col:'#f0b478'},{id:'angel',name:'Cá thiên thần',ic:'(|o>',col:'#f0e18c'},{id:'puffer',name:'Cá nóc',ic:'{oO}>',col:'#ebc86e'},{id:'eel',name:'Cá chình',ic:'~~~o>',col:'#96be78'},{id:'horse',name:'Cá ngựa',ic:'S',col:'#f096aa'},{id:'jelly',name:'Sứa',ic:'(^^^)',col:'#c896eb'},{id:'star',name:'Sao biển',ic:'*',col:'#f07858'}],AMB_MAX=8;
const AMBW={minnow:24,angel:24,puffer:30,eel:48,horse:18,jelly:30,star:18},AMBB={minnow:['><o>','<o><'],angel:['(|o>','<o|)'],puffer:['{oO}>','<{Oo}'],eel:['~~~~~~o>','<o~~~~~~']};
let pc={};try{pc=JSON.parse(store.get('reef-pc')||'{}')}catch{}
const ambient=[];
function pcSave(){store.set('reef-pc',JSON.stringify(pc))}
function spawnAmb(id,edge){const w=AMBW[id];ambient.push({id,w,entering:!!edge,x:edge?-w-6:20+Math.random()*(200-w),y:id==='star'?222:id==='eel'?165+Math.random()*45:40+Math.random()*140,dir:edge?1:(Math.random()<.5?-1:1),vx:id==='minnow'||id==='angel'?20:id==='puffer'?14:id==='eel'?15:0,ty:0,next:0,ph:Math.random()*6.28})}
for(const s of SPECIES)for(let n=0;n<Math.min(AMB_MAX,pc[s.id]||0);n++)spawnAmb(s.id,false);
function ambStep(dt,t){for(const a of ambient){
 if(a.leaving||a.entering){a.dir=a.leaving?-1:1;a.x+=a.dir*30*dt;a.sp=(a.sp||0)+(a.id==='star'?a.dir*10.5*dt:dt*6.6);if(a.entering&&a.x>=14){a.entering=false;if(a.vx>0)a.dir=1}continue}
 if(a.id==='star'){if(!a.next||t>=a.next){if(a.next&&Math.random()<.3)a.dir=-a.dir;a.vx2=Math.random()<.75?4+Math.random()*5:0;a.next=t+3+Math.random()*6}const nx=a.x+a.dir*(a.vx2||0)*dt;if(nx<4||nx>216)a.dir=-a.dir;else{a.x=nx;a.sp=(a.sp||0)+a.dir*(a.vx2||0)*dt*.35}continue}
 if(a.vx>0){if(!a.next||t>=a.next){if(a.next&&Math.random()<.3)a.dir=-a.dir;a.ty=a.id==='eel'?165+Math.random()*45:40+Math.random()*145;a.next=t+3+Math.random()*5}
  a.x+=a.dir*a.vx*dt;if(a.dir>0&&a.x>246)a.x=-a.w-6;if(a.dir<0&&a.x<-a.w-6)a.x=246;a.y+=Math.max(-14,Math.min(14,(a.ty-a.y)*.8))*dt;}
 else if(a.id==='jelly'){a.y+=Math.sin(t*.8+a.ph)*8*dt;a.x+=Math.sin(t*.3+a.ph*2)*6*dt;a.y=Math.max(20,Math.min(190,a.y))}
 else if(a.id==='horse'){a.y+=Math.max(-14,Math.min(14,(110+Math.sin(t*.4+a.ph)*35-a.y)*.8))*dt;a.x+=Math.sin(t*.25)*3*dt}
 a.x=Math.max(a.vx>0?-300:0,Math.min(a.vx>0?300:222,a.x))}
 for(let i=ambient.length-1;i>=0;i--)if(ambient[i].leaving&&ambient[i].x<-ambient[i].w-6)ambient.splice(i,1)}
function ambDraw(t){for(const a of ambient){const x=Math.trunc(a.x),y=Math.trunc(a.y),s=SPECIES.find(s=>s.id===a.id),col=s.col;
 if(AMBB[a.id]){const b=AMBB[a.id][a.dir>0?0:1],n=b.length,eel=a.id==='eel';for(let i=0;i<n;i++){const from=a.dir>0?n-1-i:i,wave=Math.sin(t*(eel?6:5)-from*(eel?.9:.8)+a.ph)*(eel?.8+from*.45:.3+from*.25);glyph(b[i],x+i*6,y+wave,1,b[i]==='o'||b[i]==='O'?'#e2d98b':col)}}
 else if(a.id==='horse'){glyph('S',x,y,2,col);glyph("'",x+9,y+1,1,'#e2d98b');line(x+2,y+16,x-2+Math.trunc(Math.sin(t*3)*2),y+21,col)}
 else if(a.id==='jelly'){textPixels('(^^^)',x,y,1,col);for(let k=0;k<4;k++){let px=x+3+k*6,py=y+8;for(let q=1;q<=4;q++){const nx=x+3+k*6+Math.trunc(Math.sin(t*2.5-q*.8+k)*q*.8),ny=y+8+q*3;line(px,py,nx,ny,col);px=nx;py=ny}}}
 else glyph('xX+*'[(((Math.floor(a.sp||0))%4)+4)%4]==='X'?'*':['*','x','+','*'][(((Math.floor(a.sp||0))%4)+4)%4],x-6,y-8,2,col)}}
function ambIndex(id){for(let i=ambient.length-1;i>=0;i--)if(ambient[i].id===id&&!ambient[i].leaving)return i;return -1}
function ambLeftmost(id){let b=-1;for(let i=0;i<ambient.length;i++)if(ambient[i].id===id&&!ambient[i].leaving&&(b<0||ambient[i].x<ambient[b].x))b=i;return b}
function updSpecies(){const box=$('speciesList');if(!box)return;const mode=state?.mode??0;
 if(!box.children.length){for(const s of SPECIES){const row=document.createElement('div');row.className='fish-card';row.dataset.id=s.id;row.style.gridTemplateColumns='62px 1fr';
  const ic=document.createElement('div');ic.className='ascii';ic.style.color=s.col;ic.style.fontSize='13px';ic.textContent=s.ic;
  const body=document.createElement('div');body.innerHTML=`<div class="fish-name">${s.name}</div><div class="fish-location">Bể bàn: <b data-k="b"></b> · Điện thoại: <b data-k="p"></b></div><div style="display:flex;gap:4px;flex-wrap:wrap;margin-top:4px"><button class="link" data-a="padd">+ ĐT</button><button class="link" data-a="pdel">− ĐT</button><button class="link" data-a="toPhone">Bàn → ĐT</button><button class="link" data-a="toBoard">ĐT → Bàn</button></div>`;
  body.onclick=e=>{const a=e.target.dataset?.a;if(a)speciesAction(s.id,a)};row.append(ic,body);box.append(row)}}
 const counts={};for(const x of state?.species||[])counts[x.id]=x.tank;
 for(const row of box.children){const id=row.dataset.id,b=counts[id]??0,p=pc[id]||0;row.querySelector('[data-k=b]').textContent=state?b:'—';row.querySelector('[data-k=p]').textContent=p;
  const q=a=>row.querySelector(`[data-a=${a}]`);q('padd').disabled=p>=AMB_MAX;q('pdel').disabled=p<=0;q('toPhone').disabled=!online||mode===1||b<=0||p>=AMB_MAX;q('toBoard').disabled=!online||mode===1||p<=0}}
async function speciesAction(id,a){
 if(a==='padd'){if((pc[id]||0)>=AMB_MAX)return;pc[id]=(pc[id]||0)+1;spawnAmb(id,false);pcSave();say('Đã thêm một con vào điện thoại.')}
 else if(a==='pdel'){const i=ambIndex(id);if(i<0)return;ambient.splice(i,1);pc[id]=Math.max(0,(pc[id]||0)-1);pcSave();say('Đã bớt một con ở điện thoại.')}
 else{if(busy)return;busy=true;try{const toPhone=a==='toPhone',op='cnt-'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2);
  const mover=toPhone?null:ambient[ambLeftmost(id)];if(!toPhone&&!mover)return;
  const delay=mover?Math.max(0,Math.round((mover.x+mover.w+6)/30*1000)):0;
  const r=await api('/api/count',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({client,kind:id,dir:a,op,delay})});apply(r,false);
  if(toPhone){pc[id]=(pc[id]||0)+1;setTimeout(()=>spawnAmb(id,true),r.crossMs||0);say('Một con đang bơi ra khỏi bể bàn, sắp tới điện thoại.')}else{if(ambient.includes(mover))mover.leaving=true;pc[id]=Math.max(0,(pc[id]||0)-1);say('Một con đang bơi sang bể để bàn.')}pcSave()}
  catch(e){if(e.state?.creatures)apply(e.state,false);say(e.message)}finally{busy=false}}
 updSpecies()}
const CITY_NAMES=['Hà Nội / TP.HCM','Bangkok','Singapore','Bắc Kinh','Tokyo','Seoul','Delhi','Dubai','Moscow','London','Paris','Berlin','New York','Chicago','Los Angeles','Sydney','São Paulo'];
for(const [i,n] of CITY_NAMES.entries()){const o=document.createElement('option');o.value=i;o.textContent=n;$('citySel').append(o)}
const form={'Content-Type':'application/x-www-form-urlencoded'};
$('citySel').onchange=async()=>{try{apply(await api('/api/city',{method:'POST',headers:form,body:new URLSearchParams({client,city:$('citySel').value})}),false);say('Đã đổi thành phố.')}catch(e){say(e.message)}};
$('staSave').onclick=async()=>{try{apply(await api('/api/wifi',{method:'POST',headers:form,body:new URLSearchParams({client,ssid:$('staSsid').value,pass:$('staPass').value})}),false);$('staPass').value='';say('Đã lưu Wi-Fi, board đang kết nối. Điện thoại có thể rớt vài giây.')}catch(e){say(e.message)}};
function updClock(){const c=state?.clock;if(!c)return;if(document.activeElement!==$('citySel'))$('citySel').value=c.city;if(document.activeElement!==$('staSsid')&&!$('staSsid').value)$('staSsid').value=c.ssid||'';
 $('clockStatus').textContent=`Wi-Fi nhà: ${c.ssid?(c.sta?'đã nối '+c.ssid:'đang nối '+c.ssid):'chưa cài'} · Giờ: ${c.synced?'đã đồng bộ':'chưa có'}`}
setInterval(()=>{updSpecies();updClock()},400);
function clearPending(){store.remove('reef-seam-pending')}
function reconcile(){const request=pending();if(!request)return;const f=animals().find(f=>f.id===request.fish),s=seamView.state;
 if(!f||f.owner!=='phone'||(s&&s.op===request.op)){clearPending();return;}
 if(!canCross()||Number(request.epoch)!==portalEpoch){clearPending();if(positions[request.fish]){motion.cancel(request.fish);positions[request.fish].x=request.fish==='crab'?1:0;}}
}
async function refresh(){if(refreshing)return;refreshing=true;try{
 // One request both renews the lease and samples RSSI; no sequential state GET.
 const desired=(state?.mode??0)===0&&autoEnabled&&near.near&&near.fresh(Date.now())&&!document.hidden;
 const response=await api('/api/portal',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({client,near:desired?'1':'0'})});
 apply(response);reconcile();handleSeam();
 }catch{link.failed();online=link.live(Date.now());if(!online){portalAck=false;reconcile();say('Mất kết nối, đã ngừng qua màn hình. Con nào đã sang thì ở lại bên đó.')}else say('Kết nối hơi chậm, đang thử lại…');render();}
 finally{refreshing=false;}}
async function sendSeam(request){
 if(seamSending||Date.now()<seamRetry)return;seamSending=true;
 try{const response=await api('/api/seam',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({...request,client})});apply(response,false);clearPending();}
 catch(e){if(e.state?.creatures)apply(e.state,false);seamRetry=Date.now()+500;if(e.status===423||e.status===409){clearPending();const p=positions[request.fish];if(p&&!p.seamControlled){p.dir=1;p.seamPreparing=false;p.seamWaiting=false;p.edgeExit=false;p.next=performance.now()/1000+3;}}if(e.status===412||e.status===400){clearPending();const p=positions[request.fish];if(p){motion.cancel(request.fish);p.x=request.fish==='crab'?1:0;}}}
 finally{seamSending=false;}
}
function returnAtEdge(id){
 if(!canCross()||seamSending||Date.now()<seamRetry)return;const f=animals().find(f=>f.id===id),p=positions[id];if(!f||f.owner!=='phone'||!(p?.seamPreparing||p?.seamWaiting))return;
 let request=pending();if(!request||request.fish!==id)request={fish:id,action:'begin',edge:'left',left:motion.bounds(f,p,height).left/width,height:p.y,speed:p.vx,epoch:portalEpoch,op:'seam-'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2)};
 request={...request,left:motion.bounds(f,p,height).left/width,height:p.y,speed:p.vx};
 const source={...motion.bounds(f,p,height),left:0};const blocked=animals().filter(other=>other.owner==='phone'&&other.id!==id).some(other=>{const q=positions[other.id];if(!q)return false;const b=motion.bounds(other,q,height);return source.left<b.right+6&&source.right+6>b.left&&source.top<b.bottom+6&&source.bottom+6>b.top;});if(blocked){p.dir=1;p.seamPreparing=false;p.seamWaiting=false;p.edgeExit=false;p.next=performance.now()/1000+3;return;}
 store.set('reef-seam-pending',JSON.stringify(request));sendSeam(request);
}
function handleSeam(){const s=seamView.state;if(!s||s.phase!=='offer'||!s.toPhone||!canCross()||seamSending)return;
 const f=animals().find(f=>f.id===s.fish);if(!f)return;const pose={...seamView.pose(performance.now()/1000),x:f.id==='crab'?1:0};
 const residents=animals().filter(f=>f.owner==='phone');if(motion.room(f,pose,pose.x,pose.y,residents,width,height))sendSeam({action:'accept',fish:s.fish,op:s.op,epoch:s.epoch});
}
function seamFrame(t,list){const s=seamView.state;motion.seamReservation=null;
 // Freeze uncertain crossings until authoritative rollback/completion arrives.
 // Never invent an ownership rollback after a lost completion response.
 if(seamView.active()&&!canCross()&&s.phase!=='rollback'&&seamView.freezeProgress===null)seamView.freezeProgress=seamView.progress(t);
 const active=seamView.active();
 for(const f of animals()){const p=positions[f.id];if(!p?.seamControlled)continue;
   if(!active||s.fish!==f.id){p.seamControlled=false;p.seamWaiting=false;p.seamPreparing=false;p.crossed=false;p.edgeExit=false;p.next=0;
     if(f.owner==='phone'){p.x=(s?.phase==='cancelled'?s.lead||0:0)+(f.id==='crab'?1:0);p.y=s?.height||p.y;p.dir=1;p.entering=true;p.vx=f.id==='crab'?20:17;p.vy=0;}
   }
 }
 if(!active)return list;
 const f=animals().find(f=>f.id===s.fish);if(!f)return list;
 if(s.phase==='rollback'&&seamView.progress(t)<=seamView.origin()+.00001){s.phase='cancelled';return seamFrame(t,list);}
 if(!s.toPhone||s.phase!=='offer'||seamSending){const pose={...seamView.pose(t),x:f.id==='crab'?1:0},box=motion.bounds(f,pose,height);if(!s.toPhone)box.right+=s.lead||0;motion.seamReservation={id:f.id,...box};}
 Object.assign(positions[f.id]||(positions[f.id]={}),seamView.pose(t),{seamWaiting:false,seamOperation:s.op});
 if(s.toPhone&&f.owner==='tank')return [...list,{...f,preview:true}];
 return list;
}
function closePortal(){portalAck=false;near.disarm();near.filtered=null;const body=new URLSearchParams({client,near:'0'});fetch('/api/portal',{method:'POST',body,keepalive:true}).catch(()=>{});render();}
$('retry').onclick=refresh;$('calibrateNear').onclick=()=>{if(near.filtered===null)return;const value=Math.round(near.filtered)-2;closePortal();near.threshold=value;store.set('reef-near-threshold',String(value));say('Đã ghi nhớ vị trí này. Đưa ra xa thì lối đi đóng, lại gần thì tự mở.');refresh()};$('resetNear').onclick=()=>{closePortal();near.threshold=null;store.remove('reef-near-threshold');say('Đã trở lại chế độ tự động. Hãy đưa điện thoại ra xa rồi lại gần.');refresh()};$('autoToggle').onclick=()=>{autoEnabled=!autoEnabled;store.set('reef-auto',autoEnabled?'on':'off');closePortal();refresh()};
function resize(){const dpr=devicePixelRatio||1;canvas.width=Math.round(canvas.clientWidth*dpr);canvas.height=Math.round(canvas.clientHeight*dpr);ctx.setTransform(canvas.width/240,0,0,canvas.height/240,0,0);ctx.imageSmoothingEnabled=false;}new ResizeObserver(resize).observe(canvas);resize();
function restoreResidents(){let saved={};try{saved=JSON.parse(store.get('reef-positions-v24')||'{}')}catch{}const list=animals().filter(f=>f.owner==='phone'),firstDirection=Math.random()<.5?-1:1;let residentIndex=0;
 for(const f of list){let p=saved[f.id];if(p&&Number.isFinite(p.x)&&Number.isFinite(p.y)&&!p.crossed){positions[f.id]={x:Math.max(12,Math.min(width-span(f)-12,p.x*width)),y:p.y,dir:p.dir===-1?-1:1,vx:Number.isFinite(p.vx)?Math.abs(p.vx):17,vy:Number.isFinite(p.vy)?p.vy:0,entering:false,next:0,crossed:false};continue;}
  for(let trial=0;trial<50;trial++){const y=f.id==='crab'?220/240:f.id==='large'?.6:f.id==='small'?.3:.75,x=12+Math.random()*(width-span(f)-24),dir=(residentIndex%2? -firstDirection:firstDirection),candidate={x,y,dir,entering:false,vx:17,vy:0,next:0,crossed:false};if(motion.room(f,candidate,x,y,list,width,height)||trial===49){positions[f.id]=candidate;residentIndex++;break}}
 }}
function savePositions(){const saved={};for(const [id,p] of Object.entries(positions))saved[id]={x:p.x/width,y:p.y,dir:p.dir,vx:p.vx,vy:p.vy};store.set('reef-positions-v24',JSON.stringify(saved))}
function screenInk(color){const n=parseInt(color.slice(1),16),r=(n>>16)&255,g=(n>>8)&255,b=n&255;return `rgb(${Math.round((r>>3)*255/31)},${Math.round((g>>2)*255/63)},${Math.round((b>>3)*255/31)})`}
function pixel(x,y,color){ctx.fillStyle=screenInk(color);ctx.fillRect(Math.trunc(x),Math.trunc(y),1,1)}
function line(x0,y0,x1,y1,color){x0=Math.trunc(x0);y0=Math.trunc(y0);x1=Math.trunc(x1);y1=Math.trunc(y1);let dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,error=dx+dy;while(true){pixel(x0,y0,color);if(x0===x1&&y0===y1)break;let e=2*error;if(e>=dy){error+=dy;x0+=sx}if(e<=dx){error+=dx;y0+=sy}}}
function glyph(ch,x,y,size,color){const columns=REEF_GLYPHS[ch]||REEF_GLYPHS[' '];ctx.fillStyle=screenInk(color);for(let c=0;c<5;c++)for(let row=0;row<8;row++)if(columns[c]&(1<<row))ctx.fillRect(Math.trunc(x)+c*size,Math.trunc(y)+row*size,size,size)}
function textPixels(text,x,y,size,color){for(let c=0;c<text.length;c++)glyph(text[c],x+c*6*size,y,size,color)}
function drawCreature(f,p,t){
 const x=p.x,phase=f.id==='large'?.1:4.8;
 let base=p.y*height;
 if(f.id==='large'||f.id==='small'){
  base+=Math.sin(t*.7+phase)*5+Math.sin(t*1.4+phase*1.3)*1.5;
  const scale=f.id==='large'?2:1,body=p.dir>0?'><(((o>':'<o)))><';
  for(let c=0;c<7;c++){const from=p.dir>0?6-c:c,wave=Math.sin(t*4-from*.8+phase)*(.4+from*.32);const ch=t<(p.biteUntil||0)&&c===(p.dir>0?6:0)?(p.dir>0?')':'('):body[c];glyph(ch,x+c*6*scale,base+wave,scale,body[c]==='o'?'#e2d98b':from>=5?'#c3ded6':f.color)}
  const finX=Math.trunc(x)+7*6*scale/2,finY=Math.trunc(base+Math.sin(t*4-3*.8+phase)*1.36)+7*scale;
  line(finX,finY,finX+(Math.sin(t*5+phase)>0?2:-2),finY+2,'#c3ded6');
 }else if(f.id==='crab'){
  const cx=Math.trunc(x),cy=Math.trunc(base),claws=Math.sin(t*4.5)>0?'Y(oo)Y':'>(oo)<';textPixels(claws,cx,cy,1,'#ffffff');
  for(let leg=0;leg<3;leg++){const step=Math.sin(t*6+leg*2)>0?1:-1,root=cx+9+leg*6;line(root,cy+8,root-3+step,cy+12,'#ffffff');line(root+2,cy+8,root+4+step,cy+13,'#ffffff')}
 }else{
  const cx=Math.trunc(x+18),cy=Math.trunc(base+Math.sin(t*1.1)*2);textPixels(' ___ ',cx-15,cy-12,1,'#90cbd4');textPixels('(~~~)',cx-15,cy-4,1,'#90cbd4');
  for(let arm=0;arm<4;arm++){const root=cx-9+arm*6;let px=root,py=cy+4;for(let seg=1;seg<=4;seg++){const ax=root+Math.trunc(Math.sin(t*2.2-seg*.7+arm)*seg*.45),ay=cy+4+seg*2;line(px,py,ax,ay,'#c4ddda');px=ax;py=ay}}
 }
 const bx=f.id==='large'||f.id==='small'?(p.dir>0?x+span(f)-2*(f.id==='large'?2:1):x):f.id==='crab'?x+17:x+34;
 if(bx>0&&bx<width&&!motion.feeding){ctx.beginPath();ctx.arc(bx,base-((t*15)%48),2,0,Math.PI*2);ctx.strokeStyle='#a3c4cb';ctx.stroke()}
}
function drawPlants(t){
 const roots=[15,32,62,164,199,220];
 for(let i=0;i<6;i++){const height=46+(i*17)%44;let px=roots[i],py=228;for(let h=3;h<=height;h+=3){const sway=Math.sin(h*.24+t*1.1+i)*(.7+h*.035),x=roots[i]+Math.trunc(sway),y=228-h;line(px,py,x,y,i%3?'#2d5e4c':'#274c48');if(h%12===0)line(x,y,x+((h/12)%2?3:-3),y-4,'#2d5e4c');px=x;py=y;}}
 for(let i=0;i<36;i++)pixel((i*37+11)%240,229+(i*7)%10,i%3?'#212021':'#424142');
}
function draw(ms){const t=ms/1000,sceneT=t+seamView.offset,dt=Math.min((ms-previous)/1000||0,.1);previous=ms;ctx.fillStyle='#000000';ctx.fillRect(0,0,width,height);drawPlants(sceneT);ctx.lineWidth=1;for(let i=0;i<3;i++){ctx.beginPath();ctx.arc((i*59+31)%width,height-((t*(8+i%3*3)+i*37)%(height-35)),1+i%2,0,Math.PI*2);ctx.strokeStyle='#456575';ctx.stroke()}const gate=canCross();if(gate!==lastCrossState){lastCrossState=gate;render();}
 const list=seamFrame(t,animals().filter(f=>f.owner==='phone')),task=pending();
 const events=motion.step(list,dt,t,width,height,canCross(),task?.fish);
 for(const f of list){const p=positions[f.id];if(p&&!p.crossed)drawCreature(f,{...p,biteUntil:p.biteUntil?p.biteUntil+seamView.offset:0},sceneT)}
 for(const food of motion.food){ctx.globalAlpha=Math.max(0,Math.min(1,(45-food.age)/3));pixel(food.x,food.y,'#e2d98b');if(!food.swallow)pixel(food.x+1,food.y+1,'#e2d98b');}ctx.globalAlpha=1;
 for(const effect of motion.effects){const age=(t-effect.t)/.45,d=3+age*5;line(effect.x-effect.dir*d,effect.y-2,effect.x-effect.dir*(d+2),effect.y-3,'#52605c');}
 ambStep(dt,sceneT);ambDraw(sceneT);
 if(events.length)returnAtEdge(events[0]);
 requestAnimationFrame(draw)}
let press=null;
canvas.style.touchAction='manipulation';
canvas.addEventListener('pointerdown',e=>{press={x:e.clientX,y:e.clientY};});
canvas.addEventListener('pointerup',e=>{if(!press||Math.hypot(e.clientX-press.x,e.clientY-press.y)>10){press=null;return;}press=null;const box=canvas.getBoundingClientRect(),x=(e.clientX-box.left)*240/box.width,y=(e.clientY-box.top)*240/box.height,t=performance.now()/1000,list=animals().filter(f=>f.owner==='phone'),hit=motion.hit(list,x,y,height);if(hit){motion.turn(hit.id,t);say(`${names[hit.id]} đã quay đầu.`)}else if(list.length){motion.feed(x,y,list,t,width,height);say('Đã rắc một nhúm thức ăn.')}else say('Điện thoại chưa có con nào, hãy đón vài con sang trước.');});
canvas.addEventListener('pointercancel',()=>{press=null;});
restoreResidents();render();refresh();requestAnimationFrame(draw);setInterval(()=>{if(seamView.active()||Date.now()-(lastPoll)>260){lastPoll=Date.now();refresh()}},100);setInterval(savePositions,3000);
addEventListener('online',refresh);addEventListener('pagehide',()=>{savePositions();closePortal()});document.addEventListener('visibilitychange',()=>{if(document.hidden){savePositions();closePortal()}else refresh()});
})();
</script>
</html>
)REEFPAGE";
