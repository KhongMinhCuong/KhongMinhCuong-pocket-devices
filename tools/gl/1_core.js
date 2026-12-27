// ===== WebGL renderer (depth buffer). Every surface is a triangle with a depth test, so draw order can never be wrong. =====
// Source lives in tools/gl/*.js; tools/embed_gl.py splices it into GamePage.h between the GL markers. The 2D canvas stays as an overlay (drone) and as a fallback.
var GLV=null,GLWHY='';
const GPAL=`const vec3 PAL[16]=vec3[16](vec3(22,40,74),vec3(52,96,150),vec3(110,164,206),vec3(178,214,234),vec3(30,58,38),vec3(54,98,56),vec3(92,142,66),vec3(150,184,92),vec3(98,72,48),vec3(166,136,96),vec3(212,186,120),vec3(78,78,86),vec3(148,146,142),vec3(150,62,50),vec3(70,118,170),vec3(238,236,226));
uniform int uRetro;
// 16-colour palette + 4x4 ordered (Bayer) dither: the look of old 16-colour graphics. Nearest colour by a luma-weighted distance.
vec3 retro(vec3 c){int x=int(mod(gl_FragCoord.x,4.)),y=int(mod(gl_FragCoord.y,4.));
 float b[16]=float[16](0.,8.,2.,10.,12.,4.,14.,6.,3.,11.,1.,9.,15.,7.,13.,5.);c+=(b[y*4+x]/16.-0.47)*0.075;
 vec3 best=PAL[0];float bd=1e9;for(int i=0;i<16;i++){vec3 p=PAL[i]/255.;vec3 d=(c-p)*vec3(0.9,1.2,0.6);float e=dot(d,d);if(e<bd){bd=e;best=p;}}return best;}`;
