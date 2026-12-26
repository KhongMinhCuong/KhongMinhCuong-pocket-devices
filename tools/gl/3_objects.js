// ---- Standing objects: houses, trees, flowers, reeds, bridges are static meshes built once per world; vehicles are rebuilt every frame (few of them). ----
const GWALL=[[196,176,140],[170,130,96],[208,200,184],[150,120,90]],GROOF=[[132,62,48],[96,70,56],[120,84,58],[74,78,70]],GFC=[[226,86,116],[244,214,86],[246,246,250],[160,112,214],[240,140,60]];
const gsc=(c,k)=>[c[0]*k,c[1]*k,c[2]*k];
// ---- Building types (tools/classify_city.py): 0 house 1 row/tube house 2 shophouse 3 large hall 4 outbuilding 5 public building 6 stilt house; -1 = no type (rule-based villages) ----
const GPUB={civic:[[218,210,190],[150,80,60]],museum:[[214,196,160],[140,76,56]],school:[[226,214,150],[150,70,52]],court:[[212,208,196],[110,90,76]],post:[[206,190,150],[150,70,52]],hotel:[[220,200,170],[130,80,60]]};
const GROW=[[222,210,186],[206,176,150],[196,206,196],[226,196,160],[210,214,222]];   // tube-house facades: cream, salmon, pale green, ochre, pale blue
function glHouse(geo,h){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,ty=h.ty===undefined?-1:h.ty;
 let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(h.x+q[0]*c-q[1]*s,h.y+q[0]*s+q[1]*c));
 const P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,z+w],wall=GWALL[Math.floor(h.wall*4)%4],roof=GROOF[Math.floor(h.roof*4)%4];
 const prism=(w0,wh,rh,wc,rc,ridgeAlongU)=>{const A=P(-hw,-hd,w0),B=P(hw,-hd,w0),C=P(hw,hd,w0),D=P(-hw,hd,w0),A2=P(-hw,-hd,wh),B2=P(hw,-hd,wh),C2=P(hw,hd,wh),D2=P(-hw,hd,wh);
  geo.quad(A,B,B2,A2,wc);geo.quad(B,C,C2,B2,gsc(wc,0.85));geo.quad(C,D,D2,C2,wc);geo.quad(D,A,A2,D2,gsc(wc,0.9));
  if(rh<=0.05){geo.quad(A2,B2,C2,D2,rc);return}
  if(ridgeAlongU){const R1=P(-hw,0,wh+rh),R2=P(hw,0,wh+rh);geo.quad(A2,B2,R2,R1,rc);geo.quad(D2,C2,R2,R1,gsc(rc,0.8));geo.tri(A2,D2,R1,wc);geo.tri(B2,C2,R2,gsc(wc,0.85))}
  else{const R1=P(0,-hd,wh+rh),R2=P(0,hd,wh+rh);geo.quad(B2,C2,R2,R1,rc);geo.quad(A2,D2,R2,R1,gsc(rc,0.8));geo.tri(A2,B2,R1,wc);geo.tri(D2,C2,R2,gsc(wc,0.85))}};
 const door=(u0,u1,hh,col)=>{const dd=-hd-0.05;geo.quad(P(u0,dd,0),P(u1,dd,0),P(u1,dd,hh),P(u0,dd,hh),col)};
 const windows=(rows,wh,col)=>{const n=Math.max(1,Math.floor(h.w/3.2)),dd=-hd-0.05;for(let r=0;r<rows;r++)for(let k=0;k<n;k++){const u=-hw+(k+0.5)*h.w/n,z0=1.1+r*3.0;geo.quad(P(u-0.55,dd,z0),P(u+0.55,dd,z0),P(u+0.55,dd,z0+1.1),P(u-0.55,dd,z0+1.1),col)}};
 // ridge runs along the long side
 const alongU=h.w>=h.d;
 if(ty===5){const pub=GPUB[h.lmk]||GPUB.civic,fl=Math.max(1,h.lv||2),wh=fl*3.4;prism(-1.5,wh,fl>=3?0.6:1.6,pub[0],pub[1],alongU);
  const gl=[96,126,150];const n=Math.max(2,Math.floor(h.w/3));for(let r=0;r<fl;r++)for(let k=0;k<n;k++){const u=-hw+(k+0.5)*h.w/n,z0=1.0+r*3.4,dd=-hd-0.05;geo.quad(P(u-0.7,dd,z0),P(u+0.7,dd,z0),P(u+0.7,dd,z0+1.5),P(u-0.7,dd,z0+1.5),gl)}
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
 const wh=(h.lv>1?h.lv*3.0:(h.kind===1?5.5:(h.kind===2?2.6:3.6))),rh=h.kind===1?3.4:(h.kind===2?1.4:2.4);prism(-1.5,wh,rh,wall,roof,true);if(h.kind===0)door(-hw*0.25,hw*0.05,2.1,[70,48,34])}
