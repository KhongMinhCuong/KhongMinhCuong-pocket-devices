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
SEA=-1.0   # water level (game metres)
gh=[max(v,SEA) for v in gh]   # sea bed raised to the surface: water = a flat block, like the lakes of the Lai Chau map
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
# ---- building boxes: 3 m cells -> roof height per cell -> flood fill of neighbours with a similar roof (within 18% / 4 m) -> one oriented rectangle per block ----
C3=3.0;N3=int(2*HALF/C3)+1;t3=[None]*(N3*N3);b3=[None]*(N3*N3);c3=[0]*(N3*N3)
for d in m['buildings']['districts']:
    o,c=d['offset'],d['count'];mn=d['min'];sp=d['span'];ms=d['maxSize']
    for k in range(o,o+c):
        px,py,pz=struct.unpack_from('<HHH',raw,k*16);s=struct.unpack_from('<HHH',raw,k*16+10)
        x=mn[0]+px/65535*sp[0];u=mn[1]+py/65535*sp[1];y=-(mn[2]+pz/65535*sp[2]);hs=s[1]/65535*ms/2
        i=int((x-CX+HALF)/C3);j=int((y-CY+HALF)/C3)
        if 0<=i<N3 and 0<=j<N3:
            q=j*N3+i;c3[q]+=1;t=u+hs
            if t3[q] is None or t>t3[q]:t3[q]=t
            if b3[q] is None or u-hs<b3[q]:b3[q]=u-hs
def gnd(x,y):
    gx=min(max((x-CX+HALF)/STEP,0),G-1.001);gy=min(max((y-CY+HALF)/STEP,0),G-1.001);i,j=int(gx),int(gy);fx,fy=gx-i,gy-j
    return gh[j*G+i]*(1-fx)*(1-fy)+gh[j*G+i+1]*fx*(1-fy)+gh[(j+1)*G+i]*(1-fx)*fy+gh[(j+1)*G+i+1]*fx*fy
roof=[None]*(N3*N3)   # roof height above the ground
for q in range(N3*N3):
    if t3[q] is not None and c3[q]>=1:
        i,j=q%N3,q//N3;h=t3[q]-gnd(CX-HALF+(i+.5)*C3,CY-HALF+(j+.5)*C3)
        if h>=4.0:roof[q]=h
