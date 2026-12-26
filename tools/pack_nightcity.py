#!/usr/bin/env python3
"""Night City (from the user's own copy of Open2077/open77_3dmap web/data, kept in raw/nightcity/, git-ignored) -> CityPacks/night_city.json,
the same pack format as the other maps. Usage: python3 tools/pack_nightcity.py   then   python3 tools/pack_city_bin.py night_city
 * h  = ground + building roofs on one grid (the flight physics only reads this), metres above `base`
 * bh = building height above the ground, same grid (the page uses it to colour buildings, the board ignores it)
 Buildings in the source are surface point clouds (255k small cubes), not footprints: each cell takes its highest roof, and cells enclosed by roof cells are filled."""
import sys,os,json,struct,math
sys.path.insert(0,os.path.dirname(__file__))
import nc_glb
D=os.path.join(os.path.dirname(__file__),'..','raw','nightcity','data')+'/'
CX,CY,HALF,G=-1700.0,200.0,1400.0,311;STEP=2*HALF/(G-1)   # 9.0 m cells = the page's 9 m lattice
P,I=nc_glb.load(D+'world.glb')['terrain']
gh=[None]*(G*G)
for t in range(0,len(I),3):
    a,b,c=P[I[t]],P[I[t+1]],P[I[t+2]]
    if max(a[0],b[0],c[0])<CX-HALF or min(a[0],b[0],c[0])>CX+HALF or max(a[1],b[1],c[1])<CY-HALF or min(a[1],b[1],c[1])>CY+HALF:continue
    x0=max(0,int((min(a[0],b[0],c[0])-CX+HALF)/STEP));x1=min(G-1,int((max(a[0],b[0],c[0])-CX+HALF)/STEP)+1)
    y0=max(0,int((min(a[1],b[1],c[1])-CY+HALF)/STEP));y1=min(G-1,int((max(a[1],b[1],c[1])-CY+HALF)/STEP)+1)
    d=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
    if abs(d)<1e-9:continue
    for j in range(y0,y1+1):
        py=CY-HALF+j*STEP
        for i in range(x0,x1+1):
            px=CX-HALF+i*STEP;l1=((b[1]-c[1])*(px-c[0])+(c[0]-b[0])*(py-c[1]))/d;l2=((c[1]-a[1])*(px-c[0])+(a[0]-c[0])*(py-c[1]))/d;l3=1-l1-l2
            if min(l1,l2,l3)>=-1e-6:gh[j*G+i]=l1*a[2]+l2*b[2]+l3*c[2]
holes=[k for k,v in enumerate(gh) if v is None]
for k in holes:   # a few cells fall between triangles: take the mean of the neighbours that exist
    j,i=divmod(k,G);v=[gh[q] for q in (k-1,k+1,k-G,k+G) if 0<=q<G*G and gh[q] is not None];gh[k]=sum(v)/len(v) if v else 0.0
# ---- building roofs from the point cloud ----
m=json.load(open(D+'manifest.json'));raw=open(D+'buildings.bin','rb').read();top=[None]*(G*G);cnt=[0]*(G*G)
for d in m['buildings']['districts']:
    o,c=d['offset'],d['count'];mn=d['min'];sp=d['span'];ms=d['maxSize']
    for k in range(o,o+c):
        px,py,pz=struct.unpack_from('<HHH',raw,k*16);s=struct.unpack_from('<HHH',raw,k*16+10)
        x=mn[0]+px/65535*sp[0];u=mn[1]+py/65535*sp[1];y=-(mn[2]+pz/65535*sp[2])
        i=int((x-CX+HALF)/STEP+0.5);j=int((y-CY+HALF)/STEP+0.5)
        if 0<=i<G and 0<=j<G:
            q=j*G+i;cnt[q]+=1;v=u+s[1]/65535*ms/2   # scene y is up: s[1] is the vertical extent
            if top[q] is None or v>top[q]:top[q]=v
bh=[0.0]*(G*G)
for q in range(G*G):
    if top[q] is not None:
        h=top[q]-gh[q]
        if h>=5.0 or cnt[q]>=3:bh[q]=max(0.0,h)   # lone low points are street furniture, not buildings
for it in range(3):   # fill: an empty cell with roof cells on at least three of four sides within 3 cells (and both ends of one axis) is inside a block
    new=bh[:]
    for j in range(3,G-3):
        for i in range(3,G-3):
            q=j*G+i
            if bh[q]>0:continue
            f=[]
            for dx,dy in((1,0),(-1,0),(0,1),(0,-1)):
                for r in(1,2,3):
                    v=bh[(j+dy*r)*G+i+dx*r]
                    if v>0:f.append(v);break
                else:f.append(0)
            if sum(1 for v in f if v>0)>=3 and ((f[0]>0 and f[1]>0) or (f[2]>0 and f[3]>0)):new[q]=min(v for v in f if v>0)
    bh=new
base=min(gh);H=[int(round(gh[q]+bh[q]-base)) for q in range(G*G)];BH=[int(round(v)) for v in bh]
# ---- roads: vehicle lanes inside the region ----
R=json.load(open(D+'manifest.json'))['roads'];rb=open(D+'roads.bin','rb').read()
def arr(n,fmt,sz):a=R['arrays'][n];return struct.unpack_from('<%d%s'%(a['length'],fmt),rb,a['offset'])
pts=arr('points','f',4);lo=arr('laneOffset','I',4);lc=arr('laneCount','H',2);lf=arr('laneFlags','H',2)
roads=[]
for L in range(R['lanes']):
    if not lf[L]&16 or lf[L]&512:continue
    p=[(pts[(lo[L]+k)*3]-CX,pts[(lo[L]+k)*3+1]-CY) for k in range(lc[L])];p=[q for q in p if abs(q[0])<HALF and abs(q[1])<HALF]
    if len(p)>=2:roads.append({'w':8 if lf[L]&16384 else 6,'p':[[round(x),round(y)] for x,y in p[::max(1,len(p)//12)]]})
# start: the empty ground cell nearest the centre
best=min((math.hypot(i-G//2,j-G//2),i,j) for j in range(G) for i in range(G) if BH[j*G+i]==0 and all(BH[(j+dj)*G+i+di]==0 for di in(-2,0,2) for dj in(-2,0,2) if 0<=i+di<G and 0<=j+dj<G))
sx=-HALF+best[1]*STEP;sy=-HALF+best[2]*STEP
pack={'name':'Night City','theme':'cyber','start':[sx,sy],'lat':0,'lon':0,'half':HALF,'grid':G,'base':base,'hmin':base,'hmax':base+max(H),'h':H,'bh':BH,'roads':roads,'rivers':[],'lakes':[],'buildings':[],'land':[],
      'treerows':[],'sites':[],'siteground':[],'credit':'Night City: CD PROJEKT RED (Cyberpunk 2077), via Open2077/open77_3dmap. Private fan project, not for distribution.'}
os.makedirs(os.path.join(os.path.dirname(__file__),'..','CityPacks'),exist_ok=True)
json.dump(pack,open(os.path.join(os.path.dirname(__file__),'..','CityPacks','night_city.json'),'w'),separators=(',',':'))
nb=sum(1 for v in BH if v>0);print(f'night_city: {G}x{G} cells of {STEP:.1f} m, ground {min(gh):.0f}..{max(gh):.0f} m, roofs up to {max(BH)} m, {nb} building cells ({100*nb/G/G:.0f}%), {len(roads)} road lanes, start ({sx:.0f},{sy:.0f})')
