"""Render the dining circulation diagram from Campus --model and the tested paths.
Usage: python -B tools/atelier/aisle_map.py dcc data/aisles.json 通行平面图.png
"""
import sys, json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from check_aisles import mesh
import west_join as west

root,routefile,target=map(Path,sys.argv[1:])
routes=json.loads(routefile.read_text(encoding='utf-8-sig'))
paths=[np.array(r['path']) for r in routes]
paper='#f7f4ec'
green='#133e36'
muted='#526d64'
accent='#e15d22'
teal='#16857c'
violet='#70518f'
im=Image.new('RGB',(2400,2567),paper)
g=ImageDraw.Draw(im)
def label(x,y,s,size=32,color=green,bold=True,anchor='lm'):
    font=ImageFont.truetype('msyhbd.ttc' if bold else 'msyh.ttc',size)
    g.text((x,y),s,font=font,fill=color,anchor=anchor)
def rule(y):
    g.line((100,y,2300,y),fill='#b7c6bc',width=2)
def pin(p,n):
    x,y=p
    g.ellipse((x-26,y-26,x+26,y+26),fill=green,outline=paper,width=4)
    label(x,y-1,n,27,paper,True,'mm')
def route(points,main=True,color=accent,branches=()):
    if main:
        # Draw the casing first so shared segments stay joined at a fork.
        for ink,width in [('#fffdf8',20),(color,11)]:
            for line in (points,*branches):
                g.line(line,fill=ink,width=width,joint='curve')
    else:
        for a,b in zip(points,points[1:]):
            v=np.subtract(b,a)
            length=np.linalg.norm(v)
            if length<1:continue
            for n in np.arange(0,length,22):
                g.line([tuple(a+v*n/length),tuple(a+v*min(n+12,length)/length)],fill=teal,width=7)
def stair(p,q,project=lambda x,y:(x,y),steps=7):
    x,y=p;a,b=q
    box=[project(x,y),project(a,y),project(a,b),project(x,b)]
    g.polygon(box,fill='#f9d293',outline=green,width=3)
    for j in range(1,steps):
        u=x+(a-x)*j/steps
        g.line([project(u,y),project(u,b)],fill='#906630',width=2)

def west_flight(project,detail=False):
    # Both plans use the same west frame, including the top landing and the
    # threshold that bridges the gap between the stair and the second floor.
    outline=[(-5.12,.15),(-5.12,3.82),(9.90,3.82),(9.90,west.Q),
             (11.98,west.Q),(11.98,3.82),(17.70,3.82),(17.70,.15)]
    g.polygon([project(*p) for p in outline],fill='#fffefa',outline=green,width=4)
    stair((-1.52,-5.12),(.15,1.55),lambda q,s:project(s,q),5)
    stair((2.43,.15),(9.76,3.82),project,23 if detail else 9)
    # Keep the upper dining room off the ground plan. The inset starts
    # at the first tread and follows the route just past the upper sill.
    lo,hi=(-1.52,west.Q+.90) if detail else (-float('inf'),west.Q)
    for index,color in [(11,accent),(12,violet)]:
        if index==11 and not detail:continue
        line=[]
        for x,d,z in paths[index]:
            s,q=west.west(x,d)
            if q>hi+.001:break
            if q>=lo-.001:line.append(project(s,q))
        route(line,color=color)
        if detail:
            x,y=line[0]
            g.ellipse((x-11,y-11,x+11,y+11),fill=color)
            x,y=line[-1]
            g.polygon([(x,y-11),(x-15,y+15),(x+15,y+15)],fill=color)

def draw(hall,level,xy,outline,model):
    # Restrict the horizontal slice to the public floor envelope. The exact
    # furniture, glazing, posts and walls come from the exported triangle soup.
    floor=[xy(*p) for p in outline]
    g.polygon(floor,fill='#fffefa',outline=green,width=5)
    t=model[1]
    z=model[2][:,2]-level
    top=model[3][:,2]-level
    inside=(z<1.83)&(top>.30)
    if hall=='M11': inside &= (model[3][:,1]>=-.02)&(model[2][:,1]<=135)
    points=xy(t[:,:,0],t[:,:,1])
    a=np.stack(points,axis=-1).round().astype(int)
    layer=Image.new('RGBA',im.size)
    d=ImageDraw.Draw(layer)
    # First low furniture, then counters and full-height structural members.
    for lower,upper,col in [(.30,.665,'#c4b79b'),(.665,.95,'#769487'),(.95,1.72,'#53766a'),(1.72,50,green)]:
        faces=a[inside&(top>lower)&(top<=upper)]
        for face in faces.reshape(-1,6).tolist():
            d.polygon(face,fill=col)
    mask=Image.new('1',im.size)
    ImageDraw.Draw(mask).polygon(floor,fill=1)
    im.paste(layer,(0,0),Image.composite(layer.getchannel('A'),Image.new('L',im.size),mask))

