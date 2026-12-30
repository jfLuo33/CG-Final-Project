"""M11. Reference order follows 五饭/southwest, south panorama, northeast and northwest."""
from parts import *
from roofs import roof, coping, duct

H=13.84
def bays(f, left, right, n, back=False, door=-1, offset=0., low=False):
    pitch=(right-left)/n
    for j in range(n):
        x=left+pitch*(j+.5)
        for k in range(2 if low else 3):
            y=k*4.53
            w=pitch*(.57 if back else .806)
            if not k and j==door:
                f.entrance(x,offset+.061,.32,w,2,PATINA)
                f.stairs(x,offset+.33,.32,w+.73,.265,.67,2,open_below=False)
                continue
            bottom=y+(1.08 if not k else .84)
            f.window(x,offset+.044,bottom,w,2.78,6 if w>4 else 4,(.72,),
                     PATINA,PANE,MILK if not back else CAP,openers=f.high and k==2 and j%3==1)
            if not k and back and f.high:
                for i in range(int(w/.16)):
                    u=x-w/2+.086+i*.16
                    f.rod(DARK,(u,.236,bottom),(u,.236,bottom+2.76),.013,5)
                for v in (.23,1.28,2.5):
                    f.box(SILVER,x,.239,bottom+v,w,.036,.028)
        if j>0 and not low:
            x-=pitch/2
            if back:
                if f.high and j%3==1:
                    f.pipe(x,.19,H-.25)
            else:
                f.rod(MILK,(x,offset+.011,.06),(x,offset+.011,H-.21),.204,14 if f.high else 6)
    for i in (1,2,3):
        if low and i>2:
            continue
        h=i*4.53
        f.box(MILK,(left+right)/2,offset+.13,h-.18,right-left,.47,.273 if i!=1 else .413)
        if f.high:
            f.box(CAP,(left+right)/2,offset+.24,h-.24,right-left,.415,.068)

