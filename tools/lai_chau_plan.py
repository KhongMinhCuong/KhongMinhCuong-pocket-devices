#!/usr/bin/env python3
"""Reference data read BY HAND from the Google Maps screenshots in reference/gmaps_lai_chau/ (taken by the project owner, for reference only).
   Nothing here is traced automatically; every number is an eyeballed pixel position, converted to latitude/longitude through a landmark anchor.
   Run:  python3 tools/lai_chau_plan.py      -> writes reference/lai_chau_plan.json  (consumed by tools/build_city.py --plan and tools/classify_city.py)
   To improve the map later: edit the pixel lists below (or add screenshots + anchors) and re-run. The JSON is in lat/lon, so it survives re-centring the pack."""
import json,math
R=6378137.0; LAT0,LON0=22.3906,103.4682          # origin of the first pack: the old frame x east / y north in metres
def ll(x,y): return [round(LAT0+math.degrees(y/R),6), round(LON0+math.degrees(x/(R*math.cos(math.radians(LAT0)))),6)]
# ---- image registration: pixel (px,py) -> old frame metres. All of 3..6 are 62 px per 100 m, north up (Google default). Anchor = the pin of "Trung tam Hoi nghi Van hoa tinh" (OpenStreetMap: 462, 68). ----
S=0.62
ANCH={'gmaps_04':(1055,692),'gmaps_05':(680,208),'gmaps_06':(175,77)}
# gmaps_07 (the Lam vien, zoomed) is registered by a least-squares fit to four pins: 0.565 m/px, image origin at old-frame (-123.4, 532.9); error 4-6 m. y is up.
S07=0.565;TX07,TY07=-123.4,532.9
def P07(px,py): return (S07*px+TX07, TY07-S07*py)
def poly07(pts): return [ll(*P07(*q)) for q in pts]   # pixel of that pin in each image. gmaps_03 has NO shared pin inside its frame, so it is not registered and nothing is read from it
def P(img,px,py):
    ax,ay=ANCH[img];return (462+(px-ax)/S, 68-(py-ay)/S)
# registrations of the three later screenshots (all north-up). g08/g10 are least-squares fits on 4 shared pins (error 1-7 m); g09 has no shared pin: it is placed on the OpenStreetMap stadium way and scaled
# from the size of a standard 400 m track (about 0.30 m/px), so its accuracy is about +-20 m.
def G08(px,py): return (0.861*px+1544.7, -0.861*py+2.8)
def G10(px,py): return (0.565*px+53.3, -0.565*py+179.3)
def G09(px,py): return (0.30*(px-440)-1481, -0.30*(py-290)+938)
REG={'gmaps_07':P07,'gmaps_08':G08,'gmaps_09':G09,'gmaps_10':G10,'old':lambda x,y:(x,y)}
def poly(img,pts): return [ll(*(REG[img](*p) if img in REG else P(img,*p))) for p in pts]
def pt(img,px,py): return ll(*P(img,px,py))
# ---------------------------------------------------------------- landmarks (pin positions) ----------------------------------------------------------------
LM=[ # name, kind, image, px, py, floors(estimate), note
 ('UBND tỉnh Lai Châu','admin','gmaps_05',900,327,9,'tall tower with a long shadow: about 9-12 floors (estimate)'),
 ('Trung tâm Hội nghị Văn hóa tỉnh','civic','gmaps_05',680,208,4,'OpenStreetMap: 4 floors'),
 ('Quảng trường Lai Châu','plaza','gmaps_05',757,266,0,'large paved square, beige, between Lê Lợi and Phạm Văn Đồng'),
 ('Tượng đài Bác Hồ với các dân tộc','monument','gmaps_05',684,122,0,'on the hill, plaza at its foot'),
 ('Bệnh viện Đa khoa tỉnh','hospital','gmaps_06',792,770,5,'campus of several 4-6 floor blocks'),
 ('Bến xe khách Lai Châu','station','gmaps_06',1063,610,1,'big paved yard, low sheds'),
 ('THPT chuyên Lê Quý Đôn','school','gmaps_06',1317,308,3,''),
 ('Bộ chỉ huy Biên phòng tỉnh','admin','gmaps_06',187,715,3,''),
 ('Hoàng Gia Hotel','hotel','gmaps_06',1063,457,6,'rated highest in the area'),
 ('Khách sạn Mường Thanh Lai Châu','hotel','gmaps_04',950,308,8,'tall block, east of Thủy Sơn, on Lê Duẩn'),
 ('Trung tâm Hoạt động Cộng đồng tỉnh','civic','gmaps_05',277,455,3,'next to the stadium (red running track) at the SW corner of Thủy Sơn'),
]
# ---------------------------------------------------------------- water ----------------------------------------------------------------
# Ho Ha read on a 100 px grid over gmaps_05 (crop 380..1000 x 380..720): the lake is a large rounded shape with a notch on its north-east side and a small island near its west edge.
LAKES=[('Hồ Hạ','gmaps_05',[(603,455),(600,520),(618,570),(665,605),(730,622),(780,625),(800,590),(850,520),(852,455),(840,418),(790,408),(745,420),(710,408),(660,405),(630,412)],'about 15 ha of water; paved promenade with a tree belt all round; a small planted island near the west shore'),
       ('Hồ Thủy Sơn (reference only: already in OpenStreetMap)','gmaps_05',[(215,215),(300,205),(430,215),(530,250),(600,330),(605,420),(560,490),(480,500),(400,440),(300,390),(240,330),(205,260)],'')]