g.rectangle((0,0,2400,214),fill=green)
label(100,63,'中山大学东校园    /    ATELIER     +     室内漫游',29,'#c3d8c7',False)
label(96,142,'食堂通行平面图',66,paper)
route([(1080,120),(1180,120)])
label(1205,119,'主路线',32,paper)
route([(1375,120),(1475,120)],False)
label(1500,119,'横向通道',32,paper)
route([(1700,120),(1800,120)],color=violet)
label(1825,119,'西外梯路线',32,paper)
stair((2070,98),(2140,142))
label(2164,119,'楼梯',32,paper)
Z=lambda x,y:(550+x*13.5,964-y*13.5)
zshape=[(-23,4.54),(30,4.54),(30,33.46),(38.88,35.81),(37.1,42.65),
        (30,west.REAR),(west.RIGHT,west.REAR),west.east(-4.99,3.82),
        west.east(1.49,3.82),(west.LEFT,west.REAR),
        (west.edge(west.REAR),west.REAR),(-23,west.limit(-23))]
draw('Z11',.944,Z,zshape,mesh(root,'Z11'))
west_flight(lambda s,q:Z(*west.east(s,q)))
route([Z(x,y) for x,y,z in paths[3]],False)
west_line=[Z(x,d) for x,d,z in paths[11]]
points=[Z(x,y) for x,y,z in paths[0]]
route(points,branches=[west_line])
for p,n in zip([points[0],points[-1],west_line[0]],['A','B','C']):pin(p,n)
label(points[0][0],points[0][1]+53,'东门',30,anchor='mm')
label(points[-1][0]+38,points[-1][1],'北门',30)
label(west_line[0][0]-38,west_line[0][1],'西门',30,anchor='rm')
label(624,454,'取餐档口',29,muted,True,'mm')
label(304,521,'回收台',26,muted,True,'mm')
label(1300,292,'01    三饭   /   一层与西外梯',43)
label(1300,391,'A   东门  →  B   北门',33)
label(1650,391,'绕过圆形卡座，沿长桌和商铺走到北门。',31,muted,False)
label(1300,467,'C   西门  →  A   东门',33)
label(1650,467,'穿过斜廊，从回收台旁直达东门门厅。',31,muted,False)
label(1300,548,'横向通道连接卡座、长桌和取餐区。',30,teal)
g.line((1300,606,2300,606),fill='#b7c6bc',width=2)
label(1300,667,'西外梯放大图',34,violet)
label(2300,667,'面向西门，在门外平台右转上二层。',30,muted,False,'rm')
W=lambda s,q:(1560+38*s,938-38*q)
west_flight(W,True)
label(*W(-4.52,4.92),'一层西门',29,anchor='mm')
label(*W(14.98,4.92),'二层门',29,anchor='mm')
label(*W(6.1,-.95),'西外梯',29,violet,True,'mm')
rule(1030)
M=mesh(root,'M11')
shape=[(-11,0),(-11,52),(-19,52),(-19,76),(-9,76),(-9,108),(0,108),(6.93,127.96),(10.54,135.59),(24,127.5),(24,108),(19,108),(19,52),(11,52),(11,0)]
for i,h in enumerate([4.55,9.08]):
    y=1384+708*i
    label(100,y-296,['02    二饭   /   二层','03    二饭   /   三层'][i],43)
    label(2295,y-296,['西南门进，穿过中段餐区后向右转，沿北区通道到东北大楼梯。','从近端楼梯上楼，沿两侧座席间的通道到远端楼梯下楼。'][i],30,muted,False,'rm')
    F=lambda x,d:(231+d*13.85,y+x*13.85)
    draw('M11',h,F,shape,M)
    for x,d in [(6,19),(14,90.2)]:stair(F(x,d),F(x+4,d+5.8))
    for p in paths[4:10]:
        if abs(p[0,2]-h)<.01:route([F(x,d) for x,d,z in p],False)
    p=paths[1] if i==0 else paths[2][abs(paths[2][:,2]-h)<.01]
    line=[F(x,d) for x,d,z in p]
    if i==0:
        for q in [paths[2][3:6],paths[2][21:25]]:
            route([F(x,d) for x,d,z in q],False)
    route(line)
    label(160,y-115,'西南门',28,anchor='mm')
    if not i:
        pin(line[0],'D')
        pin(line[-1],'E')
        label(2285,y-108,'东北大梯',29,anchor='rm')
    for x,d,s in [(8,22,'近梯'),(16,93,'远梯')]:
        a,b=F(x,d)
        label(a,b+85,s,27,anchor='mm')
    rule(y+375)
label(100,2527,'按漫游模型俯视投影绘制。主路线及横向通道取自通行检查。家具数量与部分间距为估计，图面方向按各楼长轴调整。',25,muted,False)

im.save(target)
