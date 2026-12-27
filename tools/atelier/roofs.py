"""Setbacks and roof services are inferred. They belong to a separate collection."""
from parts import *

def roof(model, frame, x, d, z, wall):
    # Set back the headhouse and pipes so they read from the tour, not the street.
    f = frame.sub('Roof | stair core and intake',x,d,z)
    f.box(wall,0,0,0,10.7,6.8,2.17)
    f.box(MILK,0,0,2.15,11.11,7.2,.17)
    f.box(ROOF,0,0,2.32,10.7,6.92,.04)
    f.box(SILVER,-3.73,3.47,.04,1.48,.16,2.02)
    f.box(DARK,-3.73,3.562,.13,1.33,.04,1.89)
    for i in range(3):
        f.vent(-1.34+i*2.35,3.44,.89,1.57,.8)
    for s in (-1,1):
        f.box(CAP,s*4.18,0,2.33,.91,1.64,.43)
        f.box(SILVER,s*4.18,0,2.76,1.13,1.86,.08)
    f=f.sub('Roof | fan batteries')
    for i in range(5):
        u=(i-2)*2.09
        f.box(GRANITE,u,-6.38,.01,1.87,1.77,.29)
        f.box(WHITE,u,-6.38,.3,1.73,1.63,1.06)
        f.vent(u,-5.55,.44,1.51,.67)
        f.rod(DARK,(u,-6.38,1.35),(u,-6.38,1.38),.626,22 if f.high else 8,True)
        if not model.high:
            continue
        for j in range(-4,5):
            a=j*.124
            f.box(SILVER,u,-6.38+a,1.38,2*(.375-a*a)**.5,.016,.022)
        f.rod(SILVER,(u,-6.38,1.39),(u,-6.38,1.46),.122,10,True)
        f.rod(SILVER,(u,-5.65,.55),(u,-4.04,.55),.066,8)
    if not model.high:
        return
    for i in range(2):
        f.rod(SILVER,(-5,-4.23+.26*i,.55),(5,-4.23+.26*i,.55),.094,10,True)
    for x in (-4,0,4):
        f.box(CAP,x,-4.1,0,.33,.65,.48)
    for i in range(9):
        f.box(SILVER,-4+i,-7.59,.01,.17,.17,.27)
    f.rail((-4,-7.59,.23),(4,-7.59,.23),.82,2)
    for i in range(5):
        f.box(GRANITE,-5.55,3.5-i*1.81,.015,.76,1.78,.095)

def duct(frame,z,routes,terminals):
    """Galvanized exhaust runs. Survey does not cover roof-level services."""
    f=frame.sub('Roof | plant and ducts',z=z)
    for points in routes:
        for x,d in points:
            f.box(SILVER,x,d,.31,.846,.846,.622)
        for (x,d),(a,b) in zip(points,points[1:]):
            dx,dy=a-x,b-d
            length=(dx**2+dy**2)**.5
            tx,ty=dx/length,dy/length
            f.beam('Steel_9c9e98',(x,d,.31),(a,b,.31),.824,.616)
            if f.high:
                pieces=max(round(length/2.18),1)
                for j in range(pieces):
                    t=(j+.5)/pieces
                    u,v=x+t*dx,d+t*dy
                    f.beam(CAP,(u-.037*tx,v-.037*ty,.29),(u+.037*tx,v+.037*ty,.29),.9,.685)
                    if j%2==0:
                        f.box(GRANITE,u,v,.017,.845+.34*abs(ty),.845+.34*abs(tx),.286)
    for x,d in terminals:
        f.box(GRANITE,x,d,.009,2.601,2.26,.229)
        f.box(WHITE,x,d,.238,2.431,2.143,1.523)
        f.vent(x,d+1.077,.53,1.915,.976)
        f.rod(DARK,(x,d,1.757),(x,d,2.13),.718,16 if f.high else 8,True)
        f.rod(CAP,(x,d,2.109),(x,d,2.25),.806,16 if f.high else 8,True,.396)
        if f.high:
            for i in range(11):
                f.rod(SILVER,(x+.719*cos(tau*i/11),d+.719*sin(tau*i/11),1.76),
                      (x+.719*cos(tau*i/11),d+.719*sin(tau*i/11),2.146),.026,6)

def coping(f, wall, h, upper=.62, reveal=MILK):
    f.box(wall,0,0,h-.04,f.w+.028,.28,upper+.04)
    f.box(reveal,0,0,h+upper,f.w+.048,.422,.091)
    if f.high:
        f.box(CAP,0,.124,h+.02,f.w,.06,.042)
        f.box(GRANITE,0,-.25,h,f.w,.225,.172)
