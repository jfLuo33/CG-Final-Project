"""Generate the assignment map and CSV from the executable's verified scene.
python tools/atlas.py <folder-with-check-results> <output-folder> [--png]
The vector drawing uses only Python's standard library. PNG requires ImageMagick.
"""
from pathlib import Path
from collections import defaultdict, Counter
from math import sin,cos,radians
from xml.sax.saxutils import escape
import argparse,base64,csv,subprocess

ROOT=Path(__file__).resolve().parents[1]
zones={'M':('明德园','#1F665B','#DFEBDF','M1 – M12'),
       'G':('格致园','#34618B','#DFE9F2','G1 – G3'),
       'S':('慎思园','#9B5051','#F2E3DE','S5 – S10'),
       'Z':('至善园','#756029','#EFEAD6','Z1 – Z11')}
SCALE=1.55

def read(p):
    with open(p,encoding='utf-8-sig') as fp:
        return list(csv.DictReader(fp))

def indexed(rows):
    d={r['id']:r for r in rows}
    assert len(d)==len(rows)==32
    return d

def point(r): return float(r['map_x']),float(r['map_y'])

def rect(b,wfactor=1,dfactor=1,shift=0):
    x,y=point(b)
    a=radians(float(b['axis_deg']))
    w,d=float(b['width_m'])/SCALE,float(b['depth_m'])/SCALE
    def at(dx,dy):
        return (x+cos(a)*dx-sin(a)*dy,y+sin(a)*dx+cos(a)*dy)
    return [at(i*w*.5*wfactor,(j*.5*dfactor+shift)*d) for i,j in
            [(-1,-1),(1,-1),(1,1),(-1,1)]]

def output(data,target,images=False):
    info=indexed(read(ROOT/'data/buildings.csv'))
    halls=defaultdict(list)
    for r in read(ROOT/'data/halls.csv'): halls[r['id']].append(point(r))
    survey=indexed(read(ROOT/'data/references.csv'))
    measured=indexed(read(data/'asset-metrics.csv'))
    assert set(info)==set(survey)==set(measured)
    outline=[point(r) for r in read(data/'boundary.csv')]
    roads=defaultdict(list)
    widths={}
    for r in read(data/'roads.csv'):
        key=int(r['road'])
        roads[key].append(point(r))
        widths[key]=float(r['width_m'])
    assert len(roads)==17 and len(outline)==11
    geo={}
    with open(target/'Campus-Buildings.csv','w',encoding='utf-8-sig',newline='') as fp:
        table=csv.writer(fp)
        table.writerow(['拾取ID','楼号','园区','名称','用途','建模级别','外观依据','参考照片或视频','待核事项',
           '底图X_px','底图Y_px','东向X_m','南向Z_m','主轴角_deg','底图包络宽_m','底图包络深_m',
           '估计层数','模型最高点_m_含设备','近景三角面','远景三角面','底面轮廓_px_北向上'])
        for n,(code,b) in enumerate(measured.items(),1):
            i,s=info[code],survey[code]
            assert point(i)==point(b) and float(i['angle_deg'])==float(b['axis_deg'])
            assert abs(float(i['width_px'])*SCALE-float(b['width_m']))<.002
            assert abs(float(i['depth_px'])*SCALE-float(b['depth_m']))<.002
            x,y=point(b)
            shapes=[halls[code]] if code in halls else [rect(b)]
            if code=='G3':
                shapes=[rect(b,1,.43,q) for q in [-.285,.285]]
            geo[code]=shapes
            pts=' | '.join('  '.join(f'({a:.2f} {c:.2f})' for a,c in shape) for shape in shapes)
            table.writerow([n,code,zones[code[0]][0],i['name'],i['use'],s['level'],s['description'],
                s['reference'],s['limits'],x,y,round((x-1360)*SCALE,3),round((y-979)*SCALE,3),
                b['axis_deg'],b['width_m'],b['depth_m'],b['levels'],b['max_y_m'],
                b['near_triangles'],b['far_triangles'],pts])
    print('Buildings:',len(measured),Counter(x['level'] for x in survey.values()))
    thumbs=[]
    if images:
        for name in ('terrace','drum'):
            path=data/'plates'/(name+'.jpg')
            if not path.exists():break
            draw_file=subprocess.run(['magick',str(path),'-resize','768x432','-strip','-quality','92','jpg:-'],
                                      capture_output=True,check=True)
            thumbs.append(base64.b64encode(draw_file.stdout).decode('ascii'))
    draw(target,outline,roads,widths,geo,measured,thumbs)

