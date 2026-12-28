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
