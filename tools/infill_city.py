#!/usr/bin/env python3
"""Fill the dense urban zones of a city pack with extra tube / row houses so the built-up share looks like the real town. Satellite footprints are far from complete
   in Lai Chau (about 7% roof cover where the screenshots show 35-40%). Usage: python3 tools/infill_city.py lai_chau   (after apply_plan.py, before classify_city.py)
   Rule: inside each plan zone of kind 'tube' (or 'block'), walk every street segment; on each side lay narrow plots (3.8-5.5 m wide, 11-17 m deep) back to back, skipping
   water, roads, existing footprints, sites, parks and slopes over 25 degrees. The result is deterministic (seeded by position), so re-running gives the same town."""
import sys,json,math
slug=sys.argv[1];target=float(sys.argv[2]) if len(sys.argv)>2 else 0.32   # target roof share inside tube zones
p=json.load(open(f'CityPacks/{slug}.json'));plan=json.load(open('reference/lai_chau_plan.json'))
R=6378137.0;la0,lo0=p['lat'],p['lon'];half=p['half']
xy=lambda ll:(math.radians(ll[1]-lo0)*R*math.cos(math.radians(la0)),math.radians(ll[0]-la0)*R)
def hash2(a,b,s=1):
    h=(a*374761393+b*668265263+s*2246822519)&0xffffffff;h=((h^(h>>13))*1274126177)&0xffffffff;return ((h^(h>>16))&0xffffff)/16777215
def inpoly(x,y,P):
    c=False
    for i in range(len(P)):
        a=P[i];b=P[i-1]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:c=not c
    return c
zones=[{**z,'poly':[xy(q) for q in z['latlon']]} for z in plan['zones'] if z['kind'] in('tube','block')]
G=p['grid'];H=p['h'];step=2*half/(G-1)
def hh(x,y):
    gx=max(0,min(G-1.001,(x+half)/step));gy=max(0,min(G-1.001,(y+half)/step));i=int(gx);j=int(gy);fx=gx-i;fy=gy-j
    return H[j*G+i]*(1-fx)*(1-fy)+H[j*G+i+1]*fx*(1-fy)+H[(j+1)*G+i]*(1-fx)*fy+H[(j+1)*G+i+1]*fx*fy
def slope(x,y):return math.hypot(hh(x+6,y)-hh(x-6,y),hh(x,y+6)-hh(x,y-6))/12
lakes=[(min(q[0] for q in L['p']),max(q[0] for q in L['p']),min(q[1] for q in L['p']),max(q[1] for q in L['p']),L['p']) for L in p['lakes']]
def in_lake(x,y,m=6):
    for x0,x1,y0,y1,P in lakes:
        if x0-m<=x<=x1+m and y0-m<=y<=y1+m and (inpoly(x,y,P) or any(math.hypot(x-q[0],y-q[1])<m for q in P)):return True
    return False
land=[l for l in p['land'] if l['k'] in('park_wood','park_grass','park_bare','park_terrace','plaza','forest','wood','grass')]
land=[{**l,'bb':(min(q[0] for q in l['p']),max(q[0] for q in l['p']),min(q[1] for q in l['p']),max(q[1] for q in l['p']))} for l in land]
def in_land(x,y):
    for l in land:
        b=l['bb']
        if b[0]<=x<=b[1] and b[2]<=y<=b[3] and inpoly(x,y,l['p']):return True
    return False
sites=[[(q[0],q[1]) for q in g['outer']] for g in p.get('siteground',[]) if g['k']=='track']+[g['p'] for g in p.get('siteground',[]) if g['k'] in('plaza_tiles','paving','garden','field','court')]
clr=[]
for st in plan.get('sites',[]):
    for c in st['clear']:clr.append([xy(q) for q in c])
def in_site(x,y):
    return any(inpoly(x,y,P) for P in sites) or any(inpoly(x,y,P) for P in clr)
