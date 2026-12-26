#!/usr/bin/env python3
"""Build a compact real-world map pack for PocketReef from open data.
   Elevation: AWS Terrain Tiles 'terrarium' (public dataset built from SRTM / Copernicus and other open sources).
   Features : OpenStreetMap through the Overpass API (c) OpenStreetMap contributors, ODbL.
   Run on a PC (not on the board):  python3 tools/build_city.py "Lai Chau" 22.3964 103.4585 [size_km=6]
   Output   : CityPacks/<slug>.json   (small, ready to be embedded in the web page)"""
import sys,os,math,json,io,urllib.request,time,zlib,struct
try:
    from PIL import Image
except ImportError:
    sys.exit("needs Pillow:  pip install pillow")
UA={'User-Agent':'pocketreef-offline-build (hobby project)'}
def get(url,data=None,tries=3):
    for k in range(tries):
        try: return urllib.request.urlopen(urllib.request.Request(url,data=data,headers=UA),timeout=90).read()
        except Exception as e:
            if k==tries-1: raise
            time.sleep(3*(k+1))
def tilexy(lat,lon,z):
    n=2**z; return (lon+180)/360*n,(1-math.log(math.tan(math.radians(lat))+1/math.cos(math.radians(lat)))/math.pi)/2*n
def quadkey(la,lo,z):
    x=int((lo+180)/360*2**z);y=int((1-math.log(math.tan(math.radians(la))+1/math.cos(math.radians(la)))/math.pi)/2*2**z);q=''
    for i in range(z,0,-1):
        d=0;m=1<<(i-1)
        if x&m:d+=1
        if y&m:d+=2
        q+=str(d)
    return q
def ms_buildings(country,la0,lo0,la1,lo1,mx,my):
    """Building footprints from the Microsoft Global ML Building Footprints (satellite-derived). OpenStreetMap is often nearly empty of
       houses in rural Vietnam; this fills the gap. Returns (cx, cy, w, d, rot) in the pack's metre frame. Licence: see the dataset page (ODbL / CDLA)."""
    import csv,gzip
    need={quadkey(a,b,9) for a in (la0,la1) for b in (lo0,lo1)}
    idx=get('https://minedbuildings.z5.web.core.windows.net/global-buildings/dataset-links.csv').decode('utf8','replace')
    rows=[r for r in csv.DictReader(io.StringIO(idx)) if r['Location']==country and r['QuadKey'] in need]
    out=[]
    for r in rows:
        for ln in gzip.decompress(get(r['Url'])).decode('utf8','replace').splitlines():
            try: g=json.loads(ln)
            except Exception: continue
            ring=g['geometry']['coordinates'][0]
            cx=sum(p[0] for p in ring)/len(ring);cy=sum(p[1] for p in ring)/len(ring)
            if not (lo0<=cx<=lo1 and la0<=cy<=la1): continue
            P=[(mx(p[1],p[0]),my(p[1],p[0])) for p in ring]
            X=sum(p[0] for p in P)/len(P);Y=sum(p[1] for p in P)/len(P);best=(0,0)
            for k in range(len(P)-1):
                l=math.hypot(P[k+1][0]-P[k][0],P[k+1][1]-P[k][1])
                if l>best[0]: best=(l,math.atan2(P[k+1][1]-P[k][1],P[k+1][0]-P[k][0]))
            c,sn=math.cos(-best[1]),math.sin(-best[1]);u=[(p[0]-X)*c-(p[1]-Y)*sn for p in P];v=[(p[0]-X)*sn+(p[1]-Y)*c for p in P]
            w_=max(u)-min(u);d_=max(v)-min(v)
            if w_>=3 and d_>=3 and w_*d_<9000: out.append([round(X),round(Y),round(w_,1),round(d_,1),round(best[1],2),1])
    return out
def pip(x,y,P):
    c=False
    for i in range(len(P)):
        a=P[i];b=P[i-1]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: c=not c
    return c
