// East gate district rebuilt from the 2027-01-01 survey
// (实景拍摄/东门, 至善园/Z1-Z2北面, 至善园/Z1-Z5东边马路).
// Local frame and unified height field live in eastgate.hpp:
//   local x = outward (north across Guangwai Rd. W.), local z = east along the top boundary.
// Every ground surface, fence base, pillar and walking height samples eastgate::heightL.

static constexpr vec3 egBrick{.612f,.290f,.212f}, egGlaze{.184f,.353f,.275f},
    egCanopy{.122f,.294f,.231f}, egIron{.114f,.118f,.118f}, egPave{.604f,.357f,.286f},
    egWalk{.604f,.600f,.575f}, egRoad{.357f,.369f,.380f}, egBase{.455f,.465f,.445f},
    egWhite{.90f,.905f,.90f}, egDark{.165f,.18f,.18f}, egRedBoard{.69f,.25f,.18f},
    egGreenRail{.18f,.36f,.29f}, egGogoCream{.80f,.77f,.69f}, egGogoCornice{.84f,.82f,.78f},
    egPink{.80f,.49f,.62f}, egYellow{.88f,.74f,.34f}, egBlue{.09f,.25f,.55f};

vec2 egW(float x,float z){return eastgate::world(x,z);}
vec2 egW(vec2 q){return eastgate::world(q);}
float egH(float x,float z){return eastgate::heightL(x,z);}
float egH(vec2 q){return eastgate::heightL(q.x,q.y);}
vec2 egDir(float ax,float az){return glm::normalize(eastgate::u*ax+eastgate::n*az);}
vec2 egDir(vec2 a){return egDir(a.x,a.y);}
vec3 egP(float x,float z,float lift=0.f){return xyz(egW(x,z),egH(x,z)+lift);}

