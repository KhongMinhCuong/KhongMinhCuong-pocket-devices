// Night City has 4584 vehicle lanes, most of them 3 m apart and parallel: drawn as separate strips they pile up into a 200k-triangle mess. glLaneDup(pts) is true when most of a lane lies within
// 5 m of a lane that was already drawn in this build (a 6 m grid remembers where strips have been), so it is skipped. The first lane of a street wins.
const LANE_SEEN=new Map();let LANE_WD=null;
function glLaneDup(pts){if(LANE_WD!==WD){LANE_SEEN.clear();LANE_WD=WD}let hit=0;for(const q of pts){const i=Math.floor(q[0]/6),j=Math.floor(q[1]/6);let f=false;for(let a=-1;a<=1&&!f;a++)for(let b=-1;b<=1;b++)if(LANE_SEEN.has((i+a)*100003+j+b)){f=true;break}if(f)hit++}
 if(hit>pts.length*0.6)return true;for(const q of pts)LANE_SEEN.set(Math.floor(q[0]/6)*100003+Math.floor(q[1]/6),1);return false}

// Roads indexed once per world by a bounding box, so building a tile looks at the few roads that touch it instead of testing all of them.
let RB_WD=null,RB=[];
function glRoadsNear(x0,y0,x1,y1){if(RB_WD!==WD){RB_WD=WD;RB=WD.roads.map(r=>{let a=1e9,b=1e9,c=-1e9,d=-1e9;for(const q of r.p){if(q[0]<a)a=q[0];if(q[0]>c)c=q[0];if(q[1]<b)b=q[1];if(q[1]>d)d=q[1]}return{r,a,b,c,d}})}
 const out=[];for(const e of RB)if(e.c>=x0&&e.a<=x1&&e.d>=y0&&e.b<=y1)out.push(e.r);return out}