def build(name,lat,lon,size_km=6.0,grid=None,country='Vietnam',max_buildings=5200,start=None,play_km=None):
    half=size_km*500.0; R=6378137.0
    fb=(play_km or size_km)*500.0   # features (roads, houses, lakes) are only collected inside this smaller box; the height grid covers the bigger one so the edge has no flat streaks
    if grid is None: grid=max(128,min(512,int(round(size_km*1000/(7 if size_km<=2.6 else 9)))))   # about 9 m between grid nodes, capped so the pack stays small
    mx=lambda la,lo:(math.radians(lo-lon))*R*math.cos(math.radians(lat)); my=lambda la,lo:math.radians(la-lat)*R
    inv=lambda x,y:(lat+math.degrees(y/R),lon+math.degrees(x/(R*math.cos(math.radians(lat)))))
    # ---- elevation: z=12 tiles (about 38 m per pixel at this latitude), bilinear sample onto a grid x grid lattice ----
    z=15 if size_km<=1.6 else (14 if size_km<=5.5 else 12)   # z15 is 4.4 m per pixel, z14 8.8 m, z12 38 m at this latitude; bigger areas would need too many tiles
    (la0,lo0),(la1,lo1)=inv(-half,-half),inv(half,half)
    xa,ya=tilexy(la1,lo0,z); xb,yb=tilexy(la0,lo1,z)
    tiles={}
    for tx in range(int(xa),int(xb)+1):
        for ty in range(int(ya),int(yb)+1):
            png=get(f'https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{tx}/{ty}.png'); im=Image.open(io.BytesIO(png)).convert('RGB'); tiles[(tx,ty)]=im.load()
    def elev(la,lo):
        fx,fy=tilexy(la,lo,z); tx,ty=int(fx),int(fy); px,py=(fx-tx)*256-0.5,(fy-ty)*256-0.5
        def px_at(ix,iy):
            tx2,ty2=tx+(ix//256),ty+(iy//256); t=tiles.get((tx2,ty2))
            if t is None: return None
            r,g,b=t[ix%256,iy%256]; return r*256+g+b/256-32768
        x0,y0=math.floor(px),math.floor(py); ax,ay=px-x0,py-y0; v=[px_at(x0,y0),px_at(x0+1,y0),px_at(x0,y0+1),px_at(x0+1,y0+1)]
        if any(q is None for q in v): return next((q for q in v if q is not None),0)
        return v[0]*(1-ax)*(1-ay)+v[1]*ax*(1-ay)+v[2]*(1-ax)*ay+v[3]*ax*ay
    # ---- OpenStreetMap ----
    (fla0,flo0),(fla1,flo1)=inv(-fb,-fb),inv(fb,fb);s,w,n,e=fla0,flo0,fla1,flo1
    # the box is cut into 3 x 3 sub-queries (the public Overpass servers refuse or time out on one big query); elements are merged by id
    ENDP=['https://overpass-api.de/api/interpreter','https://overpass.kumi.systems/api/interpreter']
    def overpass(s_,w_,n_,e_):
        q=f'''[out:json][timeout:90];(way["highway"]({s_},{w_},{n_},{e_});way["waterway"~"river|stream|canal"]({s_},{w_},{n_},{e_});way["natural"="water"]({s_},{w_},{n_},{e_});way["building"]({s_},{w_},{n_},{e_});way["landuse"~"farmland|farmyard|forest|residential|meadow|orchard|grass"]({s_},{w_},{n_},{e_});way["natural"~"wood|scrub|water"]({s_},{w_},{n_},{e_}););out geom;'''
        for k in range(14):
            try: return json.loads(urllib.request.urlopen(urllib.request.Request(ENDP[k%2],('data='+q).encode(),headers=UA),timeout=150).read())
            except Exception as ex:
                print('   overpass retry',k,str(ex)[:50],flush=True);time.sleep(10+4*k)
        raise RuntimeError('overpass failed')
    NS=3 if (play_km or size_km)>2 else 1;elems={}
    for a_ in range(NS):
        for b_ in range(NS):
            ss=s+(n-s)*a_/NS;nn=s+(n-s)*(a_+1)/NS;ww=w+(e-w)*b_/NS;ee=w+(e-w)*(b_+1)/NS
            for el in overpass(ss,ww,nn,ee).get('elements',[]):elems[(el.get('type'),el.get('id'))]=el
            print('  OSM chunk',a_,b_,'total ways so far',len(elems),flush=True)
    osm={'elements':list(elems.values())}
    def pts(g): return [(mx(p['lat'],p['lon']),my(p['lat'],p['lon'])) for p in g]
    def simp(P,tol):
        if len(P)<3: return P
        out=[P[0]]
        for p in P[1:-1]:
            if math.hypot(p[0]-out[-1][0],p[1]-out[-1][1])>=tol: out.append(p)
        out.append(P[-1]); return out
    inbox=lambda P:any(abs(x)<=fb*1.05 and abs(y)<=fb*1.05 for x,y in P)
    roads=[];rivers=[];lakes=[];bld=[];land=[]
    WIDTH={'motorway':10,'trunk':9,'primary':8,'secondary':7,'tertiary':6,'unclassified':5,'residential':5,'service':3,'track':3,'path':1.5,'footway':1.5,'living_street':4}
    for el in osm.get('elements',[]):
        if el.get('type')!='way' or 'geometry' not in el: continue
        t=el.get('tags',{});P=pts(el['geometry'])
        if not inbox(P): continue
        if 'highway' in t and t['highway'] in WIDTH:
            if WIDTH[t['highway']]>=3: roads.append({'w':WIDTH[t['highway']],'p':[[round(a),round(b)] for a,b in simp(P,8)]})
        elif 'waterway' in t: rivers.append({'w':float(t.get('width',6 if t['waterway']=='river' else 3)) if str(t.get('width','6')).replace('.','',1).isdigit() else 6,'p':[[round(a),round(b)] for a,b in simp(P,10)]})
        elif t.get('natural')=='water' or t.get('water'): lakes.append([[round(a),round(b)] for a,b in simp(P,10)])
        elif 'building' in t and len(P)>=4:
            xs=[p[0] for p in P];ys=[p[1] for p in P];cx=sum(xs)/len(xs);cy=sum(ys)/len(ys)
            # oriented footprint: along the longest edge
            best=(0,0)
            for k in range(len(P)-1):
                l=math.hypot(P[k+1][0]-P[k][0],P[k+1][1]-P[k][1])
                if l>best[0]: best=(l,math.atan2(P[k+1][1]-P[k][1],P[k+1][0]-P[k][0]))
            c,sn=math.cos(-best[1]),math.sin(-best[1]); u=[(p[0]-cx)*c-(p[1]-cy)*sn for p in P]; v=[(p[0]-cx)*sn+(p[1]-cy)*c for p in P]
            w_=max(u)-min(u); d_=max(v)-min(v)
            # skip footprints that are really whole campuses or plots, and cap very big halls so the page stays readable
            if w_>=3 and d_>=3 and w_*d_<9000: bld.append([round(cx),round(cy),round(w_,1),round(d_,1),round(best[1],2),int(float(t['building:levels'])) if str(t.get('building:levels','')).isdigit() else 1])
        elif 'landuse' in t or 'natural' in t:
            kind=t.get('landuse') or t.get('natural'); land.append({'k':kind,'p':[[round(a),round(b)] for a,b in simp(P,14)]})
    # ---- extra houses from satellite-derived footprints, where OpenStreetMap has none nearby ----
    try:
        ms=ms_buildings(country,fla0,flo0,fla1,flo1,mx,my)
        have=set((round(b[0]/12),round(b[1]/12)) for b in bld)
        added=[b for b in ms if (round(b[0]/12),round(b[1]/12)) not in have]
        bld=bld+added
        print(f'  buildings: {len(bld)-len(added)} from OpenStreetMap + {len(added)} from satellite footprints')
    except Exception as ex:
        print('  satellite building footprints unavailable:',repr(ex)[:100])
    step=2*half/(grid-1); H=[]
    for j in range(grid):
        for i in range(grid):
            x=-half+i*step; y=-half+j*step; la,lo=inv(x,y); H.append(elev(la,lo))
    lvl=[]
    for L in lakes:
        if len(L)<4: lvl.append(None); continue
        lv=min(elev(*inv(px,py)) for px,py in L[::max(1,len(L)//12)]); lvl.append(lv)
        xs=[p[0] for p in L];ys=[p[1] for p in L]
        for j in range(grid):
            y=-half+j*step
            if y<min(ys) or y>max(ys): continue
            for i in range(grid):
                x=-half+i*step
                if min(xs)<=x<=max(xs) and pip(x,y,L): H[j*grid+i]=min(H[j*grid+i],lv-1.5)
    base=min(H); hmin=min(H); hmax=max(H)
    def hg(x,y):
        gx=max(0,min(grid-1.001,(x+half)/step));gy=max(0,min(grid-1.001,(y+half)/step));i=int(gx);j=int(gy);fx=gx-i;fy=gy-j
        return H[j*grid+i]*(1-fx)*(1-fy)+H[j*grid+i+1]*fx*(1-fy)+H[(j+1)*grid+i]*(1-fx)*fy+H[(j+1)*grid+i+1]*fx*fy
    def lakeNear(x,y):
        return any(min(p[0] for p in L)-20<=x<=max(p[0] for p in L)+20 and min(p[1] for p in L)-20<=y<=max(p[1] for p in L)+20 for L in lakes)
    best=None
    rng=int(fb*0.4); stp=max(15,int(fb/50))
    for sx in range(-rng,rng+1,stp):
        for sy in range(-rng,rng+1,stp):
            if lakeNear(sx,sy): continue
            if any(abs(b[0]-sx)<25 and abs(b[1]-sy)<25 for b in bld): continue
            sl=max(abs(hg(sx+10,sy)-hg(sx-10,sy)),abs(hg(sx,sy+10)-hg(sx,sy-10)))/20
            # prefer flat ground, near the centre of the pack
            score=sl*1000+math.hypot(sx,sy)*0.05
            if best is None or score<best[0]: best=(score,sx,sy)
    start=list(start) if start else ([best[1],best[2]] if best else [0,0])
    pack={'name':name,'start':start,'lat':lat,'lon':lon,'half':half,'grid':grid,'base':round(base,1),'hmin':round(hmin,1),'hmax':round(hmax,1),
          'h':[round(v-base) for v in H],'roads':roads,'rivers':rivers,
          'lakes':[{'p':L,'lv':round(lvl[k]-base,1)} for k,L in enumerate(lakes) if lvl[k] is not None],
          'buildings':sorted(bld,key=lambda b:-b[2]*b[3])[:max_buildings],'land':land,
          'credit':'Elevation: AWS Terrain Tiles. Map data (c) OpenStreetMap contributors, ODbL. Building footprints: Microsoft Global ML Building Footprints.'}
    return pack
if __name__=='__main__':
    name=sys.argv[1];lat=float(sys.argv[2]);lon=float(sys.argv[3]);size=float(sys.argv[4]) if len(sys.argv)>4 else 6.0
    st=[float(v) for v in sys.argv[5].split(',')] if len(sys.argv)>5 else None   # optional start 'x,y' in metres from the pack centre
    play=float(sys.argv[6]) if len(sys.argv)>6 else None   # optional: edge (km) of the box that gets roads/houses; size is then only the height grid
    pk=build(name,lat,lon,size,max_buildings=7000,start=st,play_km=play);slug=''.join(c if c.isalnum() else '_' for c in name.lower());os.makedirs('CityPacks',exist_ok=True)
    raw=json.dumps(pk,separators=(',',':')).encode();open(f'CityPacks/{slug}.json','wb').write(raw)
    print(f"{name}: height {pk['hmin']:.0f}..{pk['hmax']:.0f} m (range {pk['hmax']-pk['hmin']:.0f} m), {len(pk['roads'])} roads, {len(pk['rivers'])} waterways, {len(pk['lakes'])} lakes, {len(pk['buildings'])} buildings, {len(pk['land'])} land areas; {len(raw)/1024:.0f} KB raw, {len(zlib.compress(raw,9))/1024:.0f} KB compressed")
