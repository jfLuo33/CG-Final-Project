"""Public dining areas, measured in estimated metres from the existing stair/door frames.
Coordinates within a room: x right looking in, d negative into the room, z above finish.
The unfilmed kitchens and the remainder of the footprint stay behind the service walls.
"""
from parts import *

OAK, WALNUT, SEAT = 'Plain_bd824a', 'Plain_70412a', 'Plain_19736a'
BONE, SLATE, REDPIPE = 'Plain_f4eee2', 'Plain_343940', 'Plain_ac3232'
PORCELAIN, LIME, ICE = 'Plain_d3d1c6', 'Plain_245639', 'Fixture_f5ffff'
AMBER, INK = 'Fixture_ffbe65','Plain_321d1d'

def door_cut(f,paint,a,b,d,base,top,x,w,levels):
    """The outer backing and the central door leaf must both be open."""
    if not f.high:
        f.panel(paint,a,b,d,base,top)
        return
    f.panel(paint,a,x-w/2,d,base,top)
    f.panel(paint,x+w/2,b,d,base,top)
    for y in levels:
        f.panel(paint,x-w/2,x+w/2,d,base,y)
        base=y+2.39
    f.panel(paint,x-w/2,x+w/2,d,base,top)

def table(f,x,d,style,number):
    top=[BONE,OAK,WALNUT][style]
    wood=ONYX if style==0 else WALNUT
    f.box(top,x,d,.723,.84,1.67,.058)
    f.box(wood,x,d,.635,.62,1.42,.088)
    for s in (-1,1):
        for t in (-1,1):
            f.box(wood,x+s*.314,d+t*.66,0,.058,.068,.65)
            # Each chair has a back splat, an apron and four legs. Small shifts
            # break up the continuous table rows while preserving the central aisle.
            a=x+s*(.63+.074*sin(11*number+3*t+s))
            b=d+t*.42+.036*cos(4*number+s)
            f.box(SEAT if style==2 else OAK,a,b,.405,.445,.47,.064)
            for k in (-1,1):
                for l in (-1,1):
                    f.box(wood,a+k*.177,b+l*.194,0,.041,.041,.845 if k==s else .41)
            f.box(OAK if style!=2 else WALNUT,a+s*.181,b,.669,.062,.462,.16)
            if style==2:
                for k in (-1,1):
                    f.box(WALNUT,a,b+k*.195,.605,.394,.036,.046)
    if number%4==1:
        f.box(BONE,x,d+.06,.781,.117,.225,.111)
        f.box(TEAL,x,d+.06,.801,.121,.23,.04)
    else:
        f.box(SIGN,x,d,.782,.107,.12,.003)