def portico(f):
    # The southwest photo looks up the projecting, shaded stair. The last
    # flight crosses above the first one. The right-hand wall is a return.
    f=f.sub('SW | recessed landing and wing')
    from dining import door_cut
    door_cut(f,CLAY,-f.w/2,f.w/2,0,.015,H,-3.28,7.33/3,[4.55,9.08])
    f.box(CLAY,6.26,3.96,0,8.68,7.97,H+.04)
    f.box(MILK,6.26,3.96,H+.03,8.83,8.16,.29)
    for s in (4.52,9.04,13.59):
        f.box(MILK,6.27,8.012,s-.064,8.84,.18,.22)
        f.box(MILK,1.888,4,s-.064,.17,8.08,.22)
    for j in range(3):
        f.window(6.29 if j else 7.04,7.998,1.14+j*4.53,6.11 if j else 5.06,2.58,
                 7 if j else 6,(.73,),openers=j==1)
    side=f.sub('SW | stair return',1.92,0,0,pi/2)
    side.window(5.46,.038,1.22,4.06,2.47,5,(.76,))
    side.entrance(4.48,.054,4.55,4.08,2)
    side.entrance(4.72,.054,9.06,4.74,2)
    if f.high:
        for i in range(28):
            u=2.7+i*.148
            side.rod(DARK,(u,.183,1.19),(u,.183,3.69),.013,5)
    if f.high:
        f.box(PAINT,-3.28,.148,7.51,7.6,.11,.72)
        f.lettering('中山大学东校园第二食堂',-3.28,.218,7.872,6.52,.44,ONYX)
    f.entrance(-3.28,.039,4.55,7.33,3,open_center=True)
    f.entrance(-3.28,.039,9.08,7.33,3,open_center=True)
    f.vent(-3.29,.07,.51,5.24,2.35)
    f.box(MILK,-3.14,1.47,4.218,10.06,2.94,.332)
    f=f.sub('SW | split granite stairs')
    run=f.stairs(-3.97,2.94,4.55,6.77,1.61,2.79,9,(-.484,0,.484))
    f.box(STEP,-3.97,run+.53,2.65,6.77,1.06,.29)
    for j in (-.484,0,.484):
        x=-3.97+6.77*j
        f.rail((x,run,2.97),(x,run+1.06,2.97),1.,4 if f.high else 1)
    end=f.stairs(-3.97,run+1.06,2.94,6.77,2.88,4.84,16,(-.484,0,.484))
    f.box(GRANITE,-3.97,end+.16,.021,7.19,.34,.042)
    f.box(MILK,-7.79,5.04,.014,.79,.86,13.56)
    f.box(MILK,-7.79,1.06,.014,.79,.84,13.56)
    f.box(MILK,-7.79,7.91,.014,.79,.84,8.776)
    f.box(MILK,-3.09,1.39,8.751,10.1,2.78,.329)
    f.box(MILK,-5.49,5.76,8.764,5.23,6.02,.316)
    f.rail((-7.98,.18,9.08),(-7.98,8.62,9.08),1.03)
    f.rail((-7.99,8.62,9.08),(-2.92,8.62,9.08),1.03)
    # Second-storey dogleg. Its lower flight is parallel to the brick wall.
    t=f.sub('SW | upper stair and soffit',0,7.34,0,-pi*.5)
    t.stairs(0,-2.9,9.08,2.64,2.47,4.0,14,(-.475,.475))
    t.box(MILK,0,1.54,6.28,2.64,.93,.33)
    f.beam(MILK,(.89,6.1,6.282),(.89,2.87,4.222),1.99,.33)
    for j in range(11):
        y=4.55+2.06*(j+1)/11
        f.box(STEP,.89,2.87+3.23*(j+.5)/11,y-.21,2.04,.296,.21)
    f.rail((-.103,2.86,4.56),(-.103,6.07,6.61))
    f=f.sub('SW | tiled portico and coffers')
    f.box(SOFFIT,-3.16,4.61,13.19,10.53,9.51,.58)
    f.box(MILK,-3.16,9.38,13.03,10.62,.27,.79)
    f.box(MILK,-8.35,4.6,13.03,.26,9.51,.78)
    f.box(CAP,-3.13,4.65,13.81,10.72,9.69,.105)
    if f.high:
        for i in range(4):
            f.box(PAINT,-8.2+3.38*i,4.58,12.978,.18,9.38,.22)
        for j in range(4):
            f.box(PAINT,-3.15,2.29*j+2.02,12.96,10.37,.19,.24)
            for i in range(3):
                f.lamp(-6.51+i*3.38,1.002+j*2.294,13.19,.217)
        for j in range(3):
            f.lamp(-5.29,1.26+2.85*j,8.764)
    f.box(SIGN,-3.14,9.428,13.81,10.39,.192,.904)
    for z in (13.86,14.62):
        f.box(PATINA,-3.14,9.547,z,10.42,.062,.044)
    if f.high:
        f.lettering('中山大学东校园第五食堂',-3.14,9.58,14.25,9.21,.594,GOLD,.077)
    f.box(MILK,1.71,8.88,9.08,.53,.57,4.03)
    f.rail((-7.98,.2,4.55),(-7.98,2.88,4.55),.99)
    if f.high:
        f.pipe(10.37,8.095,H-.14)
        f.box(CAP,3.09,8.003,.03,1.45,.226,2.79)
        f.box(SIGN,3.09,8.089,.08,1.19,.138,2.58)
        f.box(GOLD,3.41,8.15,.99,.07,.09,.26)
        f.vent(3.083,8.173,.3,.895,.327)
        f.box(GRANITE,3.09,8.33,.03,1.52,.71,.121)