const GLS={
vs:`#version 300 es
precision highp float;
layout(location=0) in vec3 aPos;layout(location=1) in vec4 aCol;   // aCol.a: 1 = a cyber building wall (gets the lit-window grid), 0 = everything else
uniform vec3 uCam;uniform vec4 uRot;uniform vec4 uProj;
out vec3 vW;out vec3 vCol;out float vFl;
void main(){vec3 d=aPos-uCam;float rx=d.x*uRot.x-d.y*uRot.y,dep=d.x*uRot.y+d.y*uRot.x,q1=d.z*uRot.z+dep*uRot.w,q2=dep*uRot.z-d.z*uRot.w;
 gl_Position=vec4(uProj.x*rx,1.8*q1+uProj.y*q2,uProj.z*q2+uProj.w,q2);vW=aPos;vCol=aCol.rgb;vFl=aCol.a;}`,
fs:`#version 300 es
precision highp float;
precision mediump sampler2D;
in vec3 vW;in vec3 vCol;in float vFl;out vec4 o;
uniform vec3 uCam;uniform int uMode;uniform sampler2D uTex;uniform vec4 uBox;uniform vec3 uSky;uniform vec3 uLight;uniform float uNight;uniform float uNeon;
uniform highp sampler2DShadow uSh;uniform mat4 uLP;uniform vec3 uSun;uniform float uShAmt,uShTs,uShOn;
`+GPAL+`
void main(){vec3 n=normalize(cross(dFdx(vW),dFdy(vW)));if(dot(n,uCam-vW)<0.)n=-n;
 float dist=length(vW-uCam),l,fog;vec3 c;float nf=1.-smoothstep(120.,1100.,dist);nf*=nf;   // nf: how much night light survives at this distance
 if(uMode==0){vec2 t=(vW.xy-uBox.xy)*uBox.zw,sz=vec2(textureSize(uTex,0)),cell=floor(t*sz);vec3 cs=texelFetch(uTex,ivec2(cell),0).rgb,cm=textureLod(uTex,t,log2(max(1.,length(fwidth(t*sz))*1.5))).rgb;c=mix(cs,cm,smoothstep(0.7,2.5,length(fwidth(t*sz))));
  if(uNeon>0.){vec2 fc=fract(t*sz);float hf=fc.x>=fc.y?0.:1.;vec2 cl=floor(vW.xy/9.);float hh=sin(cl.x*12.9898+cl.y*78.233+hf*37.719)*43758.5453;float wt=(c.b>c.r*1.7&&c.b>c.g*1.15)?1.:0.;c*=mix(0.82+0.36*fract(hh),0.7+0.6*fract(hh),wt);}}else c=vCol;
 if(uMode==2){l=0.5+0.6*max(0.,dot(n,uSun))+0.12*n.z;fog=pow(min(1.,dist/900.),1.2)*0.7;}
 else{l=clamp(0.86+(n.x*0.9+n.y*0.55)/max(n.z,0.25)*1.1,0.55,1.14);fog=pow(min(1.,dist/3800.),1.35)*0.82;}
 if(uShOn>0.5&&uMode<3){   // SHADOW: is this point hidden from the sun? The shadow map is an orthographic depth image seen from the sun (see glShadowUpdate)
  float ndl=dot(n,uSun);vec3 sp=vW+n*uShTs*1.8;vec4 q=uLP*vec4(sp,1.);vec3 s3=q.xyz*0.5+0.5;
  float edge=1.-smoothstep(0.78,0.97,max(abs(q.x),abs(q.y)));   // fade the shadow out towards the edge of the map (no hard cut)
  float bias=(0.15+0.55*(1.-clamp(ndl,0.,1.)))/1800.;   // metres / depth range (1800 m)
  float vis=texture(uSh,vec3(s3.xy,s3.z-bias))*smoothstep(-0.02,0.14,ndl);   // faces turned away from the sun are in shade
  float sh=mix(1.,vis,edge);l*=mix(1.-0.55*uShAmt,1.,sh);}
 if(uMode==6){   // sea surface: vCol.r = depth of the bed below this point (0 = at the shore, 1 = 40 m deep)
  float dep=vCol.r;vec3 shallow=vec3(.20,.62,.78),deepc=vec3(.03,.14,.30);if(uNeon>0.){shallow=vec3(.12,.42,.62);deepc=vec3(.02,.06,.20);}
  vec3 wc0=mix(shallow,deepc,smoothstep(0.,.35,dep));float rip0=0.5+0.5*sin(vW.x*0.09+vW.y*0.07+vW.z)*sin(vW.x*0.05-vW.y*0.11);wc0=mix(wc0*uLight,uSky,fog*0.8)+vec3(.03,.06,.1)*rip0*uLight.g;
  if(uNight>0.)wc0=mix(wc0,wc0*0.55+vec3(0.,.02,.05),uNight);
  o=vec4(wc0,clamp(smoothstep(0.,.05,dep)*(0.55+0.4*smoothstep(0.,.3,dep)),0.,0.95));return;}
 if(uMode==60){   // (old flat version, unused): sky colour tint by distance + a slow ripple; deeper water = more opaque. The bed is not known here, so opacity grows with the viewing distance.
  float rip=0.5+0.5*sin(vW.x*0.09+vW.y*0.07+vW.z)*sin(vW.x*0.05-vW.y*0.11);vec3 wc=mix(c*uLight*0.9,uSky,fog*0.8)+vec3(.03,.06,.1)*rip*uLight.g;
  if(uNight>0.)wc=mix(wc,wc*0.55+vec3(.0,.02,.05),uNight);
  o=vec4(wc,clamp(0.7+0.2*rip+fog*0.2,0.,0.92));return;}
 if(uMode==5){o=vec4(c*uNight*(1.-fog),1.);return;}   // lamp light on the ground: added to the colour below (blend ONE,ONE), fades with distance
 if(uMode==3||uMode==4){float gain=uMode==4?2.1:(1.35+0.4*uNeon);vec3 em=min(c*gain,vec3(1.))*mix(1.,nf,0.92);o=vec4(mix(uSky,em,clamp(uNight*1.4,0.,1.)),1.);if(uRetro==1)o.rgb=retro(o.rgb);return;}   // emissive: lamps, signs, neon
 // Night keeps a floor of light (uLight never goes black: moon / city glow) so the map stays readable; windows, street lamps and neon are added on top.
 vec3 lit=c*l*uLight;
 if(uNight>0.){
  vec3 sd=floor(vec3((vW.x+vW.y)*0.55,(vW.x-vW.y)*0.55,vW.z/3.4));float hsh=fract(sin(dot(sd,vec3(12.9898,78.233,37.719)))*43758.5453),h2=fract(hsh*57.31);
  float side=1.-smoothstep(0.35,0.7,abs(n.z));
  if(false){   // (the shader no longer paints a window grid on cyber towers: their windows are real quads, lit by emissive quads, see glCyberTower0) cyber BUILDINGS only (not trees, hedges, lamps, props). Other maps light their real windows from emissive quads. Lit windows are a grid on the wall: a window is 2.6 m wide, a floor is 3.4 m. The wall's own axis is the face's horizontal direction
   // (the cross product of the normal with up), so a wall at any angle has a straight grid - the old (x+y, x-y) grid was only right for walls at 45 degrees.
   vec2 ax=normalize(vec2(-n.y,n.x));float u=dot(vW.xy,ax);float fl=vW.z/3.4;vec2 gc=vec2(floor(u/2.6),floor(fl));
   float cell=fract(sin(dot(vec3(gc,floor(dot(vW.xy,vec2(.17,.31)))),vec3(12.9898,78.233,37.719)))*43758.5453),c2=fract(cell*57.31);
   // fade to the AVERAGE light when a window is smaller than ~2 pixels: far away the pattern would only flicker (that was the TV static). fwidth gives the size of one pixel in world units.
   float px=max(fwidth(u),fwidth(fl)*3.4);float sharp=1.-smoothstep(0.6,1.6,px);   // 1 near, 0 far
   float inW=smoothstep(0.12,0.2,fract(u/2.6))*(1.-smoothstep(0.78,0.86,fract(u/2.6)))*smoothstep(0.22,0.3,fract(fl))*(1.-smoothstep(0.66,0.74,fract(fl)));   // the window itself, soft edges
   float on=step(0.62,cell);vec3 wcol=vec3(1.,.82,.5)*(0.62+0.38*c2);   // warm window light, same on every map
   float avg=0.38*0.42;   // fraction of lit windows x fraction of the wall a window covers
   if(side>0.5)lit+=wcol*(on*inW*sharp+avg*(1.-sharp))*uNight*nf;
   if(uNeon>0.&&side>0.5){float nb=step(0.988,c2)*smoothstep(0.1,0.2,fract(fl))*(1.-smoothstep(0.8,0.9,fract(fl)));vec3 nc=mix(vec3(1.,.1,.6),vec3(.05,.95,1.),step(0.5,fract(cell*13.7)));lit+=nc*(nb*sharp+0.02*(1.-sharp))*0.9*uNight*nf;}}   // rare neon bands
  }
 fog=mix(fog,min(1.,fog*1.35+0.1*(1.-nf)),uNight*step(1.5,float(uMode)+0.5)*float(uMode==2));
 vec3 col=mix(lit,uSky,fog);   // c is 0..1 (RGBA8 texture and normalised byte attribute)
 if(uRetro==1)col=retro(col);o=vec4(col,1.);}`,
dvs:`#version 300 es
layout(location=0) in vec3 aPos;uniform mat4 uLP;void main(){gl_Position=uLP*vec4(aPos,1.);}`,
dfs:`#version 300 es
precision lowp float;out vec4 o;void main(){o=vec4(0.);}`,
svs:`#version 300 es
void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(p*2.-1.,0.999,1.);}`,
sfs:`#version 300 es
precision highp float;uniform vec2 uHz;uniform vec3 uSkyTop;uniform vec3 uSkyMid;uniform vec3 uSkyLow;uniform float uNight;out vec4 o;
`+GPAL+`
uniform vec3 uView;   // x: camera yaw (rad), y: pixels per radian, z: screen centre x
void main(){float y=uHz.x-gl_FragCoord.y,t=clamp(y/uHz.y,0.,1.);vec3 a=uSkyTop,b=uSkyMid,c=uSkyLow;
 vec3 col=t<0.7?mix(a,b,t/0.7):mix(b,c,(t-0.7)/0.3);
 if(uNight>0.){float az=uView.x+atan((gl_FragCoord.x-uView.z)/uView.y),el=(uHz.y-y)/uView.y;   // direction of this pixel in the world: stars stay put when the camera turns
  vec2 g=floor(vec2(az*uView.y/3.,el*uView.y/3.));float h=fract(sin(dot(g,vec2(12.9898,78.233)))*43758.5453);if(h>0.9965&&t<0.8)col+=vec3(.9)*uNight*(0.5+0.5*fract(h*97.));}if(uRetro==1)col=retro(col);o=vec4(col,1.);}`};
