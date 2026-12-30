"""Z11. Use all six photos from 三饭. Dimensions below are estimates in metres."""
from math import atan2
from parts import *
from roofs import roof, coping, duct

H = 14.19
GREEN = 'Mosaic_335c4f'
IRON = 'Steel_34453e'
TILE = 'StripTile_ae6759'
LINES = 'Plain_814f46'
GREY = 'Plain_525550'

def band(f,left,right,y,d=0):
    for z in (y,y+.19):
        f.box(LINES,(left+right)*.5,d+.014,z,right-left,.037,.026)

def brick(f,left,right,d=0,z=0,h=H):
    f.panel(TILE,left,right,d,z,h)
    if f.high:
        for y in (4.388,9.12,13.46):
            if y>z and y+.3<h:
                band(f,left,right,y,d)

def eastern(f):
    # Recess the hall in the existing footprint. At street level only 2.8 m
    # separate the outside wall line from the road. All seven risers fit inside.
    f=f.sub('E | brick returns, incised bands',-12,0)
    left,right=-f.w*.5+12,f.w*.5+12
    low,high=-14.45,14.45
    brick(f,left,low)
    brick(f,high,20.17)
    brick(f,low,high,z=12.662)
    brick(f,44.53,right)
    for x,angle in ((low,-pi/2),(high,pi/2)):
        g=f.sub('E | tiled reveals',x,0,0,angle)
        if x==high and f.high: continue
        brick(g,min(0.,-4.49*sin(angle)),max(0.,-4.49*sin(angle)),0.,.04,12.66)
        if f.high:
            g.vent(-2.67*sin(angle),.032,2.78,1.11,.42)
            g.box(IRON,-2.11*sin(angle),.081,1.33,2.55,.144,1.12)
            g.box(CAP,-2.11*sin(angle),.172,1.43,2.35,.065,.91)
    f.box(RED,0,-2.18,12.612,28.96,4.622,.47)
    f.box(ROSE,0,-.072,12.587,28.97,.165,.083)
    # The attic is lit through five tall slots and broad white-trimmed windows.
    for j in range(5):
        x=low-2.06-j*1.29
        f.window(x,.022,1.24,.58,7.41,1,(.45,.79),IRON,PANE,None)
        f.box(ROSE,x-.34,.116,1.11,.115,.242,7.734)
        f.box(TEAL,x,.096,4.32,.592,.18,1.069)
        if f.high:
            f.vent(x,.048,7.67,.574,.96)
    f.window(low-4.63,.06,9.61,8.33,2.94,6,(.703,),IRON,PANE,None)
    f.window(low-12.24,.06,9.61,4.34,2.94,3,(.703,),IRON,PANE,None)
    f.window(left+2.99,.051,1.33,3.53,11.077,3,(.3,.39,.72,.81),IRON,BLINDS,None)
    f.vent(low-12.11,.091,3.34,1.53,.77)
    f.box(RED,low-8.71,.612,.046,16.891,1.19,.58)
    f.box(CAP,low-8.71,.612,.619,16.94,1.23,.082)
    for j in range(3):
        f.window(50.82,.042,1.38+4.5*j,6.33,2.67,5,(.68,),IRON,PANE,None,openers=j==2)
        f.window(57.88,.04,1.3+4.5*j,2.14,2.83,2,(.69,),IRON,BLINDS,None)
    f.box(TEAL,55.36,.019,.01,.77,.378,H)
    if f.high:
        f.pipe(45.33,.194,13.76)
        f.pipe(left+5.37,.176,13.75)
        for j in range(3):
            f.box(ROSE,(-10.31+j*10.31),-2.19,12.351,.24,4.44,.275)
            f.lamp((-10.31+j*10.31)+1.21,-2.48,12.61,.166)
        f.box(IRON,0,-.027,H+.12,29,.138,.171)
        f.box(IRON,0,-1.3,H+.12,29,.138,.171)
        for i in range(17):
            f.box(SILVER,1.74*(i-8),-.68,H+.11,.072,1.42,.088)
    g=f.sub('E | inset jade curtain wall',0,-4.52)
    from dining import door_cut
    door_cut(g,TEAL,low,high,0.,.01,12.81,-1.36,16.78/7,[.944])
    for i in range(3):
        x=(i-1)*9.52
        g.window(x,.055,5.092,9.32,2.44,7,(.28,.69),IRON,PANE,None,.071,openers=(i!=1))
        g.window(x,.062,7.67,9.32,.762,7,(),IRON,BLINDS,None)
        g.window(x,.049,9.42,9.32,2.78,7,(.23,.67),IRON,PANE,None,.069,openers=i==2)
        g.vent(x,.097,11.621,9.32,.561)
    for x in (-4.76,4.76):
        g.box(TEAL,x,.111,.91,.44,.39,11.73)
    for y,h in ((3.966,1.122),(7.515,.191),(8.478,.913)):
        g.box(GREEN,0,.102,y,28.9,.243,h)
    g.box(MILK,-1.36,.156,3.867,17.14,.215,.345)
    g.entrance(-1.36,.108,.944,16.78,7,open_center=True)
    g.window(-12.041,.058,1.97,4.28,2.026,3,(.5,),IRON,BLINDS,None)
    g.box(CAP,-12.041,.177,.953,4.31,.46,.605)
    g.entrance(8.31,.093,.943,2.17,1,IRON)
    g.box(RED,12.28,.316,.93,4.39,.686,3.41)
    g.window(12.09,.68,2.983,2.033,.493,2,(),IRON,PANE,None)
    g.box(SIGN,12.211,.734,3.721,4.522,.184,.936)
    if f.high:
        g.box(GREEN,-1.38,.237,4.209,13.064,.166,.871)
        g.lettering('中山大学东校园第三食堂',-1.38,.373,4.65,11.6,.573,'Steel_c1bca9',.089)
        g.lettering('至善学生活动中心 (三楼)',12.104,.856,4.416,3.936,.271,PAINT)
        g.lettering('东校园第四食堂 (二楼)',12.104,.856,4.025,3.89,.27,PAINT)
    for k in (-1,1):
        # The reference shows flat faces on the east piers and a single round
        # post at the north entrance. The ground plinth steps out on all sides.
        x=k*7.49-1.22
        f.box(MILK,x,-.578,.069,.794,1.037,12.58)
        f.box(GRANITE,x,-.578,.058,.917,1.176,1.083)
        if f.high:
            f.box('Plain_1a4066',x,-.042,1.528,.61,.049,.89)
            f.box(PAINT,x,-.009,1.68,.477,.019,.336)
            f.box(RUBY,x,.003,1.83,.293,.01,.041)
            f.box(MILK,x,-.561,1.14,.845,1.077,.116)
    f=f.sub('E | stone forecourt and access ramp')
    f.box(GRANITE,0,-3.11,.024,28.93,2.841,.918)
    f.stairs(-1.11,-1.693,.943,26.65,.846,2.24,7,open_below=False)
    f.box(CAP,-.42,1.39,.015,29,1.66,.079)
    for x in (-14.18,-8.71,6.26,13.21):
        f.box(GRANITE,x,-.446,.077,.221,2.613,.338)
    ramp=f.sub('E | ramp and three rail runs',12.23,1.064,0,-pi/2)
    ramp.box(ROSE,.861,1.108,.01,3.8,2.23,.924)
    ramp.box(STEP,.861,1.108,.927,3.8,2.23,.035)
    ramp.beam(RED,(0,2.22,0),(0,11.68,-.84),2.041,.94,footing=True)
    ramp.beam(STEP,(0,2.22,.94),(0,11.68,.1),1.98,.033)
    for j in (-1,1):
        if j<0:
            ramp.rail((j*.954,.066,.95),(j*.954,2.22,.95),.91,3)
        ramp.rail((j*.954,2.22,.95),(j*.954,11.68,.117),.91,3)
    if f.high:
        for i in range(6):
            f.box(GRANITE,-12.7+4.59*i,1.42,.095,.069,1.68,.006)
        f.box(GRANITE,0,2.218,.095,29,.094,.006)