def stall(f,style,i):
    # Service counter with recessed preparation shelf and backlit fascia.
    g=f.sub(f.label+' | bay %02d'%i)
    g.box(SLATE,0,-.19,0,4.99,1.12,3.48)
    g.box(TEAL if style==1 else WALNUT,0,.72,0,4.96,.93,.9)
    g.box(SILVER,0,.85,.89,4.98,1.22,.104)
    g.box(AMBER if style==2 else ICE,0,1.198,.765,4.95,.025,.048)
    g.box(SILVER,0,.43,1.5,4.83,.32,.054)
    g.box(ICE,0,.93,2.254,4.78,.18,.042)
    for s in (-1,1):
        g.box(SILVER,s*2.44,1.101,.971,.078,.091,1.32)
        g.box(BONE,s*2.461,.69,2.28,.084,.81,.752)
    color=['Plain_ce3623','Plain_e49e33','Plain_095452','Plain_a01c20'][i%4]
    g.box(color,0,.82,2.28,4.85,.72,.748)
    g.box(AMBER,0,1.19,2.289,4.81,.03,.043)
    g.box(ICE,0,1.19,2.98,4.81,.03,.027)
    words=['自选','蒸菜','面点','小炒','汤粉','米饭','炖汤','套餐']
    g.lettering(words[i%8],0,1.203,2.65,1.02,.404,ICE,.014)
    for s in (-1,1):
        for k in range(3):
            g.box(BONE,s*1.54,1.195,2.5+k*.131,1.12-.104*k,.018,.05)
    # Raised stainless chafing dish lids at the self-serve line.
    for j in range(6):
        x=(j-2.5)*.742
        meal=['Plain_f2aa34','Plain_688140','Plain_cf6535','Plain_eee0b2'][(i+j)%4]
        if style==1:
            g.rod(SILVER,(x,1.1,.99),(x,1.1,1.14),.31,14,True,end=.337)
            g.rod(meal,(x,1.1,1.138),(x,1.1,1.15),.289,14,True)
            g.rod(SILVER,(x,.806,1.452),(x,.762,1.461),.327,14,True)
            g.rod(DARK,(x,.812,1.453),(x,.822,1.451),.252,14,True)
        else:
            g.box(SILVER,x,.894,.993,.698,.61,.104)
            g.box(meal,x,.904,1.088,.587,.495,.032)
        # Raised portions break the flat highlight of the shallow serving trays.
        for k in range(7):
            a=k*2.4
            u,v=x+.168*cos(a),(1.1 if style==1 else .905)+.142*sin(a)
            top=1.15 if style==1 else 1.12
            g.box(meal if k%3 else 'Plain_739242',u,v,top-.004,.113,.081,.034+.023*sin(k*1.7))
        g.rod(SILVER,(x+.15,.95,top+.016),(x+.27,.711,top+.162),.012,5)
    for j in range(4):
        x=(j-1.5)*1.04
        g.box(SILVER,x,.412,1.624,.804,.036,.46)
        g.box(DARK,x,.443,1.672,.718,.023,.358)
        for k in range(3):
            g.box(PAINT,x-.042,.463,1.734+.106*k,.48-.086*k,.018,.024)
        g.box(BONE,x+.172,.645,1.554,.38,.24,.095)
    g.box(ONYX,1.963,1.15,1.,.065,.086,.42)
    g.box(DARK,1.963,1.15,1.37,.436,.14,.275)
    g.box('Plain_49bfae',1.963,1.228,1.401,.36,.021,.18)

def upper_stair(f):
    # x = 6..10. d = -5..-10.8. Right flight returns toward the foyer.
    for k in range(2):
        x=7+2*k
        def at(t):
            return (-5-4.2*(t if not k else 1-t),2.265*(k+t))
        for j in range(13):
            d,z=at((j+.5)/13)
            f.box(STEP,x,d,z-.14,1.98,.326,.2271)
            f.box(GRANITE,x,d+(.14 if not k else -.14),z+.07,1.975,.04,.019)
        for s in (-.947,.947):
            def pt(t):
                d,z=at(t)
                return x+s,d,z+.085
            f.rail(pt(0),pt(1),.93,3)
    f.box(STEP,8,-10,2.055,4,1.6,.21)
    f.rail((6,-10.76,2.265),(10,-10.76,2.265))
    for x in (6,10):
        f.rail((x,-10.8,4.53),(x,-5,4.53))
    f.rail((6,-10.8,4.53),(10,-10.8,4.53))
    f.rail((6,-5,4.53),(8,-5,4.53))

# M11. Use one footprint and one grid on both levels. The exterior doors,
# photographed bypass aisles and two stair wells are fixed before furniture.
# Stationing is in metres along the inward normal of the southwest frontage.
WINGS=((-11,11,0,52),(-19,19,52,76),(-9,19,76,108))
WELLS=((6,10,19,24.8),(14,18,90.2,96))
# The last edge follows the skew northeast entrance, not the SW axes.
def ne(t,q=0):
    return 8.734367-.427168*t+.904172*q,131.770848-.904172*t-.427168*q

