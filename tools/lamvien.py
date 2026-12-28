#!/usr/bin/env python3
"""Lam vien (the hill park behind the Ho Chi Minh monument, Lai Chau): paths that follow the CONTOURS, scattered planting, flower beds.
Run:  python3 tools/lamvien.py   (reads CityPacks/lai_chau.json, writes CityPacks/lai_chau.json back; run it from the repo root; idempotent)
Everything it adds carries the tag 'lv' so a second run removes the old output first."""
import json,math,random
P='CityPacks/lai_chau.json'
p=json.load(open(P))
G=p['grid'];half=p['half'];H=p['h'];st=2*half/(G-1)
def h(x,y):
    fx=(x+half)/st;fy=(y+half)/st;i=min(G-2,max(0,int(fx)));j=min(G-2,max(0,int(fy)));a=fx-i;b=fy-j;g=lambda ii,jj:H[jj*G+ii]
    return (g(i,j)*(1-a)+g(i+1,j)*a)*(1-b)+(g(i,j+1)*(1-a)+g(i+1,j+1)*a)*b
def pip(x,y,Q):
    c=False;j=len(Q)-1
    for i in range(len(Q)):
        xi,yi=Q[i];xj,yj=Q[j]
        if (yi>y)!=(yj>y) and x<(xj-xi)*(y-yi)/(yj-yi)+xi:c=not c
        j=i
    return c
# the park outline measured on the satellite screenshot (map metres)
OUT=[(-293,612),(-235,688),(-146,724),(-57,711),(33,671),(140,630),(247,590),(323,563),(332,523),(305,470),(256,434),(211,389),(122,371),(41,354),(-39,367),(-110,389),(-164,416),(-226,443),(-280,496),(-302,559)]
p['lamvien']={'outline':OUT}
# The ORIGINAL roads and tracks of the map are kept as they are (the contour paths and stairs of an earlier version were removed: they crossed the old tracks and looked wrong).
# This script only removes anything it added before, then plants.
p['roads']=[r for r in p['roads'] if not r.get('lv')]
# (contour paths and stairs were here: removed on purpose, see above)
PARKROADS=[r for r in p['roads'] if any(pip(q[0],q[1],OUT) for q in r['p'])]   # the map's own roads and tracks that pass through the park
# The old land areas inside the park that the first version of the map drew as "park_wood" (a dark green ground, with its own scattered trees) are turned into "park_grass": the planting below decides where the trees are,
# from the planning drawing. The dark ground was making open lawns look like woods.
def _inpark(P):return sum(1 for q in P if pip(q[0],q[1],OUT))>=len(P)*0.6
for a_ in p['land']:
    if a_['k']=='park_wood' and _inpark(a_['p']):a_['k']='park_grass'
# ---- planting, read from the PLANNING DRAWING (reference/lamvien_plan.png), registered onto the map with reference/lamvien_plan_M.npy (a 2x3 affine: plan pixel -> map pixel at 1 m/px, x origin -330, y origin 330, y up).
# Colours in the drawing: dark green = a stand of trees; light green = lawn (open, NO trees); blue-violet = flowering trees on the ridge / flower beds below; pink and yellow = flower beds; blue = the two small pools.
# Plus a row of trees on each side of the main paths. Everything else stays open. Every item = [x,y,kind,size,tint]: kind 0 round tree, 4 flowering (lilac) tree, 2 flower.
import numpy as np,cv2
IM=cv2.imread('reference/lamvien_plan.png');M=np.load('reference/lamvien_plan_M.npy');PH,PW=IM.shape[:2]
HSV=cv2.cvtColor(IM,cv2.COLOR_BGR2HSV).astype(int);HH=HSV[...,0]*2;SS=HSV[...,1]/255;VV=HSV[...,2]/255;VM=cv2.blur(VV.astype(np.float32),(5,5))
Minv=cv2.invertAffineTransform(M)
def plan_class(x,y):
    X=x+330;Y=419-(y-330)
    px,py=Minv@np.array([X,Y,1.0]);ix=int(round(px));iy=int(round(py))
    if ix<1 or iy<1 or ix>=PW-1 or iy>=PH-1:return 'out'
    h=HH[iy,ix];s_=SS[iy,ix];v=VV[iy,ix];m=VM[iy,ix]
    if s_<0.10:return 'bg'
    if 175<h<215 and s_>0.5:return 'pool'
    if 215<=h<300 and s_>0.12:return 'purple'
    if (h>=325 or h<14) and s_>0.22:return 'pink'
    if 38<h<64 and s_>0.5 and v>0.55:return 'yellow'
    if 14<=h<38 and s_>0.2:return 'path'
    if 64<=h<=175:return 'tree' if m<0.40 else 'lawn'
    return 'bg'