def fins(f):
    # Three sloping segments and two landings behind the porcelain screen.
    f=f.sub('E | screened open stair',8.17,0)
    w=24.36
    if f.high:
        f.box(SOFFIT,w*.5,-2.38,H-.26,w,4.73,.26)
        f.box(TILE,w,-1.138,.01,.212,2.36,H)
    else:
        f.panel('Plain_493e37',0,w,-2.25,.032,H)
        f.box(SOFFIT,w*.5,-1.16,H-.25,w,2.36,.25)
        for x in (0,w):
            f.box(TILE,x,-1.138,.01,.212,2.36,H)
        for j in range(3):
            y=4.55*j
            f.box(CAP,w*.5,-1.25,y+.031,w,2.12,.22)
            if j<2:
                stair=f.sub('E | stair behind fins',18.72,-1.22,0,pi*.5)
                if f.high:
                    stair.stairs(0,.06,y+4.84,1.55,4.63,8.46,26)
                else:
                    stair.beam(MILK,(0,0,y+4.64),(0,8.53,y+.03),1.55,.21)
            for k in range(6):
                f.window(2.1+k*4.023,-2.17,y+1.18,3.17,2.45,3,(.64,),IRON,PANE,None)
    path=[(0,2.28),(2.93,2.28),(7.4,4.33),(10.1,4.33),(14.85,6.36),
          (17.56,6.36),(21.79,8.29),(w,8.29)]
    for (x,y),(u,z) in zip(path,path[1:]):
        f.face(TILE,(x,.046,0),(u,.046,0),(u,.046,z),(x,.046,y))
        f.beam(RED,(x,-.06,y-.075),(u,-.06,z-.075),.32,.136)
    for i in range(22):
        x=.296+i*(w-.59)/21
        for (a,y),(b,z) in zip(path,path[1:]):
            if a-.001<=x<=b+.001:
                base=y+(z-y)*(x-a)/(b-a)
                break
        f.box(MILK,x,-.23,base-.133,.406,.977,H+.41-base)
        if f.high:
            f.box(CAP,x,-.23,H+.27,.458,1.04,.09)
            f.box(MILK,x,-.21,12.89,.414,1.37,.16)
    f.box(MILK,w*.5,-.31,12.85,w,.81,.31)
    f.box(TILE,9.95,.473,.024,19.9,1.09,.39)
    f.box(TILE,23.76,.478,.02,1.2,1.1,.43)
    f.box(JOINT,21.58,.174,.062,3.41,.36,3.44)
    f.vent(21.58,.361,2.92,3.24,.54)
    f.box(ONYX,21.58,.371,.089,3.12,.047,2.82)
    if f.high:
        for i in range(4):
            f.box(SIGN,21.61,.398,.087+i*.631,3.044,.029,.028)

