#!/usr/bin/env python3
"""Merge what was read from the reference screenshots (reference/lai_chau_plan.json) into a city pack: park woods / grass / bare earth / tree rows / paved plazas
   as 'land' areas and 'treerows', so the web page draws them. Roads, lakes and buildings keep coming from OpenStreetMap + satellite data.
   Usage: python3 tools/apply_plan.py lai_chau_civic     (run AFTER tools/build_city.py, BEFORE tools/classify_city.py)"""
import sys,json,math
slug=sys.argv[1];p=json.load(open(f'CityPacks/{slug}.json'));plan=json.load(open('reference/lai_chau_plan.json'));lv=plan['lamvien']
R=6378137.0;la0,lo0=p['lat'],p['lon'];xy=lambda q:[round(math.radians(q[1]-lo0)*R*math.cos(math.radians(la0))),round(math.radians(q[0]-la0)*R)]
p['land']=[l for l in p.get('land',[]) if not l.get('plan')]
def add(kind,pts,**kw):
    P=[xy(q) for q in pts]
    if len(P)>=3:p['land'].append({'k':kind,'p':P,'plan':1,**kw})
for w in lv['woods']:add('park_wood',w)
for g in lv['grass_young_trees']:add('park_grass',g)
for b in lv['bare_patches']:add('park_bare',b)
add('park_terrace',lv['east_terrace'])
add('plaza',lv['ho_chi_minh_plaza'])
for c,r in zip(lv['crest_plaza']['centres'],lv['crest_plaza']['radius_m']):
    x,y=xy(c);add('plaza',[[math.degrees(0)+0,0]]*0) if False else None
    p['land'].append({'k':'plaza','p':[[round(x+math.cos(a/16*2*math.pi)*r),round(y+math.sin(a/16*2*math.pi)*r)] for a in range(16)],'plan':1,'round':1})
p['treerows']=[[xy(q) for q in r] for r in lv['tree_rows']]
# park footpaths read from the picture: thin paths (width 1.6 m). The ring road and the two roads along the park edge already exist in OpenStreetMap, so only paths that OSM lacks are added.
p['roads']=[r for r in p['roads'] if not r.get('plan')]
def near_existing(P):
    n=0
    for q in P:
        for r in p['roads']:
            if any(math.hypot(q[0]-a[0],q[1]-a[1])<9 for a in r['p']):n+=1;break
    return n/len(P)
added=0
for f in lv['footpaths']:
    P=[xy(q) for q in f]
    if len(P)>=2 and near_existing(P)<0.5:p['roads'].append({'w':1.6,'p':P,'plan':1,'park':1});added+=1
print('park footpaths added:',added)
# ---- SITES (stadium + market quarter, plaza + government block, Le Quy Don school): hand-read ground patches and buildings; the satellite houses inside their 'clear' polygons are removed ----
def inpoly(x,y,P):
    c=False
    for i in range(len(P)):
        a=P[i];b=P[i-1]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:c=not c
    return c
p['sites']=[];p['siteground']=[];removed=0
for st in plan.get('sites',[]):
    clear=[[xy(q) for q in c] for c in st['clear']]
    if not any(abs(q[0])<p['half'] and abs(q[1])<p['half'] for c in clear for q in c):continue
    before=len(p['buildings']);p['buildings']=[b for b in p['buildings'] if not any(inpoly(b[0],b[1],c) for c in clear)];removed+=before-len(p['buildings'])
    for g in st['ground']:
        if g['kind']=='track_ring':p['siteground'].append({'k':'track','outer':[xy(q) for q in g['outer']],'inner':[xy(q) for q in g['inner']],'site':st['id']})
        else:p['siteground'].append({'k':g['kind'],'p':[xy(q) for q in g['poly']],'site':st['id']})
    for b in st['buildings']:
        x,y=xy(b['latlon']);p['sites'].append({'site':st['id'],'name':b['name'],'x':x,'y':y,'w':b['w'],'d':b['d'],'rot':b['rot'],'lv':b['floors'],'kind':b['kind']})
print('sites in this pack:',sorted({x['site'] for x in p['sites']}),'| hand placed buildings',len(p['sites']),'| satellite houses removed inside the site areas',removed)
# ---- lakes read from the pictures that OpenStreetMap lacks (Ho Ha): added only if no existing lake already covers the same place; the height grid is carved to the water level ----
p['lakes']=[L for L in p['lakes'] if not L.get('plan')]
G=p['grid'];half=p['half'];step=2*half/(G-1)
def hgrid(x,y):
    gx=max(0,min(G-1.001,(x+half)/step));gy=max(0,min(G-1.001,(y+half)/step));i=int(gx);j=int(gy);fx=gx-i;fy=gy-j;H=p['h']
    return H[j*G+i]*(1-fx)*(1-fy)+H[j*G+i+1]*fx*(1-fy)+H[(j+1)*G+i]*(1-fx)*fy+H[(j+1)*G+i+1]*fx*fy
for L in plan['lakes']:
    if 'reference only' in L['name'] or len(L['latlon'])<4:continue
    P=[xy(q) for q in L['latlon']]
    if not any(abs(q[0])<half and abs(q[1])<half for q in P):continue
    cxm=sum(q[0] for q in P)/len(P);cym=sum(q[1] for q in P)/len(P)
    if any(inpoly(cxm,cym,Q['p']) for Q in p['lakes']):continue
    lv=min(hgrid(*q) for q in P)-0.5    # water surface: the lowest shore point
    xs=[q[0] for q in P];ys=[q[1] for q in P]
    for j in range(G):
        y=-half+j*step
        if y<min(ys) or y>max(ys):continue
        for i in range(G):
            x=-half+i*step
            if min(xs)<=x<=max(xs) and inpoly(x,y,P):p['h'][j*G+i]=int(round(lv-1.5))
    p['lakes'].append({'p':P,'lv':round(lv,1),'plan':1,'name':L['name']});print('added lake from the picture:',L['name'],'level %.1f m'%lv,'area ~%.1f ha'%(abs(sum(P[i-1][0]*P[i][1]-P[i][0]*P[i-1][1] for i in range(len(P))))/2/1e4))
# the zones of the plan that are wooded or open (hill park) become land too, so buildings are not placed there and trees grow
json.dump(p,open(f'CityPacks/{slug}.json','w'),separators=(',',':'))
import collections;print(slug,'land areas:',collections.Counter(l['k'] for l in p['land']),'tree rows:',len(p['treerows']))
