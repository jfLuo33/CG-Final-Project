"""Joint between the west stair and the east dining frame, in metres.

x,D point along and into the east wall. s,q point along and into the west
wall. Finish the three floors on the same diagonal behind the stair.
"""
from math import atan2, pi

A,B=.74227568,.67009463
X,D=-14.79362435,48.30947038
Q=4.52
REAR=40.90
LEFT,RIGHT=-15.68,-10.22
ANGLE=atan2(B,A)

def east(s,q):
    return X-A*s+B*q, D-B*s-A*q

def west(x,d):
    return -A*(x-X)-B*(d-D), B*(x-X)-A*(d-D)

def limit(x):
    return D+(B*(x-X)-Q)/A

def edge(d):
    return X+(Q+A*(d-D))/B

def outline(a,b):
    return [(a,-4.54),(b,-4.54),(b,-REAR),(edge(REAR),-REAR),(a,-limit(a))]

def corner(f,a,h,end,wall,second=False):
    from parts import MILK, CAP
    # End walls stop at the mitre. Leave the west gallery door on floor two.
    d=limit(a)
    f.box(wall,a-.06,-(4.54+d)/2,0,.12,d-4.54,h)
    b=edge(REAR)
    f.box(wall,(b+end)/2,-REAR-.06,0,end-b,.12,h)
    lo,hi=west(b,REAR)[0],west(a,d)[0]
    x,y=east(0,Q-.06)
    g=f.sub(f.label,x,-y,0,pi-ANGLE)
    def section(l,r,z=0):
        g.box(MILK,(l+r)/2,0,z,r-l,.12,h-z)
        if z==0:g.box(CAP,(l+r)/2,-.073,.006,r-l,.025,.124)
    if second:
        section(lo,9.90)
        section(9.90,11.98,2.93)
        section(11.98,hi+.07)
    else:
        section(lo-.066,hi+.07)

def vestibule(f,finish,h):
    from parts import SOFFIT, TEAL, MILK, DARK, PAINT, CAP
    # A splayed lobby fits the different headings of the two openings.
    x,d=east(0,0)
    g=f.sub('Z11 | west vestibule',x,-d,0,pi-ANGLE)
    left,right=west(RIGHT,REAR),west(LEFT,REAR)
    points=[(-4.99,-3.82),(1.49,-3.82),(right[0],-right[1]),(left[0],-left[1])]
    g.prism(finish,points,-.157,0)
    g.prism(SOFFIT,points,h,h+.07)
    for p,q in ((points[0],points[3]),(points[1],points[2])):
        for z,height,w,paint in [(0,h,.122,MILK),(.01,.146,.173,CAP),(1.06,.073,.135,TEAL)]:
            g.beam(paint,(*p,z),(*q,z),w,height)
    # Turn to follow the angled wall instead of facing an unmarked white return.
    from parts import SIGN
    a,b=points[0],points[3]
    sign=g.sub(g.label,a[0]+.512*(b[0]-a[0]),a[1]+.512*(b[1]-a[1]),0,
               atan2(b[1]-a[1],b[0]-a[0]))
    sign.box(SIGN,0,.096,1.506,2.182,.066,.526)
    sign.lettering('就餐区',-.294,.142,1.779,1.064,.258,PAINT,.01)
    sign.box(PAINT,.565,.142,1.757,.584,.018,.044)
    for k in (-1,1):
        sign.beam(PAINT,(.692,.142,1.756+k*.151),(.862,.142,1.756),.019,.044)
    g.box(MILK,-1.75,-3.882,2.93,6.53,.124,h-2.93)
    g.box(DARK,-1.75,-4.438,.001,2.87,1.17,.012)
    for s,q in [(-1.75,4.98),(.78,5.62),(2.47,6.30)]:
        g.lamp(s,-q,h,.221)
    f.box(TEAL,(LEFT+RIGHT)/2,-40.923,2.987,RIGHT-LEFT,.274,h-2.987)
    f.box(CAP,(LEFT+RIGHT)/2,-40.915,2.938,RIGHT-LEFT,.321,.05)
    f.lettering('西门    出口',(LEFT+RIGHT)/2,-40.77,3.408,1.84,.319,PAINT,.012)
    for x in (LEFT,RIGHT):
        f.box(MILK,x,-40.925,0,.196,.228,2.94)
        f.box(CAP,x,-40.925,0,.213,.263,.149)
