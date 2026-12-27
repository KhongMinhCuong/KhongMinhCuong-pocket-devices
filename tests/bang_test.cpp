// synth: a burst requested -> the first 0.5 s are loud and then decay; 4 overlapping bursts do not clip; silence when no burst
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cassert>
#include <algorithm>
#include <cstdlib>
#include "../Audio.h"
int main(){au::Synth sy;sy.rate=24000;au::Mix m;int16_t b[240];
 auto peak=[&](int blocks){int pk=0;for(int k=0;k<blocks;k++){sy.render(m,1.0f,b,240);for(int i=0;i<240;i++)pk=std::max(pk,(int)std::abs(b[i]));}return pk;};
 int quiet=peak(20);printf("idle peak %d\n",quiet);assert(quiet<400);
 sy.bangReq[0]=1.0f;int first=peak(4);printf("first 40 ms of a bang: peak %d\n",first);assert(first>6000);
 int mid=peak(40);printf("next 0.4 s: peak %d\n",mid);
 int late=peak(240);printf("1 s later: peak %d\n",late);
 for(int k=0;k<200;k++)peak(1);   // let it die
 int after=peak(50);printf("long after: peak %d\n",after);assert(after<1500);
 for(int k=0;k<4;k++)sy.bangReq[k]=1.0f;int four=peak(10);printf("4 bangs at once: peak %d (int16 max 32767)\n",four);assert(four<32000);
 puts("ALL OK");}