def draw(target,outline,roads,widths,geo,measured,thumbs):
    # Local labels and connectors are interpretations of the photo notes and plan.
    # Coordinates of all numbered buildings and road centrelines are read above.
    ink='#143936'
    grey='#516961'
    muted='#62776F'
    orange='#B34923'
    paper='#F9F8F2'
    rule='#C9D5CD'
    canvas=['<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="2260" height="1760" viewBox="0 0 2260 1760">',
            '<title>中山大学东校园生活区 · 四园建模范围与楼栋索引</title>',
            '<desc>北向上。四园 32 个编号，17 条道路和出入口示意，图中尺度是按校园底图估算。</desc>']
    add=canvas.append
    def box(x,y,w,h,c,r=0):
        add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}" rx="{r}"/>')
    def circle(x,y,r,c,stroke='none',weight=0):
        add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="{stroke}" stroke-width="{weight}"/>')
    def label(x,y,string,size,colour=ink,bold=False,anchor='start',spacing=0):
        weight='bold' if bold else 'normal'
        family='Microsoft YaHei, Noto Sans CJK SC, sans-serif'
        add(f'<text x="{x}" y="{y}" font-family="{family}" font-weight="{weight}" font-size="{size}" '
            f'letter-spacing="{spacing}" text-anchor="{anchor}" fill="{colour}">{escape(string)}</text>')
    def poly(path,fill='none',stroke='none',weight=0,closed=True,dash='',opacity=1):
        tag='polygon' if closed else 'polyline'
        dotted='stroke-dasharray="'+dash+'"' if dash else ''
        pts=' '.join(f'{x:.2f},{y:.2f}' for x,y in path)
        add(f'<{tag} points="{pts}" fill="{fill}" stroke="{stroke}" stroke-width="{weight}" '
            f'stroke-linejoin="round" stroke-linecap="round" {dotted} opacity="{opacity}"/>')
    def line(x,y,a,b,c=rule,w=2,dash=''):
        poly([(x,y),(a,b)],stroke=c,weight=w,closed=False,dash=dash)
    k=2.71
    def at(x,y): return (171+(x-1130)*k,263+(y-729)*k)
    def trace(route):return [at(*p) for p in route]
    def card(x,y,width,text,c):
        box(x,y,width,44,paper,8)
        label(x+width/2,y+30,text,22,c,True,'middle')
    box(0,0,2260,1760,paper)
    box(0,0,2260,13,ink)
    label(84,82,'SUN YAT-SEN UNIVERSITY     /     EAST CAMPUS',22,grey,True,spacing=3)
    label(78,163,'东校园生活区',67,ink,True)
    label(544,161,'四园建模范围与楼栋索引',39,ink)
    label(2178,82,'01    /    SITE PLAN',24,grey,True,'end',2)
    label(2178,155,'计算机图形学     ·     期末项目',28,ink,False,'end')
    line(81,201,2179,201,ink,3)
    for dx in range(1150,1560,50):
        x,_=at(dx,729)
        line(x,233,x,1624,'#E4E7DE',1)
    for dy in range(750,1222,50):
        _,y=at(1130,dy)
        line(86,y,1446,y,'#E4E7DE',1)
    # Four adjoining interpretation zones are split at the road axes.
    a,b,c,d,e,f,g,h,i,j,l=outline
    q,r,t=(1342,998),(1429,1094),(1450,1187)
    west=[b,(1252,911),(1282,946),(1312,968),q]
    south=[l,(1234,1075),(1282,1035),q]
    mid=[q,(1395,978),(1427,964),f]
    bend=[q,(1353,1021),(1398,1068),r,(1446,1133),t]
    fields={'G':[a]+west+south[-2::-1],'M':[b,c,d,e,f]+mid[-2::-1]+west[-2:0:-1],
            'S':south+bend[1:]+[j],'Z':mid+[g,h,i]+bend[:0:-1]}
    for key,zone in fields.items():poly(trace(zone),zones[key][2])
    for layer in [True,False]:
        for code,path in roads.items():
            edge=widths[code]*k/SCALE
            poly(trace(path),stroke='#CAD2C9' if layer else '#FFFFFF',weight=edge+(3 if layer else 0),closed=False)
    for split in [west,south,mid,bend]:
        poly(trace(split),stroke='#82A194',weight=2.4,dash='8 10',closed=False)
    x,y=at(*r)
    circle(x,y,35*k/SCALE,'#EEE7DA','#BCB8AA',1.8)
    circle(x,y,31*k/SCALE,'white')
    circle(x,y,22*k/SCALE,'#ABC698','#6A9176',2.5)
    line(x-31,y,x+31,y,paper,4)
    poly(trace(outline),stroke=ink,weight=5)
    for code,shapes in geo.items():
        colour=orange if code in ('M11','Z11') else zones[code[0]][1]
        for pts in shapes:
            corners=trace(pts)
            poly([(x+2.9,y+4.6) for x,y in corners],'#8B9B95',opacity=.58)
            poly(corners,colour,paper,1.6)
        x,y=at(*point(measured[code]))
        if code=='G3':
            for shift in [-.285,.285]:
                poly(trace(rect(measured[code],.94,.059,shift)),zones['G'][2])
        if code=='Z11': x+=13
        if code=='M11': y-=4
        w=55 if len(code)>2 else 44
        box(x-w/2,y-15,w,30,colour,6)
        label(x,y+8,code,21,'#FFFFFF',True,'middle')
    # Entry lines match the six connectors in src/perimeter.inl.
    gates=[((1140,956),(1107,944),'西侧'),((1234,1074),(1230,1105),'西南'),
           ((1534,958),(1585,957),'东侧'),((1375,1214),(1351,1230),'南侧'),
           ((1546,1167),(1584,1187),'东南'),((1404,740),(1401,719),'北侧')]
    for start,end,name in gates:
        x,y=at(*start); u,v=at(*end)
        line(x,y,u,v,ink,3.7)
        circle(x,y,10.4,paper,ink,4)
        circle(x,y,4,ink)
        anchor='start' if u>=x else 'end'
        label(u+(8 if u>x else -8),v+6,name,22,ink,True,anchor)
    # The ramp is indicated only as far as the residential-side portal.
    a1,a2=at(1244,876),at(1296.688,939.589)
    poly([a1,a2],stroke='#AB7950',weight=8,closed=False,dash='10 11')
    circle(*a1,9,orange,paper,3)
    ax,ay=at(1244,876)
    line(ax,ay,ax-82,ay-83,orange,2.5)
    line(ax-82,ay-83,ax-269,ay-83,orange,2.5)
    label(ax-269,ay-99,'下穿道 · 往教学区',22,orange,True)
    label(145,292,'N',32,ink,True,'middle')
    poly([(145,314),(171,397),(145,382),(119,397)],ink)
    poly([(145,323),(163,387),(145,377)],paper)
    label(145,435,'北',21,grey,False,'middle')
    x0=95
    bar=100*k/SCALE
    y0=1573
    for a in [0,.5]:
        box(x0+a*bar,y0,bar/2,12,ink if a==0 else '#A3B7A9')
    for a,n in [(0,'0'),(.5,'50'),(1,'100 m')]:
        label(x0+a*bar,y0-10,n,19,ink,True,'middle' if a!=0 else 'start')
    label(x0,y0+55,'底图估算尺度',20,grey)
    for key,x,y in [('M',1305,883),('S',1326,1080)]:
        a,b=at(x,y)
        card(a-53,b-21,106,zones[key][0],zones[key][1])
    def leader(p,corner,end,txt,key,anchor):
        x,y=at(*p)
        ink0=zones[key][1]
        poly([(x,y),corner,end],stroke=ink0,weight=2.5,closed=False)
        circle(x,y,5.7,ink0,paper,2.5)
        label(end[0],end[1]-10,txt,24,ink0,True,anchor)
    leader((1197,956),(223,1054),(93,1054),'格致园','G','start')
    leader((1521,1007),(1330,931),(1425,931),'至善园','Z','end')
    box(1040,234,400,543,paper)
    label(1062,270,'重点建筑',27,ink,True)
    for ix,(code,title) in enumerate([('M11','第五食堂 · 南露台'),('Z11','第三食堂 · 南塔')]):
        y=292+244*ix
        if len(thumbs)==2:
            add(f'<image x="1063" y="{y}" width="336" height="189" xlink:href="data:image/jpeg;base64,{thumbs[ix]}"/>')
        else:
            pts=geo[code][0]
            cx,cy=point(measured[code])
            poly([(1227+2.3*(x-cx),y+84+2.3*(v-cy)) for x,v in pts],orange)
        label(1063,y+220,code,23,orange,True)
        label(1140,y+220,title,22,ink,True)
    line(1478,247,1478,1610,rule,2)
    x=1543
    label(x,301,'楼栋清单',38,ink,True)
    label(2175,300,'32  栋',33,grey,True,'end')
    line(x,338,2171,338)
    for n,(zone,(name,colour,bg,code)) in enumerate(zones.items()):
        y=387+78*n
        box(x,y-28,44,39,colour,5)
        label(x+22,y+1,zone,22,'#FFFFFF',True,'middle')
        label(x+71,y+1,name,27,ink,True)
        label(x+274,y+1,code,25,grey)
        label(2175,y+1,str(sum(k.startswith(zone) for k in measured))+' 栋',25,ink,True,'end')
    line(x,672,2171,672)
    label(x,737,'图例与定位',33,ink,True)
    for n,(txt,kind) in enumerate([('生活区建模边界',0),('按路网划分的园区界线',1),
                         ('道路与园区间通道',2),('对外连接方向，位置为示意',3),('Blender 精建的两座食堂',4)]):
        y=799+n*59
        if kind<3:
            line(x+4,y-6,x+61,y-6,[ink,'#82A194','#B9C8BC'][kind],4 if kind!=2 else 14,'8 8' if kind==1 else '')
            if kind==2: line(x+4,y-6,x+61,y-6,'white',8)
        elif kind==3:
            circle(x+32,y-6,10,paper,ink,4)
            circle(x+32,y-6,4,ink)
        else: box(x+6,y-22,52,29,orange,5)
        label(x+93,y+3,txt,25,ink)
    line(x,1097,2171,1097)
    label(x,1168,'底图与精度',33,ink,True)
    lines=['北向上，以校方东校园底图估读。','原点为底图像素（1360，979）。',
           'X 向东、Z 向南，每像素约 1.55 米。','','慎思园北侧未核地块保留草地。','格致园外廊按文字说明推定。',
           '店铺与立面对应采集时的外观。','','楼号可在程序的平面图中点击查看。']
    for j,txt in enumerate(lines):label(x,1234+44*j,txt,24,grey if j<8 else ink,j==8)
    line(81,1667,2179,1667,ink,2)
    label(82,1723,'依据中山大学东校园地图册及 2026 年 12 月实拍资料绘制',23,grey)
    label(2178,1723,'用于课程建模  ·  尺度与边界均为近似值',23,grey,False,'end')
    add('</svg>')
    (target/'Campus-Atlas.svg').write_text('\n'.join(canvas),encoding='utf8')

if __name__=='__main__':
    c=argparse.ArgumentParser()
    c.add_argument('checks',type=Path)
    c.add_argument('output',type=Path)
    c.add_argument('--png',action='store_true')
    a=c.parse_args()
    a.output.mkdir(exist_ok=True,parents=True)
    output(a.checks,a.output,a.png)
    if a.png:
        subprocess.run(['magick','-density','144','Campus-Atlas.svg','-background','#f9f8f2',
                        '-alpha','remove','-depth','8','Campus-Atlas.png'],check=True,cwd=a.output)