def envelope(f,upper):
    floor='Plain_d7b591' if upper else PORCELAIN
    h=4.32
    def layer(mat,z,thick,holes):
        def slab(l,r,a,b):
            f.box(mat,(l+r)/2,-(a+b)/2,z,r-l,b-a,thick)
        for l,r,a,b in WINGS:
            well=next((w for w in WELLS if a<w[2]<b),None) if holes else None
            if well:
                u,v,s,t=well
                slab(l,r,a,s)
                slab(l,u,s,t)
                slab(v,r,s,t)
                slab(l,r,t,b)
            else:slab(l,r,a,b)
        # Split the oblique vestibule into convex panels.
        left,right=ne(4.22),ne(-4.22)
        f.prism(mat,[(x,-y) for x,y in [(0,108),(24,108),(24,127.5),right,left]],z,z+thick)
    layer(floor,-.155,.155,upper)
    layer(SLATE if upper else PAINT,h,.055,not upper)
    # The two skins surrounding the stairwells meet without a lip.
    for a,b,c,d in WELLS:
        for x in (a,b):
            f.box(SILVER,x,-(c+d)/2,-.155 if upper else 4.27,.036,d-c,.154 if upper else .097)
    def edge(a,b):
        x,y=a;u,v=b
        f.beam(SOFFIT if upper else MILK,(x,-y,0),(u,-v,0),.105,h)
        f.beam(WALNUT if upper else LIME,(x,-y,.003),(u,-v,.003),.132,.145 if upper else .8)
    for l,r,a,b in WINGS:
        for x in (l,r):edge((x,a),(x,b))
    for a,b in [((-11,0),(-4.49,0)),((-2.07,0),(11,0)),
                ((-19,52),(-11,52)),((11,52),(19,52)),((-19,76),(-9,76)),
                ((-9,108),(0,108)),((19,108),(24,108)),((0,108),ne(4.22)),
                ((24,108),(24,127.5)),((24,127.5),ne(-4.22))]:edge(a,b)
    f.box(SOFFIT,-3.28,-.066,2.39,2.43,.126,h-2.39)
    f.box(RUBY,-3.28,-1.14,.005,4.81,1.88,.008)
    if not upper:
        for t in (-1,1):
            a,b,c,d=[ne(s*t,q) for s,q in [(0,0),(1.24,0),(1.24,4),(0,4)]]
            f.face(GRANITE,*[(x,-y,z) for (x,y),z in zip([a,b,c,d],[.052,.052,.003,.003])])
    # Glazed band and pale tiled jambs on the dining side.
    for l,r,a,b in WINGS:
        g=f.sub(f.label+' | glazing',r-.11,0,0,pi/2)
        for i in range(int((b-a)/5.9)):
            y=a+3.4+5.9*i
            g.window(-y,0,1.06,5.34,2.25,5,(.74,),frame=PATINA,glazing=OPAL,trim=CAP)
            g.box(SILVER,-y,.088,1.02,5.5,.205,.064)

def sign(f,x,d,z,text,width,paint=SIGN):
    f.box(paint,x,-d,z-.29,width,.112,.58)
    f.lettering(text,x,-d+.07,z,width*.83,.283,ICE,.014)
    for s in (-1,1):f.rod(SILVER,(x+s*width*.39,-d,z+.29),(x+s*width*.39,-d,4.32),.014)

