"""Z11. Public circulation fitted to the eastern and northern facade frames.
Floor names come from the entrance plaque. Upper interiors are illustrative.
Local x follows the long east elevation. Negative d is inside the building.
"""
from parts import *
IRON='Steel_34453e'
WALNUT='Plain_70412a'

OAK='Plain_b27b50'
BIRCH='Plain_e4bb82'
INK='Plain_213e3d'
JADEWALL='Plain_0d574e'
RUST='Plain_b95433'
PORCELAIN='Plain_d9d7ce'
LED='Fixture_fff6df'
COLD='Fixture_e9f9ff'
LEVELS=(.944,5.12,9.52)

def plaque(f,x,d,z,text,width,paint=JADEWALL,letter=PAINT,height=.34):
    f.box(paint,x,d,z-height*.89,width,.096,height*1.78)
    f.lettering(text,x,d+.064,z,min(width*.885,len(text)*height*1.25),height,letter,.013)

def east_stairs(base):
    f=base.sub('East stair | terrazzo flights and handrails')
    # Four runs, with the former fourth canteen landing between runs two and three.
    f.box(GRANITE,2.72,-2.624,.025,.56,3.72,.919)
    runs=[(3.,7.25,8.65,.944,3.032),(8.65,12.9,14.9,3.032,5.12),
          (14.9,19.15,20.55,5.12,7.32),(20.55,24.8,28.1,7.32,9.52)]
    for i,(a,b,c,low,high) in enumerate(runs):
        g=f.sub('East stair | run %d'%(i+1),b,-2.632,0,pi/2)
        g.stairs(0,0,high,3.67,high-low,b-a,13,paint='Plaster_ab9a8a')
        g.box(STEP,0,(b-c)/2,high-.246,3.67,c-b,.246)
        for s in (-1,1):
            def edge(t,h):
                return (t,-2.632+1.681*s,h)
            g.rail((s*1.679,0,high+.03),(s*1.679,b-a,low+.046),.91,1,DARK,1.73,.042)
            if s==1 or i%2==0:
                f.rod(DARK,edge(b,high+.94),edge(c,high+.94),.043)
            f.box(BRONZE,b-.4,-2.632+s*1.804,high+.45,.34,.083,.215)
            f.box(LED,b-.4,-2.632+s*1.752,high+.49,.29,.024,.106)
        # Closed spandrel on the outer side; no invisible slabs through the climbing line.
        f.beam(RED,(a,-.784,low-.42),(b,-.784,high-.42),.13,1.12)
        f.box(RED,(b+c)/2,-.784,high-.32,c-b,.14,1.02)
    f.box(RED,28.19,-2.64,.045,.19,3.88,13.78)
    f.box(RED,5.315,-.68,.06,5.73,.23,13.64)
    f.box(RED,5.314,-1.682,12.695,5.81,3.53,1.09)
    # Slim louvres above the stair and white tiled jambs at the turn.
    for i in range(36):
        x=2.83+.701*i
        f.box(CAP,x,-2.63,13.55,.127,3.84,.27)
        f.box(COLD if i%3==0 else SOFFIT,x,-2.63,13.51,.087,3.71,.043)
    for x,z in [(13.9,5.12),(26.1,9.52)]:
        for s in (-1,1):
            f.box(MILK,x+s*.967,-4.44,z,.161,.32,2.83)
        f.box(TEAL,x,-4.457,z+2.69,2.03,.285,.212)
        f.box(STEP,x,-4.55,z-.167,2.02,.291,.168)
    stop=f.sub('East stair | upper wayfinding',28.076,-2.63,9.52,pi/2)
    plaque(stop,0,0,1.94,'至善学生活动中心',3.23,height=.296)
    plaque(stop,0,0,1.21,'3F   ←',1.79,INK,LED,.32)
    for x in (7.94,19.83):
        f.box(MILK,x,-.793,.16,.39,.44,13.59)