B=p['buildings']
def near_building(x,y,r):return any(abs(b[0]-x)<b[2]/2+r and abs(b[1]-y)<b[3]/2+r for b in B)
# a grid of the old roads inside the park, to keep the planting off them
cell=6;grid={}
for r in PARKROADS:
    for a,b in zip(r['p'],r['p'][1:]):
        n=max(1,int(math.hypot(b[0]-a[0],b[1]-a[1])/3))
        for k in range(n+1):
            q=(a[0]+(b[0]-a[0])*k/n,a[1]+(b[1]-a[1])*k/n);grid.setdefault((int(q[0]//cell),int(q[1]//cell)),[]).append((q,r['w']))
def road_gap(x,y,extra):
    for i in range(int(x//cell)-2,int(x//cell)+3):
        for j in range(int(y//cell)-2,int(y//cell)+3):
            for q,w in grid.get((i,j),()):
                if (q[0]-x)**2+(q[1]-y)**2<(w/2+extra)**2:return False
    return True
plants=[];rng=random.Random(77);nt=0;nf=0;flt=0
# trees: only where the drawing is dark green
for x0 in range(-320,350,5):
    for y0 in range(340,740,5):
        x=x0+rng.random()*5;y=y0+rng.random()*5
        if not pip(x,y,OUT) or not road_gap(x,y,2.2) or near_building(x,y,3):continue
        c=plan_class(x,y)
        if c=='tree' and rng.random()<0.8:
            wave=math.sin(x*0.11)+math.sin(y*0.13+1.3)+0.6*math.sin((x+y)*0.07)
            kind=1 if (wave>0.15) else 0
            plants.append([round(x,1),round(y,1),kind,round(5+5*rng.random(),1),round(rng.random(),2)]);nt+=1
        elif c=='purple' and h(x,y)>50 and rng.random()<0.45:
            plants.append([round(x,1),round(y,1),4,round(5+4*rng.random(),1),round(rng.random(),2)]);nt+=1;flt+=1
# avenues: a row of trees on both sides of every main path (width 5 or more) of the old map that crosses the park
for r in PARKROADS:
    if r['w']<5:continue
    pts=r['p']
    for a,b in zip(pts,pts[1:]):
        L=math.hypot(b[0]-a[0],b[1]-a[1])
        if L<4:continue
        nx=-(b[1]-a[1])/L;ny=(b[0]-a[0])/L
        for k in range(int(L/9)):
            t=(k+0.5)*9/L
            for side in(-1,1):
                x=a[0]+(b[0]-a[0])*t+nx*(r['w']/2+3.2)*side;y=a[1]+(b[1]-a[1])*t+ny*(r['w']/2+3.2)*side
                if pip(x,y,OUT) and not near_building(x,y,3) and road_gap(x,y,2.0):
                    plants.append([round(x,1),round(y,1),(1 if (k&1) else 0),round(6+3*rng.random(),1),round(rng.random(),2)]);nt+=1
# flowers: where the drawing is purple (below the ridge), pink or yellow
PAL={'purple':0,'pink':1,'yellow':2}
for x0 in range(-320,350,2):
    for y0 in range(340,740,2):
        x=x0+rng.random()*2;y=y0+rng.random()*2
        if not pip(x,y,OUT):continue
        c=plan_class(x,y)
        if c not in PAL or (c=='purple' and h(x,y)>50):continue
        if rng.random()>0.5 or not road_gap(x,y,1.4) or near_building(x,y,2):continue
        plants.append([round(x,1),round(y,1),2,round(1.5+1.0*rng.random(),2),PAL[c]+round(rng.random()*0.08,3)]);nf+=1
# a few white / orange flowers on the lawn beside the paths
for r in PARKROADS:
    if r['w']<3:continue
    for a,b in zip(r['p'],r['p'][1:]):
        L=math.hypot(b[0]-a[0],b[1]-a[1])
        if L<1:continue
        nx=-(b[1]-a[1])/L;ny=(b[0]-a[0])/L
        for k in range(max(1,int(L/8))):
            if rng.random()>0.45:continue
            t=rng.random();side=rng.choice((-1,1));off=r['w']/2+1.2+rng.random()*1.2
            x=a[0]+(b[0]-a[0])*t+nx*off*side;y=a[1]+(b[1]-a[1])*t+ny*off*side
            if not pip(x,y,OUT) or near_building(x,y,2) or plan_class(x,y)=='tree':continue
            plants.append([round(x,1),round(y,1),2,round(1.3+0.8*rng.random(),2),float(3+(k&1))+round(rng.random()*0.08,3)]);nf+=1
print('trees %d (%d flowering), flower plants %d, total %d'%(nt,flt,nf,len(plants)))
p['lvplants']=plants
json.dump(p,open(P,'w'),separators=(',',':'),ensure_ascii=False)