void egUpTri(vec3 a,vec3 b,vec3 c,vec3 col,Material mat=Plain){
    if(glm::cross(b-a,c-a).y<0) std::swap(b,c);
    tri(a,b,c,col,mat);
}
void egUpQuad(vec3 a,vec3 b,vec3 c,vec3 d,vec3 col,Material mat=Plain,vec2 uv={1,1}){
    if(glm::cross(b-a,c-a).y<0) std::swap(b,d);
    quad(a,b,c,d,col,mat,uv);
}
// Flat local rectangle at a fixed world height (outside street furniture, road markings).
void egFlat(float x0,float x1,float z0,float z1,float y,vec3 col,Material mat=Plain){
    if(x0>x1) std::swap(x0,x1);
    if(z0>z1) std::swap(z0,z1);
    egUpQuad(xyz(egW(x0,z0),y),xyz(egW(x1,z0),y),xyz(egW(x1,z1),y),xyz(egW(x0,z1),y),col,mat,{x1-x0,z1-z0});
}
void egFlatPoly(std::initializer_list<vec2> pts,float y,vec3 col,Material mat=Plain){
    std::vector<vec2> p(pts); if(p.size()<3) return;
    for(size_t i=1;i+1<p.size();++i)
        egUpTri(xyz(egW(p[0]),y),xyz(egW(p[i]),y),xyz(egW(p[i+1]),y),col,mat);
}
// Terrain patch following the height field, subdivided along the steep axis.
void egPatch(float x0,float x1,float z0,float z1,float lift,vec3 col,Material mat,float sx=1.5f,float sz=4.f){
    if(x0>x1) std::swap(x0,x1);
    if(z0>z1) std::swap(z0,z1);
    int nx=std::max(1,int(ceil((x1-x0)/sx))), nz=std::max(1,int(ceil((z1-z0)/sz)));
    for(int i=0;i<nx;++i) for(int j=0;j<nz;++j){
        float xa=x0+(x1-x0)*i/nx, xb=x0+(x1-x0)*(i+1)/nx;
        float za=z0+(z1-z0)*j/nz, zb=z0+(z1-z0)*(j+1)/nz;
        egUpQuad(xyz(egW(xa,za),egH(xa,za)+lift),xyz(egW(xb,za),egH(xb,za)+lift),
                 xyz(egW(xb,zb),egH(xb,zb)+lift),xyz(egW(xa,zb),egH(xa,zb)+lift),col,mat,{xb-xa,zb-za});
    }
}
// Box in local coordinates, base sampled from the height field.
void egBoxL(vec2 lp,vec2 axisL,float w,float d,float b,float t,vec3 col,Material mat=Plain){
    vec2 p=egW(lp); float g=egH(lp);
    box(p,egDir(axisL),w,d,g+b,g+t,col,mat);
}
// Vertical disc facing world direction F. Also an annulus when r0>0.
void egDisc(vec3 c,vec2 F,float r,vec3 col,Material mat,int seg=18,float r0=0.f){
    vec3 f=glm::normalize(vec3(F.x,0,F.y));
    vec3 right=glm::normalize(glm::cross(vec3(0,1,0),f));
    auto pt=[&](float ang,float rr){return c+right*(rr*cosf(ang))+vec3(0,rr*sinf(ang),0);};
    for(int i=0;i<seg;++i){
        float a0=2*pi*i/seg,a1=2*pi*(i+1)/seg;
        if(r0<=0) tri(c,pt(a0,r),pt(a1,r),col,mat);
        else quad(pt(a0,r0),pt(a0,r),pt(a1,r),pt(a1,r0),col,mat);
    }
}
// One iron railing bay between two local points (plinth, rails, vertical bars, spear tips).
void egFenceBay(vec2 a,vec2 b,float plinthH,float topH,float lowEnd=.42f){
    vec2 aw=egW(a),bw=egW(b); float ga=egH(a),gb=egH(b);
    vec2 u=glm::normalize(bw-aw),v=side(u); float len=glm::distance(aw,bw);
    if(len<.3f) return;
    vec2 mid=(aw+bw)*.5f; float gm=(ga+gb)*.5f;
    box(mid,u,len,.27f,gm-.35f,gm+plinthH,{.545f,.535f,.505f},Plaster);
    box(mid,u,len+.04f,.33f,gm+plinthH,gm+plinthH+.07f,{.60f,.59f,.555f},Plaster);
    float yb=gm+plinthH+.05f, yt=gm+topH;
    box(mid,u,len,.055f,yt-.06f,yt,egIron,Steel);
    box(mid,u,len,.05f,yb+.5f,yb+.56f,egIron,Steel);
    box(mid,u,len,.05f,yb,yb+.06f,egIron,Steel);
    int bars=std::max(2,int(len/.17f));
    for(int i=0;i<bars;++i){
        vec2 q=glm::mix(aw,bw,(i+.5f)/bars);
        box(q,u,.036f,.036f,yb,yt+.02f,egIron,Steel);
        vec3 base=xyz(q,yt+.02f), tip=xyz(q,yt+.20f);
        vec3 r1=xyz(q+v*.036f,yt+.02f), r2=xyz(q-v*.036f,yt+.02f),
             r3=xyz(q+u*.036f,yt+.02f), r4=xyz(q-u*.036f,yt+.02f);
        tri(base,r1,tip,egIron,Steel); tri(base,tip,r2,egIron,Steel);
        tri(base,r3,tip,egIron,Steel); tri(base,tip,r4,egIron,Steel);
    }
    (void)lowEnd;
}
// Red-brick fence pillar with grey plinth and either a glazed hip cap or a flat stone cap.
void egFencePillar(vec2 lp,float size,bool glazed,float topH=2.42f){
    egBoxL(lp,{0,1},size+.16f,size+.16f,-.34f,.42f,{.545f,.535f,.505f},Plaster);
    egBoxL(lp,{0,1},size,size,.42f,topH,egBrick,StripTile);
    if(glazed){
        float e=size+.36f;
        egBoxL(lp,{0,1},e,e,topH,topH+.09f,egGlaze,Plain);
        float g=egH(lp);
        float y0=g+topH+.09f, y1=g+topH+.58f;
        vec2 c[4]={{lp.x-e*.43f,lp.y-e*.43f},{lp.x-e*.43f,lp.y+e*.43f},
                   {lp.x+e*.43f,lp.y+e*.43f},{lp.x+e*.43f,lp.y-e*.43f}};
        for(int i=0;i<4;++i){
            vec3 a=xyz(egW(c[i]),y0),b=xyz(egW(c[(i+1)%4]),y0),t=xyz(egW(lp),y1);
            tri(a,b,t,egGlaze*.9f,Plain);
        }
        egBoxL(lp,{0,1},.13f,.13f,topH+.58f,topH+.76f,egGlaze*.8f,Plain);
    } else {
        egBoxL(lp,{0,1},size+.16f,size+.16f,topH,topH+.12f,{.55f,.53f,.49f},Plain);
    }
}