def northeast(f):
    f=f.sub('NE | stepped roof and window courses')
    from dining import door_cut
    left=-f.w/2
    x=left+4.62
    # Keep the wall aperture aligned with the middle pair of doors on the landing.
    door_cut(f,CLAY2,left,f.w/2,0,.015,H,x,7.44/3,[4.6])
    split=left+10.38
    bays(f,split,f.w/2,3,door=2)
    f.box(CLAY2,split+3.47,0,H,.01+6.94,.51,1.26)
    f.box(MILK,split+3.47,0,H+1.22,7.12,.6,.26)
    f.box(MILK,split-.055,0,0,.278,.57,H+1.22)
    f=f.sub('NE | gallery and three stair lanes')
    f.box(MILK,x+.62,1.79,4.295,10.42,3.59,.305)
    f.entrance(x,.057,4.6,7.44,3,open_center=True)
    for j in (-1,1):
        f.box(MILK,x+4.14*j,3.12,.03,.48,.52,4.27)
        f.box(MILK,x+4.14*j,3.12,4.6,.48,.52,3.81)
        f.rail((x+4.24*j,.12,4.6),(x+4.24*j,3.43,4.6))
    f.box(MILK,x+.285,1.87,8.37,9.57,4.16,.59)
    for j in (-1,0,1):
        f.box(WHITE,x+2.67*j,1.94,8.18,.173,3.71,.19)
        if f.high:
            f.lamp(x+2.67*j+1,2.21,8.362,.156)
    f.window(x,0.06,9.67,7.72,2.66,7)
    r=(-.487,-.164,.164,.487)
    a=f.stairs(x,3.58,4.6,8.46,2.10,3.74,12,r)
    f.box(STEP,x,a+.62,2.22,8.46,1.24,.28)
    for t in r:
        f.rail((x+8.46*t,a,2.52),(x+8.46*t,a+1.24,2.52),.98,4)
    f.stairs(x,a+1.24,2.5,8.46,2.42,4.36,14,r)
    f.beam(OPAL,(split-1.04,.1,7.81),(split-1.04,4.26,7.3),2.02,.053)
    for t in (split-2.03,split-.1):
        f.beam(DARK,(t,.1,7.74),(t,4.26,7.23),.097,.129)
    if f.high:
        for j in range(7):
            f.box(DARK,split-1.04,.115+j*.68,7.73-.083*j,2.03,.069,.089)
        f.box(MILK,split+.1,8.36,.045,.83,16.1,.011)
        f.box(GRANITE,split+.1,8.36,.056,.183,16.1,.006)
        for d in (10.6,13.04):
            f.rod(DARK,(split+.1,d,.072),(split+.1,d,.085),.297,28,True)
            f.rod(SILVER,(split+.1,d,.085),(split+.1,d,.091),.252,28,True)

def bow(f):
    """The continuous tall glass corner and the red band from the south panorama."""
    f=f.sub('S | curved shop glazing')
    x,d,r=17.25,1.61,3.64
    heights=[.22,1.33,2.58,3.65,4.54,5.9,7.26,8.64,9.52,10.76,12.02,13.34]
    points=[(9.37,d+r),(x,d+r)]
    n=12 if f.high else 5
    points.extend([(x+r*sin(j*pi/(2*n)),d+r*cos(j*pi/(2*n))) for j in range(1,n+1)])
    points.append((x+r,-.027))
    for i,(a,b) in enumerate(zip(points,points[1:])):
        l=V(b)-V(a)
        g=f.sub('S | faceted panes',*a,0.,__import__('math').atan2(l.y,l.x))
        g.panel(PANE,0,l.length,0.,.21,13.47)
        if i==0:
            for j in range(1,5):
                g.box(PATINA,l.length*j/5,.035,.2,.09,.133,13.25)
        g.box(MILK if i==0 else PATINA,0,.044,.17,.19 if i==0 else .056,.125,13.28)
        for z in heights if f.high else heights[::4]:
            g.box(PATINA,l.length/2,.038,z,l.length+.022,.11,.076)
        g.box(MILK,l.length/2,.016,13.38,l.length+.078,.34,.35)
        g.box(GRANITE,l.length/2,0,0,l.length+.053,.22,.25)
        if 1<=i<=n:
            g.box('Plain_a91914',l.length/2,.092,3.008,l.length+.012,.039,.621)
    f.box(MILK,9.28,2.59,.03,.29,5.32,13.63)
    side=f.sub('S | glass return',9.28,0,0,pi/2)
    side.window(2.59,.157,.21,5.02,13.05,3,(.215,.33,.447,.56,.665,.799,.9),PATINA,PANE,None,.091)
    f.box(ROOF,15.07,.77,13.42,11.62,1.7,.16)
    f.prism(ROOF,points[:-1]+[(9.37,d)],13.48,13.66)
    f.box('Plain_ab181a',15.77,5.35,3.01,3.05,.099,.62)
    if f.high:
        f.lettering('KFC',16.01,5.444,3.319,1.81,.502,PAINT)
        for j in (10.98,14.09,17.22):
            f.rod(SILVER,(j,5.36,.09),(j,5.36,13.41),.077,12)
    # Taper the junction into the east wall without a free-standing glass panel.
    f.box(CLAY,22.46,.724,0,3.23,1.5,13.48)
    for k in range(3):
        f.window(22.45,1.52,k*4.53+1.06,2.34,2.53,3)
        f.box(MILK,22.46,.76,k*4.53+4.29,3.43,1.64,.235)

