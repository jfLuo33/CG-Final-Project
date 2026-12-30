"""Z11 shared dining floor. East foyer, booths and counters from 77ce.
North cafe and the second exit from d097. Furniture counts are estimates.
"""
import west_join as west
from math import cos, sin, pi, tau
from parts import RED, ROSE, MILK, SOFFIT, SILVER, DARK, PAINT, SIGN, RUBY, OPAL, TEAL, ONYX
from dining import BONE, WALNUT, SLATE, REDPIPE, ICE, OAK, table, stall

H = 3.938
LEATHER = 'Plain_97523d'
COCOA = 'Plain_4a3530'
PARCHMENT = 'Plain_e3c39c'


def _round_booth(f):
    # Horseshoe bench, open to the longitudinal aisle.
    for i in range(18):
        a = -pi*.21 + (i+.5)*pi*1.42/18
        g = f.sub(f.label, 1.588*cos(a), 1.588*sin(a), 0, a+pi/2)
        g.box(WALNUT, 0, 0, 0, .407, .181, 1.094)
        g.box(BONE, 0, -.014, 1.088, .425, .246, .062)
        g.box(LEATHER, 0, -.13, .417, .38, .096, .544)
        g.box(LEATHER, 0, -.337, .102, .363, .509, .352)
    f.rod(DARK, (0,0,0), (0,0,.725), .129, 12)
    f.rod(BONE, (0,0,.719), (0,0,.784), .774, 32, True)
    f.box(SIGN, 0, 0, .785, .17, .11, .005)


def _booth(f, dark=False):
    wood = COCOA if dark else LEATHER
    for s in (-1,1):
        f.box(wood if dark else BONE, s*1.119, 0, .005, .137, 1.686, 1.164)
        f.box(wood, s*.873, 0, .08, .464, 1.632, .374)
        f.box(wood, s*.982, 0, .453, .121, 1.61, .528)
        f.box(ONYX, 0, s*.472, .005, .089, .118, .731)
        f.box(ONYX, 0, s*.472, .002, .663, .12, .06)
    f.box(WALNUT if dark else BONE, 0,0,.726,.818,1.626,.061)
    f.box(SIGN, .221, .4,.788,.129,.176,.005)