def pantry(f,upper):
    # c907 00:31..00:39, side passage on the left before the self-service line.
    g=f.sub(f.label+' | return and staff doors',-10.85,-6.3,0,-pi/2)
    for x,word in ((-1.96,'卫生间'),(2.08,'后厨')):
        g.box(TEAL,x,.058,.016,1.88,.117,2.36)
        for y in (-.426,.426):
            g.box(BRONZE,x+y,.132,.065,.819,.05,2.232)
            g.box(OPAL,x+y,.169,1.39,.49,.028,.63)
            g.box(SILVER,x+y*.28,.221,.88,.046,.053,.52)
        g.box(SIGN,x,.073,2.59,1.93,.125,.43)
        g.lettering(word,x,.148,2.59,1.3,.24,ICE)
    if upper:
        for i in range(2):stall(f.sub(f.label+' | green counter',-10.08,-(14+5*i),0,-pi/2),2,6+i)
        return
    sign(f,-4.34,8.5,2.99,'←  餐具回收',3.21)
    sign(f,-.89,8.5,2.99,'自选餐区  ↑',3.21)
    for i in range(3):
        f.box('Plain_2361ab',-9.38,-9.27,i*.305,.67,.58,.299)
        f.box(SILVER,-8.6,-9.29,.145+.377*i,.65,.84,.043)
    for x in (-8.9,-8.3):
        f.box(SILVER,x,-9.29,.027,.043,.83,1.022)
    # Freestanding two-sided green buffet island. Both ends are open.
    for k in range(2):
        y=14.91+4.18*k
        f.box(SIGN,-4.05,-y,.052,1.294,4.154,.834)
        f.box(SILVER,-4.05,-y,.882,1.4,4.177,.08)
        for j in range(5):
            d=-y+(j-2)*.794
            f.rod(SILVER,(-4.02,d,.958),(-4.02,d,1.145),.341,16,True)
            f.rod([OAK,'Plain_eba542','Plain_8eab42'][j%3],(-4.02,d,1.14),(-4.02,d,1.16),.294,14,True)
            f.rod(SILVER,(-4.375,d,1.49),(-4.326,d,1.48),.347,18,True)
            f.rod(DARK,(-4.326,d,1.48),(-4.317,d,1.478),.291,18,True)
    sign(f,-4.05,12.69,2.92,'A 区   自选餐台',3.13)
    # Curved dark floor inlay around the stair base seen at 00:54.
    for r in (4.65,7.23):
        for i in range(32):
            a,b=pi*(.5+i/32),pi*(.5+(i+1)/32)
            f.face(DARK,*[(8+x*cos(t),-22+x*sin(t),.009) for x,t in ((r,a),(r+.29,a),(r+.29,b),(r,b))])
    for x in (-7.27,-1.57,1.59):
        f.box(DARK,x,-9.55,.003,.107,18.71,.003)
    for d in (3.51,11.44,25.74,52.99,74.32,99.92,109.33):
        f.box(DARK,0 if d<75 else 7,-d,.003,21.54 if d<75 else 24 if d<108 else 13.8,.138,.003)

def seat_rows(f,style):
    def bay(rows,starts,count):
        for y in starts:
            for j,x in enumerate(rows):
                for i in range(count):
                    table(f,x,-y-i*1.736,style,int(y)*17+j*5+i)
    if style==1:
        bay((3.04,6.04,8.98),(4.8,12.55),3)
    else:
        bay((2.7,5.7,8.8),(6.51,13.73),2)
        bay((-5.8,-2.74),(12.8,19.51),2)
    bay((-5.56,-2.69,2.69,5.56,8.53),(27.76,37.03,46.31),3)
    bay((-12.93,-9.04,-5.72,-2.73,2.73,5.72,9.04,12.93,16.35),(56.68,66.46),4)
    bay((-3.48,-.38,7.34,10.37),(78.88,86.94,98.16),3)
    bay((14.16,17.22),(78.88,),4)
    bay((8.6,18.97,21.94),(111.71,119.4),3)
    # Vertical planting dividers break only the long runs, not the cross passages.
    for x,y in [(1.44,13.68),(1.44,30.3),(-14.56,59),(14.56,59),(14.56,69.2),(12.5,81)]:
        f.box(SLATE if style==2 else CAP,x,-y,0,.42,4.69,.688)
        f.box(SILVER,x,-y,.681,.48,4.74,.045)
        for j in range(20):
            s=j*2.37;d=-y-2.14+.225*j
            f.rod('Plain_47783d',(x,d,.709),(x+.129*cos(s),d+.103*sin(s),.941+.108*cos(3*s)),.123,6,True,end=.055)

