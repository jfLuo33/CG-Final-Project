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
    g.panel(TEAL,low,high,0.,.01,12.81)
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
    g.entrance(-1.36,.108,.944,16.78,7)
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
    for h in (4.71,9.24):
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
    brick(f,17.7,b)
    f.panel('Plaster_675c55',-9.6,17.7,-3.82,.01,H)
    f.window(14.182,-3.78,4.93,5.94,2.132,5,(.692,),IRON,PANE,None)
    f.entrance(-.027,-3.765,1.64,3.88,2,IRON)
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
    f.vent(20.83,.11,2.19,2.7,1.081)
    f.box(JOINT,18.978,.112,.04,1.45,.223,2.63)
    f.box(TEAL,18.932,.792,2.611,2.841,1.775,.21)
    f.box(RED,30.81,.614,.015,20.611,1.382,.631)
    f.box(ROSE,30.81,.614,.631,20.71,1.418,.081)
    f.box(RED,-24.87,.668,.012,28.941,1.338,.688)
    if f.high:
        for x in (-35.25,-14.61,17.139,29.17,42.29):
            f.pipe(x,.206,13.43)
        for x in (-30.12,-26.61,-22.57):
            f.vent(x,.135,.793,2.24,.461)
        for j in range(2):
            f.rod(CAP,(-36.14,.12,.84+j*.171),(-11.04,.12,.84+j*.171),.031,7)
    f=f.sub('W | recessed stair and projecting brick stairwell')
    # A solid, angled upstand hides the lower treads in the same way as the photo.
    f.box(TILE,-3.02,-1.327,.01,7.87,3.844,11.76)
    f.box(ROSE,-3.02,-1.327,11.78,7.87,3.844,.26)
    for i in range(3):
        f.window(-4.35+i*1.26,.64,1.114,.663,9.181,1,(.363,.71),IRON,BLINDS,None)
        f.vent(-4.35+i*1.26,.675,9.551,.643,1.121)
    for i in range(3):
        for j in range(3):
            f.window(-8.991+i*.891,.032,1.523+j*.771,.494,.424,1,(),IRON,PANE,None)
    f.box(TILE,-8.226,-1.864,.01,3.171,3.765,5.61)
    f.box(TILE,9.28,-1.343,.01,16.83,2.85,1.92)
    f.face(TILE,(.87,.108,.012),(17.71,.108,.012),(17.71,.108,5.806),
           (10.92,.108,5.806),(4.48,.108,2.48),(.87,.108,2.48))
    f.face(TILE,(.941,.132,3.883),(4.373,.132,3.883),(10.98,.132,7.251),
           (17.74,.132,7.251),(17.74,.132,H),(.941,.132,H))
    for a,b in (((.94,3.88),(4.37,3.88)),((4.37,3.88),(10.98,7.25)),((10.98,7.25),(17.74,7.25))):
        x,z=a
        u,y=b
        f.beam('Plaster_786c61',(x,-1.88,z),(u,-1.88,y),4.014,.28)
        f.beam('StripTile_89594c',(x,.042,z),(u,.042,y),.212,.088)
    f.box(CAP,17.377,-.121,5.63,.421,.528,1.73)
    if f.high:
        f.box(IRON,14.317,-.364,5.85,5.973,.122,.067)
        f.window(14.33,-.425,5.89,6.057,1.34,5,(.36,),IRON,PANE,None)
        f.box(LINES,9.313,.138,1.718,16.704,.034,.023)
        f.box(LINES,14.318,.168,4.472,6.537,.034,.023)
    for x,y,r in ((.938,2.491,4.49),(10.90,5.81,17.72)):
        f.beam(RED,(x,.02,y-.069),(r,.02,y-.069),.27,.115)
        f.rail((x,.097,y),(r,.097,y),.39,2)
    f.beam(RED,(4.48,.02,2.416),(10.92,.02,5.747),.27,.126)
    f.rail((4.48,.101,2.481),(10.92,.101,5.814),.39,2)
    st=f.sub('W | upper landing',10.94,-1.21,0,pi/2)
    st.stairs(0,0,4.92,2.11,3.322,6.46,20)
    st.box(STEP,0,8.26,1.325,2.11,3.69,.286)
    st.box(STEP,0,-3.324,4.614,2.138,6.65,.316)
    f.window(14.13,.165,9.671,4.64,2.809,4,(.73,),IRON,PANE,MILK)
    f=f.sub('W | cantilevered steel canopy')
    f.box(SILVER,5.6,1.933,8.163,23.279,4.13,.195)
    f.box(IRON,5.6,3.998,8.056,23.397,.106,.17)
    for i in range(15):
        x=-5.8+1.62*i
        f.box(SILVER,x,1.994,7.982,.123,4.06,.219)
        if f.high:
            f.box(CAP,x+.734,2.93,8.141,1.146,1.298,.036)
            f.box(WHITE,x+.734,2.93,8.115,.781,1.011,.031)
    # Rounded end with a radial soffit.
    for i in range(12):
        a=i*pi/12
        b=(i+1)*pi/12
        f.prism(SILVER,[(-6.,1.932),(-6.-2.066*sin(a),1.932-2.066*cos(a)),
                        (-6.-2.066*sin(b),1.932-2.066*cos(b))],8.061,8.337)
    if f.high:
        for x in (-4.73,-1.63,4.89,13.72):
            f.rod(PATINA,(x,.124,10.299),(x,3.768,8.289),.044,8)
            f.box(IRON,x,.22,10.19,.211,.24,.212)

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

