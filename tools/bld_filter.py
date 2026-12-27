"""The page (GamePage.h, makeRealWorld) does NOT draw a building when any of 9 points of its footprint (grown by 1 m) lies in a lake, within 2 m of a river, or within 0.5 m of a road's edge.
The board's collision boxes must follow exactly the same rule, or the drone hits buildings nobody can see. keep(pack) returns the building rows that the page draws."""
import math
def _dseg(x,y,a):
    ax,ay,bx,by=a;dx,dy=bx-ax,by-ay;l2=dx*dx+dy*dy;t=((x-ax)*dx+(y-ay)*dy)/l2 if l2 else 0;t=max(0,min(1,t));return math.hypot(x-(ax+dx*t),y-(ay+dy*t))
class _Net:
    def __init__(s,lines,CELL=40):
        s.CELL=CELL;s.g={}
        for pts,w in lines:
            for k in range(len(pts)-1):
                a=(pts[k][0],pts[k][1],pts[k+1][0],pts[k+1][1]);x0=min(a[0],a[2])-w;x1=max(a[0],a[2])+w;y0=min(a[1],a[3])-w;y1=max(a[1],a[3])+w
                for i in range(int(x0//CELL),int(x1//CELL)+1):
                    for j in range(int(y0//CELL),int(y1//CELL)+1):s.g.setdefault((i,j),[]).append((a,w))
    def d(s,x,y):   # distance to the nearest edge of any line (its half width already subtracted), like roadD()/riverD() in the page
        best=1e9
        for a,w in s.g.get((int(x//s.CELL),int(y//s.CELL)),()):best=min(best,_dseg(x,y,a)-w*0.5)
        return best
def _pip(x,y,P):
    c=False;j=len(P)-1
    for i in range(len(P)):
        a,b=P[i],P[j]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:c=not c
        j=i
    return c
def keep(p):
    roads=_Net([(r['p'],r['w']) for r in p.get('roads',[])]);rivers=_Net([(r['p'],r['w']) for r in p.get('rivers',[])]);lakes=[l['p'] for l in p.get('lakes',[])]
    out=[]
    for b in p['buildings']:
        x,y,w,d,rot=b[0],b[1],b[2],b[3],b[4];c,s=math.cos(rot),math.sin(rot);hw,hd=w/2+1,d/2+1;ok=True
        for qx,qy in((0,0),(-hw,-hd),(hw,-hd),(hw,hd),(-hw,hd),(0,-hd),(0,hd),(-hw,0),(hw,0)):
            px,py=x+qx*c-qy*s,y+qx*s+qy*c
            if any(_pip(px,py,L) for L in lakes) or rivers.d(px,py)<2 or roads.d(px,py)<0.5:ok=False;break
        if ok:out.append(b)
    return out