def terrace(f):
    f=f.sub('S | recessed entrance')
    half=f.w/2
    f.panel(CLAY,-half,-7.9,0,.01,H)
    f.panel(CLAY,3.3,half,0,.01,H)
    f.panel(CLAY,-7.9,3.3,0,4.32,H)
    f.panel(SOFFIT,-7.9,3.3,-2.03,.01,4.32)
    for s in (-7.9,3.3):
        f.box(MILK,s,-.98,0,.31,2.21,4.41)
    f.box(SOFFIT,-2.3,-.99,4.214,11.29,2.17,.159)
    f.box(STEP,-2.3,-.13,.05,11.38,3.86,.34)
    f.stairs(-2.3,1.81,.39,11.38,.35,.84,3,open_below=False)
    f.entrance(-2.27,-1.941,.39,9.02,4)
    f.box(SOFFIT,-2.27,-1.746,3.33,9.48,.27,.875)
    if f.high:
        f.lettering('中山大学东校园第五食堂',-2.27,-1.565,3.762,8.12,.495,BRONZE,.061)
        for j in (-5.77,-2.26,1.22):
            f.lamp(j,-.43,4.21)
    bays(f,-half,-8.11,3)
    for j in (1,2):
        for k in (-5.2,.64,6.42):
            f.window(k,.047,.807+j*4.53,4.76,2.88,6,(.734,),openers=k<0)
        f.box(MILK,.37,.117,j*4.53-.19,17.23,.39,.258)
    f.vent(6.34,.054,.67,4.35,2.69)
    bow(f)
    f=f.sub('S | tile balcony and sunshade')
    f.prism(MILK,[(-15.9,.01),(-15.9,3.68),(-14.05,5.15),(8.65,5.15),(9.33,4.4),(9.33,.01)],4.03,4.61)
    f.box(CAP,-2.715,5.151,4.021,22.74,.052,.064)
    for x in (-13.72,-7.84,3.35,8.88):
        f.box(MILK,x,1.47,.04,.56,.78,4.002)
        f.box(PAINT,x,2.44,3.81,.35,4.82,.23)
    f.rail((-14.1,5,4.61),(8.64,5,4.61),1.11,6 if f.high else 2,pitch=1.23)
    f.rail((8.64,5,4.61),(9.21,4.37,4.61),1.11)
    f.rail((-15.81,3.62,4.61),(-14.1,5,4.61),1.11)
    f.rail((-15.81,3.62,4.61),(-15.81,2.98,4.61),1.11)
    for i in range(5):
        x=-13.91+i*5.265
        for d in (.4,4.22):
            f.rod(WHITE,(x,d,4.57),(x,d,8.296),.108,12)
            f.rod(SILVER,(x,d,4.58),(x,d,4.83),.142,10)
            if f.high:
                f.rod(WHITE,(x,d,7.63),(x+(.69 if i<4 else -.69),d,8.17),.046)
        f.beam(WHITE,(x,0,8.08),(x,5.12,8.34),.148,.173)
    for j in range(6):
        f.box(WHITE,-3.38,.14+j*.98,8.16+j*.05,21.47,.125,.13)
    for i in range(12):
        x=-13.92+1.758*(i+.5)
        f.beam(OPAL,(x,.07,8.26),(x,5.04,8.52),1.706,.031)
        f.beam(SILVER,(x-.878,.07,8.245),(x-.878,5.04,8.505),.052,.077)
    t=f.sub('S | west access stair',-15.91,1.51,0,pi/2)
    t.stairs(0,0,4.605,2.93,4.53,8.342,26,(-.47,.47))
    if f.high:
        for j in range(5):
            f.lamp(-12.28+4.56*j,3.59,4.029)
        f.box(SILVER,-2.22,7.038,.046,.828,8.805,.012)
        f.box(GRANITE,-2.22,7.038,.058,.205,8.805,.009)
        for x in (-17.41,-16.79):
            f.rod(RUBY,(x,3.63,.03),(x,3.63,.814),.093,12)
            f.rod(RUBY,(x,3.63,.798),(x,3.63,.938),.143,12,True,end=.069)
            f.rod(RUBY,(x-.183,3.63,.624),(x+.183,3.63,.624),.056,10,True)