function glProg(gl,vs,fs){const mk=(t,s)=>{const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(x));return x};
 const p=gl.createProgram();gl.attachShader(p,mk(gl.VERTEX_SHADER,vs));gl.attachShader(p,mk(gl.FRAGMENT_SHADER,fs));gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));
 const U={};const n=gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);for(let i=0;i<n;i++){const nm=gl.getActiveUniform(p,i).name;U[nm]=gl.getUniformLocation(p,nm)}return{p,U}}
function glInit(){let gl=null;try{gl=$('gl').getContext('webgl2',{antialias:!/Mobi|Android|iPhone|iPad/i.test(navigator.userAgent),alpha:false,powerPreference:'high-performance'})   /* no MSAA on phones: on a tile GPU it costs memory bandwidth on every pixel */}catch(e){}
 if(!gl){GLWHY='trình duyệt không cấp WebGL2 (tăng tốc phần cứng tắt hoặc GPU bị chặn)';return false}
 try{const dbg=gl.getExtension('WEBGL_debug_renderer_info');GLWHY='GPU: '+(dbg?gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL):'?').slice(0,60);GLV={ok:true,gl,main:glProg(gl,GLS.vs,GLS.fs),sky:glProg(gl,GLS.svs,GLS.sfs),dp:glProg(gl,GLS.dvs,GLS.dfs),terrNear:null,terrFar:null,tex:null,houses:null,bridges:null,veg:new Map(),vehGeo:new Geo(2048),vehMesh:null,box:null,hg:new Map()};
  GLV.emptyVao=gl.createVertexArray();const ext=gl.getExtension('EXT_texture_filter_anisotropic');GLV.aniso=ext?Math.min(8,gl.getParameter(ext.MAX_TEXTURE_MAX_ANISOTROPY_EXT)):0;GLV.anisoExt=ext;glResize();return true}
 catch(e){console.log('GL init failed',e);GLWHY='lỗi shader/GPU: '+String(e.message).split('\n')[0].slice(0,90);GLV=null;return false}}