def north(f):
    f=f.sub('N | brick stair tower and reveals')
    a,b=-f.w/2,f.w/2
    brick(f,a,-13.68)
    brick(f,-13.68,11.76,z=12.99)
    brick(f,11.76,b)
    for x in (-13.68,11.76):
        f.box(TILE,x,-2.51,.01,.312,5.21,13.03)
    f.box(SOFFIT,-.89,-2.55,12.965,25.33,5.25,.18)
    if f.high:
        from zhishan_public import north_stairs
        north_stairs(f)
        f.box(MILK,.534,-4.753,3.531,12.52,.24,.67)
    else:
        f.panel(TEAL,-13.73,11.79,-5.04,.01,13.1)
        f.window(-1.24,-4.99,4.74,22.17,3.71,16,(.24,.73),IRON,PANE,None)
        f.window(-1.24,-4.99,9.34,22.17,3.52,16,(.71,),IRON,PANE,None)
        f.window(9.113,-4.91,.94,4.249,3.13,4,(.28,.7),IRON,BLINDS,None)
        f.entrance(.633,-4.95,.55,12.48,6,BRONZE)
        f.box(MILK,.534,-4.753,3.531,12.52,.24,.67)
        f.box(RED,-8.44,-2.541,.038,.893,5.412,12.97)
        # The stairwell behind the left-hand slots remains open to the forecourt.
        for j in range(3):
            h=j*4.55
            f.box(MILK,-11.05,-2.04,h+.212,4.69,5.11,.24)
            f.box(RED,-11.05,.211,h+.165,4.67,.396,.76 if j else .318)
            if j<2:
                t=f.sub('N | stair flights',-11.19,-4.14,0)
                t.stairs(-1.03,0,h+2.73,1.79,2.27,3.79,13,(.453,))
                t.box(CAP,.01,-.41,h+2.47,3.91,.82,.26)
                t=t.sub('N | stair flights',1.01,3.78,0,pi)
                t.stairs(0,0,h+5.,1.78,2.27,3.78,13,(-.45,))
            if j:
                f.rail((-13.52,.18,h+.82),(-8.8,.18,h+.82),.86,3,IRON)
            f.box(RED,-6.52,-.146,h+3.98,3.26,.69,.408)
        f.box(RED,-4.81,-.283,3.84,.553,.797,9.41)
        f.box(TILE,-6.697,-4.57,.46,3.61,1.02,3.81)
        f.box(TILE,-6.697,-.31,3.83,3.55,.66,.713)
        for j in range(2):
            f.rail((-8.21,-.031,4.67+j*4.53),(-4.91,-.031,4.67+j*4.53),1.011,3,IRON)
    f=f.sub('N | two stacked loggias')
    f.box(GRANITE,-.19,-1.11,.018,24.03,8.151,.526)
    f.stairs(-.361,2.97,.55,24.39,.502,1.205,4,open_below=False)
    for h in (5.12,9.52):
        f.box(SOFFIT,.698,-1.932,h-.399,11.664,6.471,.399)
        f.box(GREEN,.691,1.266,h-.493,11.69,.261,.806)
        f.box(MILK,.691,1.266,h+.313,11.69,.261,.829)
        f.box(GREEN,6.39,-1.913,h-.493,.241,6.32,.801)
        f.box(MILK,6.39,-1.913,h+.308,.241,6.32,.834)
        f.rail((-5.106,1.307,h+1.142),(6.37,1.307,h+1.142),.18,1,IRON,1.56)
        f.rail((6.43,1.267,h+1.142),(6.43,-4.93,h+1.142),.18,1,IRON,1.56)
        if f.high:
            f.lettering('中山大学东校园第三食堂' if h<5 else '中山大学东校园第四食堂',
                        .306,1.468,h+.745,9.834,.581,GEM,.08)
            for x in (-3.63,.29,4.23):
                f.box(WHITE,x,-1.762,h-.511,.244,5.73,.136)
                f.lamp(x+.62,-1.76,h-.398,.13)
    f.rod(MILK,(6.41,1.202,.497),(6.41,1.202,13.056),.413,32 if f.high else 12,True)
    f.box(TILE,-.198,.754,12.958,14.509,2.34,1.35)
    f.box(CAP,-.198,.755,14.298,14.73,2.42,.071)
    f.box(TEAL,9,0,.53,1.4,.71,12.73)
    for h in (.85,5.13,9.53):
        f.window(9.418,-.413,h,4.345,3.277,3,(.7,),IRON,PANE,None)
    f=f.sub('N | ribbon windows and service doors')
    for j in range(3):
        f.window(13.644+1.63*j,.045,.939,.967,11.49,1,(.24,.34,.61,.75),IRON,BLINDS,None)
    f.vent(-18.14,.061,.58,2.6,3.279)
    f.box(PATINA,-15.456,.416,2.57,2.34,.92,.243)
    f.panel(BRONZE,-16.124,-14.93,.07,.55,2.57)
    f.box(STEP,-17.841,.556,.046,9.048,1.237,.506)
    for j in range(3):
        f.window(-27.77,.037,1.08+j*4.491,8.46,2.54,6,(.72,),IRON,PANE,None,openers=j==1)
        f.window(23.47,.044,1.08+j*4.491,8.36,2.618,6,(.7,),IRON,PANE,None)
    if f.high:
        for x in (-22.16,18.31):
            f.pipe(x,.173,13.78)
        for i in range(4):
            x=-7.59+1.01*i
            y=-1.543+.23*cos(i)
            color=(RUBY,SIGN,'Plain_b63e20',GEM)[i]
            f.box(color,x,y,.55,.871,.68,1.918)
            f.box(ONYX,x,y+.364,.747,.73,.054,1.256)
            f.box(LIGHT,x,y+.371,2.179,.69,.044,.147)
            for k in range(4):
                f.box(CAP,x,y+.409,.935+k*.19,.478,.029,.038)