# ---------------------------------------------------------------- zones (what is built where) ----------------------------------------------------------------
# kind -> how buildings in the zone look; floors = typical number of storeys; every zone lists the streets seen in it.
ZONES=[   # pixel polygons per image (gmaps_04 and gmaps_05 are registered); drawn so that each lies on what the picture really shows there
 {'id':'old_town','name':'Phố cũ tây bắc Hồ Thủy Sơn (Trần Hưng Đạo, Trần Phú, Chu Văn An, Ngô Quyền, Hoàng Công Chất, Trương Định)',
  'img':'gmaps_04','px':[(0,150),(250,80),(420,170),(520,250),(660,300),(700,420),(740,540),(700,630),(560,690),(360,640),(0,430)],
  'kind':'tube','floors':[2,4],'density':'very high','notes':'rows of narrow, deep tube houses with no gaps, on narrow lanes; red clay-tile and blue/grey tin roofs; tight street grid (D3, D5, D11, N3, N4, N5 lanes)'},
 {'id':'civic_new','name':'Khu hành chính mới đông Lê Lợi (UBND, quảng trường, Phạm Văn Đồng, Nguyễn Văn Linh, Nguyễn Đức Cảnh)',
  'img':'gmaps_05','px':[(700,90),(1250,40),(1290,300),(1120,420),(960,460),(760,420)],
  'kind':'block','floors':[3,6],'density':'medium, many empty lots','notes':'planned orthogonal grid of wide boulevards (Lê Lợi: 6 lanes with a green median); buildings set back from the street, pale walls and flat or low roofs; several lots are still empty'},
 {'id':'ql_residential','name':'Khu dân cư lưới ô bàn cờ phía nam QL4D (đường 30/4, Trần Quốc Toản, Đặng Thai Mai, A1-A14)',
  'img':'gmaps_05','px':[(250,540),(560,640),(900,700),(1380,640),(1500,780),(1500,950),(300,950),(230,700)],
  'kind':'tube','floors':[3,5],'density':'high','notes':'regular plot grid; rows of narrow tube houses of 3-5 floors with coloured facades; hotels and cafes on the main road'},
 {'id':'hill_park','name':'Đồi công viên và Tượng đài Bác Hồ','img':'gmaps_04','px':[(560,260),(760,200),(1010,260),(1060,420),(1000,560),(900,610),(760,640),(600,560)],
  'kind':'open','floors':[0,0],'density':'none','notes':'grassed hill with sparse young trees, a loop road and the monument; no houses'},
 {'id':'forest_south','name':'Núi rừng phía nam QL4D','img':'gmaps_04','px':[(0,520),(200,620),(560,700),(790,945),(0,960)],
  'kind':'forest','floors':[0,0],'density':'none','notes':'dense dark-green forest on the slope south of the main road, no buildings'},
]
# ---------------------------------------------------------------- Lam vien (about 19 ha forest park behind the Ho Chi Minh monument), read from gmaps_07_lamvien.png ----------------------------------------------------------------
# Facts from the city website: about 19-20 ha, hill near 1000 m, built from 2017, perimeter road + ring road + central road + small footpaths, a playground, car park, fountain, flower beds
# with trees in rows ("phong linh" and "hoa ban"), the Lam vien symbol and a water-wheel model as photo spots, cafe "Chang vang" by the entrance gate, views of the civic centre and both lakes.
# What the picture shows: a bowl-shaped grassed hill with young trees planted in a regular pattern, two dense dark woods on the SW slope, a double circular plaza on the crest, a ring road that follows the
# outline, thin switchback footpaths on the north slope, a wide planted terrace/bank on the east side facing the monument, and housing along Tran Phu on the SW side.
LAMVIEN={   # every pixel below was read against 100 px and 50 px grids laid over gmaps_07 (1322 x 861 px, 0.565 m/px)
 # ring road: the wide paved loop that follows the outline of the hill (west gate by cafe Chang Vang, north slope, crest, east side, south edge back to Tran Phu)
 'ring_road':[(160,195),(215,235),(260,290),(330,335),(430,355),(560,362),(660,385),(760,410),(830,440),(880,500),(915,570),(960,650),(1005,725),(975,790),(900,835),(780,850),(650,860),(560,845),(525,800),(520,745),(560,695),(535,640),(520,585),(545,540)],
 'north_road':[(200,95),(330,92),(450,85),(560,80),(650,65)],     # lower road along the north edge (Nguyen Viet Xuan towards Thanh Nien)
 'thanh_nien_edge':[(610,15),(680,60),(745,125),(830,195),(905,265),(950,300),(1010,330),(1050,375),(1080,425)],   # embankment road on the north-east side
 'footpaths':[[(290,205),(335,255),(405,300),(455,325),(525,345)],[(285,205),(305,255),(318,300)],[(335,300),(385,325),(440,338),(490,343)],[(170,445),(240,432),(335,438)],[(560,470),(610,520),(640,570)]],
 'woods':[   # dense dark stands, read from the dark-green areas of the picture
  [(205,370),(300,360),(430,360),(540,368),(610,382),(610,425),(530,452),(410,458),(300,448),(215,432)],           # belt south of the crest road
  [(235,410),(330,462),(430,476),(520,474),(610,486),(560,526),(430,545),(330,516),(245,474)],                     # lower belt behind the Tran Phu houses
  [(470,95),(565,100),(670,150),(720,225),(705,262),(640,268),(590,205),(520,150)],                              # north wood beside the crest plazas
  [(610,5),(700,25),(745,120),(700,190),(640,170),(610,110)],
  [(1000,300),(1050,315),(1082,365),(1040,365)],                                                                  # copse by the NE embankment
  [(0,0),(205,0),(285,70),(230,175),(140,200),(0,195)],                                                           # tea hill and trees NW of the west gate
  [(860,545),(925,570),(940,675),(870,700),(838,630)]],                                                           # small stand on the east terrace
 'grass_young_trees':[   # grassed slopes with trees planted in a regular pattern (about 0.45 of full density)
  [(300,300),(500,250),(700,300),(800,420),(880,500),(915,570),(960,650),(1005,725),(900,835),(650,855),(525,800),(545,540),(430,480),(300,440)]],
 'tree_rows':[   # long lines of planted trees on the east terrace, facing the monument
  [(1010,300),(1005,410),(965,520),(905,625),(840,705),(775,765),(700,815)],[(1042,320),(1035,435),(992,545),(932,648),(868,728),(798,788),(722,835)]],
 'bare_patches':[[(425,100),(520,150),(600,215),(520,252),(440,200)],[(700,372),(790,440),(765,520),(695,500)]],
 'east_terrace':[(960,470),(1000,420),(1075,420),(1085,560),(1020,720),(930,800),(870,830),(900,690),(930,590)],
 'ho_chi_minh_plaza':[(1020,540),(1090,500),(1230,520),(1250,640),(1140,700),(1060,650)],
 'houses_sw':[(0,430),(150,460),(340,500),(420,560),(430,640),(470,700),(380,800),(300,861),(0,861)],
 'height_m':{'crest_above_valley':'about 70-80 m above Thuy Son lake (pack grid: crest about 70 m above the 895.9 m base, hill top near 960 m)','note':'elevation comes from the AWS grid; the picture only fixes the footprint'},
}
LAMVIEN['crest_plaza']={'centres':[(722,290),(676,345)],'radius_px':[30,42],'note':'two linked circular plazas with concentric paving (read on a 50 px grid, gmaps_07 crop 560..860 x 200..420); the upper one has a dark fountain basin'}
LAMVIEN_OUT={k:(poly07(v) if k in('ring_road','north_road','thanh_nien_edge','east_terrace','ho_chi_minh_plaza','houses_sw') else
              ([poly07(q) for q in v] if k in('footpaths','woods','grass_young_trees','bare_patches','tree_rows') else v)) for k,v in LAMVIEN.items()}