def north_stairs(f):
    # Two real returns. The front landing bridges to the open loggia.
    for j,z in enumerate((.55,5.12,9.52)):
        if j:
            f.box(CAP,-9.07,.207,z-.21,8.19,2.03,.21)
            f.rail((-13.14,1.17,z),(-5.14,1.17,z),1.04,3,IRON)
            f.rail((-13.14,1.17,z),(-13.14,-.82,z),1.04,3,IRON)
        if j==2: break
        nextz=LEVELS[j+1]
        rise=(nextz-z)/2
        lower=f.sub('N | ascending',-12.014,-3.871)
        lower.stairs(0,0,z+rise,1.85,rise,3.06,12,(-.474,.474))
        f.box(CAP,-11.027,-4.442,z+rise-.223,4.235,1.144,.223)
        back=f.sub('N | return',-10.04,-.811,0,pi)
        back.stairs(0,0,nextz,1.85,rise,3.06,12,(-.474,.474))
        plaque(f,-11.025,-4.954,z+rise+1.64,str(j+2)+'F',1.18,height=.382)
    # Door opening is centred on the fourth double leaf.
    for j,h in enumerate((.55,5.12,9.52)):
        for a,b in [(-13.73,.633),(2.713,11.79)]:
            f.panel(TEAL,a,b,-5.04,h-.12,LEVELS[j+1]-.12 if j<2 else 13.1)
        f.panel(TEAL,.633,2.713,-5.04,h+2.39,LEVELS[j+1]-.12 if j<2 else 13.1)
        f.entrance(.633,-4.95,h,12.48,6,BRONZE,open_center=True)
        if j:
            plaque(f,1.67,-4.804,h+3.19,'至善学生活动中心' if j==2 else '第四食堂',5.23)
    f.box(GRANITE,-12.63,-1.071,.022,1.514,7.98,.52)
    # A splayed access hall from the angled north front to the orthogonal hall.
    for j,z in enumerate(LEVELS):
        g=f.sub('N | link %d'%(j+1))
        a,b=-2.0,5.09
        def end(x):return -5.04-(8.771516-.25547947*x)/.96681448
        def start(x):return .55 if j==0 else z
        pts=[(a,-5.04,start(a)),(b,-5.04,start(b)),(b,end(b),z),(a,end(a),z)]
        g.face(PORCELAIN,*pts)
        roof=z+(3.82 if j==0 else 4.01)
        g.face(PAINT,*[(x,d,roof) for x,d,_ in pts[::-1]])
        for x in (a,b):
            g.face(MILK,(x,end(x),z),(x,-5.04,start(x)),(x,-5.04,roof),(x,end(x),roof))
            g.box(LED,x+(.28 if x<0 else -.28),-9.01,roof-.072,.111,7.21,.069)
        for d in (-6.44,-9,-11.66):
            g.box(LED,1.64,d,roof-.091,2.89,.46,.087)

def plant(f,x,d):
    f.rod(PORCELAIN,(x,d,.01),(x,d,.61),.23,14,True,end=.331)
    f.rod(INK,(x,d,.604),(x,d,.62),.309,14,True)
    for i in range(15):
        a=i*2.4
        r=.34+.174*sin(i)
        tip=(x+r*cos(a),d+r*sin(a),1.2+.36*cos(i*5.02))
        f.rod('Plain_31704a' if i%2 else 'Plain_5d8546',(x,d,.605),tip,.074,5,True,end=.012)

def wall_art(f,x,d,z,w,h,i):
    # Abstract prints, not facsimiles of actual event posters.
    main,accent=[('Plain_185460',BIRCH),(RUST,'Plain_ffd98f'),('Plain_c39554',INK)][i%3]
    f.box(BRONZE,x,d,z-h/2-.055,w+.11,.092,h+.11)
    f.box(PAINT,x,d+.047,z-h/2,w,.034,h)
    f.box(main,x,d+.07,z-h*.46,w*.92,.021,h*.92)
    f.rod(accent,(x-w*.133,d+.084,z+h*.127),(x-w*.133,d+.098,z+h*.127),w*.21,30,True)
    for j in range(6):
        f.box(accent,x+w*(j-2.5)*.112,d+.117,z-h*.293,w*.067,.014,h*(.08+.04*j))

def seat(g,x,d):
    for k in (-1,1):
        g.box(INK,x+k*.238,d,.045,.049,.43,.365)
        g.box(DARK,x+k*.238,d,.009,.084,.56,.045)
        g.box(OAK,x+k*.26,d,.53,.071,.508,.054)
    g.box('Plain_236558',x,d,.362,.496,.482,.097)
    g.box('Plain_285b53',x,d+.238,.403,.506,.094,.44)
    g.box(OAK,x,d+.286,.426,.499,.03,.351)

def lounge(g,x,d):
    for s in (-1,1):
        u=x+s*1.47
        g.box(INK,u,d,.055,1.23,2.85,.17)
        for i in (-1,0,1):
            g.box('Plain_407f74',u,d+i*.944,.202,1.16,.911,.245)
        g.box('Plain_285c54',u+s*.462,d,.327,.29,2.84,.568)
        for k in (-1,1):g.box('Plain_285c54',u,d+k*1.441,.21,1.15,.111,.419)
    g.rod(BRONZE,(x,d,.036),(x,d,.454),.144,12,True)
    g.rod(BIRCH,(x,d,.436),(x,d,.503),.563,24,True)
    g.box(RUST,x+.096,d,.51,.237,.314,.028)