# close pin-holes: a cell with >=5 roofed neighbours takes their median (the point cloud is a surface sample, so interiors have gaps)
for _ in range(2):
    nr=roof[:]
    for j in range(1,N3-1):
        for i in range(1,N3-1):
            q=j*N3+i
            if roof[q] is None:
                v=sorted(roof[(j+dj)*N3+i+di] for di in(-1,0,1) for dj in(-1,0,1) if (di or dj) and roof[(j+dj)*N3+i+di] is not None)
                if len(v)>=5:nr[q]=v[len(v)//2]
    roof=nr
seen=[False]*(N3*N3);boxes=[]
for q0 in range(N3*N3):
    if roof[q0] is None or seen[q0]:continue
    st=[q0];seen[q0]=True;cells=[]
    while st:
        q=st.pop();cells.append(q);i,j=q%N3,q//N3
        for di,dj in((1,0),(-1,0),(0,1),(0,-1)):
            ii,jj=i+di,j+dj
            if 0<=ii<N3 and 0<=jj<N3:
                r=jj*N3+ii
                if not seen[r] and roof[r] is not None and abs(roof[r]-roof[q])<=max(4.0,0.18*roof[q]):seen[r]=True;st.append(r)
    if len(cells)<6:continue
    pts=[(CX-HALF+(q%N3+.5)*C3,CY-HALF+(q//N3+.5)*C3) for q in cells];hs=sorted(roof[q] for q in cells);top_=hs[int(len(hs)*0.85)]
    mx=sum(p[0] for p in pts)/len(pts);my=sum(p[1] for p in pts)/len(pts);best=None
    for deg in range(0,90,5):   # minimum-area rectangle over 18 orientations (a block's footprint has no larger rotation than 90 deg)
        a_=math.radians(deg);ca,sa=math.cos(a_),math.sin(a_);us=[(p[0]-mx)*ca+(p[1]-my)*sa for p in pts];vs=[-(p[0]-mx)*sa+(p[1]-my)*ca for p in pts]
        w=max(us)-min(us)+C3;d_=max(vs)-min(vs)+C3
        if best is None or w*d_<best[0]:best=(w*d_,a_,w,d_,(max(us)+min(us))/2,(max(vs)+min(vs))/2)
    area,a_,w,d_,cu,cv=best
    if area>len(cells)*C3*C3*2.2 and len(cells)>40:   # an L or ring-shaped block: one rectangle would fill the courtyard, so split it into its cells' 3x3 patches
        for q in cells[::9]:
            pcx,pcy=CX-HALF+(q%N3+.5)*C3,CY-HALF+(q//N3+.5)*C3;boxes.append((pcx,pcy,C3*1.5*2,C3*1.5*2,0.0,roof[q]))
        continue
    ca,sa=math.cos(a_),math.sin(a_);bx=mx+cu*ca-cv*sa;by=my+cu*sa+cv*ca
    if w<4 or d_<4:continue
    boxes.append((bx,by,w,d_,a_,top_))
TALL=0.5   # towers are built at half their real height: fewer huge faces on the screen (smoother on phones) and a lower skyline to fly between
boxes=[(bx,by,w,d_,a_,t*TALL) for bx,by,w,d_,a_,t in boxes]
print('building boxes',len(boxes),'tallest',round(max(b[5] for b in boxes)),'m')
# ground = terrain only; the roofs are the BOXES now (physics reads obs::Box, the page draws the same boxes)
bh=[0.0]*(G*G)
# ---- relief + props. Open land (far from roads and buildings) gets rolling hills so the triangles of the ground face different ways (like the Lai Chau map), and scenery:
#      holo trees, fly-through gate rings, landing pads, radio masts, monoliths. Positions are decided here (clear of roads / buildings / water) and shipped as pack['props']. ----
import random
from collections import deque
def hsh(i,j,sd):
    h=(int(i)*374761393+int(j)*668265263+sd*2147483647)&0xFFFFFFFF;h=((h^(h>>13))*1274126177)&0xFFFFFFFF;return ((h^(h>>16))&0xFFFFFF)/16777215.0
def vn(x,y,sd):
    xi,yi=math.floor(x),math.floor(y);fx,fy=x-xi,y-yi;u=fx*fx*(3-2*fx);v=fy*fy*(3-2*fy);a_,b_,c_,d_=hsh(xi,yi,sd),hsh(xi+1,yi,sd),hsh(xi,yi+1,sd),hsh(xi+1,yi+1,sd)
    return a_+(b_-a_)*u+(c_-a_)*v+(a_-b_-c_+d_)*u*v
def fbm(x,y,o,sd):
    t=0;am=.5;f=1
    for k in range(o):t+=am*vn(x*f,y*f,sd+k*13);am*=.5;f*=2.03
    return t
def sstep(a_,b_,x):
    t=min(1,max(0,(x-a_)/(b_-a_)));return t*t*(3-2*t)
occ=[False]*(G*G)
def mark(x,y):
    i=int((x+HALF)/STEP+0.5);j=int((y+HALF)/STEP+0.5)
    if 0<=i<G and 0<=j<G:occ[j*G+i]=True
R0=json.load(open(D+'manifest.json'))['roads'];rb0=open(D+'roads.bin','rb').read()
def arr0(n,fmt):a_=R0['arrays'][n];return struct.unpack_from('<%d%s'%(a_['length'],fmt),rb0,a_['offset'])
P0=arr0('points','f');LO0=arr0('laneOffset','I');LC0=arr0('laneCount','H');LF0=arr0('laneFlags','H')
for L in range(R0['lanes']):
    if not LF0[L]&16 or LF0[L]&512:continue
    q=[(P0[(LO0[L]+k)*3]-CX,P0[(LO0[L]+k)*3+1]-CY) for k in range(LC0[L])]
    for k in range(len(q)-1):
        (x0,y0),(x1,y1)=q[k],q[k+1]
        if max(abs(x0),abs(y0),abs(x1),abs(y1))>HALF+20:continue
        n=max(1,int(math.hypot(x1-x0,y1-y0)/4))
        for t in range(n+1):mark(x0+(x1-x0)*t/n,y0+(y1-y0)*t/n)
for (bx,by,bw,bd,ba,bt) in boxes:
    cx_,cy_=bx-CX,by-CY;ca_,sa_=math.cos(ba),math.sin(ba);Rr=math.hypot(bw/2,bd/2)+6
    for j in range(max(0,int((cy_-Rr+HALF)/STEP)),min(G-1,int((cy_+Rr+HALF)/STEP))+1):
        for i in range(max(0,int((cx_-Rr+HALF)/STEP)),min(G-1,int((cx_+Rr+HALF)/STEP))+1):
            dx,dy=-HALF+i*STEP-cx_,-HALF+j*STEP-cy_;u=dx*ca_+dy*sa_;v=-dx*sa_+dy*ca_
            if abs(u)<=bw/2+5 and abs(v)<=bd/2+5:occ[j*G+i]=True
dist=[999]*(G*G);dq=deque()
for q in range(G*G):
    if occ[q]:dist[q]=0;dq.append(q)
while dq:
    q=dq.popleft();i,j=q%G,q//G
    for di in(-1,0,1):
        for dj in(-1,0,1):
            ii,jj=i+di,j+dj
            if (di or dj) and 0<=ii<G and 0<=jj<G and dist[jj*G+ii]>dist[q]+1:dist[jj*G+ii]=dist[q]+1;dq.append(jj*G+ii)
for j in range(G):
    for i in range(G):
        q=j*G+i;x,y=-HALF+i*STEP,-HALF+j*STEP;dm=dist[q]*STEP;mask=sstep(14,44,dm);land=sstep(SEA+1.0,SEA+5.0,gh[q])
        if mask<=0 or land<=0:continue
        rel=16*(fbm(x/80,y/80,3,5)-0.40)+30*max(0,fbm(x/220,y/220,2,9)-0.5);rel=max(rel,-1.2)
        gh[q]+=rel*mask*land
rng=random.Random(2077);cellsL=[(i,j) for j in range(G) for i in range(G) if gh[j*G+i]>SEA+2.5];rng.shuffle(cellsL)
props=[];buckets={}
def spaced(kind,x,y,r):
    kx,ky=int(x//40),int(y//40)
    for a_ in range(kx-4,kx+5):
        for b_ in range(ky-4,ky+5):
            for (k2,x2,y2,r2) in buckets.get((a_,b_),()):
                if math.hypot(x-x2,y-y2)<max(r,r2)*(1 if k2==kind else 0.6):return False
    buckets.setdefault((kx,ky),[]).append((kind,x,y,r));return True
def put(kind,x,y,r,s):
    if spaced(kind,x,y,r):props.append([kind,round(x,1),round(y,1),round(s,3)]);return True
    return False
cnt={0:0,1:0,2:0,3:0,4:0}
caps={1:34,2:26,3:46,4:44}
for (i,j) in cellsL:   # big things first (they need the most free land), small ones fill in
    q=j*G+i;x,y=-HALF+i*STEP+rng.uniform(-3,3),-HALF+j*STEP+rng.uniform(-3,3);dm=dist[q]*STEP
    if cnt[1]<caps[1] and dm>=54 and put(1,x,y,170,rng.random()):cnt[1]+=1;continue
    if cnt[2]<caps[2] and dm>=34 and put(2,x,y,95,rng.random()):cnt[2]+=1;continue
    if cnt[3]<caps[3] and dm>=28 and put(3,x,y,75,rng.random()):cnt[3]+=1;continue
    if cnt[4]<caps[4] and dm>=26 and put(4,x,y,50,rng.random()):cnt[4]+=1
for (i,j) in cellsL:   # groves of holo trees: dense where a low-frequency noise is high
    q=j*G+i;dm=dist[q]*STEP
    if dm<22:continue
    x,y=-HALF+i*STEP,-HALF+j*STEP;g=fbm(x/60,y/60,2,17);pt=0.55*sstep(0.45,0.62,g)+0.012
    for _ in range(2):
        if rng.random()<pt:
            xx,yy=x+rng.uniform(-4.5,4.5),y+rng.uniform(-4.5,4.5)
            if put(0,xx,yy,7.5,rng.random()):cnt[0]+=1
print('props',cnt,'total',len(props),'| relief applied to',sum(1 for q in range(G*G) if dist[q]*STEP>=14),'cells')
HS=1   # 1 m per unit: faceted ground like the Lai Chau map (the 0.1 m version was smoother than wanted)
base=min(gh);H=[int(round((gh[q]-base)*HS)) for q in range(G*G)];BH=[0]*(G*G)   # decimetres: 0.1 m steps (1 m steps made the shore and the ground into stairs). pack['hs'] = 10
# ---- roads: vehicle lanes inside the region ----
R=json.load(open(D+'manifest.json'))['roads'];rb=open(D+'roads.bin','rb').read()
def arr(n,fmt,sz):a=R['arrays'][n];return struct.unpack_from('<%d%s'%(a['length'],fmt),rb,a['offset'])
pts=arr('points','f',4);lo=arr('laneOffset','I',4);lc=arr('laneCount','H',2);lf=arr('laneFlags','H',2)
roads=[]
for L in range(R['lanes']):
    if not lf[L]&16 or lf[L]&512:continue
    p=[(pts[(lo[L]+k)*3]-CX,pts[(lo[L]+k)*3+1]-CY,pts[(lo[L]+k)*3+2]-base) for k in range(lc[L])];p=[q for q in p if abs(q[0])<HALF and abs(q[1])<HALF]
    if len(p)>=2:roads.append({'w':8 if lf[L]&16384 else 6,'p':[[round(x),round(y)] for x,y,z in p[::max(1,len(p)//12)]],'z':[round(z,1) for x,y,z in p[::max(1,len(p)//12)]]})
# start: the empty ground cell nearest the centre
def free(x,y):return all(math.hypot(x-b[0],y-b[1])>max(b[2],b[3])*0.75+14 for b in boxes)
best=min((math.hypot(i-G//2,j-G//2),i,j) for j in range(G) for i in range(G) if gh[j*G+i]>SEA+1.0 and free(-HALF+i*STEP,-HALF+j*STEP))
sx=-HALF+best[1]*STEP;sy=-HALF+best[2]*STEP
nb=0
SEA=-1.0
#  # the game's water plane (world.glb layer 'water' sits at z = -1 m); ground below it is sea / canal
pack={'name':'Night City','theme':'cyber','hs':HS,'fade':200,'rev':__import__('time').strftime('%m%d-%H%M'),'sea':round((SEA-base),1),'start':[sx,sy],'lat':0,'lon':0,'half':HALF,'grid':G,'base':base,'hmin':base,'hmax':base+max(H),'h':H,'bh':BH,'props':props,'roads':roads,'rivers':[],'lakes':[],'buildings':[[round(x-CX),round(y-CY),round(w,1),round(d,1),round(a,3),max(1,round(t/3.2)),-1,round(t,1)] for x,y,w,d,a,t in boxes],'land':[],
      'treerows':[],'sites':[],'siteground':[],'credit':'Night City: CD PROJEKT RED (Cyberpunk 2077), via Open2077/open77_3dmap. Private fan project, not for distribution.'}
os.makedirs(os.path.join(os.path.dirname(__file__),'..','CityPacks'),exist_ok=True)
json.dump(pack,open(os.path.join(os.path.dirname(__file__),'..','CityPacks','night_city.json'),'w'),separators=(',',':'))
print(f'night_city: {G}x{G} cells of {STEP:.1f} m, ground {min(gh):.0f}..{max(gh):.0f} m, {len(boxes)} buildings (tallest {max(b[5] for b in boxes):.0f} m), {len(roads)} road lanes, start ({sx:.0f},{sy:.0f})')
