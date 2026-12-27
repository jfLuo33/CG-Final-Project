"""Step-through campus bicycle based on the racks in 三饭西侧 and 花坛."""
from parts import *

COAT='Paint_18a995'
TYRE='Plain_232824'
RIM='Steel_929e96'
SPOKE='Steel_757b78'
GRIP='Plain_262a2a'
MUD='Plain_343933'
BASKET='Steel_315251'
REFLECT='Plain_f0a42e'

def ring(f,x,z,profile,n,start=0.,sweep=tau,close=True):
    """Sweep a small compound radial profile around the wheel axle."""
    vs,fs,colors,coords,smooth=f.m.data[f.label]
    first=len(vs)
    steps=len(profile)
    N=n if sweep==tau else n+1
    for i in range(N):
        angle=start+sweep*i/n
        for j,(r,d,paint) in enumerate(profile):
            vs.append(f.at(x+r*cos(angle),d,z+r*sin(angle)))
            coords.append((i/n,j/steps))
    for i in range(n):
        a=first+i*steps
        b=first+(i+1)%N*steps
        for j in range(steps if close else steps-1):
            k=(j+1)%steps
            fs.append((a+j,b+j,b+k,a+k))
            colors.append(profile[j][-1])
            smooth.append(True)

def wheel(f,x):
    z=.337
    if not f.high:
        ring(f,x,z,[(.337,-.019,TYRE),(.337,.019,TYRE),(.281,0,TYRE)],12)
        return
    ring(f,x,z,[(.337,0,TYRE),(.326,.021,TYRE),(.297,.021,TYRE),
                  (.294,.014,COAT),(.277,.009,RIM),(.277,-.009,COAT),
                  (.294,-.014,TYRE),(.297,-.021,TYRE),(.326,-.021,TYRE)],26)
    f.rod(DARK,(x,-.066,z),(x,.066,z),.035,10,True)
    for i in range(18):
        mid=tau*i/18.
        s=1 if i%2==0 else -1
        start=mid+s*.64
        f.rod(SPOKE,(x+.023*cos(start),s*.029,z+.023*sin(start)),
                    (x+.279*cos(mid),0,z+.279*sin(mid)),.0033,3)
        if i in (2,11):
            f.rod(REFLECT,(x+.213*cos(mid-.13),0,z+.213*sin(mid-.13)),
                          (x+.213*cos(mid+.13),0,z+.213*sin(mid+.13)),.012,5)
    ring(f,x,z,[(.352,-.044,MUD),(.368,0,COAT),(.352,.044,MUD)],
         16 if x<0 else 10, .26 if x<0 else 1.17, 2.62 if x<0 else 1.03,False)

def basket(f):
    if not f.high:
        f.box(BASKET,.577,0,.779,.307,.37,.162)
        return
    # Horizontal, flared upper ring, perforated sides, front reflector.
    for z,w,d in ((.75,.264,.291),(.873,.305,.349),(.965,.337,.385)):
        corners=[(.568+i*w*.5,j*d*.5,z) for i,j in ((-1,1),(1,1),(1,-1),(-1,-1),(-1,1))]
        f.path(COAT,corners,.009 if z>.95 else .005,5)
    f.box(BASKET,.568,0,.742,.273,.309,.011)
    for j in (-1,1):
        f.rod(DARK,(.52,.056*j,.34),(.62,.095*j,.742),.009,5)
        for i in range(-3,4):
            f.rod(BASKET,(.568+i*.04,j*.145,.749),(.568+i*.054,j*.192,.966),.0044,4)
            f.rod(BASKET,(.568+.132*j,i*.048,.749),(.568+.169*j,i*.064,.966),.0044,4)
    f.box(DARK,.734,0,.85,.029,.097,.071)
    f.box(PAINT,.751,0,.861,.007,.083,.042)