LAMVIEN_OUT['crest_plaza']={**LAMVIEN['crest_plaza'],'centres':[ll(*P07(*c)) for c in LAMVIEN['crest_plaza']['centres']],'radius_m':[round(r*S07,1) for r in LAMVIEN['crest_plaza']['radius_px']]}
# ---------------------------------------------------------------- SITES the owner asked for: the city stadium + Chieu Tan market quarter, the Plaza + the government block, Le Quy Don high school ----------------------------------------------------------------
# A site has ground patches (kind, polygon) and hand placed buildings (centre in image px, size in metres, rotation in radians (map, counter-clockwise from east), floors, kind).
import math as _m
def _stadium(cx,cy,ang_deg,L,Wd,n=14):
    """outline of a running track as a rounded rectangle (a stadium shape): centre px, axis angle in image degrees (y down), full length L and full width Wd in px."""
    a=_m.radians(ang_deg);ux,uy=_m.cos(a),_m.sin(a);vx,vy=-uy,ux;r=Wd/2;ex=L/2-r;pts=[]
    for side,start in((+1,-90),(-1,90)):
        for i in range(n+1):
            t=_m.radians(start+180*i/n);px=side*ex+r*_m.cos(t)*(1 if side==1 else 1);py=r*_m.sin(t)
            if side==-1:px=-ex+r*_m.cos(t)
            pts.append((cx+ux*px+vx*py,cy+uy*px+vy*py))
    return pts
