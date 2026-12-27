#!/usr/bin/env python3
"""CityPacks/<slug>.json -> firmware/PocketReef/maps/<slug>.bin (flight data, read into PSRAM by the board) + <slug>.json.gz (served to the browser) + index.txt.
   Usage: python3 tools/pack_city_bin.py lai_chau [more slugs]   then commit + push firmware/, then menu "Update maps" on the board."""
import sys,os,json,gzip,struct,math
sys.path.insert(0,os.path.dirname(__file__))
import bld_filter
OUT=os.path.join(os.path.dirname(__file__),'..','firmware','PocketReef','maps');os.makedirs(OUT,exist_ok=True)
def top(b):
    ty=b[6] if len(b)>6 else -1;lv=max(1,b[5]);return {1:lv*3.1+0.7,3:min(8.0,3.5+b[2]*b[3]/900)+1.6,4:3.4,2:lv*3.2+0.8,5:lv*3.4+0.8}.get(ty,max(3.6,lv*3.0)+2.4)
for slug in sys.argv[1:]:
    p=json.load(open(f'CityPacks/{slug}.json'));n0=len(p['buildings']);p['buildings']=bld_filter.keep(p)   # delete the buildings that sit on a road / river / lake: they are never drawn, so they must not exist (page and board get the same list)
    H=p['h'];half=float(p['half']);CELL=30.0;NC=int(2*half/CELL)+1;boxes=[]
    for b in p['buildings']:boxes+=[b[0],b[1],b[2]/2,b[3]/2,math.cos(b[4]),math.sin(b[4]),top(b)]
    for s_ in p.get('sites',[]):
        k=s_['kind'];t={'tower':max(3,s_['lv'])*3.4+4,'hall':6.5,'stand':5.2,'gym':11.2,'school':max(3,s_['lv'])*3.5+1.2}.get(k,max(3,s_['lv'])*3.0+2.6)
        boxes+=[s_['x'],s_['y'],s_['w']/2,s_['d']/2,math.cos(s_['rot']),math.sin(s_['rot']),t]
    nbox=len(boxes)//7;cells=[[] for _ in range(NC*NC)]
    for i in range(nbox):
        x,y,hw,hd=boxes[i*7:i*7+4];R=math.hypot(hw,hd)+1.0
        for gx in range(max(0,int((x-R+half)//CELL)),min(NC-1,int((x+R+half)//CELL))+1):
            for gy in range(max(0,int((y-R+half)//CELL)),min(NC-1,int((y+R+half)//CELL))+1):cells[gy*NC+gx].append(i)
    cs=[0];ci=[]
    for c in cells:ci+=c;cs.append(len(ci))
    assert len(ci)<65535 and nbox<65535
    st=p.get('start',[0,0])
    hdr=struct.pack("<4s24s32siffffiifiif",b"PRC1",slug.encode(),p["name"].encode(),p["grid"],half,float(st[0]),float(st[1]),float(p.get('hs',1)),nbox,NC,CELL,len(cs),len(ci),float(p.get('fade',0)))
    # layout must match CityHdr in Maps.h: grid, half, startX, startY, (pad float unused), nBox, cells, cell, nCS, nCI
    hb=struct.pack(f'<{len(H)}h',*H);hb+=b'\0'*(-len(hb)%4)   # boxes are float32: keep them 4-byte aligned (Xtensa faults on a misaligned float load)
    blob=hdr+hb+struct.pack(f'<{len(boxes)}f',*boxes)+struct.pack(f'<{len(cs)}H',*cs)+struct.pack(f'<{len(ci)}H',*ci)
    assert len(hdr)==104 and (104+len(hb))%4==0 and len(blob)==104+len(hb)+4*len(boxes)+2*(len(cs)+len(ci))   # self-check: Maps.h reads exactly this layout
    open(f'{OUT}/{slug}.bin','wb').write(blob)
    open(f'{OUT}/{slug}.json.gz','wb').write(gzip.compress(json.dumps(p,separators=(',',':')).encode(),9))
    print(slug,len(blob)//1024,'KB bin,',nbox,'boxes; removed',n0-len(p['buildings']),'buildings that were under roads / water')
open(f'{OUT}/index.txt','w').write('\n'.join(sorted(f[:-4] for f in os.listdir(OUT) if f.endswith('.bin')))+'\n')