def build(m):
    f=m.facade('01 Wheels | rims, spokes, reflectors and guards')
    for x in (-.522,.52):
        wheel(f,x)
    f=f.sub('02 Frame | step through and fork')
    n=7 if m.high else 4
    f.path(COAT,[(-.126,0,.585),(.033,0,.481),(.145,0,.483),(.365,0,.744)],.023,n)
    f.path(COAT,[(-.054,0,.309),(.096,0,.347),(.159,0,.399),(.387,0,.698)],.031,n)
    f.rod(COAT,(-.055,0,.298),(-.191,0,.726),.031,n)
    f.rod(SILVER,(-.188,0,.69),(-.231,0,.876),.019,n)
    f.rod(COAT,(.406,0,.63),(.342,0,.862),.042,n)
    f.rod(SILVER,(.342,0,.861),(.306,0,1.019),.026,n)
    f.rod(DARK,(.306,-.267,1.025),(.306,.267,1.025),.019,n)
    if not m.high:
        f.path(COAT,[(-.055,0,.298),(-.522,0,.337),(-.192,0,.69)],.023,n)
        f.rod(COAT,(.52,0,.337),(.406,0,.64),.021,n)
        f.box(GRIP,-.229,0,.847,.235,.184,.063)
        basket(f)
        return
    for i in (-1,1):
        f.path(COAT,[(-.055,i*.032,.316),(-.522,i*.058,.337),(-.173,i*.036,.652)],.014,n)
        f.path(COAT,[(.52,i*.052,.337),(.477,i*.054,.402),(.407,i*.024,.656)],.019,n)
        f.rod(DARK,(-.517,i*.049,.337),(-.844,i*.022,.451),.007,5)
    f=f.sub('03 Transmission and stand')
    f.rod(DARK,(-.059,-.088,.312),(-.059,.088,.312),.041,9,True)
    f.rod(COAT,(-.059,.029,.312),(-.059,.069,.312),.102,16,True)
    f.rod(COAT,(-.522,.031,.337),(-.522,.071,.337),.067,12,True)
    f.beam(COAT,(-.522,.052,.277),(-.057,.052,.222),.037,.127)
    f.beam(DARK,(-.495,.072,.326),(-.081,.072,.296),.009,.021)
    for i in (-1,1):
        f.rod(SILVER,(-.059,i*.091,.312),(-.059+.128*i,i*.09,.312+.094*i),.015,6)
        f.box(GRIP,-.059+.128*i,i*.127,.298+.094*i,.073,.107,.032)
        f.box(REFLECT,-.016+.128*i,i*.127,.307+.094*i,.008,.078,.011)
    f.rod(DARK,(-.206,-.045,.309),(-.314,-.167,.017),.014,6)
    f.box(GRIP,-.326,-.17,.002,.082,.046,.019)
    f=f.sub('04 Saddle, handles and cables')
    saddle=[(-.345,.076),(-.306,.105),(-.239,.096),(-.175,.053),(-.098,.036),
            (-.088,0),(-.098,-.036),(-.175,-.053),(-.239,-.096),(-.306,-.105),(-.345,-.076)]
    f.prism(GRIP,saddle,.85,.904)
    f.prism(MUD,[(x,.91*d) for x,d in saddle],.903,.915)
    f.box(RUBY,-.351,0,.853,.016,.091,.038)
    for i in (-1,1):
        f.rod(GRIP,(.311,i*.179,1.025),(.238,i*.287,1.063),.026,7,True)
        f.rod(SILVER,(.314,i*.143,1.024),(.349,i*.224,1.041),.009,5)
        f.path(GRIP,[(.312,i*.159,1.02),(.354,i*.166,.915),
                     (.361,i*.117,.79),(.416,i*.043,.601)],.005,4)
    f.rod(SILVER,(.31,-.167,1.044),(.31,-.167,1.082),.029,8,True)
    f.box(DARK,.316,0,1.041,.086,.073,.037)
    f.box(CAP,.316,0,1.076,.061,.051,.007)
    f.box(GRIP,-.429,0,.668,.113,.141,.092)
    f.box(RUBY,-.492,0,.692,.019,.092,.021)
    basket(f.sub('05 Wire basket'))
