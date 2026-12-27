// ---- Shadow map. One 2048 x 2048 depth image of the scene seen from the sun, orthographic, covering a 480 m square (SH_R = 240 m each way) ahead of the drone. Everything outside fades to "no shadow".
// It is re-rendered only now and then (the sun barely moves; the box is snapped to texels so shadows do not crawl), so the per-frame cost is one texture lookup per pixel. ----
const SH_N=2048,SH_R=240,SH_D=900;
const v3x=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],v3n=a=>{const l=Math.hypot(a[0],a[1],a[2])||1;return[a[0]/l,a[1]/l,a[2]/l]},v3d=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
function glShadowMake(gl,unit){const t=gl.createTexture();gl.activeTexture(unit);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.DEPTH_COMPONENT24,SH_N,SH_N,0,gl.DEPTH_COMPONENT,gl.UNSIGNED_INT,null);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_FUNC,gl.LEQUAL);
 const fb=gl.createFramebuffer();gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,gl.TEXTURE_2D,t,0);gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);
 const ok=gl.checkFramebufferStatus(gl.FRAMEBUFFER)===gl.FRAMEBUFFER_COMPLETE;gl.bindFramebuffer(gl.FRAMEBUFFER,null);return{tex:t,fb,ok}}
function glShadowInit(){const gl=GLV.gl;GLV.sh={ok:false,tex:null,fb:null,M:new Float32Array(16),c:[1e9,1e9],sun:[0,0,1],t:0,dirty:true,queue:null};const S=GLV.sh;
 try{const A=glShadowMake(gl,gl.TEXTURE1),B=glShadowMake(gl,gl.TEXTURE1);gl.activeTexture(gl.TEXTURE0);S.show=A;S.build=B;S.ok=A.ok&&B.ok;S.tex=A.tex}
 catch(e){S.ok=false;console.log('shadow map unavailable',e)}
 if(!S.tex){const t=gl.createTexture();gl.activeTexture(gl.TEXTURE1);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.DEPTH_COMPONENT24,1,1,0,gl.DEPTH_COMPONENT,gl.UNSIGNED_INT,null);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);S.tex=t;gl.activeTexture(gl.TEXTURE0)}}
let FPS_EMA=60,FPS_LAST=0,SH_PAUSE=false;
function glFpsTick(now){if(FPS_LAST){const dt=now-FPS_LAST;if(dt>0&&dt<1000)FPS_EMA+= (1000/dt-FPS_EMA)*0.05}FPS_LAST=now;if(FPS_EMA<28)SH_PAUSE=true;else if(FPS_EMA>45)SH_PAUSE=false}   // the shadow rebuild is skipped while the frame rate is low
function glShadowUpdate(d,now){const gl=GLV.gl;if(!GLV.sh)glShadowInit();const S=GLV.sh;if(!S.ok)return;glFpsTick(now);if(SH_PAUSE&&!S.queue)return;
 const sun=DAYC.sun,hd=cam.yaw+Math.PI/2,cw=[d[0]+Math.cos(hd)*70,d[1]+Math.sin(hd)*70,d[2]];
 // The map is rebuilt in SLICES, not all at once: a full redraw of every tile in 900 m in one frame was the stutter. Now:
 //  - when the sun turned a little or the view moved 35 m, the light matrix is recomputed and a rebuild is STARTED: it clears the depth image once and queues the pieces to draw
 //  - then ONE piece (the far ground, or one 400 m tile) is drawn per frame, nearest first, so a whole map takes 5..12 frames instead of one very long frame
 const moved=Math.hypot(cw[0]-S.c[0],cw[1]-S.c[1])>35,turned=v3d(sun,S.sun)<Math.cos(0.0105);
 if((moved||turned||(S.dirty&&now-S.t>250))&&!S.queue){   // start a rebuild only when the last one is finished
  S.t=now;S.dirty=false;S.sun=sun.slice();S.c=[cw[0],cw[1]];
  const f=[-sun[0],-sun[1],-sun[2]],r=v3n(v3x(f,Math.abs(f[2])>0.95?[1,0,0]:[0,0,1])),u=v3x(r,f),ts=2*SH_R/SH_N;
  const cx=Math.round(v3d(r,cw)/ts)*ts,cy=Math.round(v3d(u,cw)/ts)*ts,cz=v3d(f,cw),M=S.nextM||(S.nextM=new Float32Array(16));
  M[0]=r[0]/SH_R;M[1]=u[0]/SH_R;M[2]=f[0]/SH_D;M[3]=0;M[4]=r[1]/SH_R;M[5]=u[1]/SH_R;M[6]=f[1]/SH_D;M[7]=0;M[8]=r[2]/SH_R;M[9]=u[2]/SH_R;M[10]=f[2]/SH_D;M[11]=0;M[12]=-cx/SH_R;M[13]=-cy/SH_R;M[14]=-cz/SH_D;M[15]=1;
  const q=[];if(glBig()){if(TILE_FAR)q.push([0,TILE_FAR]);const T2=[];for(const T of TILES.values()){const dd=Math.hypot((T.i+0.5)*TILE-cw[0],(T.j+0.5)*TILE-cw[1]);if(dd<(WD.cyber?420:700))T2.push([dd,T])}T2.sort((a,b)=>a[0]-b[0]);for(const [dd,T] of T2){q.push([dd,T.ground]);q.push([dd,T.objs])}}
  else{q.push([0,GLV.far]);q.push([1,GLV.near]);q.push([2,GLV.objs])}
  S.queue=q;S.qi=0;S.fresh=true}
 if(!S.queue)return;
 // draw a slice: one mesh per frame, except the first slice of a rebuild which also clears the image. The matrix used for the lookups in the main pass only changes when the rebuild is DONE
 // (S.M) so the picture never mixes two different light matrices.
 const n=Math.min(S.queue.length-S.qi,glBig()?2:3);
 gl.bindFramebuffer(gl.FRAMEBUFFER,S.build.fb);gl.viewport(0,0,SH_N,SH_N);gl.disable(gl.BLEND);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.depthMask(true);
 if(S.fresh){gl.clear(gl.DEPTH_BUFFER_BIT);S.fresh=false}
 gl.colorMask(false,false,false,false);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(1.5,3);gl.useProgram(GLV.dp.p);gl.uniformMatrix4fv(GLV.dp.U.uLP,false,S.nextM);
 for(let k=0;k<n;k++)glDraw(S.queue[S.qi+k][1]);S.qi+=n;
 gl.disable(gl.POLYGON_OFFSET_FILL);gl.colorMask(true,true,true,true);gl.bindFramebuffer(gl.FRAMEBUFFER,null);
 if(S.qi>=S.queue.length){const t=S.show;S.show=S.build;S.build=t;S.tex=S.show.tex;S.M.set(S.nextM);S.queue=null;S.ready=true}}   // swap: the finished image is shown, the old one is rebuilt next time   // finished: from the next frame the main pass looks shadows up with the new matrix
