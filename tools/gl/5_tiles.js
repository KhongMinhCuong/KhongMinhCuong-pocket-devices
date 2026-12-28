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