_SC=(440,290,38)   # fitted by overlaying outlines on gmaps_09: outer edge of the dark-red track is 640 x 420 px (about 192 x 126 m at 0.30 m/px)
SITES=[
 {'id':'stadium','name':'Sân vận động thành phố Lai Châu và khu Chiêu Tấn / Chợ Tạm','img':'gmaps_09',
  'note':'Oval running track (dark red) around a rough grass pitch, stands on the south-west side, a pale roofed hall; the old stadium is abandoned and overgrown. Around it a dense old quarter: Chieu Tan street (market stalls with umbrellas), D3, Vu A Dinh; tube houses and tin roofs',
  'ground':[
    {'kind':'track_ring','outer':_stadium(*_SC[:2],_SC[2],640,420),'inner':_stadium(*_SC[:2],_SC[2],545,325)},
    {'kind':'field','poly':_stadium(*_SC[:2],_SC[2],545,325)},
    {'kind':'dirt','poly':[(520,560),(660,545),(780,470),(830,400),(780,350),(760,440),(640,520),(540,500)]},
    {'kind':'market_street','poly':[(822,415),(870,405),(905,480),(850,640),(790,740),(750,780),(715,760),(780,640),(815,520)]}],
  'clear':[[(120,200),(320,0),(560,0),(760,150),(790,330),(760,440),(640,540),(520,590),(320,540),(150,400)]],
  'buildings':[('Khán đài tây',(305,372),44,11,0.74,1,'stand'),('Khán đài nam',(497,545),38,10,0.74,1,'stand'),('Nhà thi đấu mái sáng',(360,435),24,17,0.74,2,'hall'),
               ('Nhà dài mái đỏ phía tây',(60,330),52,16,0.74,2,'house'),('Trung tâm huấn luyện',(500,740),70,22,0.74,2,'house')]},
 {'id':'plaza','name':'Quảng trường Lai Châu và khối cơ quan tỉnh (UBND, các Sở)','img':'gmaps_10',
  'note':'A very large paved square (about 120 x 150 m, pale gold tiles in a grid, a darker diagonal band) beside the 6-lane Le Loi avenue, a row of garden beds with round fountains on its east side, and behind them a cluster of high government blocks (10-14 floors) whose long shadows fall to the south-west; low solar-roof halls to the north-east',
  'ground':[
    {'kind':'plaza_tiles','poly':[(985,235),(1182,372),(1095,592),(850,445)]},
    {'kind':'plaza_band','poly':[(1010,270),(1050,300),(985,395),(945,365)]},
    {'kind':'garden','poly':[(1110,470),(1215,430),(1250,555),(1170,610),(1100,560)]},
    {'kind':'garden','poly':[(690,690),(790,660),(850,740),(770,805),(700,770)]},
    {'kind':'garden','poly':[(540,250),(700,235),(720,330),(600,350),(520,320)]},
    {'kind':'paving','poly':[(1020,230),(1180,330),(1330,420),(1210,470),(1080,380)]}],
  'clear':[[(850,235),(1182,372),(1550,430),(1620,760),(1330,880),(1100,700),(850,445)]],
  'buildings':[('UBND tỉnh - khối 1',(1290,440),62,30,-0.70,12,'tower'),('UBND tỉnh - khối 2',(1365,545),72,30,-0.70,14,'tower'),('Sở Nông nghiệp và Môi trường',(1252,690),62,30,-0.70,10,'tower'),
               ('Sở Nội vụ',(1300,800),52,28,-0.70,9,'tower'),('Sở Công thương',(1560,690),44,24,-0.70,6,'tower'),
               ('Nhà mái pin mặt trời 1',(1500,300),90,16,-0.70,2,'hall'),('Nhà mái pin mặt trời 2',(1570,360),80,16,-0.70,2,'hall'),('VinFast Lai Châu 3S',(1610,255),40,24,-0.70,2,'hall')]},
 {'id':'lequydon','name':'Trường THPT chuyên Lê Quý Đôn','img':'gmaps_08',
  'note':'Large new campus on the north side of QL4D: a white flat-roofed gymnasium, a dark main teaching block 4-5 floors, long red-roofed classroom wings, a paved yard and sports court; open scrub hills behind; Kim Dong primary school to the south',
  'ground':[
    {'kind':'paving','poly':[(837,380),(974,380),(974,443),(837,443)]},
    {'kind':'court','poly':[(726,311),(795,311),(795,370),(726,370)]},
    {'kind':'paving','poly':[(640,400),(770,400),(780,520),(640,520)]}],
  'clear':[[(700,230),(985,230),(985,455),(700,455),(640,330)]],
  'buildings':[('Nhà thi đấu',(826,359),34,30,0.45,3,'gym'),('Khối lớp học chính',(895,300),48,22,0.78,5,'school'),('Khối học 2',(942,262),40,20,0.78,5,'school'),
               ('Dãy lớp mái đỏ 1',(792,411),26,9,-0.78,3,'house'),('Dãy lớp mái đỏ 2',(752,468),44,9,-0.78,3,'house'),('Nhà hiệu bộ',(905,335),24,18,0.78,4,'school')]},
]
SITES_OUT=[]
for _s in SITES:
    _img=_s['img'];_reg=REG[_img]
    SITES_OUT.append({'id':_s['id'],'name':_s['name'],'note':_s['note'],
      'ground':[{k:(poly(_img,v) if k in('poly','outer','inner') else v) for k,v in g.items()} for g in _s['ground']],
      'clear':[poly(_img,c) for c in _s['clear']],
      'buildings':[{'name':n,'latlon':ll(*_reg(*c)),'w':w,'d':d,'rot':r,'floors':f,'kind':k} for n,c,w,d,r,f,k in _s['buildings']]})
