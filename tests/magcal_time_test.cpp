// How long does a hand-turned calibration take with the board's real Collector + coverage rule? A synthetic hand: a random slow rotation (angular speed ~ 90 deg/s, changing smoothly), sensor at 50 Hz.
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include "../Compass.h"
using namespace mag;
static float rnd(){return (rand()/(float)RAND_MAX)*2-1;}
struct Q{float w,x,y,z;};
static Q mul(Q a,Q b){return{a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};}
static V rot(Q q,V v){Q p={0,v.x,v.y,v.z};Q qc={q.w,-q.x,-q.y,-q.z};Q r=mul(mul(q,p),qc);return{r.x,r.y,r.z};}
int main(){
  const V off={-9.8f,32.5f,-76.3f};const float R=41.0f;
  for(float speed: {90.0f,180.0f}){   // deg/s the user turns the board
    double sum=0,errSum=0;int errN=0;int runs=40;int fail=0;
    for(int r=0;r<runs;++r){
      srand(100+r);Collector col;col.reset();Q q={1,0,0,0};V axis={1,0,0};float t=0;int reach=0;float t22=-1,t24=-1;
      for(int step=0;step<50*120;++step){            // up to 120 s at 50 Hz
        t+=0.02f;
        axis=axis+V{rnd()*0.15f,rnd()*0.15f,rnd()*0.15f};axis=axis*(1/len(axis));   // the turning axis wanders
        float da=speed*0.0174533f*0.02f;Q dq={cosf(da/2),axis.x*sinf(da/2),axis.y*sinf(da/2),axis.z*sinf(da/2)};q=mul(dq,q);
        V earth={R,0,0};   // the field in the room frame, with a dip: use a general direction
        V fieldRoom=V{0.5f,0.1f,-0.86f}*R;Q qi={q.w,-q.x,-q.y,-q.z};V inBoard=rot(qi,fieldRoom);
        V raw={off.x+inBoard.x+rnd()*0.6f,off.y+inBoard.y+rnd()*0.6f,off.z+inBoard.z+rnd()*0.6f};
        col.add(raw);
        if(step%50==0&&col.n>=60){bool cell[27];int k=coverage(col.p,col.n,[](V v){return v;},cell);Cal ls;if(k>=14&&fitLS(col.p,col.n,ls)&&ls.coverage>=0.99f&&ls.roundness<0.05f){
            // the quality the user gets: direction error over fresh random directions
            double ang=0;for(int i=0;i<300;++i){V d={rnd(),rnd(),rnd()};d=d*(1.0f/len(d));V rawv=V{off.x+d.x*R,off.y+d.y*R,off.z+d.z*R};V c=calibrate(ls,rawv);double dt=(c.x*d.x+c.y*d.y+c.z*d.z)/len(c);ang+=acos(fmax(-1,fmin(1,dt)))*57.2958;}
            t22=t;errSum+=ang/300;++errN;break;}}
      }
      if(t22<0)++fail;else sum+=t22;
    }
    if(speed>=90){ if(fail!=0||errN==0||errSum/errN>1.0||sum/(runs-fail)>40){puts("FAIL: calibration too slow or too inaccurate");return 1;} }
    printf("turn speed %3.0f deg/s: a GOOD fit after %.1f s on average, direction error %.2f deg (%d of %d runs did not get there in 120 s)\n",speed,runs-fail?sum/(runs-fail):0,errN?errSum/errN:0,fail,runs);
  }
  puts("ALL OK");return 0;
}
