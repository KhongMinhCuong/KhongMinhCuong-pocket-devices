// ---- Per-frame: sky, terrain textured by the position-based colour atlas, static meshes, vehicles. One depth test decides every pixel. ----
// The ground colour atlas: one texel per 9 m lattice cell over the near area, drawn from the same latColour() as before, so colours stay stable.
function glBuildAtlas(){if(glBig()){GLV.atlas=null;return}const gl=GLV.gl,P=glParams(),nh=P.nh,N=Math.round(2*nh/9),data=new Uint8Array(N*N*4);
 for(let j=0;j<N;j++)for(let i=0;i<N;i++){const c=latColour(Math.floor(-nh/9)+i,Math.floor(-nh/9)+j),k=(j*N+i)*4;data[k]=c[0];data[k+1]=c[1];data[k+2]=c[2];data[k+3]=255}
 // Road cells take the colour of their non-road neighbours: the road itself is a real strip drawn on top, so square road-coloured cells would only make stair-stepped edges.
 {const x0=Math.floor(-nh/9),zr=new Uint8Array(N*N);for(let j=0;j<N;j++)for(let i=0;i<N;i++){const cx=(x0+i+0.5)*9,cy=(x0+j+0.5)*9;zr[j*N+i]=WD.zoneAt(cx,cy)===1?1:0}
  for(let j=0;j<N;j++)for(let i=0;i<N;i++){if(!zr[j*N+i])continue;let r=0,g=0,b=0,c=0;for(let R=1;R<=3&&!c;R++)for(let dj=-R;dj<=R;dj++)for(let di=-R;di<=R;di++){const ii=i+di,jj=j+dj;if(ii<0||jj<0||ii>=N||jj>=N||zr[jj*N+ii])continue;const k=(jj*N+ii)*4;r+=data[k];g+=data[k+1];b+=data[k+2];c++}
   if(c){const k=(j*N+i)*4;data[k]=r/c;data[k+1]=g/c;data[k+2]=b/c}}}
 if(GLV.tex)gl.deleteTexture(GLV.tex);const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,N,N,0,gl.RGBA,gl.UNSIGNED_BYTE,data);gl.generateMipmap(gl.TEXTURE_2D);
 gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
 if(GLV.anisoExt)gl.texParameterf(gl.TEXTURE_2D,GLV.anisoExt.TEXTURE_MAX_ANISOTROPY_EXT,GLV.aniso);GLV.tex=t;GLV.atlas={x0:Math.floor(-nh/9)*9,y0:Math.floor(-nh/9)*9,N}}
function glBuildWorld(){if(!GLV)return;glClearTiles();for(const m of['near','far','objs','lin','lamps','ads','pools','sea'])if(GLV[m]){glFree(GLV[m]);GLV[m]=null}
 glBuildTerrain();GLV.sea=glSeaMesh();if(glBig()){glBuildFar();return}glBuildAtlas();const lg=new Geo(60000);glLinear(lg);GLV.lin=glUpload(lg,false);glBuildObjects()}