# a zone for the dense old quarter round the stadium and market (the tube-house rule covers Chieu Tan, D3, Vu A Dinh and Hoang Hoa Tham streets)
ZONES.append({'id':'old_core','name':'Khu phố cũ quanh sân vận động, Chợ Tạm, Chiêu Tấn, Vừ A Dính','img':'old','px':[(-1900,1150),(-1000,1150),(-980,500),(-1300,420),(-1850,640)],'kind':'tube','floors':[2,4],'density':'very high','notes':'tin and tile roofs, narrow plots, market stalls under umbrellas on Chieu Tan'})
STREETS=['Võ Nguyên Giáp (QL4D, đường 30 Tháng 4 là đoạn trong phố, đường trục chính nhiều làn, nhiều tuyến song song)','Lê Lợi (đại lộ 6 làn, dải phân cách xanh)','Phạm Văn Đồng','Nguyễn Văn Linh','Nguyễn Đức Cảnh','Nguyễn Hữu Thọ','Mường Kim','Lê Hồng Phong','Lê Duẩn','Trường Chinh','Hoàng Văn Thụ','Trần Hưng Đạo','Trần Phú','Nguyễn Chí Thanh','Chu Văn An','Ngô Quyền','Hoàng Công Chất','Trương Định','Trần Quang Diệu','Lê Đại Hành','Tô Hiến Thành','Nguyễn Thị Định','Tản Đà','Hồ Xuân Hương','Trần Quốc Toản','Đặng Thai Mai','Nguyễn Trãi','Lê Quý Đôn']
# the hill-park zone of the plan is the convex hull of the park features read on gmaps_07 (more exact than the earlier hand polygon on gmaps_04)
def hull(P):
    P=sorted(set(P));
    def cr(o,a,b):return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    lo=[];up=[]
    for q in P:
        while len(lo)>=2 and cr(lo[-2],lo[-1],q)<=0:lo.pop()
        lo.append(q)
    for q in reversed(P):
        while len(up)>=2 and cr(up[-2],up[-1],q)<=0:up.pop()
        up.append(q)
    return lo[:-1]+up[:-1]