def _foyer(f):
    g=f.sub(f.label,-22.845,-12.58,0,-pi/2)
    g.box(WALNUT, 0, 0, .964, 4.718, .142, 1.51)
    g.box(PAINT, 0, .077, 1.022, 4.604, .019, 1.397)
    g.box(SIGN, 0, .102, 2.155, 4.60, .058, .252)
    g.lettering('食堂公示栏', 0, .141, 2.28, 1.4, .18, ICE, .009)
    for i in range(6):
        x=(i-2.5)*.746
        g.box(BONE, x,.096,1.068,.643,.019,1.03)
        g.box(RUBY if i%2 else TEAL, x,.111,1.887,.547,.017,.122)
        for n in range(6):
            g.box(SILVER,x,.111,1.184+n*.104,.513-.037*(n%3),.014,.026)
    for i in range(3):
        x=-8.6+i*1.432
        g=f.sub(f.label, x, -5.041, 0, pi)
        g.box(SILVER,0,0,.016,1.4,.889,2.196)
        g.box([RUBY,SIGN,'Plain_35648a'][i],0,.44,1.882,1.351,.166,.301)
        g.box(OPAL,0,.454,.236,1.296,.042,1.64)
        for j in range(4):
            g.box(ICE,0,.501,.26+j*.401,1.29,.09,.038)
            for k in range(7):
                u=(k-3)*.169
                g.rod((RUBY,OAK,SIGN,PAINT)[(k//2+j)%4],(u,.496,.31+j*.401),
                      (u,.496,.559+j*.401),.055,6,True,end=.047)
    for j,x in enumerate((-20.91,-17.97)):
        for k in range(7):
            table(f,x,-(16.78+1.72*k+(k//4)*2.71),0,17*k+j)
    # The counter runs parallel to the stair wall, opposite the west passage.
    x,d=west.east(10.12,4.675)
    g=f.sub('Z11 | tray return',x,-d,0,-west.ANGLE)
    g.box(WALNUT,0,-.064,.044,5.42,.125,3.466)
    g.window(0,.024,1.116,4.92,1.565,6,(.72,),SILVER,OPAL,MILK,skirt=False)
    g.box(SILVER,0,.499,.022,5.358,.921,.856)
    g.box(DARK,0,.512,.019,5.38,.924,.109)
    g.box(BONE,0,.55,.878,5.472,1.047,.086)
    for u in (-1.72,0,1.72):
        g.box(TEAL,u,.567,.965,1.485,.679,.136)
        g.box(DARK,u,.567,1.102,1.36,.588,.018)
        g.box(SILVER,u,.996,.146,1.655,.036,.688)
    g.box(SIGN,0,.088,2.821,5.237,.174,.593)
    g.lettering('餐具回收',0,.193,3.127,1.697,.306,PAINT,.013)
    for i,u in enumerate((-3.91,-3.063)):
        g.box(('Plain_276391',TEAL)[i],u,.473,0,.682,.723,.941)
        g.box(DARK,u,.473,.932,.74,.806,.089)
        g.box(PAINT,u,.845,.477,.422,.021,.19)
        g.lettering(('可回收','其他')[i],u,.864,.573,.303 if not i else .217,.091,DARK,.006)


def _north_shop(g):
    # The last part of the route opens directly to the splayed north lobby.
    for x in (22.89,25.47,28.05):
        _booth(g.sub(g.label,x,-39.63),True)
    g.box(RED,20.72,-37.626,0,.139,6.553,H)
    g.box(RED,22.723,-34.238,0,4.17,.15,H)
    g.box(PAINT,23.976,-34.699,.091,.681,.084,1.737)
    g.box(RUBY,23.976,-34.754,1.398,.42,.024,.134)
    g.box(RED,23.976,-34.489,.057,.778,.389,1.832)
    k=g.sub(g.label,28.471,-33.501,0,pi)
    k.box(SLATE,0,0,0,2.916,.54,H)
    k.box(TEAL,0,.571,0,2.886,.839,.989)
    k.box(BONE,0,.611,.975,2.949,.934,.091)
    k.box('Plain_253c69',0,.629,2.373,2.938,.838,.863)
    k.lettering('轻食简餐',0,1.077,2.825,1.647,.349,ICE,.012)
    for x in (-.961,0,.961):
        k.box(ICE,x,.525,1.307,.794,.077,.742)
        k.rod(OAK,(x,.57,1.667),(x,.602,1.667),.298,14,True)
        k.rod(RUBY,(x,.607,1.667),(x,.626,1.667),.159,9,True)
    for x in (22.14,25.33,28.52):
        g.rod(ONYX,(x,-37.29,3.28),(x,-37.29,H),.034)
        for i in range(20):
            def tip(j):
                a=tau*j/20
                return x+.498*cos(a),-37.29+.498*sin(a),3.274
            g.rod(ICE,tip(i),tip(i+1),.037,6)


def _ceiling(g):
    for d in (7.19,14.69,22.19,29.69,37.19):
        left=max(-22.92,west.edge(d+.412)+.08)
        g.box('Plain_656569',(left+29.92)/2,-d,H-.472,29.92-left,.824,.387)
        for off in (-.766,.766):
            start=max(-22.92,west.edge(d-off)+.094)
            g.rod(REDPIPE,(start,-d+off,H-.297),(29.92,-d+off,H-.297),.069)
        for i in range(13):
            x=-20.65+3.94*i
            if d>36 and i<2:continue
            g.box(SILVER,x,-d,H-.487,.079,.865,.422)
            if i%2==1:
                g.box(BONE,x,-d,H-.55,1.174,1.174,.143)
                g.box(ONYX,x,-d,H-.568,.949,.949,.024)
                g.box(PAINT,x,-d,H-.591,.686,.686,.046)
            if x>20 and d>36: continue
            for off in (-1.65,1.65):
                y=-d+off
                if y< -38 and i==2:continue
                g.rod(DARK,(x,y,H-.637),(x,y,H),.024)
                g.rod(ONYX,(x,y,H-.546),(x,y,H-.738),.101,10,True,end=.253)
                g.rod(ICE,(x,y,H-.739),(x,y,H-.761),.239,10,True)
    for x in (-20.65,-12.77,-4.89,2.99,10.87,18.75,26.63):
        end=min(40.84,west.limit(x-.096)-.028)
        g.box(SOFFIT,x,-(4.59+end)/2,H-.214,.192,end-4.59,.195)


def third_hall(base):
    f=base.sub('Z11 | shared ground hall',0,0,.944)
    f.prism(PARCHMENT,west.outline(-23,-9.8),-.157,0)
    f.box('Plain_cb8244',10.1,-22.72,-.157,39.8,36.36,.157)
    f.prism(SLATE,west.outline(-23,30),H,H+.06)
    west.corner(f,-23,H,west.LEFT,RED)
    f.box(ROSE,(west.RIGHT+30)/2,-40.96,0,30-west.RIGHT,.12,H)
    west.vestibule(f,PARCHMENT,H)
    f.box(RED,30.06,-19.0145,0,.12,28.949,H)
    f.box(RED,30.06,-40.861,0,.12,.078,H)
    f.box(RED,30.06,-37.156,3.82,.12,7.334,H-3.82)
    # Keep the counter backs local to the kitchen. Neither end closes a public aisle.
    f.box(ROSE,5.61,-34.238,.001,30.22,.149,H)
    f.box(RED,-9.49,-37.573,.001,.141,6.65,H)
    f.box(RED,20.62,-33.461,.001,.161,1.602,H)
    for i in range(6):
        stall(f.sub('Z11 | serving line',-7+5*i,-33.47),0,i)
    _foyer(f.sub('Z11 | pale foyer'))
    _north_shop(f.sub('Z11 | north cafe'))
    # Three long runs of tables. Leave crossing aisles at x=4 and before x=26.
    g=f.sub('Z11 | long tables')
    for j,d in enumerate((21.35,24.4,27.5)):
        for start,count in ((-8.54,6),(6.61,5),(17.47,4)):
            for i in range(count):
                table(g.sub(g.label,start+1.718*i,-d,0,pi/2),0,0,0,17*i+j)
    seats=f.sub('Z11 | white and curved booths')
    for x in (-7.26,-2.97):
        _round_booth(seats.sub(seats.label,x,-16.03))
    for d in (8.26,12.07,16.03):
        for x in (-7.26,-4.53,-1.8,.93,7.01,9.74,12.47,17.42,20.15,22.88,27.77):
            if d>15 and x<0:continue
            _booth(seats.sub(seats.label,x,-d))
    columns=f.sub('Z11 | square columns')
    for x in (-9.41,2.08,15.32,24.39):
        for d in (6.627,14.121,22.87,29.168):
            columns.box(PAINT,x,-d,0,.669,.691,H)
            columns.box(MILK,x,-d,.005,.698,.712,.146)
            columns.box(SOFFIT,x,-d,H-.451,.814,.833,.437)
            if d>28:
                columns.box(RUBY,x,-d+.374,1.294,.426,.085,.577)
                columns.box(BONE,x,-d+.426,1.523,.298,.033,.093)
    _ceiling(f.sub('Z11 | exposed services'))