def west(f):
    a,b=-f.w*.5,f.w*.5
    brick(f,a,-9.6)
    brick(f,17.7,18.12)
    brick(f,19.58,b)
    brick(f,18.12,19.58,z=2.62)
    # Only the two real door bays are left clear through the stair backing.
    for l,r,z,h in [(-9.6,-4.99,.01,H),(-4.99,1.49,4.56,H),(1.49,9.90,.01,H),
                    (9.90,11.98,.01,5.12),(9.90,11.98,8.05,H),(11.98,17.7,.01,H)]:
        f.panel('Plaster_81746a',l,r,-3.82,z,h)
    f.window(14.86,-3.78,5.75,5.23,1.94,5,(.692,),IRON,PANE,None)
    f.entrance(-1.75,-3.82,.944,6.48,3,IRON,open_center=True)
    f.entrance(10.94,-3.82,5.12,2.08,1,IRON,open_center=True)
    for x in (9.90,11.98):
        f.box(MILK,x,-4.17,5.12,.101,.72,2.93)
    f.box(STEP,10.94,-4.17,4.96,2.08,.70,.16)
    f.box(MILK,10.94,-4.17,8.05,2.08,.70,.183)
    for x in (-9.64,17.74):
        f.box(TILE,x,-1.897,.01,.23,3.91,H)
    for j in range(3):
        y=4.49*j
        f.window(-24,.044,1.44+y,19.13,1.88,14,(.74,),IRON,PANE,None,openers=j>0)
        f.vent(-24,.042,3.41+y,18.92,.42)
        f.window(-12.38,.044,1.47+y,1.86,2.46,2,(.77,),IRON,BLINDS,None)
        f.window(-37.24,.05,1.42+y,2.092,2.31,2,(.74,),IRON,PANE,None)
        f.window(25.782,.045,1.317+y,4.92,2.77,4,(.812,),IRON,PANE,MILK)
        f.window(36.324,.05,1.362+y,9.87,2.566,7,(.69,),IRON,PANE,None)
    f.vent(21.18,.11,1.88,2.7,1.428)
    # Separate recessed service door under the green hood, normally closed.
    for x in (18.12,19.58):
        f.box(ROSE,x,-.303,.01,.104,.637,2.62)
        f.box(IRON,x,-.591,.012,.141,.142,2.61)
    f.box(STEP,18.85,-.32,.01,1.47,.749,.096)
    f.box(SOFFIT,18.85,-.32,2.56,1.47,.73,.08)
    f.box(DARK,18.85,-.627,.062,1.462,.104,2.552)
    f.box(PATINA,18.85,-.56,.161,1.253,.044,2.246)
    f.box(SILVER,19.291,-.503,.971,.061,.093,.312)
    if f.high:
        f.vent(18.85,-.52,.299,1.112,.443)
        f.lamp(18.85,.592,2.613)

    f.box(TEAL,18.932,.792,2.611,2.841,1.775,.21)
    f.box(RED,30.81,.614,.015,20.611,1.382,.631)
    f.box(ROSE,30.81,.614,.631,20.71,1.418,.081)
    f.box(RED,-24.87,.668,.012,28.941,1.338,.688)
    if f.high:
        for x in (-35.25,-14.61,17.538,29.17,42.29):
            f.pipe(x,.206,13.43)
        for x in (-30.12,-26.61,-22.57):
            f.vent(x,.135,.793,2.24,.461)
        for j in range(2):
            f.rod(CAP,(-36.14,.12,.84+j*.171),(-11.04,.12,.84+j*.171),.031,7)
    f=f.sub('W | open entrance and west gallery')
    # The three narrow windows belong to the storey over the portico.
    f.box(TILE,-3.02,-1.616,4.56,7.87,4.422,7.22)
    f.box(ROSE,-3.02,-1.616,11.78,7.87,4.422,.26)
    f.box(MILK,-3.02,-1.616,4.421,7.87,4.422,.14)
    for i in range(3):
        u=-4.35+i*1.26
        f.window(u,.64,4.991,.663,5.481,1,(.446,.72),IRON,BLINDS,None)
        f.vent(u,.775,9.551,.643,1.121)
    f.box(TILE,-7.395,-1.864,.01,4.472,3.765,5.61)
    f.box(MILK,-5.08,-1.886,.01,.182,3.89,4.421)
    for i in range(3):
        for j in range(3):
            f.window(-8.991+i*.891,.049,1.523+j*.771,.494,.424,1,(),IRON,PANE,None)
    f.stairs(-1.785,-.15,.944,6.67,.90,1.67,5,open_below=False)
    f.box(STEP,(-5.12+2.43)/2,-1.985,.01,7.55,3.67,.934)
    f.box(ROSE,-5.227,.758,.01,.232,1.76,1.027)
    f.box(CAP,-5.227,.758,1.037,.251,1.781,.081)
    f.box(SIGN,-1.75,-3.699,3.889,6.463,.166,.526)
    if f.high:
        f.lettering('第三食堂   西门',-1.75,-3.59,4.155,2.389,.272,LIGHT,.014)
        for x in (-4.141,-1.75,.641):
            f.lamp(x,-1.56,4.421,.208)
        f.rail((-4.87,1.51,.172),(-4.87,-.15,.955),.91,2)
        f.rail((-4.87,-.15,.955),(-4.87,-1.31,.955),.91,2)
    # A continuous brick parapet follows the actual treads. Split the two
    # sloping profiles into quads to avoid diagonals through the opening.
    line=[(1.55,.944),(2.43,.944),(9.76,5.12),(17.74,5.12)]
    for (x,z),(u,y) in zip(line,line[1:]):
        a,b=z+.756,y+.756
        c,e=z+3.306,y+3.306
        f.face(TILE,(x,.108,.012),(u,.108,.012),(u,.108,b),(x,.108,a))
        f.face(TILE,(x,.132,c),(u,.132,e),(u,.132,H),(x,.132,H))
        f.beam(TILE,(x,-.026,a-.985),(u,-.026,b-.985),.262,.986)
        f.beam(ROSE,(x,-.021,a),(u,-.021,b),.284,.071)
        f.rail((x,-.018,a+.07),(u,-.018,b+.07),.347,2)
        f.beam(SOFFIT,(x,-1.844,c),(u,-1.844,e),3.956,.238)
        f.beam(ROSE,(x,.042,c),(u,.042,e),.212,.088)
    # The left-hand reveal frames the opening without closing the landing.
    f.box(TILE,1.568,-.035,.01,.174,.31,4.24)
    f.box(TILE,1.238,-1.847,4.25,.648,3.953,H-4.25)
    f.box(CAP,17.377,-.121,5.88,.421,.528,2.731)
    st=f.sub('W | west flight',9.76,-1.985,0,pi/2)
    st.stairs(0,0,5.12,3.67,4.176,7.33,23)
    f.box(STEP,13.73,-1.985,4.865,7.94,3.67,.255)
    if f.high:
        f.rail((2.43,-3.586,.981),(9.76,-3.586,5.155),.931,3)
        f.box(LINES,9.652,.123,1.317,16.079,.034,.023)
        f.box(LINES,13.726,.127,4.479,7.89,.034,.023)
        for x in (3.13,6.55,10.97,15.77):
            f.lamp(x,-2.12,4.25+4.176*min(1,(x-2.43)/7.33),.152)
    f.window(14.13,.165,9.671,4.64,2.809,4,(.73,),IRON,PANE,MILK)
    f=f.sub('W | cantilevered steel canopy')
    # Stop at the tower face. The outer portion runs across the full bay.
    f.box(SILVER,5.6,2.299,8.677,23.279,3.398,.195)
    f.box(SILVER,9.362,.366,8.677,15.755,.468,.195)
    f.box(SILVER,1.209,.367,8.677,.553,.466,.195)
    f.box(IRON,5.6,3.998,8.570,23.397,.106,.17)
    for i in range(15):
        x=-5.8+1.62*i
        f.box(SILVER,x,2.303,8.496,.123,3.394,.219)
        if f.high and i<14:
            f.box(CAP,x+.734,2.93,8.655,1.146,1.298,.036)
            f.box(WHITE,x+.734,2.93,8.629,.781,1.011,.031)
    # Rounded end with a radial soffit.
    for i in range(12):
        a=i*pi/12
        b=(i+1)*pi/12
        f.prism(SILVER,[(-6.,1.932),(-6.-2.066*sin(a),1.932-2.066*cos(a)),
                        (-6.-2.066*sin(b),1.932-2.066*cos(b))],8.575,8.851)
    if f.high:
        for x in (-5.45,-.71,5.14,11.12,16.89):
            face=.595 if x<.9 else .132
            f.rod(PATINA,(x,face+.103,10.526),(x,3.768,8.829),.044,8)
            f.box(IRON,x,face+.086,10.417,.211,.174,.212)