_pk=[q for k in('ring_road','east_terrace') for q in LAMVIEN[k]]+[q for w in LAMVIEN['woods'][2:4] for q in w]
for z in ZONES:
    if z['id']=='hill_park':z['img']='gmaps_07';z['px']=hull(_pk)
out={'source':'reference/gmaps_lai_chau/gmaps_01..06.png (Google Maps satellite and map screenshots, 2026, supplied by the project owner for reference)',
 'registration':{'accuracy':'about +-30 m: positions are eyeballed on the screenshots, checked by overlaying the OpenStreetMap lake and road lines on gmaps_04/05 (they sit within about 15-25 px of the picture)','scale_px_per_m':S,'anchor_pin':'Trung tâm Hội nghị Văn hóa tỉnh Lai Châu = old-frame (462, 68) m = '+str(ll(462,68)),'old_frame_origin':[LAT0,LON0],
   'note':'gmaps_01 and gmaps_02 are zoomed 1.14 px/m on Quyết Thắng ward (Nguyễn Trãi street, schools); they are not registered because no shared pin was found'},
 'landmarks':[{'name':n,'kind':k,'floors':f,'latlon':pt(i,x,y),'note':no} for n,k,i,x,y,f,no in LM],
 'lakes':[{'name':n,'note':no,'latlon':poly(i,p)} for n,i,p,no in LAKES],
 'zones':[{**{k:v for k,v in z.items() if k not in('px','img')},'latlon':poly(z['img'],z['px'])} for z in ZONES],
 'streets':STREETS,'lamvien':LAMVIEN_OUT,'sites':SITES_OUT,
 'rules':{'tube':'narrow deep plots; 2-5 floors; coloured facade, balcony band, almost flat roof with a low parapet',
          'block':'planned blocks 3-6 floors, pale walls, flat or very low roofs, set back from the street, big yards',
          'house':'detached 1-3 floors, pitched red roof','open':'no buildings; sparse trees; paths','forest':'no buildings; dense conifer and broadleaf trees'}}
json.dump(out,open('reference/lai_chau_plan.json','w'),ensure_ascii=False,indent=1)
print('wrote reference/lai_chau_plan.json:',len(out['landmarks']),'landmarks,',len(out['lakes']),'lakes,',len(out['zones']),'zones')
for l in out['landmarks']:print(' ',l['name'],l['latlon'])
