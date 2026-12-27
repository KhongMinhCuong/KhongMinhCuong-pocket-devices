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
