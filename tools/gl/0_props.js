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