// ---- Hand placed buildings of the SITES (stadium stands + hall, government towers, solar-roof halls, school blocks, gymnasium); read from the reference screenshots ----
function glSiteBuilding(geo,b){const c=Math.cos(b.rot),s=Math.sin(b.rot),hw=b.w/2,hd=b.d/2,k=b.kind;
 let z=1e9;for(const q of[[-hw,-hd],[hw,-hd],[hw,hd],[-hw,hd],[0,0]])z=Math.min(z,glMeshH(b.x+q[0]*c-q[1]*s,b.y+q[0]*s+q[1]*c));
 const P=(u,v,w)=>[b.x+u*c-v*s,b.y+u*s+v*c,z+w];
 const box=(u0,u1,v0,v1,w0,w1,col,roof)=>{const A=P(u0,v0,w0),B=P(u1,v0,w0),C=P(u1,v1,w0),D=P(u0,v1,w0),A2=P(u0,v0,w1),B2=P(u1,v0,w1),C2=P(u1,v1,w1),D2=P(u0,v1,w1);
  geo.quad(A,B,B2,A2,col);geo.quad(B,C,C2,B2,gsc(col,0.82));geo.quad(C,D,D2,C2,gsc(col,0.95));geo.quad(D,A,A2,D2,gsc(col,0.88));geo.quad(A2,B2,C2,D2,roof||gsc(col,1.08))};
 const windows=(rows,col,u0,u1,v,hh)=>{const n=Math.max(2,Math.floor((u1-u0)/3.2));for(let r=0;r<rows;r++)for(let i=0;i<n;i++){const u=u0+(i+0.5)*(u1-u0)/n,w0=1.2+r*hh;geo.quad(P(u-0.7,v,w0),P(u+0.7,v,w0),P(u+0.7,v,w0+hh*0.5),P(u-0.7,v,w0+hh*0.5),col)}};
 if(k==='tower'){const fl=Math.max(3,b.lv),H=fl*3.4,glass=[86,112,138],wall=[198,200,204];   // a government block: pale concrete frame with bands of glass
  box(-hw,hw,-hd,hd,-1.5,H,wall,[120,124,130]);windows(fl-1,glass,-hw+1,hw-1,-hd-0.05,3.4);windows(fl-1,glass,-hw+1,hw-1,hd+0.05,3.4);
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
function glLampPost(geo,x,y,hgt,col){const z=glMeshH(x,y),w=0.09;geo.box([[x-w,y-w,z],[x+w,y-w,z],[x+w,y+w,z],[x-w,y+w,z],[x-w,y-w,z+hgt],[x+w,y-w,z+hgt],[x+w,y+w,z+hgt],[x-w,y+w,z+hgt]],[60,60,66]);
 const r=0.38;geo.box([[x-r,y-r,z+hgt],[x+r,y-r,z+hgt],[x+r,y+r,z+hgt],[x-r,y+r,z+hgt],[x-r,y-r,z+hgt+0.5],[x+r,y-r,z+hgt+0.5],[x+r,y+r,z+hgt+0.5],[x-r,y+r,z+hgt+0.5]],col)}
function glRoadLamps(lamps,glow){   // every ~26 m along each road, alternating sides
 const P=glParams(),nh=P.nh,cyber=!!WD.cyber;let n=0;
 for(const r of WD.roads||[]){const pts=r.p;if(!pts||pts.length<2)continue;let carry=13;for(let i=0;i<pts.length-1;i++){const ax=pts[i][0],ay=pts[i][1],bx=pts[i+1][0],by=pts[i+1][1],L=Math.hypot(bx-ax,by-ay);if(L<1)continue;const dx=(bx-ax)/L,dy=(by-ay)/L;
   for(let t=carry;t<L;t+=26,carry=t-L+0){const x=ax+dx*t,y=ay+dy*t;if(Math.abs(x)>=nh||Math.abs(y)>=nh)continue;const side=(n++&1)?1:-1,off=(r.w||6)*0.5+1.2,px=x-dy*off*side,py=y+dx*off*side;
    glLampPost(lamps,px,py,cyber?7.5:6,cyber?GNEON[n%2?1:0]:GLAMP);if(cyber&&n%3===0){const z=glMeshH(px,py)+7.8;glow.quad([px-1.2,py-0.05,z],[px+1.2,py-0.05,z],[px+1.2,py-0.05,z+0.5],[px-1.2,py-0.05,z+0.5],GNEON[(n>>1)&3])}}
   carry=carry-L>0?carry-L:carry+0}}}   // (the spacing continues across segments)
function glHouseLights(geo,h){const c=Math.cos(h.rot),s=Math.sin(h.rot),hw=h.w/2,hd=h.d/2,P=(u,v,w)=>[h.x+u*c-v*s,h.y+u*s+v*c,glMeshH(h.x,h.y)+w],cyber=!!WD.cyber,fl=Math.max(1,h.lv||2),hh=fl*3.1;
 const k=WD.hash2(Math.floor(h.x),Math.floor(h.y),41);
 geo.quad(P(-0.5,-hd-0.12,2.3),P(0.5,-hd-0.12,2.3),P(0.5,-hd-0.12,2.9),P(-0.5,-hd-0.12,2.9),cyber?GNEON[Math.floor(k*4)]:GLAMP);   // porch light by the door
 if(cyber&&hh>=12){const col=GNEON[Math.floor(k*4)];   // tall towers: a neon band round the top and a vertical sign on the street face
  for(const [u0,v0,u1,v1] of[[-hw,-hd,hw,-hd],[hw,-hd,hw,hd],[hw,hd,-hw,hd],[-hw,hd,-hw,-hd]]){const a=P(u0,v0,hh-1.4),b=P(u1,v1,hh-1.4),a2=P(u0,v0,hh-0.8),b2=P(u1,v1,hh-0.8);geo.quad(a,b,b2,a2,col)}
  if(h.w>10)geo.quad(P(-hw*0.25,-hd-0.2,hh*0.35),P(hw*0.25,-hd-0.2,hh*0.35),P(hw*0.25,-hd-0.2,hh*0.8),P(-hw*0.25,-hd-0.2,hh*0.8),GNEON[(Math.floor(k*4)+1)&3])}}
function glBuildObjects(){const P=glParams(),nh=P.nh,BS=64,geo=new Geo(60000);
 for(let bx=Math.floor(-nh/BS);bx<=Math.floor(nh/BS);bx++)for(let by=Math.floor(-nh/BS);by<=Math.floor(nh/BS);by++){const blk=objBlock(bx,by,BS);
  for(const o of blk.trees)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glTree(geo,o);for(const o of blk.flowers)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glFlower(geo,o);for(const o of blk.reeds)if(Math.abs(o.x)<nh&&Math.abs(o.y)<nh)glReed(geo,o)}
 if(WD.real){for(let i=0;i<WD.buildings.length;i++){const h=WD.houseAt(i);if(Math.abs(h.x)<nh&&Math.abs(h.y)<nh)glHouse(geo,h)}
  for(const b of WD.sites||[])if(Math.abs(b.x)<nh&&Math.abs(b.y)<nh)glSiteBuilding(geo,b)}
 else{for(let vi=0;vi<WD.VILLAGES;vi++){const v=WD.village(vi);for(let k=0;k<v.houses;k++)glHouse(geo,WD.house(vi,k))}for(const b of BR)glBridge(geo,b)}
 glHedges(geo);GLV.objs=glUpload(geo,false);
 const lg=new Geo(30000);if(GLV.lamps){glFree(GLV.lamps);GLV.lamps=null}glRoadLamps(lg,lg);
 if(WD.real)for(let i=0;i<WD.buildings.length;i++){const h=WD.houseAt(i);if(Math.abs(h.x)<nh&&Math.abs(h.y)<nh&&(WD.cyber||WD.hash2(i,3,17)<0.7))glHouseLights(lg,h)}
 else for(let vi=0;vi<WD.VILLAGES;vi++){const v=WD.village(vi);for(let k=0;k<v.houses;k++){const h=WD.house(vi,k);if(h.w)glHouseLights(lg,h)}}
 GLV.lamps=glUpload(lg,false)}
// ---- vehicles (dynamic): rigid boxes that follow the mesh ----
const GVC=[[190,70,60],[70,110,150],[70,140,70],[150,110,60],[210,200,60]];
function glVehicle(geo,v){const k=v.kind,L=[4.2,7.5,3.8,3.6,1.8][k],Wd=[1.8,2.4,2.0,1.6,0.6][k],Ht=[1.5,3.0,2.4,1.2,1.1][k],c=Math.cos(v.heading),s=Math.sin(v.heading),col=GVC[k],gz=glMeshH(v.x,v.y);
 const P=(u,w,h)=>{const x=v.x+u*c-w*s,y=v.y+u*s+w*c;return[x,y,gz+(glMeshH(x,y)-gz)*0.35+h]};
 const body=(u0,u1,h0,h1,colr)=>geo.box([P(u0,-Wd/2,h0),P(u1,-Wd/2,h0),P(u1,Wd/2,h0),P(u0,Wd/2,h0),P(u0,-Wd/2,h1),P(u1,-Wd/2,h1),P(u1,Wd/2,h1),P(u0,Wd/2,h1)],colr),glass=[150,190,210];
 if(k===0){body(-L/2,L/2,0.35,Ht*0.62,col);body(-L*0.22,L*0.22,Ht*0.62,Ht,glass)}else if(k===1){body(-L/2,-L*0.12,0.5,Ht,[210,206,196]);body(-L*0.12,L/2,0.4,Ht*0.78,col);body(L*0.28,L/2,Ht*0.78,Ht*0.92,glass)}
 else if(k===2){body(-L/2,L*0.2,0.5,Ht*0.55,col);body(-L*0.1,L*0.2,Ht*0.55,Ht,glass)}else if(k===3){body(-L/2,L/2,0.4,Ht,col);body(-L/2,L/2,Ht,Ht+0.45,[198,170,92])}else body(-L/2,L/2,0.3,Ht,col);
 for(const side of[-1,1])for(const u of[-L*0.3,L*0.3]){const r=k===2?0.7:0.38,w=0.12,y0=side*(Wd/2+0.02);geo.box([P(u-r,y0-w,0),P(u+r,y0-w,0),P(u+r,y0+w,0),P(u-r,y0+w,0),P(u-r,y0-w,2*r),P(u+r,y0-w,2*r),P(u+r,y0+w,2*r),P(u-r,y0+w,2*r)],[30,30,32])}}