function glRender(d,now,W0,H0){dayUpdate(now);if(!GLV||!(GLV.near||TILE_FAR))return false;if(glBig())glTileUpdate(d);const gl=GLV.gl,U=GLV.main.U,W=gl.canvas.width,H=gl.canvas.height;gl.viewport(0,0,W,H);gl.clearColor(DAYC.low[0],DAYC.low[1],DAYC.low[2],1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.enable(gl.CULL_FACE);gl.disable(gl.CULL_FACE);
 const sky=GLV.sky;gl.depthMask(false);gl.useProgram(sky.p);const hz=H*CYF-H*0.9*Math.tan(TILT);gl.bindVertexArray(GLV.emptyVao);gl.uniform1i(sky.U.uRetro,RETRO?1:0);gl.uniform2f(sky.U.uHz,H,Math.max(1,hz));gl.uniform3fv(sky.U.uSkyTop,DAYC.top);gl.uniform3fv(sky.U.uSkyMid,DAYC.mid);gl.uniform3fv(sky.U.uSkyLow,DAYC.low);gl.uniform1f(sky.U.uNight,DAYC.night);gl.drawArrays(gl.TRIANGLES,0,3);gl.depthMask(true);
 gl.useProgram(GLV.main.p);const cs=Math.cos(-cam.yaw),sn=Math.sin(-cam.yaw),CT=Math.cos(TILT),ST=Math.sin(TILT),f=0.9;   // same camera as the 2D renderer
 gl.uniform3f(U.uCam,cam.x,cam.y,cam.z);gl.uniform4f(U.uRot,cs,sn,CT,ST);
 // screen y = H*CYF - q1/q2*f*H  ->  clip y = (-2*f*q1 ... ) expressed with uProj: x: 2*f*H/W ; clip.y = -2*f*q1/ (1) + (1-2*CYF)*q2
 const aspectX=2*f*H/W,Yoff=1-2*CYF,nr=0.3,fr=14000;   // clip.x = aspectX*rx ; clip.y = 1.8*q1 + Yoff*q2 (see the vertex shader)
 gl.uniform4f(U.uProj,aspectX,Yoff,(fr+nr)/(fr-nr),-2*fr*nr/(fr-nr));gl.uniform3fv(U.uSky,DAYC.low);gl.uniform3fv(U.uLight,DAYC.light);gl.uniform1f(U.uNight,DAYC.night);gl.uniform1f(U.uNeon,WD.cyber?1:0);gl.uniform1i(U.uRetro,RETRO?1:0);
 const a=GLV.atlas;if(a){gl.uniform4f(U.uBox,a.x0,a.y0,1/(a.N*9),1/(a.N*9));gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,GLV.tex);gl.uniform1i(U.uTex,0)}
 if(glBig()){gl.uniform1i(U.uMode,1);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(2,2);glDraw(TILE_FAR);gl.polygonOffset(1,1);for(const T of TILES.values())glDraw(T.ground);
  gl.polygonOffset(-1,-1);for(const T of TILES.values())glDraw(T.lin);gl.disable(gl.POLYGON_OFFSET_FILL);gl.uniform1i(U.uMode,2);for(const T of TILES.values())glDraw(T.objs);gl.uniform1i(U.uMode,2);if(DAYC.night>0.02){gl.uniform1i(U.uMode,3);for(const T of TILES.values()){if(T.lamps)glDraw(T.lamps)}gl.uniform1i(U.uMode,4);for(const T of TILES.values())if(T.ads)glDraw(T.ads);gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);gl.uniform1i(U.uMode,5);for(const T of TILES.values())if(T.pools)glDraw(T.pools);gl.depthMask(true);gl.disable(gl.BLEND);}else if(true){gl.uniform1i(U.uMode,2);for(const T of TILES.values())if(T.ads)glDraw(T.ads)}}
 else{gl.uniform1i(U.uMode,1);gl.enable(gl.POLYGON_OFFSET_FILL);gl.polygonOffset(2,2);glDraw(GLV.far);
 gl.uniform1i(U.uMode,0);gl.polygonOffset(1,1);glDraw(GLV.near);
 gl.uniform1i(U.uMode,1);gl.polygonOffset(-1,-1);glDraw(GLV.lin);gl.disable(gl.POLYGON_OFFSET_FILL);
 gl.uniform1i(U.uMode,2);glDraw(GLV.objs);if(DAYC.night>0.02){gl.uniform1i(U.uMode,3);if(GLV.lamps)glDraw(GLV.lamps);if(GLV.ads){gl.uniform1i(U.uMode,4);glDraw(GLV.ads)}gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE);gl.depthMask(false);gl.uniform1i(U.uMode,5);if(GLV.pools)glDraw(GLV.pools);gl.depthMask(true);gl.disable(gl.BLEND);}else if(GLV.ads){gl.uniform1i(U.uMode,2);glDraw(GLV.ads)}}
 if(GLV.sea){gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);gl.uniform1i(U.uMode,6);glDraw(GLV.sea);gl.depthMask(true);gl.disable(gl.BLEND)}
 const g2=GLV.vehGeo;g2.n=0;const ts=playT/1000;for(let i=0;i<WD.VEHICLES;i++)glVehicle(g2,WD.vehicleAt(i,ts));GLV.vehMesh=glUpload(g2,true,GLV.vehMesh);glDraw(GLV.vehMesh);
 return true}