// Retro look: render at a low fixed height, let the browser scale it up with hard pixels (CSS image-rendering), and cut colours to the 16-colour palette in the shader.
let RETRO=localStorage.getItem('retro')==='1';const RETRO_H=270;
function glResize(){if(!GLV||!GLV.gl)return;const c=GLV.gl.canvas;if(RETRO){c.height=RETRO_H;c.width=Math.max(2,Math.round(RETRO_H*cv.width/cv.height))}else{c.width=cv.width;c.height=cv.height}c.style.imageRendering=RETRO?'pixelated':'auto'}
function setRetro(on){RETRO=on;localStorage.setItem('retro',on?'1':'0');glResize();$('rt').textContent='Màu: '+(on?'retro 16':'đầy đủ')}
// ---- geometry builder: interleaved 16-byte vertices (3 float position, 3 byte colour, 1 pad) ----
function Geo(cap){this.n=0;this.cap=Math.max(16,Math.ceil(cap||4096));   // always a whole number of vertices (a fractional size breaks the typed array)
 this.buf=new ArrayBuffer(this.cap*16);this.f=new Float32Array(this.buf);this.u=new Uint8ClampedArray(this.buf)}
Geo.prototype.v=function(x,y,z,c){if(this.n>=this.cap){const nb=new ArrayBuffer(Math.ceil(this.cap)*32);new Uint8Array(nb).set(new Uint8Array(this.buf));this.buf=nb;this.f=new Float32Array(nb);this.u=new Uint8ClampedArray(nb);this.cap*=2}
 const i=this.n++,j=i*4,k=i*16+12;this.f[j]=x;this.f[j+1]=y;this.f[j+2]=z;this.u[k]=c[0];this.u[k+1]=c[1];this.u[k+2]=c[2];this.u[k+3]=this.flag||0};
Geo.prototype.tri=function(a,b,c,col){this.v(a[0],a[1],a[2],col);this.v(b[0],b[1],b[2],col);this.v(c[0],c[1],c[2],col)};
Geo.prototype.quad=function(a,b,c,d,col){this.tri(a,b,c,col);this.tri(a,c,d,col)};
Geo.prototype.box=function(P,col){this.quad(P[0],P[1],P[5],P[4],col);this.quad(P[1],P[2],P[6],P[5],col);this.quad(P[2],P[3],P[7],P[6],col);this.quad(P[3],P[0],P[4],P[7],col);this.quad(P[4],P[5],P[6],P[7],col)};
function glUpload(geo,dynamic,into){const gl=GLV.gl;let m=into;if(!m){m={vao:gl.createVertexArray(),vb:gl.createBuffer(),n:0};gl.bindVertexArray(m.vao);gl.bindBuffer(gl.ARRAY_BUFFER,m.vb);
  gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,16,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,4,gl.UNSIGNED_BYTE,true,16,12)}
 gl.bindVertexArray(m.vao);gl.bindBuffer(gl.ARRAY_BUFFER,m.vb);gl.bufferData(gl.ARRAY_BUFFER,new Uint8Array(geo.buf,0,geo.n*16),dynamic?gl.DYNAMIC_DRAW:gl.STATIC_DRAW);m.n=geo.n;gl.bindVertexArray(null);return m}
function glFree(m){if(m&&GLV){GLV.gl.deleteVertexArray(m.vao);GLV.gl.deleteBuffer(m.vb)}}
function glDraw(m){if(!m||!m.n)return;const gl=GLV.gl;gl.bindVertexArray(m.vao);gl.drawArrays(gl.TRIANGLES,0,m.n)}