// ---------------------------------------------------------------------------
// Rebuilt east gate cluster, plaza, outside roads and boundary scenery
// ---------------------------------------------------------------------------
void eastGate(){
    const float gateX=0.45f, gateZ=12.f, gateHalf=4.5f;
    // --- 1. ground: brick plaza, ramps, outside roads and east boundary road --------
    egPatch(-33.5f,6.5f,-12.f,163.5f,.03f,egPave,WalkBrick,1.3f,6.f);
    // dark stone inlay strips across the red brick plaza
    for(float z=8.f;z<158.f;z+=16.f)
        egPatch(-29.f,-27.4f,z-1.1f,z+1.1f,.035f,{.68f,.66f,.61f},Paving,1.f,2.2f);
    for(float z=14.f;z<158.f;z+=24.f)
        egPatch(-19.f,4.2f,z-.65f,z+.65f,.035f,{.635f,.62f,.585f},Paving,4.f,1.3f);
    // circular cast-iron manholes and pale square slabs (121955)
    for(auto q:{vec2(-6.5f,10.f),vec2(-17.f,32.f),vec2(-2.2f,55.f),vec2(-22.f,78.f),vec2(-8.f,104.f),vec2(-15.f,132.f)}){
        float y=egH(q)+.042f; vec2 p=egW(q);
        disc(p,.43f,y,{.23f,.235f,.225f},Steel,18);
        disc(p,.33f,y+.004f,{.31f,.31f,.295f},Steel,18);
        disc(p,.22f,y+.008f,{.24f,.245f,.235f},Steel,18);
    }
    for(auto q:{vec2(-12.f,19.f),vec2(-3.f,42.f),vec2(-23.f,61.f),vec2(-9.f,90.f),vec2(-18.f,118.f)})
        egPatch(q.x-.95f,q.x+.95f,q.y-.62f,q.y+.62f,.045f,{.75f,.74f,.71f},Paving,1.8f,1.3f);
    // outside bank: 12 m ramp from the plateau edge (x=6) down to the road (x=18)
    egPatch(6.5f,18.f,-40.f,176.f,.022f,egWalk,Paving,1.5f,8.f);
    // gate driveway apron across the bank
    egPatch(6.5f,18.f,8.0f,16.0f,.038f,egRoad,Asphalt,1.2f,2.f);
    for(float z:{7.7f,16.3f}) egPatch(6.5f,18.f,z-.15f,z+.15f,.05f,{.68f,.675f,.64f},Plaster,1.2f,6.f);
    egFlat(16.55f,16.95f,8.0f,16.0f,.062f,egWhite,Paving);
    // roadside drainage gratings along the foot of the ramp (165807)
    for(float z=-32.f;z<170.f;z+=2.2f){
        if(z>6.f&&z<18.f) continue;
        egFlat(17.55f,17.95f,z,z+1.0f,.062f,{.18f,.185f,.18f},Steel);
        for(int k=0;k<4;++k) egFlat(17.60f+.075f*k,17.64f+.075f*k,z+.07f,z+.93f,.065f,{.36f,.36f,.34f},Steel);
    }
    // --- 2. outside roads and pavements ------------------------------------------
    // east-west road in front of the gate and the east wing
    egFlat(18.f,37.5f,-40.f,178.f,.03f,egRoad,Asphalt);
    // diagonal road along the north-west boundary
    egFlatPoly({{18.f,eastgate::diagEdgeZ(18.f)+3.2f},{360.f,eastgate::diagEdgeZ(360.f)+3.2f},
                {360.f,eastgate::diagEdgeZ(360.f)+22.7f},{18.f,eastgate::diagEdgeZ(18.f)+22.7f}},.03f,egRoad,Asphalt);
    // east boundary road (Z1-Z5 east road), x from 6.2 down to -331.7
    auto edge=[](float x){return eastgate::eastEdgeZ(x);};
    egFlatPoly({{6.2f,edge(6.2f)+2.5f},{-331.7f,edge(-331.7f)+2.5f},
                {-331.7f,edge(-331.7f)+14.5f},{6.2f,edge(6.2f)+14.5f}},.03f,egRoad,Asphalt);
    // grey earth outside the roads / GOGO block
    egFlatPoly({{0,0},{6.2f,162.8f},{-331.7f,193.75f},{-331.7f,262.f},{104.f,262.f},
                {104.f,-44.f},{18.f,-1.6f},{18.f,0}},-.02f,egBase,Paving);
    // campus-side pavement along the east boundary fence
    egFlatPoly({{6.2f,edge(6.2f)},{6.2f,edge(6.2f)+2.5f},
                {-331.7f,edge(-331.7f)+2.5f},{-331.7f,edge(-331.7f)}},.052f,egWalk,Paving);
    // far-side pavement, kerb, drain strip, grass bank and woodland along the east road
    egFlatPoly({{6.2f,edge(6.2f)+14.5f},{-331.7f,edge(-331.7f)+14.5f},
                {-331.7f,edge(-331.7f)+17.2f},{6.2f,edge(6.2f)+17.2f}},.052f,egWalk,Paving);
    egFlatPoly({{6.2f,edge(6.2f)+17.2f},{-331.7f,edge(-331.7f)+17.2f},
                {-331.7f,edge(-331.7f)+66.f},{6.2f,edge(6.2f)+66.f}},.0f,{.37f,.50f,.27f},Grass);
    // far-side pavement of the east-west road and GOGO forecourt
    egFlat(37.5f,42.f,-40.f,178.f,.052f,egWalk,Paving);
    egFlat(42.f,47.f,12.f,174.f,.047f,{.565f,.555f,.525f},Paving);
    // a low grey block retaining wall at the far end of the east pavement (08s keyframe)
    box(egW(-326.f,edge(-326.f)+19.2f),egDir({0,-1}),10.5f,.55f,0.f,1.35f,{.70f,.70f,.67f},Plaster);
    box(egW(-326.f,edge(-326.f)+19.2f),egDir({0,-1}),10.7f,.72f,1.35f,1.48f,{.78f,.78f,.74f},Plaster);

    // --- 3. road markings, white median rails and green roadside rail -------------
    for(float z=-36.f;z<174.f;z+=8.f){
        egFlat(23.15f,23.33f,z,z+3.5f,.061f,egWhite,Paving);
        egFlat(31.95f,32.13f,z,z+3.5f,.061f,egWhite,Paving);
    }
    for(float z=-38.f;z<176.f;z+=1.6f) egFlat(18.22f,18.40f,z,z+1.0f,.061f,{.72f,.72f,.70f},Paving);
    for(float x=4.f;x>-330.f;x-=8.f){
        float za=edge(x)+7.7f, zb=edge(x-3.6f)+7.7f;
        egUpQuad(xyz(egW(x,za),.061f),xyz(egW(x-3.6f,zb),.061f),
                 xyz(egW(x-3.6f,zb+.18f),.061f),xyz(egW(x,za+.18f),.061f),egWhite,Paving);
    }
    auto whiteRail=[&](float x,float z0,float z1){
        if(z1-z0<1.4f) return;
        vec2 u=egDir({0,1});
        int n=std::max(1,int((z1-z0)/2.8f)); float step=(z1-z0)/n;
        for(int i=0;i<=n;++i){
            vec2 p=egW(x,z0+i*step);
            box(p,u,.16f,.38f,.025f,.18f,{.20f,.21f,.21f},Steel);
            box(p,u,.085f,.085f,.18f,1.04f,egWhite,Steel);
            box(p,u,.13f,.13f,1.00f,1.08f,egWhite,Steel);
        }
        for(int i=0;i<n;++i){
            vec2 q0=egW(x,z0+i*step),q1=egW(x,z0+(i+1)*step),mid=(q0+q1)*.5f;
            box(mid,u,step,.055f,.95f,1.00f,egWhite,Steel);
            box(mid,u,step,.045f,.20f,.25f,egWhite,Steel);
            for(int k=1;k<12;++k) box(glm::mix(q0,q1,k/12.f),u,.026f,.026f,.25f,.95f,egWhite,Steel);
        }
    };
    // white median rail through the east-west road, with a gap for the gate crossing
    whiteRail(27.75f,-39.f,2.5f);
    whiteRail(27.75f,21.5f,177.f);
    // deep-green box-section rail between the east carriageway and the woodland pavement
    {
        vec2 u=egDir({0,1});
        float x=6.0f;
        while(x>-331.f){
            float xn=std::max(-331.f,x-3.2f);
            float z0=edge(x)+14.35f, z1=edge(xn)+14.35f;
            vec2 a=egW(x,z0),b=egW(xn,z1);
            vec2 dir=glm::normalize(b-a); float len=glm::distance(a,b);
            vec2 m=(a+b)*.5f;
            box(m,dir,len,.075f,1.08f,1.16f,egGreenRail,Steel);
            box(m,dir,len,.06f,.62f,.68f,egGreenRail,Steel);
            box(m,dir,len,.06f,.16f,.22f,egGreenRail,Steel);
            box(a,dir,.09f,.09f,.05f,1.16f,egGreenRail,Steel);
            box(b,dir,.09f,.09f,.05f,1.16f,egGreenRail,Steel);
            // V braces inside each bay
            tube(xyz(a,.18f),xyz(glm::mix(a,b,.5f),.66f),.028f,egGreenRail);
            tube(xyz(b,.18f),xyz(glm::mix(a,b,.5f),.66f),.028f,egGreenRail);
            x=xn;
        }
    }
    // drain grates along the woodland edge of the east pavement
    {
        vec2 u=egDir({0,1});
        for(float x=1.f;x>-329.f;x-=2.1f){
            float z=edge(x)+17.08f;
            vec2 p=egW(x,z);
            vec2 dir=glm::normalize(egW(x-1.f,edge(x-1.f)+17.08f)-p);
            box(p,dir,.96f,.34f,.03f,.07f,{.19f,.19f,.18f},Steel);
            for(int k=-2;k<=2;++k) box(p+dir*(k*.16f),dir,.045f,.30f,.07f,.085f,{.38f,.38f,.35f},Steel);
        }
        (void)u;
    }

    // --- 4. boundary fence: red-brick pillars, grey plinth and black iron bars ----
    auto topFence=[&](float za,float zb){
        if(zb-za<.7f) return;
        int bays=std::max(1,int((zb-za)/3.9f)); float step=(zb-za)/bays;
        for(int i=0;i<=bays;++i){
            float z=za+i*step, x=eastgate::topEdgeX(z);
            bool glazed=!(z>72.f && z<100.f);
            egFencePillar({x,z},.56f,glazed,2.42f);
            if(i<bays){
                float zn=za+(i+1)*step, xn=eastgate::topEdgeX(zn);
                egFenceBay({x,z},{xn,zn},.38f,2.28f);
            }
        }
    };
    topFence(0.f,gateZ-gateHalf-.55f);
    topFence(gateZ+gateHalf+.55f,162.6f);
    // east boundary fence along the Z1-Z5 side
    {
        float x=6.2f;
        while(x>-331.5f){
            float xn=std::max(-331.5f,x-5.4f);
            float z0=eastgate::eastEdgeZ(x), z1=eastgate::eastEdgeZ(xn);
            bool glazed=true;
            egFencePillar({x,z0},.56f,glazed,2.42f);
            egFenceBay({x,z0},{xn,z1},.38f,2.28f);
            if(xn<=-331.5f) egFencePillar({xn,z1},.56f,glazed,2.42f);
            x=xn;
        }
    }

    // --- 5. gate cluster: brick pillars, glazed caps, iron leaves, canopy, gatehouse
    const float gBase=egH(gateX,gateZ);
    // main gate pillars
    egFencePillar({gateX,gateZ-gateHalf-.35f},.92f,true,2.86f);
    egFencePillar({gateX,gateZ+gateHalf+.35f},.92f,true,2.86f);
    // two iron gate leaves, closed across the opening
    egFenceBay({gateX,gateZ-gateHalf+.42f},{gateX,gateZ-.16f},.06f,2.56f);
    egFenceBay({gateX,gateZ+.16f},{gateX,gateZ+gateHalf-.42f},.06f,2.56f);
    // centre vertical stiles and lock plates
    for(float s:{-1.f,1.f}){
        box(egW(gateX,gateZ+s*.18f),egDir({0,1}),.10f,.09f,gBase+.09f,gBase+2.64f,egIron,Steel);
    }
    box(egW(gateX,gateZ),egDir({0,1}),.34f,.15f,gBase+1.12f,gBase+1.28f,{.42f,.42f,.39f},Steel);
    // small white numbered plaque above the gate? keep the gate plain dark iron.

    // dark-green canopy inside the gate, with the white round university emblem on its eave
    {
        float y0=gBase+3.55f;
        for(float x:{-3.7f,-.1f}) for(float z:{gateZ-5.2f,gateZ+5.2f}){
            vec3 foot=xyz(egW(x,z),egH(x,z));
            tube(foot,foot+vec3(0,3.55f,0),.065f,egDark);
            // small diagonal knee brace
            tube(foot+vec3(0,2.85f,0),xyz(egW(x+.5f,z),egH(x,z)+3.4f),.032f,egDark);
        }
        // hipped fabric roof with a short ridge along z
        vec2 A=egW(-4.5f,gateZ-6.0f),B=egW(-4.5f,gateZ+6.0f),
             C=egW(.9f,gateZ+6.0f),D=egW(.9f,gateZ-6.0f);
        float y1=gBase+3.55f, yr=gBase+4.35f;
        vec2 R1=egW(-1.8f,gateZ-4.2f),R2=egW(-1.8f,gateZ+4.2f);
        auto V=[&](vec2 p,float y){return xyz(p,y);};
        quad(V(D,y1),V(C,y1),V(R2,yr),V(R1,yr),egCanopy,Plain);
        quad(V(B,y1),V(A,y1),V(R1,yr),V(R2,yr),egCanopy,Plain);
        tri(V(A,y1),V(D,y1),V(R1,yr),egCanopy,Plain);
        tri(V(C,y1),V(B,y1),V(R2,yr),egCanopy,Plain);
        // eave fascia bands
        box(egW(.94f,gateZ),egDir({0,1}),12.1f,.13f,y1-.08f,y1+.10f,egCanopy*.86f,Plain);
        box(egW(-4.54f,gateZ),egDir({0,1}),12.1f,.13f,y1-.08f,y1+.10f,egCanopy*.86f,Plain);
        // white circular school emblem on the outward (road-facing) eave
        vec3 emblem=xyz(egW(1.03f,gateZ),y1+.01f);
        vec3 emShift=vec3(eastgate::u.x,0.f,eastgate::u.y);
        egDisc(emblem,eastgate::u,.44f,egWhite,Plain,26);
        egDisc(emblem+emShift*.012f,eastgate::u,.34f,egCanopy,Plain,26);
        egDisc(emblem+emShift*.024f,eastgate::u,.20f,egWhite,Plain,26);
    }

    // red-brick flat-roofed gatehouse on the inner side of the gate
    {
        vec2 c{-3.35f,20.6f};
        float g=egH(c);
        egBoxL(c,{0,1},6.3f,3.3f,0.f,3.15f,egBrick,StripTile);
        egBoxL(c,{0,1},6.7f,3.7f,3.15f,3.34f,{.70f,.69f,.65f},Plaster);
        // slim metal rail around the flat roof
        for(int i=0;i<=9;++i){
            float z=c.y-3.05f+i*6.1f/9.f;
            tube(xyz(egW(c.x+1.50f,z),g+3.34f),xyz(egW(c.x+1.50f,z),g+3.82f),.024f,egDark);
        }
        tube(xyz(egW(c.x+1.50f,c.y-3.05f),g+3.80f),xyz(egW(c.x+1.50f,c.y+3.05f),g+3.80f),.032f,egDark);
        // outward face: green-framed door and small window, white label patches (121955)
        egBoxL({c.x+1.66f,19.4f},{0,1},1.18f,.08f,.05f,2.12f,{.20f,.30f,.27f},Plain);
        egBoxL({c.x+1.70f,20.75f},{0,1},1.42f,.08f,1.10f,2.22f,{.17f,.31f,.33f},Windows);
        egBoxL({c.x+1.73f,20.75f},{0,1},1.54f,.05f,1.05f,1.12f,{.78f,.79f,.76f},Plaster);
        egBoxL({c.x+1.73f,20.75f},{0,1},1.54f,.05f,2.20f,2.27f,{.78f,.79f,.76f},Plaster);
        // white notice / number plate beside the door
        egBoxL({c.x+1.68f,18.35f},{0,1},.48f,.035f,1.48f,1.78f,egWhite,Plain);
        egBoxL({c.x+1.70f,18.35f},{0,1},.34f,.03f,1.58f,1.68f,{.38f,.39f,.37f},Plain);
    }

    // --- 6. red "中山大学" construction hoarding west of the gate ------------------
    {
        float xh=17.55f;
        box(egW(xh,-16.5f),egDir({0,1}),42.f,.12f,.03f,2.42f,egRedBoard,Steel);
        box(egW(xh,-16.5f),egDir({0,1}),42.2f,.16f,2.42f,2.55f,egWhite,Steel);
        box(egW(xh,-16.5f),egDir({0,1}),42.2f,.18f,.03f,.18f,{.50f,.20f,.14f},Steel);
        for(int i=0;i<=16;++i){
            float z=-37.5f+i*2.625f;
            box(egW(xh-.055f,z),egDir({0,1}),.06f,.04f,.20f,2.40f,{.48f,.18f,.13f},Steel);
        }
        // white running-script institution name on the outward face (+x)
        sign(egW(xh+.075f,-25.5f),egDir({0,-1}),.80f,"中山大学",.66f,egRedBoard,egWhite);
        sign(egW(xh+.075f,-6.0f),egDir({0,-1}),.80f,"中山大学",.66f,egRedBoard,egWhite);
    }

    // --- 7. blue road name sign on the Z1-Z2 north pavement -----------------------
    {
        vec3 foot=xyz(egW(4.9f,58.f),0.f);
        tube(foot,foot+vec3(0,3.25f,0),.075f,{.42f,.44f,.45f});
        vec2 u=egDir({0,-1}); // readable from the outside pavement / road
        sign(egW(4.9f,58.f),u,2.62f,"广外西路 Guangwai Rd. W",.22f,egBlue,egWhite);
        sign(egW(4.9f,58.f),u,2.06f,"中大东二路 Zhongdaer Rd. E.",.22f,egBlue,egWhite);
    }

    // --- 8. GOGO commercial block across the road (massing, colonnade, facade signs) ---
    {
        const float frontX=47.f;
        // main 4-storey block
        egBoxL({63.f,69.f},{0,1},102.f,32.f,-.05f,16.3f,egGogoCream,Plaster);
        egBoxL({63.f,69.f},{0,1},104.f,34.f,16.3f,17.35f,egGogoCornice,Plaster);
        // hotel / KTV wing at the east end
        egBoxL({66.f,143.f},{0,1},44.f,38.f,-.05f,18.6f,{.84f,.80f,.69f},Plaster);
        egBoxL({66.f,143.f},{0,1},46.f,40.f,18.6f,19.55f,egGogoCornice,Plaster);
        // tall entrance canopy over the central glass podium
        egBoxL({44.2f,69.f},{0,1},44.f,7.8f,4.55f,5.22f,egGogoCornice,Plaster);
        // large square colonnade columns along the shopfronts
        for(float z=22.f;z<118.f;z+=8.f){
            if(z>48.f&&z<90.f) continue;
            egBoxL({45.6f,z},{0,1},.95f,.95f,0.f,4.55f,{.82f,.79f,.71f},Plaster);
        }
        for(float z=53.f;z<88.f;z+=9.6f) egBoxL({44.4f,z},{0,1},.82f,.82f,0.f,4.55f,egGogoCornice,Plaster);
        // facade colour panels (pink cartoon wall, brick-red McDonald's bay, cream wing)
        panel(egW(frontX-.02f,49.f),egW(frontX-.02f,89.f),5.30f,15.9f,egPink,Plain,{1,1});
        panel(egW(frontX-.02f,21.f),egW(frontX-.02f,48.6f),5.30f,16.1f,{.74f,.43f,.33f},Plain,{1,1});
        panel(egW(frontX-.02f,90.f),egW(frontX-.02f,117.f),5.30f,16.1f,{.82f,.79f,.71f},Plain,{1,1});
        // central curtain wall and dark entrance glazing
        panel(egW(frontX-.05f,49.f),egW(frontX-.05f,89.f),.25f,4.55f,{.18f,.30f,.30f},Curtain,{12,2});
        panel(egW(frontX-.10f,60.f),egW(frontX-.10f,78.f),5.45f,12.3f,{.30f,.16f,.25f},Frost,{3,2});
        // side glazing on the east wing
        panel(egW(frontX+.02f,122.f),egW(frontX+.02f,164.f),.4f,4.3f,{.20f,.32f,.31f},Curtain,{10,1});
        // white vertical pilaster strips
        for(float z:{24.f,41.f,48.5f,61.f,76.f,89.2f,101.f,117.f})
            egBoxL({frontX-.18f,z},{0,1},.42f,.30f,5.25f,16.25f,egGogoCornice,Plaster);
        // GOGO signs
        vec2 su=egDir({0,1}); // text advances east, faces the campus
        auto gs=[&](float z,float y,const char* text,float h,vec3 board,vec3 ink){
            sign(egW(frontX-.14f,z),su,y,text,h,board,ink);
        };
        gs(69.f,14.75f,"GOGO",1.30f,egGogoCornice,{.88f,.32f,.55f});
        gs(92.5f,14.15f,"GOGO 星园",.68f,egGogoCornice,{.86f,.32f,.55f});
        gs(69.f,12.55f,"GOGO 星园",.78f,{.62f,.30f,.48f},egWhite);
        gs(69.f,4.92f,"McDonald's",.56f,{.60f,.14f,.10f},egWhite);
        gs(104.f,5.55f,"manfen 满纷面包",.46f,{.12f,.32f,.62f},egWhite);
        gs(104.f,4.78f,"蛋糕 面包",.28f,{.12f,.32f,.62f},egWhite);
        gs(143.f,11.35f,"YBOX KTV",.80f,egYellow,{.10f,.10f,.09f});
        gs(143.f,4.40f,"BANANA FUN HOTEL",.48f,{.90f,.88f,.78f},{.82f,.63f,.18f});
        gs(143.f,13.7f,"GOGO",.72f,{.84f,.80f,.69f},{.72f,.55f,.18f});
        // small red-orange kiosk on the forecourt
        egBoxL({44.2f,38.f},{0,1},2.6f,2.2f,0.f,2.35f,{.72f,.30f,.18f},Plaster);
        egBoxL({44.2f,38.f},{0,1},2.9f,2.5f,2.35f,2.55f,{.86f,.84f,.78f},Plaster);
        // palm trees in front of the mall
        for(int i=0;i<5;++i) palm(egW(43.4f,28.f+i*29.f),17+i*5,true);
    }

    // --- 9. grass bank and woodland east of the east road -------------------------
    for(int i=0;i<26;++i){
        float x=2.f-i*12.6f;
        float z=edge(x)+24.f+22.f*(.5f+.5f*sinf(i*2.3f));
        vec2 p=egW(x,z);
        float h=9.5f+4.f*(.5f+.5f*sinf(i*1.7f));
        limb(xyz(p,-.08f),xyz(p+direction(i*1.1f)*.42f,h*.60f),.13f,.055f,5,Bark,{.39f,.32f,.26f});
        for(int j=0;j<4;++j){
            vec2 d=direction(i*1.3f+j*1.57f);
            branch(xyz(p,h*.52f),d,h*.55f,h*.62f,vec3(.20f,.45f,.22f)*(.82f+.18f*sinf(i+j*1.7f)),0.f);
        }
    }
    // scattered low shrubs on the grass bank
    for(int i=0;i<18;++i){
        float x=-4.f-i*18.f;
        float z=edge(x)+20.f+4.f*(.5f+.5f*cosf(i*1.9f));
        vec2 p=egW(x,z);
        for(int k=0;k<3;++k)
            branch(xyz(p,.05f),direction(i+k*2.1f),1.6f,.75f,vec3(.35f,.52f,.27f),.15f);
    }
    (void)gBase;
}