def drum(f):
    # Rotate the local origin to the surveyed south end, with a narrower visible
    # arc flanked by red brick blades, stainless steel ducts and drain pipes.
    f.panel(TEAL,-f.w*.5,f.w*.5,0,.034,H)
    for x in (-7.55,7.55):
        f.box(TILE,x,1.47,.041,2.86,3.106,H+.03)
        f.box(RED,x*1.126,3.92,.021,.33,3.379,14.372)
        f.box(RED,x*1.04,4.07,.031,.17,2.65,13.56)
        if f.high:
            f.box(SILVER,x*.958,3.457,4.21,.63,.57,9.63)
            f.box(SILVER,x*.886,3.462,13.49,1.31,.575,.44)
            f.box(SILVER,x*.863,3.41,12.99,.74,1.71,.56)
            f.pipe(x*.849,4.131,11.66)
            for j in range(8):
                f.box(DARK,x*.956,3.486,4.64+j*1.103,1.32,.72,.061)
            for j in range(3):
                f.box(WHITE,x*.954,3.361,1.033+j*.94,.984,.64,.732)
                f.vent(x*.954,3.707,1.165+j*.94,.812,.47)
    c=f.sub('S | green ceramic drum',-.22,3.07)
    n=40 if f.high else 22
    radius=5.94
    # Full roof and a 240 degree glazed sweep. The rear connects to the hall.
    outline=[(radius*sin(i*tau/n),radius*cos(i*tau/n)) for i in range(n)]
    c.prism(TEAL,outline,14.168,15.198)
    c.prism(ROOF,[(x*.973,z*.973) for x,z in outline],15.187,15.244)
    for i in range(n):
        a,b=outline[i],outline[(i+1)%n]
        diff=V(b)-V(a)
        g=c.sub('S | transoms, vents and roof rails',*a,0,atan2(diff.y,diff.x))
        w=diff.length
        if (a[1]+b[1])*.5 > -3.3:
            g.box(GREEN,w*.5,0,.019,w+.031,.183,1.12)
            for j in range(3):
                y=1.047+j*4.682
                g.panel(BLINDS,0,w,0,y,y+3.559)
                g.box(IRON,0,.039,y,.052,.123,3.563)
                g.box(GREEN,w*.5,.041,y+3.498,w+.044,.222,1.191)
                if f.high:
                    g.box(PATINA,w*.5,.093,y+3.442,w+.024,.143,.064)
                    for t in (.107,.888,1.779,2.647,3.482):
                        g.box(IRON,w*.5,.048,y+t-.028,w+.009,.107,.056)
                    if (i+2*j)%5:
                        g.box(IRON,w*.49,.04,y+.873,.042,.074,1.803)
                    if (i,j) in ((3,2),(1,1),(37,1),(4,0)):
                        y+=1.749
                        g.face(PANE,(0,.38,y),(w,.38,y),(w,.097,y+.886),(0,.097,y+.886),
                               uv=[(0,y),(w,y),(w,y+.886),(0,y+.886)])
                        g.box(DARK,w*.5,.392,y,w,.077,.051)
                        for x in (0,w):
                            g.rod(IRON,(x,.387,y),(x,.081,y+.9),.026)
        g.rod(IRON,(0,-.08,15.132),(0,-.08,16.049),.029,6)
        for t in ((.21,.46,.69,.807) if f.high else (.807,)):
            g.rod(IRON,(-.018,-.08,15.21+t),(w+.018,-.08,15.21+t),.027 if t<.8 else .038,7)
    h=f.sub('S | brick planter',-.22,3.07)
    for i in range(40):
        a=pi*(i/40-.5)
        b=pi*((i+1)/40-.5)
        def point(r,t):
            return (r*sin(t),r*cos(t)*.784)
        h.prism(ROSE,[point(9.46,a),point(9.46,b),point(9.11,b),point(9.11,a)],.018,.943)
        h.prism(RED,[point(9.51,a),point(9.51,b),point(9.08,b),point(9.08,a)],.93,1.048)
        h.face('Plain_495737',(*point(9.21,a),.96),(*point(9.21,b),.96),
               (*point(5.65,b),.96),(*point(5.65,a),.96))


