// ---- Night City LED billboards: 8 pictures of 64x32 pixels drawn from code (original pixel art), baked into 32x16 colour blocks (AD_PIX). A billboard is a grid of those blocks on a tower face,
// drawn emissive at night. No texture is used. ----
const AD_W=64,AD_H=32,AD_N=8;
function adDraw(g,i){const rnd=(n)=>{let x=(i*7919+n*104729)>>>0;x=Math.imul(x^(x>>>15),2246822519)>>>0;return((x^(x>>>13))>>>0)/4294967295};
 const pal=[['#ff2d95','#1a0033','#22e5ff'],['#ffd23f','#2a0a4a','#ff4fd8'],['#2cffb0','#001f3a','#ff9f1c'],['#8a5cff','#12002b','#ffee58'],['#ff5252','#10101e','#4dd0e1'],['#22e5ff','#240046','#ff2d95'],['#ffa726','#1b0033','#7cff6b'],['#e040fb','#001a33','#fff176']][i];
 const [A,B,C]=pal;g.fillStyle=B;g.fillRect(0,0,AD_W,AD_H);
 const px=(x,y,w=1,h=1,c=A)=>{g.fillStyle=c;g.fillRect(x|0,y|0,w,h)};
 for(let y=0;y<AD_H;y+=2)px(0,y,AD_W,1,'#00000033');   // scan lines
 if(i===0){for(let k=0;k<7;k++)px(6+k*8,22-((k*5)%9),5,10+(k*5)%9,k&1?A:C);px(4,26,56,2,'#ffffff');}                          // bar chart: "stocks to the moon"
 else if(i===1){px(18,6,28,20,A);px(22,11,5,5,B);px(37,11,5,5,B);px(24,20,16,2,B);px(22,18,3,2,B);px(39,18,3,2,B);}              // big smiley
 else if(i===2){for(let k=0;k<6;k++)px(4+k*10,4+Math.sin(k)*3+8,8,8,k&1?A:C);px(4,24,56,3,C);}                                  // noodle bowl dots
 else if(i===3){px(8,4,48,3,A);px(8,10,34,3,C);px(8,16,44,3,A);px(8,22,22,3,C);}                                                // text lines (news ticker)
 else if(i===4){px(24,4,16,16,A);px(20,8,24,10,A);px(26,10,4,4,B);px(34,10,4,4,B);px(28,16,8,2,B);px(12,22,40,4,C);}              // robot head
 else if(i===5){for(let k=0;k<64;k++)px(k,16+Math.sin(k*0.35)*9,1,2,A);for(let k=0;k<64;k+=3)px(k,16+Math.sin(k*0.35+2)*7,1,2,C);}   // sound wave
 else if(i===6){px(10,6,44,20,A);px(14,10,36,12,B);for(let k=0;k<5;k++)px(16+k*7,12,5,8,k%2?C:A);}                                 // 'cassette'
 else{for(let k=0;k<14;k++)px((rnd(k)*60)|0,(rnd(k+40)*28)|0,3,3,k&1?A:C);px(20,12,24,8,A);px(22,14,20,4,B);}                    // glitch
 for(let k=0;k<4;k++)px((rnd(k+90)*64)|0,(rnd(k+97)*32)|0,(rnd(k+3)*20+8)|0,1,'#ffffff55')}   // glitch streaks
const AD_PIX=[];
function adBake(){for(let i=0;i<AD_N;i++){const t=document.createElement('canvas');t.width=AD_W;t.height=AD_H;const g=t.getContext('2d');adDraw(g,i);const d=g.getImageData(0,0,AD_W,AD_H).data,out=[];
  for(let j=0;j<16;j++)for(let x=0;x<32;x++){let r=0,gg=0,b=0;for(let a=0;a<2;a++)for(let c=0;c<2;c++){const k=((j*2+a)*AD_W+x*2+c)*4;r+=d[k];gg+=d[k+1];b+=d[k+2]}out.push([r>>2,gg>>2,b>>2])}AD_PIX[i]=out}}
adBake();
// Optional: your own pictures. Put ads/0.png .. ads/7.png next to the page (any size, they are shrunk to 64x32, then to the 32x16 blocks the billboards use). They replace the built-in ones
// and the world is rebuilt once they have loaded.
function adLoadUser(){let left=0;for(let i=0;i<AD_N;i++){const im=new Image();left++;im.onload=()=>{const t=document.createElement('canvas');t.width=AD_W;t.height=AD_H;const g=t.getContext('2d');g.imageSmoothingEnabled=true;g.imageSmoothingQuality='low';g.drawImage(im,0,0,AD_W,AD_H);
   const d=g.getImageData(0,0,AD_W,AD_H).data,out=[];for(let j=0;j<16;j++)for(let x=0;x<32;x++){let r=0,gg=0,b=0;for(let a=0;a<2;a++)for(let c=0;c<2;c++){const k=((j*2+a)*AD_W+x*2+c)*4;r+=d[k];gg+=d[k+1];b+=d[k+2]}out.push([r>>2,gg>>2,b>>2])}
   AD_PIX[i]=out;if(typeof glBuildWorld==='function'&&WD&&WD.cyber)glBuildWorld()};im.onerror=()=>{};im.src='ads/'+i+'.png'}}