def services(f,style):
    upper=style==2
    # Shared structural bays and ducts leave a continuous view through the hall.
    for ranges,depths in [((-7.23,-1.51,4.16,9.89),(10.75,29.32,38.6,47.89)),
                          ((-14.63,-7.33,1.43,7.36,14.63),(58.38,68.16)),
                          ((-5.04,1.37,8.91,12.62),(80.62,88.62,99.84)),
                          ((6.43,17.61,23.18),(112.46,121.06))]:
        for x in ranges:
            for y in depths:
                f.box(PAINT,x,-y,0,.63,.652,4.32)
                f.box(SILVER if upper else LIME,x,-y,.002,.664,.682,.809)
                f.box(CAP,x,-y,3.89,.82,.838,.42)
    for rows,a,b in [((-7.5,0,7.5),0,52),((-15,-7.5,0,7.5,15),52,76),((-7.5,0,7.5,15),76,108),((7.5,15),108,126)]:
        for x in rows:
            gaps=[(a,b)]
            if x==7.5 and a==0:gaps=[(a,18.69),(25.11,b)]
            if x==15 and a==76:gaps=[(a,89.91),(96.32,b)]
            for c,e in gaps:
                f.box('Plain_585d65' if upper else SOFFIT,x,-(e+c)/2,3.89,.67,e-c,.368)
                f.rod(REDPIPE if upper else WHITE,(x-.62,-c,4.08),(x-.62,-e,4.08),.059)
                for i in range(34):
                    y=2.19+i*3.94
                    if not c+.43<y<e-.43:continue
                    if upper:
                        f.rod(BRONZE,(x,-y,3.92),(x,-y,3.48),.03)
                        for j in range(6):
                            u=x+.456*cos(j*tau/6);d=-y+.456*sin(j*tau/6)
                            f.rod(BRONZE,(x,-y,3.49),(u,d,3.53),.026)
                            f.rod(ICE,(u,d,3.36),(u,d,3.573),.122,9,True,end=.096)
                    else:
                        f.box(ICE,x+1.36,-y,4.065,.728,1.273,.12)
                        f.box(ICE,x-1.59,-y,4.14,.151,2.16,.078)
                    if i%3==0:
                        f.box(BONE,x,-y,3.816,1.112,1.112,.085)
                        f.box(DARK,x,-y,3.796,.87,.87,.03)
                        f.box(PAINT,x,-y,3.769,.629,.632,.04)

def ming_hall(base,upper):
    style=2 if upper else 1
    name='M11 | L3' if upper else 'M11 | L2'
    f=base.sub(name,0,0,9.08 if upper else 4.55)
    envelope(f.sub(name+' | aligned wings'),upper)
    if not upper:
        upper_stair(f.sub(name+' | SW stair',0,-14))
        upper_stair(f.sub(name+' | NE stair',24,-101,0,pi))
    pantry(f.sub(name+' | entrance'),upper)
    # Service counters on the far wall stay behind the free-standing buffet.
    for x,first,n in [(-10.09,24.8 if upper else 14.8,5 if upper else 7),(-18.1,54.7,4),(-8.09,78.73,5)]:
        for i in range(n):
            stall(f.sub(name+' | stalls',x,-first-i*5,0,-pi/2),style,i)
    if upper:
        sign(f,0,27.13,3.01,'成都美食集市',4.47,RUBY)
        for y in (29.6,38.94,48.02):
            f.box('Plain_69615c',10.5,-y,.01,.217,5.84,1.386)
            f.box(WALNUT,10.26,-y,.14,.501,5.72,.35)
    seat_rows(f.sub(name+' | dining'),style)
    services(f.sub(name+' | MEP and pillars'),style)
    for x,d,label in [(0,51.36,'用餐区  ↑'),(4.12,76.78,'↑  餐厅北区'),(12.4,107.2,'楼梯  ↗' if not upper else '←  下楼')]:
        sign(f,x,d,3.01,label,3.09)
    for x,y in [(6.97,17.56),(16.84,97.32)]:
        sign(f,x,y,2.939,'↓  二楼' if upper else '↑  三楼',2.66)

def dining(model):
    if not model.high or not model.frames:return
    if model.name.startswith('Z'):
        from third_dining import third_hall
        third_hall(model.frames[3])
    else:
        for upper in (False,True):ming_hall(model.frames[10],upper)