# spatial index of existing footprints (rotated rectangles approximated by circles) and roads
cell=20;occ={}
def mark(x,y,r):
    for i in range(int((x-r)//cell),int((x+r)//cell)+1):
        for j in range(int((y-r)//cell),int((y+r)//cell)+1):occ.setdefault((i,j),[]).append((x,y,r))
for b in p['buildings']:mark(b[0],b[1],max(b[2],b[3])*0.5)
def occupied(x,y,r):
    for i in range(int((x-r)//cell),int((x+r)//cell)+1):
        for j in range(int((y-r)//cell),int((y+r)//cell)+1):
            for (a,b,rr) in occ.get((i,j),[]):
                if math.hypot(x-a,y-b)<r+rr:return True
    return False
roads=[(r['w'],r['p']) for r in p['roads']]
def dseg(x,y,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1];l2=dx*dx+dy*dy;t=0 if not l2 else max(0,min(1,((x-a[0])*dx+(y-a[1])*dy)/l2));return math.hypot(x-(a[0]+dx*t),y-(a[1]+dy*t))
rg={}
for w,P in roads:
    for i in range(len(P)-1):
        for ci in range(int(min(P[i][0],P[i+1][0])//cell)-1,int(max(P[i][0],P[i+1][0])//cell)+2):
            for cj in range(int(min(P[i][1],P[i+1][1])//cell)-1,int(max(P[i][1],P[i+1][1])//cell)+2):rg.setdefault((ci,cj),[]).append((w,P[i],P[i+1]))
def road_clear(x,y,hw):   # distance from the carriageway edge
    m=1e9
    for i in(-1,0,1):
        for j in(-1,0,1):
            for w,a,b in rg.get((int(x//cell)+i,int(y//cell)+j),[]):m=min(m,dseg(x,y,a,b)-w/2)
    return m
new=[];tube_area=0;built=0
for z in zones:
    P=z['poly'];xs=[q[0] for q in P];ys=[q[1] for q in P]
    fl=z['floors']
    # walk every road segment crossing the zone; plots on both sides
    for w,R_ in roads:
        if w<3 or w>8:continue
        for i in range(len(R_)-1):
            a,b=R_[i],R_[i+1];L=math.hypot(b[0]-a[0],b[1]-a[1])
            if L<3:continue
            ux,uy=(b[0]-a[0])/L,(b[1]-a[1])/L;nx,ny=-uy,ux;rot=math.atan2(uy,ux)
            t=0.0
            while t<L:
                pw=3.8+1.7*hash2(int(a[0]*3+t),int(a[1]*3),5);t+=pw
                cx_=a[0]+ux*(t-pw/2);cy_=a[1]+uy*(t-pw/2)
                for side in(1,-1):
                    dp=11+6*hash2(int(cx_),int(cy_)+side,7)
                    off=w/2+2.2+dp/2   # a 2 m verge / pavement, then the plot
                    x=cx_+nx*off*side;y=cy_+ny*off*side
                    if not inpoly(x,y,P):continue
                    if abs(x)>half-40 or abs(y)>half-40:continue
                    if hash2(int(x),int(y),9)<0.12:continue            # some empty plots, courtyards
                    if in_lake(x,y) or in_land(x,y) or in_site(x,y) or slope(x,y)>0.42:continue
                    if road_clear(x,y,0)<dp*0.45:continue              # not on another street
                    if occupied(x,y,min(pw,dp)*0.30):continue
                    rr=hash2(int(x*2),int(y*2),11);lv=int(round(fl[0]+(fl[1]-fl[0])*rr))
                    new.append([round(x),round(y),round(pw,1),round(dp,1),round(rot+(0 if side==1 else math.pi),2),max(1,lv)]);mark(x,y,min(pw,dp)*0.5);built+=1
    tube_area+=0
print(f'{slug}: added {len(new)} infill houses; total buildings {len(p["buildings"])+len(new)}')
p['buildings']=p['buildings']+new
# ---- final clean-up of ALL buildings (satellite + infill): drop any that touch water, sit on a road, or overlap an earlier one ----
def corners(b):
    x,y,w,d,r=b[:5];c,sn=math.cos(r),math.sin(r);return [(x+u*c-v*sn,y+u*sn+v*c) for u,v in((-w/2,-d/2),(w/2,-d/2),(w/2,d/2),(-w/2,d/2),(0,0))]
keep=[];grid2={};drop_w=drop_r=drop_o=0
def sat_overlap(A,B):   # separating-axis test of two rotated rectangles, shrunk by 0.35 m so neighbours may touch
    def ax(b):c,sn=math.cos(b[4]),math.sin(b[4]);return [(c,sn),(-sn,c)]
    def cr(b):x,y,w,d=b[0],b[1],b[2]-0.7,b[3]-0.7;c,sn=math.cos(b[4]),math.sin(b[4]);return [(x+u*c-v*sn,y+u*sn+v*c) for u,v in((-w/2,-d/2),(w/2,-d/2),(w/2,d/2),(-w/2,d/2))]
    for axis in ax(A)+ax(B):
        pa=[q[0]*axis[0]+q[1]*axis[1] for q in cr(A)];pb=[q[0]*axis[0]+q[1]*axis[1] for q in cr(B)]
        if max(pa)<=min(pb) or max(pb)<=min(pa):return False
    return True
for b in sorted(p['buildings'],key=lambda b:-(b[2]*b[3])):
    pts=corners(b)
    if any(in_lake(x,y,2) for x,y in pts):drop_w+=1;continue
    if min(road_clear(x,y,0) for x,y in pts)<0.4:drop_r+=1;continue
    rad=math.hypot(b[2],b[3])/2;clash=False
    for i in range(int((b[0]-rad)//cell),int((b[0]+rad)//cell)+1):
        for j in range(int((b[1]-rad)//cell),int((b[1]+rad)//cell)+1):
            for o in grid2.get((i,j),[]):
                if math.hypot(b[0]-o[0],b[1]-o[1])<rad+math.hypot(o[2],o[3])/2 and sat_overlap(b,o):clash=True;break
            if clash:break
        if clash:break
    if clash:drop_o+=1;continue
    for i in range(int((b[0]-rad)//cell),int((b[0]+rad)//cell)+1):
        for j in range(int((b[1]-rad)//cell),int((b[1]+rad)//cell)+1):grid2.setdefault((i,j),[]).append(b)
    keep.append(b)
print(f'clean-up: removed {drop_w} in water, {drop_r} on roads, {drop_o} overlapping; kept {len(keep)}')
p['buildings']=keep
roof=sum(b[2]*b[3] for b in p['buildings']);print('roof area %.1f ha (%.1f%% of %.2f km2)'%(roof/1e4,100*roof/(2*half*2*half),(2*half/1000)**2))
json.dump(p,open(f'CityPacks/{slug}.json','w'),separators=(',',':'))