def activities(f):
    # An illustrative foyer, open reading space, seminar room and small hall.
    g=f.sub('3F | reception')
    g.box(INK,12.12,-12.15,.01,13.36,.297,4.06)
    for i in range(78):
        x=5.6+.168*i
        g.box(OAK,x,-11.96,.03,.103,.114,4.012)
    g.box(JADEWALL,12.15,-11.79,1.275,8.034,.237,1.971)
    g.lettering('至善学生活动中心',12.16,-11.629,2.542,6.076,.583,LED)
    g.lettering('STUDENT  ACTIVITY  CENTER',12.16,-11.635,1.872,5.093,.167,BIRCH)
    g.box(JADEWALL,12.11,-9.748,.042,6.397,.92,1.021)
    g.box(BIRCH,12.11,-9.72,1.057,6.572,1.076,.082)
    g.box(LED,12.11,-9.272,.127,6.36,.05,.041)
    for x in (10.39,13.87):
        g.box(DARK,x,-9.825,1.14,.078,.154,.381)
        g.box(INK,x,-9.769,1.32,.698,.075,.39)
    for x in (7.29,17.02):plant(g,x,-10.076)
    g=f.sub('3F | exhibition',29.78,-17.4,0,pi/2)
    for i in range(6):
        wall_art(g,-6.3+i*2.53,0,1.91,1.693,2.33,i)
        g.box(LED,-6.3+i*2.53,.45,3.56,1.9,.122,.068)
    for d in (-16.6,-23.38):lounge(f,23.83,d)
    g=f.sub('3F | reading')
    for x in (-16.9,-10.7,-4.5):
        lounge(g,x,-8.78)
        g.box(WALNUT,x,-12.243,0,5.394,.432,2.743)
        for k in range(6):
            y=.167+k*.418
            g.box(BIRCH,x,-11.98,y,5.38,.549,.052)
            for j in range(23):
                if (j+k)%8==0:continue
                g.box([INK,BIRCH,RED,GEM,PAINT][(j*3+k)%5],x-2.455+.221*j,-11.89,y+.052,.168,.228,.27+.067*sin(j*k+2.8))
    # Central doors in the acoustic partition open to the stage aisle.
    g=f.sub('3F | auditorium',0,-15)
    for a,b in [(-20.7,-2.14),(2.14,14.93)]:
        g.box(JADEWALL,(a+b)/2,0,.003,b-a,.209,4.07)
        g.box(BIRCH,(a+b)/2,.13,.09,b-a,.14,.112)
    g.box(INK,0,0,2.724,4.34,.244,1.355)
    plaque(g,0,.183,3.27,'多功能厅',3.89,height=.389)
    g.box(OAK,0,-22.48,.006,22.827,5.76,.472)
    g.box(LED,0,-19.59,.351,22.7,.04,.044)
    for i in range(3):
        g.box(BIRCH,0,-18.681-i*.303,.01,4.15,.308,.155*(i+1))
    for i in range(80):
        x=(i-39.5)*.374
        g.box(INK if abs(x)<5 else 'Plain_194c46',x,-25.153+.109*sin(i*3.11),.16,.311,.281,3.85)
    g.box(INK,0,-24.756,.681,8.797,.096,3.17)
    g.box('Plain_c8dcda',0,-24.676,.782,8.54,.089,2.979)
    g.lettering('至 善',0,-24.568,2.487,2.45,.949,JADEWALL)
    g.lettering('Z H I S H A N',0,-24.562,1.56,2.04,.2,JADEWALL)
    for s in (-1,1):
        for k in range(3):g.box(LED,s*(5.7+.718*k),-24.364,.546,.057,.071,2.27-.428*k)
        g.box(DARK,s*9.9,-20.76,.478,.747,.64,1.22)
        plant(g,s*11.97,-20.72)
        for row in range(8):
            for col in range(10):seat(g,s*(1.53+col*.747),-5.23-row*1.354)
    g.box(OAK,5.04,-21.1,.48,.929,.62,1.076)
    g.box(INK,5.04,-21.1,1.54,1.014,.7,.082)
    g.rod(DARK,(5.04,-21,1.62),(4.98,-21.22,1.876),.014)
    for x in (-13.23,13.23):
        g.box(JADEWALL,x,-10.44,0,.15,20.9,4.1)
        for i in range(10):
            g.box(BIRCH,x*.987,-1.15-i*2.001,.232,.167,1.794,3.51)
            g.box(LED,x*.977,-1.15-i*2.001,.39,.08,.063,3.1)
    g=f.sub('3F | workshop')
    for i in range(2):
        x=19.64+6.007*i
        g.box(OAK,x,-33.15,.709,1.892,6.97,.088)
        for s in (-1,1):
            for k in (-1,1):g.box(INK,x+s*.816,-33.15+k*3.019,0,.102,.121,.73)
            for k in range(6):
                a=g.sub(g.label,x+1.24*s,-35.696+k*1.016,0,-s*pi/2)
                seat(a,0,0)
    g.box(JADEWALL,22.12,-40.72,.86,8.56,.073,2.68)
    g.box(PAINT,22.12,-40.663,.956,8.29,.069,2.48)