def northwest(model):
    # Upper open crown visible at 00:54 of the original ride.
    p=V(((1374-1398)*1.55, (1029-1019)*1.55,0.))
    c=model.facade('NW | arc and roof band',p)
    n=26 if model.high else 14
    chord=[(14.24*cos(2.44+1.98*i/n),14.24*sin(2.44+1.98*i/n)) for i in range(n+1)]
    model.face(c.label,ROOF,[c.at(0,0,H+.031)]+[c.at(*p,H+.031) for p in chord[::-1]])
    for j,(a,b) in enumerate(zip(chord,chord[1:])):
        delta=V(a)-V(b)
        w=delta.length
        g=c.sub(c.label,*b,0,atan2(delta.y,delta.x))
        g.box(TILE,w/2,0,0,w+.017,.297,H+.23)
        g.box(TILE,w/2,0,16.221,w+.037,.474,1.316)
        g.box(CAP,w/2,0,17.537,w+.047,.534,.068)
        if j%int(n/4)==0 or j==n-1:
            g.box(TILE,0,0,H,.433,.478,2.51)
        if j<n*.45:
            for k in range(3):
                g.window(.52*w,.17,1.167+k*4.532,w*.649,2.433,1,(.724,),IRON,PANE,None)

def build(model):
    frames=model.footprint('Z11',H)
    for i,f in enumerate(frames):
        if i!=4:
            coping(f,TILE,H,.164,RED)
        if i==1:
            north(f)
        elif i==3:
            eastern(f)
            fins(f)
        elif i==4:
            drum(f)
        elif i==5:
            west(f)
        else:
            brick(f,-f.w/2,f.w/2)
    if model.high:
        from zhishan_public import public_floors
        public_floors(frames[3])
    northwest(model)
    roof(model,frames[3],15.41,-16.173,H,TILE)
    roof(model,frames[1],6.64,-15.34,H,TILE)
    duct(frames[3],H,[
        [(10.3,-18.),(8.7,-18.),(8.7,-28.),(25.4,-28.),(25.4,-35.)],
        [(20.,-15.),(34.,-15.),(34.,-8.)],
        [(-20.,-10.),(-20.,-16.),(-29.,-16.)],
        [(24.,-46.),(24.,-58.),(30.,-58.)]],
        [(34.,-8.),(-29.,-16.),(30.,-58.)])
    f=frames[3].sub('Roof | vents over kitchens',-13.29,-9.126,H)
    f.box(GRANITE,0,0,.041,17.1,4.29,.28)
    for i in range(5):
        x=(i-2)*3.226
        f.box(SILVER,x,0,.29,2.746,3.589,.78)
        for s in (-1,1):
            f.rod(IRON,(x,s*.726,1.02),(x,s*.726,1.231),.638,16,True)
            f.rod(SILVER,(x,s*.726,1.19),(x,s*.726,1.273),.463,16,True)
        f.vent(x,1.818,.43,2.276,.532)

