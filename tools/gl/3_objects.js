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
 const R=10,rings=[[0,0.45,[84,66,28]],[0.45,1,[30,23,10]]];
 for(const [r0,r1,col] of rings){for(let i=0;i<10;i++){const a0=i/10*6.2832,a1=(i+1)/10*6.2832,P=(r,a)=>{const px=ax+Math.cos(a)*r*R,py=ay+Math.sin(a)*r*R;return[px,py,glMeshH(px,py)+0.5]};
   if(r0===0)pool.tri(P(0,0),P(r1,a0),P(r1,a1),col);else pool.quad(P(r0,a0),P(r1,a0),P(r1,a1),P(r0,a1),col)}}
 // HALO round the lamp head, the same look as the lantern halo: two crossed upright discs (so it reads from any side without following the camera), 8 sides, the inner one bright and the outer twice as wide and half as bright.
 const hz=z+H-0.1;for(const [ux,uy] of[[1,0],[0,1]])for(let r2=0;r2<2;r2++){const rr=1.9*(1+r2*0.9),ff=r2?0.045:0.1,cc=[255*ff,176*ff,64*ff];for(let i=0;i<8;i++){const a0=i/8*6.2832,a1=(i+1)/8*6.2832,P=(ang)=>[ax+ux*Math.cos(ang)*rr,ay+uy*Math.cos(ang)*rr,hz+Math.sin(ang)*rr];pool.tri([ax,ay,hz],P(a0),P(a1),cc)}}}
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
  for(const b of WD.sites||[])if(Math.abs(b.x)<nh&&Math.abs(b.y)<nh)glSiteBuilding(geo,b)}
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