def old_canteen(g):
    # Closed servery shutters and nested furniture, no active counters.
    for i in range(7):
        x=-15.28+i*5.927
        g.box(INK,x,-33.299,0,5.861,.34,3.79)
        for j in range(19):
            g.box(SILVER,x,-33.06,.897+.108*j,5.56,.148,.095)
        g.box(GRANITE,x,-32.882,0,5.78,.682,.935)
        g.box(CAP,x,-32.86,.931,5.82,.821,.097)
        g.box(GEM,x,-33.02,2.973,5.68,.195,.638)
        g.lettering('%02d'%(i+1),x,-32.878,3.273,.551,.312,PAINT)
    plaque(g,13.84,-13.21,2.985,'第四食堂',4.27,height=.42)
    for x in (12.18,15.5):g.rod(IRON,(x,-13.215,3.29),(x,-13.215,3.99),.023)
    for k in range(5):
        for i in range(5):
            x,d=-14+5.8*k,-12.41-i*3.17
            g.box(BIRCH,x,d,.729,2.01,1.21,.072)
            for s in (-1,1):
                g.box(IRON,x+s*.77,d,0,.095,1.081,.74)
                g.box(TEAL,x,d+s*.96,.412,1.94,.378,.09)
                for t in (-1,1):
                    g.box(DARK,x+t*.742,d+s*.96,0,.076,.099,.42)

def public_floors(base):
    import west_join as west
    for j,z in enumerate(LEVELS[1:],1):
        g=base.sub('%dF | north access and finishes'%(j+1),0,0,z)
        x0=-20.7
        h=[3.938,4.103,4.078][j]
        corners=west.outline(x0,30)
        g.prism(PORCELAIN if j<2 else 'Plain_d2a879',corners,-.154,0)
        g.prism(PAINT if j!=2 else 'Plain_a29986',corners,h,h+.081)
        west.corner(g,x0,h,30,MILK,second=j==1)
        g.box(MILK,30.063,-18.997,0,.126,28.914,h)
        for x in ([-17.67,-10.01,-2.67,4.56,18.33,27.76] if j<2 else [-18.92,3.42,18.98,28.576]):
            if x<x0:continue
            for d in (-11.22,-20.49,-29.76,-38.15):
                if j==2 and (x<18 or (x<20 and d< -26)):continue
                if j==0 and d==-38.15 and x>25:continue
                g.box(MILK,x,d,0,.59,.59,h)
                g.box(JADEWALL,x,d,0,.632,.638,.72)
                g.box(BRONZE,x,d,.719,.644,.65,.064)
        for k in range(9):
            d=-6.988-3.96*k
            for x in range(-18,29,6):
                if x-1.702<max(x0,west.edge(-d+.17)):continue
                g.box(INK,x,d,h-.108,3.39,.336,.106)
                g.box(COLD if j==1 else LED,x,d,h-.122,3.221,.192,.021)
            left=max(x0,west.edge(-d+1.69))
            g.box(SOFFIT if j<2 else OAK,(left+30)/2,d-1.59,h-.182,30-left,.19,.171)
        if j:
            for i in range(5):
                x=-17.7+i*4.213
                f=g.sub(g.label,x,-4.705,0,pi)
                f.window(0,0,.81,3.976,2.379,4,(.731,),IRON,OPAL,CAP)
            if j==1:old_canteen(g)
            else:activities(g)
    # Full-height masonry inner stringer with genuine apertures on levels 2 and 3.
    g=base.sub('East stair | doorways')
    for a,b,low in [(-20.7,2.445,4.995),(2.445,12.99,.052),(14.81,25.126,.052),(27.09,30,.052)]:
        g.box(RED,(a+b)*.5,-4.526,low,b-a,.122,13.78-low)
    for a,b,y in [(12.99,14.81,5.12),(25.126,27.09,9.52)]:
        g.box(RED,(a+b)*.5,-4.526,.05,b-a,.121,y-.05)
        g.box(RED,(a+b)*.5,-4.526,y+2.633,b-a,.121,13.77-y-2.633)
    g.box(RED,2.214,-4.53,3.54,.481,.11,1.457)
    east_stairs(base)
