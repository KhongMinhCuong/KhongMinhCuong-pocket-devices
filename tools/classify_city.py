#!/usr/bin/env python3
"""Give every building in a city pack an architectural TYPE, from open data only. Usage: python3 tools/classify_city.py lai_chau_1km
   Output: adds pack['buildings'][i][6] = type id, and pack['landmarks']. Types (see TYPES below) change the model drawn by the web page.
   Rules are heuristics from footprint shape and from distance to main roads / landmarks, NOT surveyed building data: see the notes in the printout."""
import sys,json,math,collections
TYPES=['house','row','shop','big','small','public','stilt']   # 0 detached house, 1 tube/row house (narrow, deep), 2 shophouse on a main road, 3 large hall/block, 4 shed/outbuilding, 5 public building (landmark), 6 stilt house
slug=sys.argv[1];p=json.load(open(f'CityPacks/{slug}.json'))
LM=[l for l in (p.get('landmarks') or []) if not l.get('plan')]
# ---- optional plan read from reference screenshots (tools/lai_chau_plan.py): zones decide the building type and storeys, named landmarks replace guesses ----
ZN=[];PLAN=None
try:
    PLAN=json.load(open('reference/lai_chau_plan.json'))
    R=6378137.0;la0,lo0=p['lat'],p['lon']
    xy=lambda ll:((math.radians(ll[1]-lo0))*R*math.cos(math.radians(la0)),math.radians(ll[0]-la0)*R)
    for z in PLAN['zones']:ZN.append({**z,'poly':[xy(q) for q in z['latlon']]})
    for l in PLAN['landmarks']:
        x,y=xy(l['latlon'])
        if abs(x)<540 and abs(y)<540 and not any(m.get('name')==l['name'] for m in LM):LM.append({'x':round(x),'y':round(y),'k':{'admin':'civic','hotel':'hotel','school':'school','hospital':'civic','market':'civic','station':'civic','plaza':'civic','monument':'civic'}.get(l['kind'],'civic'),'name':l['name'],'lv':max(1,l['floors']),'plan':1})
    print('plan loaded:',len(ZN),'zones;',sum(1 for l in LM if l.get('plan')),'landmarks inside the pack')
except FileNotFoundError:print('no reference/lai_chau_plan.json: using shape rules only')
def inpoly(x,y,P):
    c=False
    for i in range(len(P)):
        a=P[i];b=P[i-1]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:c=not c
    return c
def zone_at(x,y):
    for z in ZN:
        if inpoly(x,y,z['poly']):return z
    return None
def dseg(x,y,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1];l2=dx*dx+dy*dy;t=0 if not l2 else max(0,min(1,((x-a[0])*dx+(y-a[1])*dy)/l2));return math.hypot(x-(a[0]+dx*t),y-(a[1]+dy*t))
main=[r for r in p['roads'] if r['w']>=6]
def road_d(x,y,rs):
    m=1e9
    for r in rs:
        q=r['p']
        for i in range(len(q)-1):
            if abs((q[i][0]+q[i+1][0])/2-x)<250 and abs((q[i][1]+q[i+1][1])/2-y)<250:m=min(m,dseg(x,y,q[i],q[i+1])-r['w']/2)
    return m
out=[]
# density: houses within 60 m (an urban/rural indicator)
import bisect
B=p['buildings'];grid=collections.defaultdict(list)
for i,b in enumerate(B):grid[(int(b[0]//60),int(b[1]//60))].append(i)
def dens(b):
    gx,gy=int(b[0]//60),int(b[1]//60);c=0
    for i in(-1,0,1):
        for j in(-1,0,1):
            for k in grid[(gx+i,gy+j)]:
                if math.hypot(B[k][0]-b[0],B[k][1]-b[1])<60:c+=1
    return c
keep=[];hs=[0]*len(TYPES);dropped=0
for i,b in enumerate(B):
    x,y,w,d,rot,lv=b[:6];a=w*d;nar,deep=sorted([w,d]);ratio=deep/max(nar,0.1)
    land=[l for l in LM if math.hypot(l['x']-x,l['y']-y)<30+max(w,d)/2]
    zn=zone_at(x,y);zk=zn['kind'] if zn else None;fl=None
    if land:t=5;fl=land[0].get('lv')
    elif zk in ('open','forest'):dropped+=1;continue                       # a park or forest: no building (satellite footprints there are mostly sheds or errors)
    elif a>=400:t=3
    elif a<28:t=4
    else:
        dm=road_d(x,y,main);dn=dens(b)
        if zk=='tube' and nar<=9:t=1;fl=zn['floors']
        elif zk=='block' and a>=60:t=3 if a>=300 else 0;fl=zn['floors']
        elif zk=='house':t=0;fl=zn['floors']
        elif nar<=6.5 and ratio>=1.9 and dn>=14:t=1                         # no plan here: narrow and deep in a dense block = tube house
        elif dm<14 and dn>=10 and a>=40:t=2                                 # fronting a main road in a built-up area: shophouse
        else:t=0
        # ponytail: no stilt houses (type 6) in the town map: Lai Chau city is built of masonry. Add a rule for a village map, where Thai stilt houses are real.
    if fl:   # storeys inside the zone's range, varied by the building (a stable pseudo-random from its position)
        lo,hi=(fl if isinstance(fl,list) else [fl,fl]);r=((int(x)*73856093^int(y)*19349663)&0xffff)/65535.0;b[5]=max(1,round(lo+(hi-lo)*r))
    hs[t]+=1;b[6:]=[t];keep.append(b)
p['buildings']=keep
json.dump(p,open(f'CityPacks/{slug}.json','w'),separators=(',',':'))
print('dropped inside parks/forest:',dropped);print({TYPES[i]:hs[i] for i in range(len(TYPES))})