def build(model):
    frames=model.footprint('M11',H)
    for i,f in enumerate(frames):
        coping(f,CLAY,H,.567)
        if i==10:
            portico(f)
        elif i==5:
            terrace(f)
        elif i==3:
            northeast(f)
        else:
            rear=i in (0,1,2)
            f.panel(CLAY if rear else CLAY2,-f.w/2,f.w/2,0,.01,H)
            bays(f,-f.w/2,f.w/2,max(1,round(f.w/(6.9 if rear else 6.15))),rear,
                 1 if i in (0,4) else -1)
            if rear and f.high:
                f.box(CAP,0,.16,.09,f.w,.36,.234)
                for j in range(4 if f.w>20 else 1):
                    x=f.w*((j+.47)/4-.5) if f.w>20 else 0
                    f.vent(x,.081,8.295,1.49,.438)
                    f.box(WHITE,x,.219,4.78,1.041,.456,.561)
                    f.vent(x,.461,4.82,.91,.457)
                for z in (3.99,4.096):
                    f.rod(CAP,(-f.w*.48,.27,z),(f.w*.48,.27,z),.034)
                if i==0:
                    f.box(SIGN,-20.84,1.04,3.461,6.43,2.09,.21)
                    for j in (-1,1):
                        f.rod(SILVER,(-20.84+j*2.54,.1,4.3),(-20.84+j*2.54,1.88,3.65),.031)
    roof(model,frames[5],-5,-17.85,H,CLAY)
    roof(model,frames[0],-2.5,-14.29,H,CLAY)
    duct(frames[5],H,[
        [(-4.,-17.),(12.,-17.),(12.,-8.),(18.,-8.)],
        [(-8.,-16.),(-25.,-16.),(-25.,-11.),(-49.,-11.),(-49.,-19.)],
        [(-76.,-15.),(-83.,-15.),(-83.,-4.),(-87.,-4.),(-87.,4.)]],
        [(18.,-8.),(-49.,-19.),(-87.,4.)])
    # A separate central roof lantern preserves the stepped silhouette in flight.
    f=frames[1].sub('Roof | daylight clerestory',6,-14,H)
    f.box(MILK,0,0,.03,14.23,5.78,.72)
    for i in range(8):
        for s in (-1,1):
            x=(i-3.5)*1.76
            f.beam(OPAL,(x,0,1.36),(x,2.89*s,.719),1.716,.065)
            f.beam(SILVER,(x-.879,0,1.356),(x-.879,2.89*s,.716),.055,.114)
    f.box(CAP,0,0,1.402,14.31,.202,.11)

