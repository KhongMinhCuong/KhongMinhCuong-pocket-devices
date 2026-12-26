#!/usr/bin/env python3
"""Download a 3x3 grid of Google Static Maps tiles (satellite + roadmap) covering the 1 km pack area, as REFERENCE images only.
   Uses the official Static Maps API with YOUR key (needs billing enabled on your Google Cloud project).
   The key is read from the environment, never from a file in the project:   export GOOGLE_MAPS_API_KEY=...
   Usage: python3 tools/gmaps_ref.py 22.3906 103.4682 [out_dir=gmaps_ref]
   Images go to out_dir (not embedded in the firmware). Claude reads them to hand-place landmarks, heights and zones."""
import os,sys,math,urllib.request,urllib.parse
key=os.environ.get('GOOGLE_MAPS_API_KEY')
if not key: sys.exit('set GOOGLE_MAPS_API_KEY first (export GOOGLE_MAPS_API_KEY=...)')
lat,lon=float(sys.argv[1]),float(sys.argv[2]);out=sys.argv[3] if len(sys.argv)>3 else 'gmaps_ref';os.makedirs(out,exist_ok=True)
Z=18;PX=640                                           # 640 px at zoom 18 is about 353 m at this latitude
mpp=156543.03392*math.cos(math.radians(lat))/2**Z;span=mpp*PX;R=6378137.0
for j,dy in enumerate((-1,0,1)):
    for i,dx in enumerate((-1,0,1)):
        la=lat+math.degrees(dy*span*0.93/R);lo=lon+math.degrees(dx*span*0.93/(R*math.cos(math.radians(lat))))   # 7% overlap
        for mt in('satellite','roadmap'):
            q=urllib.parse.urlencode({'center':f'{la:.6f},{lo:.6f}','zoom':Z,'size':f'{PX}x{PX}','scale':2,'maptype':mt,'key':key})
            f=f'{out}/{mt}_r{j}_c{i}.png'
            try: open(f,'wb').write(urllib.request.urlopen('https://maps.googleapis.com/maps/api/staticmap?'+q,timeout=60).read());print('saved',f)
            except Exception as e: print('FAILED',f,type(e).__name__,str(e).replace(key,'***')[:100])
print('tile centres: rows r0 (south) to r2 (north), columns c0 (west) to c2 (east); each tile about %.0f m wide'%span)
