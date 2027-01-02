// East gate district rebuilt from the 2027-01-01 survey (round 5).
// Fences hug the dorm walls; pavements and carriageways lie just outside them.
// The gate sits on the Mingde east fence 17.3 m north of the elbow C and faces
// +z (east), opening straight onto Mingde Road with the GOGO block opposite.
// Local frame and unified height field live in eastgate.hpp.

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
// Flat local rectangle at a fixed world height (pavements, roads, markings).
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
// Terrain patch following the height field, subdivided along both axes.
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
// Open iron gate leaf between two local points, without the concrete plinth of a fence bay.
void egGateLeaf(vec2 a,vec2 b,float topH=2.52f){
    vec2 aw=egW(a),bw=egW(b); float ga=egH(a),gb=egH(b);
    vec2 u=glm::normalize(bw-aw),v=glm::normalize(side(u)); float len=glm::distance(aw,bw);
    if(len<.3f) return;
    vec2 mid=(aw+bw)*.5f; float gm=(ga+gb)*.5f;
    float y0=gm+.14f, yt=gm+topH;
    box(mid,u,len,.055f,yt-.06f,yt,egIron,Steel);
    box(mid,u,len,.05f,gm+1.08f,gm+1.14f,egIron,Steel);
    box(mid,u,len,.05f,y0,y0+.06f,egIron,Steel);
    box(aw,u,.06f,.06f,y0,yt,egIron,Steel);
    box(bw,u,.06f,.06f,y0,yt,egIron,Steel);
    int bars=std::max(2,int(len/.17f));
    for(int i=0;i<bars;++i){
        vec2 q=glm::mix(aw,bw,(i+.5f)/bars);
        box(q,u,.034f,.034f,y0,yt+.02f,egIron,Steel);
        vec3 base=xyz(q,yt+.02f), tip=xyz(q,yt+.20f);
        vec3 r1=xyz(q+v*.036f,yt+.02f), r2=xyz(q-v*.036f,yt+.02f),
             r3=xyz(q+u*.036f,yt+.02f), r4=xyz(q-u*.036f,yt+.02f);
        tri(base,r1,tip,egIron,Steel); tri(base,tip,r2,egIron,Steel);
        tri(base,r3,tip,egIron,Steel); tri(base,tip,r4,egIron,Steel);
    }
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
// Rebuilt east gate cluster, fences, boundary roads and GOGO block
// ---------------------------------------------------------------------------
void eastGate(){
    auto zf=[](float x){return eastgate::mingdeFenceZ(x);};   // Mingde east fence
    auto ef=[](float x){return eastgate::eastFenceZ(x);};     // Zhishan east fence
    auto nf=[](float z){return eastgate::northRefX(z);};      // north fence line (straight reference)
    // Round 5: the gate sits on the Mingde east fence, 17.3 m north of the
    // fence elbow C, and faces +z (east) across Mingde Road to GOGO.
    const vec2 gS{eastgate::gateWX,zf(eastgate::gateWX)};   // south pillar
    const vec2 gN{eastgate::gateEX,zf(eastgate::gateEX)};   // north pillar
    const vec2 gC{-49.27f,-16.48f};                         // fence elbow C
    // Rotated frame along the north fence: d = perpendicular distance outward
    // (north, behind GOGO), z = reference coordinate along the fence.
    auto gp=[&](float d,float z){return vec2(nf(z)+.99026f*d,z-.13918f*d);};
    auto gpW=[&](float d,float z){return egW(gp(d,z));};
    const vec2 AX{.13918f,.99026f};

    // --- 1. base earth of the whole rebuilt district ----------------------------
    egFlatPoly({{-60.f,zf(-60.f)-.4f},{352.f,zf(352.f)-.4f},{352.f,zf(352.f)+21.6f},{-60.f,zf(-60.f)+21.6f}},
               -.031f,egBase,Paving);
    egFlatPoly({gp(-2.f,-20.f),gp(112.f,-20.f),gp(112.f,172.f),gp(-2.f,172.f)},-.031f,egBase,Paving);
    egFlatPoly({{-335.f,ef(-335.f)-2.f},{-8.f,ef(-8.f)-2.f},{-8.f,ef(-8.f)+62.f},{-335.f,ef(-335.f)+62.f}},
               -.029f,egBase,Paving);

    // --- 2. gate terrace: 22 m inner brick ramp, 10 m platform and 3.2 m outer apron
    // The terrace runs east-west across the Mingde fence: low campus toe at
    // z = zf(x)-32, rising to 0.80 m at the platform, then the 1:4 apron drops
    // east onto the Mingde Road pavement.
    {
        const float x0=-41.9f, x1=-22.1f;         // full sideF support width
        const float s1=.05f;                      // brick patch stops at the fence line
        const int nx=14, ns=26;
        auto P=[&](float x,float s){float z=zf(x)+s;return xyz(egW(x,z),egH(x,z)+.03f);};
        for(int i=0;i<nx;++i) for(int j=0;j<ns;++j){
            float xa=glm::mix(x0,x1,i/float(nx)), xb=glm::mix(x0,x1,(i+1)/float(nx));
            float sa=glm::mix(eastgate::toeS,s1,j/float(ns)), sb=glm::mix(eastgate::toeS,s1,(j+1)/float(ns));
            egUpQuad(P(xa,sa),P(xb,sa),P(xb,sb),P(xa,sb),egPave,WalkBrick);
        }
        // grey pavement apron over the outer 1:4 ramp, across the full terrace width
        const float ss[]={0.f,.4f,.8f,1.2f,1.6f,2.0f,2.4f,2.8f,3.25f};
        auto A=[&](float x,float s){float z=zf(x)+s;return xyz(egW(x,z),egH(x,z)+.042f);};
        for(int i=0;i<nx;++i) for(int j=0;j+1<9;++j){
            float xa=glm::mix(x0,x1,i/float(nx)), xb=glm::mix(x0,x1,(i+1)/float(nx));
            egUpQuad(A(xa,ss[j]),A(xb,ss[j]),A(xb,ss[j+1]),A(xa,ss[j+1]),egWalk,Paving);
        }
    }
    // dark stone inlay bands across the platform (parallel to the fence)
    for(float s:{-8.2f,-4.4f}){
        float zc=zf(eastgate::gateX)+s;
        egPatch(-39.4f,-24.6f,zc-.45f,zc+.45f,.036f,{.68f,.66f,.61f},Paving,1.f,1.2f);
    }
    // manholes and pale slabs on the terrace
    for(auto q:{vec2(-34.6f,-26.9f),vec2(-29.4f,-26.5f),vec2(-35.2f,-22.6f),vec2(-29.0f,-21.8f)}){
        float y=egH(q)+.042f; vec2 p=egW(q);
        disc(p,.43f,y,{.23f,.235f,.225f},Steel,18);
        disc(p,.33f,y+.004f,{.31f,.31f,.295f},Steel,18);
        disc(p,.22f,y+.008f,{.24f,.245f,.235f},Steel,18);
    }
    for(auto q:{vec2(-33.0f,-25.4f),vec2(-30.4f,-24.2f),vec2(-34.0f,-20.6f)})
        egPatch(q.x-.95f,q.x+.95f,q.y-.62f,q.y+.62f,.045f,{.75f,.74f,.71f},Paving,1.8f,1.3f);

    // --- 3. Mingde east side: pavement, 12 m carriageway, far pavement ----------
    egFlatPoly({{-49.27f,zf(-49.27f)+.35f},{352.f,zf(352.f)+.35f},{352.f,zf(352.f)+3.55f},{-49.27f,zf(-49.27f)+3.55f}},
               .056f,egWalk,Paving);
    egFlatPoly({{-49.27f,zf(-49.27f)+3.55f},{352.f,zf(352.f)+3.55f},{352.f,zf(352.f)+15.55f},{-49.27f,zf(-49.27f)+15.55f}},
               .050f,egRoad,Asphalt);
    egFlatPoly({{-49.27f,zf(-49.27f)+15.55f},{352.f,zf(352.f)+15.55f},{352.f,zf(352.f)+18.55f},{-49.27f,zf(-49.27f)+18.55f}},
               .058f,egWalk,Paving);
    egFlatPoly({{-49.27f,zf(-49.27f)+18.55f},{352.f,zf(352.f)+18.55f},{352.f,zf(352.f)+21.4f},{-49.27f,zf(-49.27f)+21.4f}},
               .048f,{.37f,.50f,.27f},Grass);
    for(float x=-42.f;x<348.f;x+=8.f)
        egFlatPoly({{x,zf(x)+9.45f},{x+3.5f,zf(x+3.5f)+9.45f},{x+3.5f,zf(x+3.5f)+9.63f},{x,zf(x)+9.63f}},.061f,egWhite,Paving);

    // --- 4. Zhishan north side: fence, 3.5 m pavement, 12 m carriageway, 2.5 m pavement -
    auto nStrip=[&](float d0,float d1,float z0,float z1,float y,vec3 col,Material mat){
        egFlatPoly({gp(d0,z0),gp(d1,z0),gp(d1,z1),gp(d0,z1)},y,col,mat);
    };
    nStrip(.30f,3.80f,-16.30f,172.f,.044f,egWalk,Paving);
    nStrip(3.80f,15.80f,-16.45f,172.f,.052f,egRoad,Asphalt);
    nStrip(15.80f,18.60f,-16.45f,172.f,.046f,egWalk,Paving);
    for(float z=-12.f;z<168.f;z+=8.f) nStrip(9.62f,9.80f,z,z+3.5f,.061f,egWhite,Paving);

    // --- 5. Zhishan east side: pavement, carriageway, far pavement, grass bank ---
    auto eastStrip=[&](float o0,float o1,float y,vec3 col,Material mat,float x0,float x1){
        egFlatPoly({{x0,ef(x0)+o0},{x1,ef(x1)+o0},{x1,ef(x1)+o1},{x0,ef(x0)+o1}},y,col,mat);
    };
    eastStrip(.30f,2.80f,.054f,egWalk,Paving,-331.5f,-12.7f);
    eastStrip(2.80f,14.80f,.034f,egRoad,Asphalt,-331.5f,-12.7f);
    eastStrip(14.80f,17.30f,.054f,egWalk,Paving,-331.5f,-12.7f);
    eastStrip(17.30f,56.f,.012f,{.37f,.50f,.27f},Grass,-335.f,-29.f);
    for(float x=-329.f;x<-14.f;x+=8.f)
        egFlatPoly({{x,ef(x)+8.6f},{x-3.6f,ef(x-3.6f)+8.6f},{x-3.6f,ef(x-3.6f)+8.78f},{x,ef(x)+8.78f}},.061f,egWhite,Paving);
    // deep-green box-section rail between the east carriageway and the far pavement
    {
        float x=-12.7f;
        while(x>-331.f){
            float xn=std::max(-331.f,x-3.2f);
            float z0=ef(x)+14.65f, z1=ef(xn)+14.65f;
            vec2 a=egW(x,z0),b=egW(xn,z1);
            vec2 dir=glm::normalize(b-a); float len=glm::distance(a,b);
            vec2 m=(a+b)*.5f;
            box(m,dir,len,.075f,1.08f,1.16f,egGreenRail,Steel);
            box(m,dir,len,.06f,.62f,.68f,egGreenRail,Steel);
            box(m,dir,len,.06f,.16f,.22f,egGreenRail,Steel);
            box(a,dir,.09f,.09f,.05f,1.16f,egGreenRail,Steel);
            box(b,dir,.09f,.09f,.05f,1.16f,egGreenRail,Steel);
            tube(xyz(a,.18f),xyz(glm::mix(a,b,.5f),.66f),.028f,egGreenRail);
            tube(xyz(b,.18f),xyz(glm::mix(a,b,.5f),.66f),.028f,egGreenRail);
            x=xn;
        }
    }
    // drain grates along the woodland edge of the east pavement
    for(float x=-14.f;x>-329.f;x-=2.1f){
        float z=ef(x)+17.15f;
        vec2 p=egW(x,z);
        vec2 dir=glm::normalize(egW(x-1.f,ef(x-1.f)+17.15f)-p);
        box(p,dir,.96f,.34f,.03f,.07f,{.19f,.19f,.18f},Steel);
        for(int k=-2;k<=2;++k) box(p+dir*(k*.16f),dir,.045f,.30f,.07f,.085f,{.38f,.38f,.35f},Steel);
    }
    // low grey retaining wall at the far south end of the east pavement (08s keyframe)
    box(egW(-326.f,ef(-326.f)+19.2f),egDir({0,-1}),10.5f,.55f,0.f,1.35f,{.70f,.70f,.67f},Plaster);
    box(egW(-326.f,ef(-326.f)+19.2f),egDir({0,-1}),10.7f,.72f,1.35f,1.48f,{.78f,.78f,.74f},Plaster);

    // --- 6. white median rails on the boundary roads ----------------------------
    auto whiteRail=[&](vec2 a,vec2 b){
        vec2 A=egW(a),B=egW(b),U=glm::normalize(B-A);
        float len=glm::distance(A,B);
        if(len<1.4f) return;
        int n=std::max(1,int(len/2.8f)); float step=len/n;
        for(int i=0;i<=n;++i){
            vec2 p=A+U*(i*step);
            box(p,U,.16f,.38f,.025f,.18f,{.20f,.21f,.21f},Steel);
            box(p,U,.085f,.085f,.18f,1.04f,egWhite,Steel);
            box(p,U,.13f,.13f,1.00f,1.08f,egWhite,Steel);
        }
        for(int i=0;i<n;++i){
            vec2 q0=A+U*(i*step),q1=A+U*((i+1)*step),mid=(q0+q1)*.5f;
            box(mid,U,step,.055f,.95f,1.00f,egWhite,Steel);
            box(mid,U,step,.045f,.20f,.25f,egWhite,Steel);
            for(int k=1;k<12;++k) box(glm::mix(q0,q1,k/12.f),U,.026f,.026f,.25f,.95f,egWhite,Steel);
        }
    };
    whiteRail({-28.f,zf(-28.f)+9.55f},{350.f,zf(350.f)+9.55f});
    whiteRail(gp(9.8f,-14.f),gp(9.8f,166.f));
    whiteRail({-327.f,ef(-327.f)+8.8f},{-27.f,ef(-27.f)+8.8f});

    // --- 7. boundary fences hugging the dorm walls ------------------------------
    auto fenceRun=[&](vec2 a,vec2 b,float maxBay=3.9f,bool skipFirst=false,bool skipLast=false){
        float L=glm::distance(a,b); if(L<.8f) return;
        int bays=std::max(1,int(L/maxBay)); float st=L/bays;
        vec2 d=(b-a)/L;
        for(int i=0;i<=bays;++i){
            vec2 p=a+d*(i*st);
            if(!(skipFirst&&i==0) && !(skipLast&&i==bays)) egFencePillar(p,.56f,true,2.42f);
            if(i<bays) egFenceBay(p,p+d*st,.38f,2.28f);
        }
    };
    fenceRun({351.85f,-35.65f},{308.10f,-52.75f});
    // Mingde fence runs south from the far north to the NORTH gate pillar gN,
    // breaks at the east-facing bay, resumes at the SOUTH pillar gS and
    // continues south to the elbow C.
    fenceRun({308.10f,-52.75f},gN,3.9f,true,true);
    fenceRun(gS,gC,3.9f,true,false);
    // Zhishan north fence starts at the elbow C and runs east.
    fenceRun(gC,{-38.24f,62.f},3.9f,true);
    fenceRun({-38.24f,62.f},{-35.55f,74.08f},3.9f,true);
    fenceRun({-35.55f,74.08f},{-29.18f,146.85f},3.9f,true);
    fenceRun({-29.18f,146.85f},{-331.50f,174.02f},3.9f,true);

    // --- 8. gate cluster: pillars, open leaves, canopy, emblem, gatehouse -------
    egFencePillar(gS,.92f,true,2.86f);
    egFencePillar(gN,.92f,true,2.86f);
    // grey stone base under both gate pillars, reaching below the terrace bevel
    for(vec2 g:{gS,gN}) egBoxL(g,{0,1},1.06f,1.06f,-.95f,0.f,{.545f,.535f,.505f},Plaster);
    {
        // Double iron leaves are modelled open inward (toward the campus, -z) so
        // the gateway reads from both the inner terrace and the outer apron.
        vec2 d=glm::normalize(gN-gS);
        float leaf=(glm::distance(gS,gN)-.92f)*.5f;
        vec2 nIn=glm::normalize(vec2(d.y,-d.x)); // toward the campus (-z)
        vec2 hS=gS+d*.46f, hN=gN-d*.46f;
        egGateLeaf(hS,hS+nIn*leaf);
        egGateLeaf(hN,hN+nIn*leaf);
    }
    // dark-green hip canopy over the gateway, white round emblem on the east eave
    {
        const float eave=4.52f, ridge=5.35f;
        auto V=[&](float x,float z,float y){return xyz(egW(x,z),y);};
        const float zfg=zf(eastgate::gateX);           // fence line at the gate axis
        const float x0=-36.4f, x1=-27.6f;              // north-south extent (8.8 m)
        const float z0=zfg-4.2f, z1=zfg+3.6f;          // campus / road eave lines
        const float zr=zfg-.30f;                       // ridge, parallel to the fence
        const float xr0=x0+1.35f, xr1=x1-1.35f;
        // posts (foot sampled on the terrace / outer apron)
        for(auto q:{vec2(-35.62f,z0+.55f),vec2(-28.38f,z0+.55f),
                    vec2(-35.62f,z1-.55f),vec2(-28.38f,z1-.55f)}){
            vec3 foot=xyz(egW(q),egH(q));
            tube(foot,foot+vec3(0,eave-egH(q),0),.065f,egDark);
            float sx=q.x<-32.f?-.5f:.5f;
            tube(foot+vec3(0,eave-egH(q)-.7f,0),xyz(egW(q.x+sx,q.y),eave-.05f),.03f,egDark);
        }
        // hipped roof: eave rectangle x0..x1, z0..z1; ridge parallel to the fence
        egUpQuad(V(x0,z0,eave),V(x1,z0,eave),V(xr1,zr,ridge),V(xr0,zr,ridge),egCanopy,Plain);
        egUpQuad(V(x1,z1,eave),V(x0,z1,eave),V(xr0,zr,ridge),V(xr1,zr,ridge),egCanopy,Plain);
        egUpTri(V(x0,z1,eave),V(x0,z0,eave),V(xr0,zr,ridge),egCanopy,Plain);
        egUpTri(V(x1,z0,eave),V(x1,z1,eave),V(xr1,zr,ridge),egCanopy,Plain);
        // eave fascia bands
        const float xm=(x0+x1)*.5f, zm=(z0+z1)*.5f;
        box(egW(xm,z0),egDir({1,0}),x1-x0+.2f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(xm,z1),egDir({1,0}),x1-x0+.2f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(x0,zm),egDir({0,1}),z1-z0+.1f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(x1,zm),egDir({0,1}),z1-z0+.1f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        // white circular emblem on the east (+z, outward) eave
        vec3 emblem=xyz(egW(xm,z1-.03f),4.34f);
        vec2 fE=egDir({0,1});
        vec3 emShift=vec3(fE.x,0.f,fE.y);
        egDisc(emblem,fE,.42f,egWhite,Plain,26);
        egDisc(emblem+emShift*.012f,fE,.32f,egCanopy,Plain,26);
        egDisc(emblem+emShift*.024f,fE,.19f,egWhite,Plain,26);
    }
    // red-brick flat-roofed gatehouse on the terrace, hugging the south pillar
    {
        vec2 c{-38.45f,-21.9f};
        float g=egH(c);
        egBoxL(c,{1,0},4.1f,4.6f,0.f,3.15f,egBrick,StripTile);
        egBoxL(c,{1,0},4.4f,4.9f,3.15f,3.34f,{.70f,.69f,.65f},Plaster);
        // roof railing on the gate side (+x face)
        for(int i=0;i<=7;++i){
            float z=c.y-2.1f+i*4.2f/7.f;
            tube(xyz(egW(c.x+2.07f,z),g+3.34f),xyz(egW(c.x+2.07f,z),g+3.82f),.024f,egDark);
        }
        tube(xyz(egW(c.x+2.07f,c.y-2.15f),g+3.80f),xyz(egW(c.x+2.07f,c.y+2.15f),g+3.80f),.032f,egDark);
        // door on the +z (ramp-facing) wall, window on the +x (gate-facing) wall
        egBoxL({c.x-.4f,c.y+2.32f},{1,0},1.15f,.08f,.05f,2.12f,{.20f,.30f,.27f},Plain);
        egBoxL({c.x+2.07f,c.y},{0,1},1.50f,.08f,1.10f,2.22f,{.17f,.31f,.33f},Windows);
        egBoxL({c.x+2.09f,c.y},{0,1},1.62f,.05f,1.05f,1.12f,{.78f,.79f,.76f},Plaster);
        egBoxL({c.x+2.09f,c.y},{0,1},1.62f,.05f,2.20f,2.27f,{.78f,.78f,.76f},Plaster);
        egBoxL({c.x-.4f,c.y+2.34f},{1,0},.46f,.035f,1.48f,1.78f,egWhite,Plain);
        egBoxL({c.x-.4f,c.y+2.36f},{1,0},.32f,.03f,1.58f,1.68f,{.38f,.39f,.37f},Plain);
    }

    // --- 9. red "中山大学" hoarding along the Mingde carriageway edge -----------
    {
        auto zEdge=[&](float x){return zf(x)+3.66f;};
        vec2 a{-20.f,zEdge(-20.f)}, b{42.f,zEdge(42.f)};
        vec2 mid=(a+b)*.5f; float len=glm::distance(a,b);
        vec2 d=glm::normalize(b-a);
        box(egW(mid),egDir(d),len,.12f,.03f,2.42f,egRedBoard,Steel);
        box(egW(mid),egDir(d),len+.15f,.16f,2.42f,2.55f,egWhite,Steel);
        box(egW(mid),egDir(d),len+.15f,.18f,.03f,.18f,{.50f,.20f,.14f},Steel);
        vec2 su=egDir({1,0});
        sign(egW(mid.x-14.f,zEdge(mid.x-14.f)+.10f),su,.80f,"中山大学",.66f,egRedBoard,egWhite);
        sign(egW(mid.x+14.f,zEdge(mid.x+14.f)+.10f),su,.80f,"中山大学",.66f,egRedBoard,egWhite);
    }

    // --- 10. blue road name sign on the Zhishan north pavement -------------------
    {
        vec2 p=gp(2.9f,36.f);
        vec3 foot=xyz(egW(p),0.f);
        tube(foot,foot+vec3(0,3.55f,0),.075f,{.42f,.44f,.45f});
        vec2 u=-eastgate::n; // faces north, readable from the carriageway
        sign(egW(p),u,2.98f,"广外西路 Guangwai Rd. W",.22f,egBlue,egWhite);
        sign(egW(p),u,2.42f,"中大东二路 Zhongdaer Rd. E.",.22f,egBlue,egWhite);
    }

    // --- 11. GOGO block with a surface car park in front -------------------------
    {
        // Round 4 (2027-01-02): the 4-storey block and the KTV/hotel wing step
        // back 13 m. The strip between the far pavement and the facade holds a
        // 5.8 m drive aisle, a 5.3 m row of perpendicular bays and a 1.9 m
        // shopfront pavement, matching the surface car park at GOGO Phase 1.
        const float front=31.6f;    // facade distance from the north fence (was 18.6)
        const float g0=7.f, g1=108.f, gc=(g0+g1)*.5f, gl=g1-g0;
        const float aisleIn=18.6f;  // drive aisle starts where the far pavement ends
        const float aisleOut=24.4f; // 5.8 m wide drive aisle
        const float bayBack=29.7f;  // rear line of the 5.3 m perpendicular bays
        const float walkBack=31.6f; // 1.9 m shopfront pavement
        const float crossA=gc-7.f, crossB=gc+7.f;   // 50.5..64.5 pedestrian crossing
        const float entryA=72.f, entryB=78.f;       // one-in/one-out driveway from the road

        // surface car park ground: drive aisle, bay row and shopfront pavement
        egFlatPoly({gp(aisleIn,g0),gp(aisleOut,g0),gp(aisleOut,g1),gp(aisleIn,g1)},.050f,egRoad,Asphalt);
        egFlatPoly({gp(aisleOut,g0),gp(bayBack,g0),gp(bayBack,g1),gp(aisleOut,g1)},.052f,{.333f,.342f,.351f},Asphalt);
        egFlatPoly({gp(bayBack,g0),gp(walkBack,g0),gp(walkBack,g1),gp(bayBack,g1)},.125f,egWalk,Paving);
        // the same bands continue in front of the KTV/hotel wing
        egFlatPoly({gp(aisleIn,g1),gp(aisleOut,g1),gp(aisleOut,166.f),gp(aisleIn,166.f)},.050f,egRoad,Asphalt);
        egFlatPoly({gp(aisleOut,g1),gp(bayBack,g1),gp(bayBack,166.f),gp(aisleOut,166.f)},.052f,{.333f,.342f,.351f},Asphalt);
        egFlatPoly({gp(bayBack,g1),gp(walkBack,g1),gp(walkBack,166.f),gp(bayBack,166.f)},.125f,egWalk,Paving);

        // kerb between the far pavement and the car park, broken at the driveway
        box(egW(gp(18.68f,(g0+entryA-.1f)*.5f)),egDir(AX),entryA-.1f-g0,.22f,0.f,.135f,{.58f,.57f,.54f},Plaster);
        box(egW(gp(18.68f,(entryB+.1f+g1)*.5f)),egDir(AX),g1-entryB-.1f,.22f,0.f,.135f,{.58f,.57f,.54f},Plaster);
        // kerb along the back of the bays, below the shopfront pavement
        box(egW(gp(29.78f,gc)),egDir(AX),gl,.18f,0.f,.16f,{.58f,.57f,.54f},Plaster);

        // driveway: asphalt ramp across the far pavement, bollards on both sides
        egFlatPoly({gp(15.80f,entryA),gp(18.60f,entryA),gp(18.60f,entryB),gp(15.80f,entryB)},.051f,egRoad,Asphalt);
        for(float z:{entryA-.55f,entryB+.55f})
            box(egW(gp(15.95f,z)),egDir(AX),.22f,.22f,0.f,.95f,{.86f,.74f,.20f},Steel);

        // perpendicular bays: 16 west of the crossing (z 10..50) and 16 east (64..104)
        auto bayLine=[&](float z){
            egFlatPoly({gp(aisleOut+.05f,z-.06f),gp(bayBack-.05f,z-.06f),
                        gp(bayBack-.05f,z+.06f),gp(aisleOut+.05f,z+.06f)},.058f,egWhite,Paving);
        };
        for(int i=0;i<=16;++i) bayLine(10.f+2.5f*i);
        for(int i=0;i<=16;++i) bayLine(64.f+2.5f*i);
        // zebra crossing linking the crossing to the main entrance
        for(int i=0;i<10;++i){
            float z0=crossA+.15f+i*1.4f;
            egFlatPoly({gp(aisleIn+.15f,z0),gp(bayBack-.15f,z0),
                        gp(bayBack-.15f,z0+.5f),gp(aisleIn+.15f,z0+.5f)},.056f,egWhite,Paving);
        }

        // barrier gate: one-in / one-out booms just inside the driveway
        {
            for(float z:{entryA+.25f,75.f,entryB-.25f})
                box(egW(gp(19.6f,z)),egDir(AX),.30f,.30f,0.f,1.18f,{.86f,.74f,.20f},Steel);
            auto boom=[&](float a,float b){
                int n=4; float seg=(b-a)/n;
                for(int i=0;i<n;++i)
                    box(egW(gp(19.6f,a+seg*(i+.5f))),egDir(AX),seg-.02f,.09f,.96f,1.06f,
                        i%2?egWhite:egRedBoard,Steel);
            };
            boom(entryA+.45f,74.85f);
            boom(75.15f,entryB-.45f);
        }

        // blue parking sign beside the driveway: P / car entrance / accessible bay
        {
            vec2 p=gp(16.55f,79.65f);
            vec3 foot=xyz(egW(p),0.f);
            tube(foot,foot+vec3(0,3.60f,0),.07f,{.42f,.44f,.45f});
            vec2 sp=egDir(AX);
            sign(egW(p),sp,2.62f,"P",.76f,egBlue,egWhite);
            sign(egW(p),sp,2.02f,"汽车出入口",.26f,egBlue,egWhite);
            sign(egW(p),sp,1.62f,"无障碍停车位",.19f,egBlue,egWhite);
        }

        // six parked cars (paint along +d, parked nose-in toward the block)
        {
            const vec2 carAx{.99026f,-.13918f};
            auto car=[&](float zc,vec3 paint){
                egBoxL(gp(27.0f,zc),carAx,4.5f,1.8f,.28f,.92f,paint,Plain);
                egBoxL(gp(26.9f,zc),carAx,2.7f,1.62f,.92f,1.46f,{.17f,.20f,.24f},Plain);
                egBoxL(gp(26.9f,zc),carAx,2.4f,1.52f,1.46f,1.52f,paint,Plain);
                for(float dd:{25.5f,28.4f}) for(float s:{-.88f,.88f}){
                    vec3 c=xyz(egW(gp(dd,zc+s)),.33f);
                    egDisc(c,egDir(AX),.33f,{.10f,.10f,.10f},Plain,12);
                    egDisc(c,egDir(AX)*-1.f,.33f,{.10f,.10f,.10f},Plain,12);
                }
            };
            car(11.25f,{.72f,.74f,.76f});
            car(13.75f,{.16f,.20f,.34f});
            car(18.75f,{.80f,.81f,.80f});
            car(21.25f,{.86f,.87f,.86f});
            car(26.25f,{.14f,.15f,.16f});
            car(31.25f,{.13f,.14f,.15f});
            car(36.25f,{.63f,.65f,.67f});
            car(43.75f,{.44f,.46f,.48f});
            car(46.25f,{.56f,.14f,.13f});
            car(48.75f,{.64f,.66f,.68f});
            car(65.25f,{.84f,.85f,.84f});
            car(70.25f,{.15f,.23f,.43f});
            car(75.25f,{.52f,.12f,.11f});
            car(87.75f,{.71f,.67f,.58f});
            car(92.75f,{.22f,.23f,.25f});
            car(102.75f,{.74f,.70f,.60f});
        }

        // ---- GOGO 新天地: facade rebuilt from the 2027-01-01 survey (170009 / 170131 /
        // 171501); online material only fills the unseen east end. Order west -> east,
        // as read from the East Gate:
        //   z   7.0-30.5  new-wing hotel tower (YBOX KTV / BANANA FUN HOTEL), fluted beige
        //   z  30.5-52.0  two-storey green glass podium under the cartoon roof billboard
        //   z  52.0-91.0  deep canopy bay: terracotta wall + M box | pink cartoon entrance
        //                 with LED screen and gold porch | plaque bay | terracotta wall;
        //                 light fascia carries coloured GOGO letters + vertical blue 新天地
        //   z  91.0-108.0 two blue tumbler billboards over the shopfronts
        //   z 108.0-166.0 phase 2 wing (cinema / J-hotel), simplified beige-grey block
        const float zG=30.5f, zC=52.0f, zM=60.5f, zP=84.0f, zQ=86.5f, zE=91.0f;
        const float tH=20.6f, pH=9.4f, cD=front-6.3f, fH=15.8f;
        const vec3 gogBeige{.80f,.74f,.60f}, gogFin{.87f,.81f,.68f}, gogTrim{.82f,.81f,.77f},
            gogTerra{.66f,.36f,.235f}, gogPink{.80f,.55f,.71f}, gogLilac{.56f,.38f,.60f},
            gogGreen{.18f,.42f,.35f}, gogFascia{.80f,.80f,.77f}, gogSoffit{.235f,.24f,.25f},
            gogBoard{.63f,.66f,.66f}, gogAdBlue{.105f,.395f,.62f}, gogAdRed{.69f,.16f,.185f},
            gogAdGreen{.22f,.44f,.33f}, gogGold{.91f,.70f,.30f}, gogLed{.045f,.046f,.055f},
            gogPlaque{.72f,.57f,.33f}, gogCream{.95f,.90f,.82f}, gogPinkSheep{.80f,.42f,.62f};
        const char* gogL[4]={"G","O","G","O"};
        const vec3 gogInk[4]={{.93f,.64f,.22f},{.95f,.74f,.30f},{.88f,.47f,.63f},{.85f,.52f,.69f}};
        vec2 su=egDir(AX);
        auto gq=[&](float d,float z0,float z1,float y0,float y1,vec3 col,Material mat,vec2 uv){
            panel(gpW(d,z0),gpW(d,z1),y0,y1,col,mat,uv);
        };
        auto gwq=[&](float z,float d0,float d1,float y0,float y1,vec3 col,Material mat,vec2 uv){
            panel(gpW(d1,z),gpW(d0,z),y0,y1,col,mat,uv);
        };
        auto gsDown=[&](float d0,float d1,float z0,float z1,float y,vec3 col,Material mat){
            quad(xyz(gpW(d0,z0),y),xyz(gpW(d1,z0),y),xyz(gpW(d1,z1),y),xyz(gpW(d0,z1),y),col,mat);
        };
        // glyph run (same code path as sign(), without a backing board box)
        auto gte=[&](vec2 center,vec2 u,float y,const char* text,float h,vec3 ink){
            auto* font=ImGui::GetIO().Fonts->Fonts.back();
            float width=font->CalcTextSizeA(h,1000,0,text).x;
            vec2 origin=center+side(u)*.106f-u*(width*.5f);
            const char* ptr=text;
            while(*ptr){
                unsigned code;
                ptr+=ImTextCharFromUtf8(&code,ptr,nullptr);
                auto glyph=font->FindGlyph(ImWchar(code));
                float s=h/font->FontSize;
                vec2 a=origin+u*(s*glyph->X0),b=origin+u*(s*glyph->X1);
                float top=y+h-glyph->Y0*s,bottom=y+h-glyph->Y1*s;
                vec3 n=xyz(side(u),0);
                Vertex tl{xyz(a,top),n,ink,{glyph->U0,glyph->V0},Letter};
                Vertex tr{xyz(b,top),n,ink,{glyph->U1,glyph->V0},Letter};
                Vertex bl{xyz(a,bottom),n,ink,{glyph->U0,glyph->V1},Letter};
                Vertex br{xyz(b,bottom),n,ink,{glyph->U1,glyph->V1},Letter};
                data.insert(data.end(),{bl,br,tr,bl,tr,tl});
                origin+=u*(glyph->AdvanceX*s);
            }
        };
        // south-facing text whose glyph plane sits at local distance dp
        auto gt=[&](float dp,float z,float y,const char* text,float h,vec3 ink){
            gte(gpW(dp+.106f,z),su,y,text,h,ink);
        };
        auto fpt=[&](float d,float z,float y){return xyz(gpW(d,z),y);};
        auto fquad=[&](float d,float z0,float y0,float z1,float y1,vec3 col,Material mat){
            quad(fpt(d,z0,y0),fpt(d,z1,y0),fpt(d,z1,y1),fpt(d,z0,y1),col,mat);
        };
        auto fpoly=[&](float d,std::initializer_list<vec2> pts,vec3 col,Material mat){
            std::vector<vec2> p(pts);
            for(size_t i=1;i+1<p.size();++i)
                tri(fpt(d,p[0].x,p[0].y),fpt(d,p[i].x,p[i].y),fpt(d,p[i+1].x,p[i+1].y),col,mat);
        };
        auto fdisc=[&](float d,float z,float y,float r,vec3 col,Material mat,int seg){
            vec3 c=fpt(d,z,y), R=glm::normalize(vec3(su.x,0.f,su.y));
            for(int i=0;i<seg;++i){
                float a0=2*pi*i/seg,a1=2*pi*(i+1)/seg;
                tri(c,c+R*(r*cosf(a0))+vec3(0,r*sinf(a0),0),
                      c+R*(r*cosf(a1))+vec3(0,r*sinf(a1),0),col,mat);
            }
        };
        // simplified painted firework on the glass (petal fan + core)
        auto fburst=[&](float d,float z,float y,float R,vec3 colA,vec3 colB){
            for(int i=0;i<8;++i){
                float th=i*2*pi/8+.32f;
                float dz=sinf(th),dy=cosf(th),pz=cosf(th),py=-sinf(th);
                float r0=R*.16f,r1=R,w0=R*.055f,w1=R*.14f;
                fpoly(d,{{z+dz*r0+pz*w0,y+dy*r0+py*w0},{z+dz*r1+pz*w1,y+dy*r1+py*w1},
                         {z+dz*r1-pz*w1,y+dy*r1-py*w1},{z+dz*r0-pz*w0,y+dy*r0-py*w0}},i%2?colA:colB,Plain);
            }
            fdisc(d,z,y,R*.17f,colB,Plain,10);
        };
        // downlight on the canopy soffit (faces down)
        auto ddisc=[&](float d,float z,float y,float r,vec3 col){
            vec3 c=xyz(gpW(d,z),y), R=glm::normalize(vec3(su.x,0.f,su.y));
            vec3 S=glm::normalize(glm::cross(R,vec3(0,1,0)));
            for(int i=0;i<10;++i){
                float a0=2*pi*i/10,a1=2*pi*(i+1)/10;
                tri(c,c+R*(r*cosf(a0))+S*(r*sinf(a0)),c+R*(r*cosf(a1))+S*(r*sinf(a1)),col,Plain);
            }
        };
        // simplified pink cartoon sheep: body blob, face, ears, eyes, optional crown
        auto sheep=[&](float d,float z,float y,float r,bool crown){
            fdisc(d,z,y,r,gogPinkSheep,Plain,18);
            fdisc(d-.004f,z+r*.18f,y+r*.10f,r*.52f,gogCream,Plain,16);
            fdisc(d-.005f,z-r*.02f,y+r*.55f,r*.20f,gogCream,Plain,10);
            fdisc(d-.005f,z+r*.42f,y+r*.55f,r*.20f,gogCream,Plain,10);
            fdisc(d-.006f,z+r*.06f,y+r*.10f,r*.07f,{.25f,.18f,.18f},Plain,8);
            fdisc(d-.006f,z+r*.30f,y+r*.10f,r*.07f,{.25f,.18f,.18f},Plain,8);
            if(crown)
                fpoly(d-.006f,{{z-r*.30f,y+r*.80f},{z+r*.30f,y+r*.80f},{z,y+r*1.28f}},gogGold,Plain);
        };

        // -------- 1. new-wing hotel tower (z 7.0-30.5), fluted beige -----------
        {
            const float tc=(g0+zG)*.5f;
            egBoxL(gp(front+16.f,tc),AX,zG-g0,32.f,-.05f,tH,gogBeige,Plaster);
            egBoxL(gp(front+16.f,tc),AX,zG-g0+.4f,32.4f,tH,tH+.55f,gogTrim,Plain);
            for(float z=g0+.62f;z<zG-.4f;z+=.62f)
                egBoxL(gp(front-.16f,z),AX,.17f,.32f,5.15f,tH-.15f,gogFin,Plain);
            gq(front-.04f,g0+.2f,zG-.2f,.15f,4.30f,{.16f,.28f,.28f},Curtain,{6,1});
            egBoxL(gp(front-.24f,tc),AX,zG-g0-1.0f,.30f,4.36f,5.14f,{.20f,.17f,.13f},Plain);
            gt(front-.42f,tc,4.48f,"BANANA FUN HOTEL",.58f,gogGold);
            gt(front-.06f,tc+7.4f,3.42f,"蕉FUN酒店",.36f,gogGold);
            // multicolour GOGO + vertical blue 新天地 near the parapet (in front of the fins)
            for(int i=0;i<4;++i) gt(front-.36f,12.9f+i*1.52f,17.15f,gogL[i],1.60f,gogInk[i]);
            egBoxL(gp(front-.38f,19.35f),AX,.95f,.18f,16.95f,19.55f,{.10f,.30f,.60f},Plain);
            gt(front-.50f,19.35f,18.78f,"新",.56f,egWhite);
            gt(front-.50f,19.35f,18.08f,"天",.56f,egWhite);
            gt(front-.50f,19.35f,17.38f,"地",.56f,egWhite);
            // red 红花猫 KTV poster with a cream cat-face blob, on top of the fins
            egBoxL(gp(front-.375f,26.4f),AX,5.8f,.09f,8.0f,18.6f,gogAdRed,Plain);
            fdisc(front-.435f,26.4f,16.0f,1.45f,gogCream,Plain,18);
            fdisc(front-.44f,25.05f,16.85f,.52f,gogCream,Plain,12);
            fdisc(front-.44f,27.75f,16.85f,.52f,gogCream,Plain,12);
            fdisc(front-.445f,25.75f,16.1f,.17f,{.25f,.16f,.16f},Plain,8);
            fdisc(front-.445f,27.05f,16.1f,.17f,{.25f,.16f,.16f},Plain,8);
            fdisc(front-.445f,26.4f,15.5f,.22f,{.85f,.45f,.55f},Plain,10);
            gt(front-.44f,26.4f,13.0f,"本栋4楼",.46f,gogGold);
            gt(front-.44f,26.4f,11.9f,"红花猫KTV",.86f,egWhite);
            gt(front-.44f,26.4f,10.65f,"广东新晋人气KTV品牌",.40f,egWhite);
            gt(front-.44f,26.4f,9.45f,"美团·抖音 热门KTV",.40f,egWhite);
            // two tall food banners at the east corner of the tower front, in front of the poster
            egBoxL(gp(front-.44f,28.45f),AX,1.25f,.10f,4.5f,14.6f,{.92f,.90f,.86f},Plain);
            gt(front-.51f,28.45f,8.1f,"79元",.60f,{.80f,.45f,.20f});
            gt(front-.51f,28.45f,6.9f,"自助餐",.34f,{.80f,.45f,.20f});
            egBoxL(gp(front-.44f,29.8f),AX,1.15f,.10f,4.5f,14.6f,gogAdGreen,Plain);
            gt(front-.51f,29.8f,12.4f,"江南小炒",.28f,egWhite);
            gt(front-.51f,29.8f,8.4f,"一期三楼",.28f,egWhite);
            // west end wall facing Mingde Road: YBOX lettering and LED strip
            vec2 suW=egDir({-.99026f,.13918f});
            const vec3 gogInkGold{.74f,.57f,.30f};
            gwq(g0-.04f,33.0f,62.4f,.15f,4.3f,{.16f,.28f,.28f},Curtain,{8,1});
            gwq(g0-.04f,34.0f,61.4f,5.5f,7.1f,{.14f,.22f,.24f},Frost,{6,1});
            egBoxL(gp(47.6f,g0-.10f),{1,0},24.f,.16f,7.35f,7.85f,{.12f,.12f,.13f},Plain);
            gte(gpW(47.6f,g0-.12f),suW,7.45f,"YBOX KTV · 量贩商务酒店 · 欢迎光临",.34f,{.95f,.33f,.20f});
            gte(gpW(47.6f,g0-.06f),suW,15.4f,"YBOX KTV",1.95f,gogInkGold);
            gte(gpW(47.6f,g0-.06f),suW,12.7f,"量贩商务酒店",1.75f,gogInkGold);
            gte(gpW(47.6f,g0-.06f),suW,11.05f,"18813758222",.66f,gogInkGold);
            gte(gpW(47.6f,g0-.06f),suW,10.25f,"18913758288",.66f,gogInkGold);
        }

        // -------- 2. green glass podium + cartoon roof billboard (z 30.5-52.0) --
        {
            const float pc=(zG+zC)*.5f, pl=zC-zG;
            egBoxL(gp(front+16.f,pc),AX,pl,32.f,-.05f,pH,{.72f,.71f,.67f},Plain);
            egBoxL(gp(front+16.f,pc),AX,pl+.4f,32.4f,pH,pH+.35f,gogTrim,Plain);
            // ground shopfront under the dark fascia, green curtain wall above
            gq(front-.05f,zG+.25f,zC-.25f,.15f,3.15f,{.16f,.28f,.28f},Curtain,{8,1});
            egBoxL(gp(front-.10f,pc),AX,pl-.6f,.26f,3.12f,4.32f,{.125f,.12f,.12f},Plain);
            gq(front-.05f,zG+.3f,zC-.3f,4.32f,9.05f,gogGreen,GreenPane,{10,2});
            // tenant signs on the dark fascia
            egBoxL(gp(front-.27f,38.8f),AX,5.6f,.28f,3.42f,4.42f,{.075f,.27f,.58f},Plain);
            gt(front-.43f,38.8f,3.72f,"manfen 满纷面包",.50f,egWhite);
            egBoxL(gp(front-.27f,42.6f),AX,1.75f,.28f,3.42f,4.10f,{.68f,.16f,.14f},Plain);
            gt(front-.43f,42.6f,3.58f,"蛋糕 面包",.27f,egWhite);
            gt(front-.16f,47.8f,3.55f,"McDonald's",.56f,{.97f,.87f,.39f});
            // painted firework decals on the upper glass
            fburst(front-.11f,35.0f,6.25f,1.75f,{.95f,.94f,.88f},{.86f,.62f,.72f});
            fburst(front-.11f,41.3f,6.25f,1.75f,{.95f,.94f,.88f},{.55f,.78f,.76f});
            fburst(front-.11f,47.7f,6.25f,1.75f,{.95f,.94f,.88f},{.86f,.62f,.72f});
            // cartoon roof billboard, 21 m wide and 7.4 m deep, wrapping the west corner
            egBoxL(gp(front+3.25f,pc),AX,pl-.5f,7.4f,9.45f,15.6f,gogBoard,Plain);
            {
                const float bd=front-.465f;
                gt(bd,44.6f,12.9f,"2027",1.05f,{.97f,.97f,.95f});
                gt(bd,44.4f,10.8f,"咩都OK",1.45f,{.97f,.97f,.95f});
                gt(bd,44.6f,9.85f,"GOGO",.38f,{.88f,.42f,.58f});
                sheep(bd,37.2f,11.4f,1.75f,true);
                sheep(bd,42.1f,14.3f,1.05f,false);
                sheep(bd,49.6f,11.6f,1.20f,false);
                fdisc(bd,41.0f,12.5f,.20f,{.94f,.75f,.30f},Plain,10);
                fdisc(bd,47.0f,13.4f,.20f,{.94f,.75f,.30f},Plain,10);
                // west face of the billboard (read from the gate corner)
                vec2 suW2=egDir({-.99026f,.13918f});
                auto gtW=[&](float d,float y,const char* text,float h,vec3 ink){
                    gte(gpW(d,zG+.25f+.125f),suW2,y,text,h,ink);
                };
                gtW(front+2.2f,13.55f,"M",.95f,{.98f,.73f,.15f});
                for(int i=0;i<4;++i) gtW(front+4.5f-i*1.15f,12.0f,gogL[i],1.15f,gogInk[i]);
                gtW(front+2.9f,10.55f,"咩都OK",.82f,{.97f,.97f,.95f});
                // simplified sheep on the west face (seen from the gate corner)
                auto wdisc=[&](float d,float y,float r,vec3 col){
                    vec3 c=xyz(gpW(d,zG+.23f),y), R=glm::normalize(vec3(suW2.x,0.f,suW2.y));
                    for(int i=0;i<14;++i){
                        float a0=2*pi*i/14,a1=2*pi*(i+1)/14;
                        tri(c,c+R*(r*cosf(a0))+vec3(0,r*sinf(a0),0),
                              c+R*(r*cosf(a1))+vec3(0,r*sinf(a1),0),col,Plain);
                    }
                };
                wdisc(front+5.2f,13.9f,1.05f,gogPinkSheep);
                wdisc(front+4.82f,14.06f,.56f,gogCream);
                wdisc(front+5.05f,14.5f,.22f,gogCream);
                wdisc(front+5.75f,14.42f,.22f,gogCream);
                wdisc(front+4.95f,14.1f,.075f,{.25f,.18f,.18f});
                wdisc(front+5.32f,14.1f,.075f,{.25f,.18f,.18f});
            }
        }

        // -------- 3. deep canopy bay: terracotta / pink entrance / plaque ------
        {
            const float cc=(zC+zE)*.5f, cl=zE-zC;
            egBoxL(gp(front+16.f,cc),AX,cl,32.f,-.05f,10.3f,{.70f,.70f,.68f},Plain);
            auto wall=[&](float z0,float z1,float y0,vec3 col,Material mat){
                egBoxL(gp(front-.08f,(z0+z1)*.5f),AX,z1-z0+.02f,.24f,y0,8.8f,col,mat);
            };
            wall(zC,zM,3.0f,gogTerra,StripTile);          // above the McDonald's shopfront
            wall(zM,zP,-.02f,gogPink,Plain);
            wall(zP,zQ,-.02f,{.74f,.72f,.67f},Plaster);
            wall(zQ,zE,-.02f,gogTerra,StripTile);
            // McDonald's ground floor glazing, name and M light box
            gq(front-.215f,zC+.2f,zM-.15f,.12f,3.02f,{.14f,.22f,.22f},Curtain,{4,1});
            gt(front-.24f,56.3f,3.35f,"McDonald's",.42f,{.97f,.87f,.39f});
            egBoxL(gp(front-.34f,56.3f),AX,1.75f,.18f,5.55f,7.30f,{.035f,.035f,.04f},Plain);
            gt(front-.45f,56.3f,5.86f,"M",1.12f,{.98f,.73f,.15f});
            // pink cartoon entrance wall: sheep, stars, clouds
            const float wd=front-.215f;
            sheep(wd,63.3f,1.9f,1.35f,false);
            sheep(wd,79.6f,2.35f,1.5f,true);
            sheep(wd,63.0f,6.55f,.80f,false);
            sheep(wd,81.2f,6.55f,.80f,false);
            fdisc(wd,61.5f,4.3f,.62f,gogLilac,Plain,14);
            fdisc(wd,66.0f,3.15f,.44f,gogLilac,Plain,12);
            fdisc(wd,78.2f,4.55f,.52f,gogLilac,Plain,12);
            fdisc(wd,65.0f,3.1f,.20f,{.94f,.75f,.30f},Plain,8);
            fdisc(wd,77.9f,5.3f,.20f,{.94f,.75f,.30f},Plain,8);
            fdisc(wd,66.4f,7.0f,.18f,{.94f,.75f,.30f},Plain,8);
            // gold-framed LED screen above the porch, cloud title painted on the pink wall
            egBoxL(gp(front-.22f,71.5f),AX,9.9f,.10f,4.15f,6.60f,{.62f,.50f,.30f},Plain);
            egBoxL(gp(front-.30f,71.5f),AX,9.4f,.08f,4.30f,6.45f,gogLed,Plain);
            fquad(front-.345f,67.6f,4.48f,75.4f,4.62f,{.12f,.20f,.30f},Plain);
            gt(front-.35f,71.5f,4.86f,"GOGO 星园",.62f,{.95f,.88f,.70f});
            gt(front-.35f,71.5f,5.62f,"第十三届星座系一咩",.34f,{.90f,.78f,.86f});
            gt(front-.25f,71.5f,7.02f,"GOGO 星园",.40f,{.10f,.30f,.33f});
            gt(front-.25f,71.5f,6.62f,"第十三届星座系一咩",.25f,{.10f,.30f,.33f});
            // gold porch and entrance doors under the screen
            gq(wd,68.4f,74.6f,.08f,2.70f,{.10f,.14f,.14f},Frost,{3,1});
            for(float zz:{69.2f,71.5f,73.8f}) egBoxL(gp(front-.25f,zz),AX,.14f,.14f,.08f,2.95f,{.76f,.62f,.36f},Plain);
            egBoxL(gp(front-.60f,71.5f),AX,7.0f,1.0f,2.95f,3.22f,{.76f,.62f,.36f},Plain);
            egBoxL(gp(front-.13f,71.5f),AX,4.8f,.18f,3.22f,4.05f,{.87f,.74f,.46f},Plain);
            gt(front-.24f,71.5f,3.40f,"GOGO",.54f,{.42f,.30f,.12f});
            // gold plaque on the grey bay
            egBoxL(gp(front-.255f,85.25f),AX,1.85f,.12f,5.35f,6.85f,gogPlaque,Plain);
            gt(front-.32f,85.25f,5.95f,"星园",.36f,{.30f,.22f,.10f});
            gt(front-.32f,85.25f,5.50f,"GOGO",.30f,{.30f,.22f,.10f});
            // deep canopy: slab, dark soffit with downlights, light fascia
            egBoxL(gp((cD+front)*.5f,cc),AX,cl,front-cD,7.80f,8.40f,gogFascia,Plain);
            gsDown(cD+.02f,front-.02f,zC+.05f,zE-.05f,7.795f,gogSoffit,Plain);
            for(float z=zC+3.2f;z<zE-1.0f;z+=4.4f)
                for(float d=cD+1.7f;d<front-1.2f;d+=3.7f)
                    ddisc(d,z,7.79f,.11f,{.99f,.95f,.82f});
            egBoxL(gp(cD+.16f,cc),AX,cl,.32f,8.40f,10.55f,gogFascia,Plain);
            // big beige square columns at the canopy edge (clear of the parked cars)
            for(float zc:{53.6f,85.6f})
                egBoxL(gp(front-5.7f,zc),AX,1.4f,1.4f,0.f,7.80f,{.82f,.76f,.63f},Plain);
            // multicolour GOGO letters + vertical blue 新天地 on the fascia
            for(int i=0;i<4;++i) gt(cD-.02f,68.2f+i*1.95f,8.95f,gogL[i],1.90f,gogInk[i]);
            egBoxL(gp(cD+.02f,75.6f),AX,.95f,.22f,8.75f,10.95f,{.10f,.30f,.60f},Plain);
            gt(cD-.10f,75.6f,10.48f,"新",.60f,egWhite);
            gt(cD-.10f,75.6f,9.82f,"天",.60f,egWhite);
            gt(cD-.10f,75.6f,9.15f,"地",.60f,egWhite);
        }

        // -------- 4. blue tumbler billboards over the shopfronts (z 91-108) -----
        {
            const float ec=(zE+g1)*.5f, el=g1-zE;
            egBoxL(gp(front+16.f,ec),AX,el,32.f,-.05f,fH,gogBeige,Plaster);
            egBoxL(gp(front+16.f,ec),AX,el+.4f,32.4f,fH,fH+1.05f,gogTrim,Plain);
            gq(front-.05f,zE+.2f,g1-.2f,.15f,4.25f,{.17f,.29f,.28f},Curtain,{7,1});
            egBoxL(gp(front-.26f,101.8f),AX,2.3f,.24f,3.10f,3.95f,{.10f,.42f,.36f},Plain);
            gt(front-.39f,101.8f,3.25f,"邻里",.55f,egWhite);
            const float bd=front-.40f;
            for(int k=0;k<2;++k){
                float z0=k? 99.5f: 91.5f, z1=k? 106.8f: 99.0f, zc=(z0+z1)*.5f;
                egBoxL(gp(front-.22f,zc),AX,z1-z0,.30f,4.85f,15.85f,gogAdBlue,Plain);
                fdisc(bd,zc-1.3f,6.7f,1.45f,{.92f,.93f,.90f},Plain,16);
                fquad(bd,zc+.1f,6.4f,zc+1.7f,12.0f,{.88f,.90f,.93f},Plain);
                fquad(bd,zc+.3f,11.45f,zc+1.5f,12.0f,{.17f,.31f,.55f},Plain);
                gt(bd,zc,13.65f,"哈尔斯",.95f,egWhite);
                gt(bd,zc,10.45f,"75折",1.30f,{.97f,.86f,.35f});
            }
        }

        // -------- 5. phase 2 wing: cinema / J-hotel, simplified (z 108-166) -----
        {
            const float wc=(g1+166.f)*.5f, wl=58.f;
            egBoxL(gp(front+19.f,wc),AX,wl,38.f,-.05f,18.6f,{.84f,.80f,.71f},Plaster);
            egBoxL(gp(front+19.f,wc),AX,wl+2.f,40.f,18.6f,19.55f,gogTrim,Plain);
            gq(front-.015f,g1+.5f,165.5f,.2f,4.25f,{.18f,.29f,.28f},Curtain,{12,1});
            for(int f=0;f<3;++f){
                float y0=5.7f+f*4.1f;
                gq(front-.015f,g1+1.2f,164.8f,y0,y0+2.0f,{.18f,.26f,.28f},Frost,{14,1});
            }
            egBoxL(gp(front-.15f,121.f),AX,7.6f,.24f,8.5f,9.95f,{.68f,.13f,.16f},Plain);
            gt(front-.28f,121.f,8.68f,"金逸影城",.72f,egWhite);
            egBoxL(gp(front-.15f,138.f),AX,5.0f,.24f,8.8f,9.95f,{.13f,.22f,.40f},Plain);
            gt(front-.28f,138.f,8.92f,"J-hotel",.64f,egWhite);
            // roof-top car-park railing along the parapet
            for(float z=g1+2.4f;z<165.4f;z+=3.4f)
                egBoxL(gp(front+.5f,z),AX,.10f,.10f,19.55f,20.9f,{.55f,.55f,.52f},Steel);
            egBoxL(gp(front+.5f,wc),AX,wl-2.4f,.08f,20.75f,20.93f,{.55f,.55f,.52f},Steel);
        }
        // -------- 5b. full-depth GOGO massing (round 5) ---------------------------
        // OSM footprints: phase 1 is 73 m deep (d 31.6..104.6), phase 2 59 m deep
        // (d 31.6..90.6), joined by an 8 m glazed "West Street" hall at z 104..112.
        // The grass and scrub behind the former 32/38 m stubs is built over: two
        // glazed courtyard atria, an indoor street under a glass vault, rooftop
        // car parking with plant rooms and parapets, and continued beige-tile /
        // glass-shopfront elevations on every outer face.
        {
            const float dP1=front+73.f;   // 104.6 phase-1 rear wall
            const float dP2=front+59.f;   // 90.6  phase-2 rear wall
            const float h1=20.6f, h2=18.6f, r2=h2+.95f; // r2 = top of the phase-2 roof cap
            const vec3 roofCol{.315f,.325f,.335f}, deckCol{.23f,.24f,.25f},
                frameCol{.20f,.21f,.22f}, steelCol{.36f,.38f,.39f},
                glassCol{.58f,.73f,.77f}, shopCol{.16f,.25f,.26f};
            auto gb=[&](float d0,float d1,float z0,float z1,float y0,float y1,
                        vec3 col,Material mat=Plain){
                egBoxL(gp((d0+d1)*.5f,(z0+z1)*.5f),AX,z1-z0,d1-d0,y0,y1,col,mat);
            };
            // north-facing panel (constant d) facing +d
            auto gqN=[&](float d,float z0,float z1,float y0,float y1,vec3 col,
                         Material mat,vec2 uv){
                panel(gpW(d,z1),gpW(d,z0),y0,y1,col,mat,uv);
            };
            auto gzE=[&](float z,float d0,float d1,float y0,float y1,vec3 col,
                         Material mat,vec2 uv){
                panel(gpW(d0,z),gpW(d1,z),y0,y1,col,mat,uv);
            };
            auto gzW=[&](float z,float d0,float d1,float y0,float y1,vec3 col,
                         Material mat,vec2 uv){
                panel(gpW(d1,z),gpW(d0,z),y0,y1,col,mat,uv);
            };
            // continuing elevations: glass shopfront + 3 ribbon-window storeys
            auto wallZ=[&](float d,bool north,float z0,float z1){
                vec2 uvS={std::max(1.f,roundf((z1-z0)/3.2f)),1.f};
                vec2 uvW={std::max(1.f,roundf((z1-z0)/2.4f)),1.f};
                if(north) gqN(d,z0,z1,.25f,4.35f,shopCol,Curtain,uvS);
                else gq(d,z0,z1,.25f,4.35f,shopCol,Curtain,uvS);
                for(int fi=0;fi<3;++fi){
                    float y0=6.0f+fi*4.7f, yb=4.55f+fi*4.7f;
                    if(north) gqN(d,z0,z1,y0,y0+3.0f,{.17f,.26f,.27f},Frost,uvW);
                    else gq(d,z0,z1,y0,y0+3.0f,{.17f,.26f,.27f},Frost,uvW);
                    if(north) gqN(d,z0,z1,yb,yb+.36f,gogFin,Plain,{1,1});
                    else gq(d,z0,z1,yb,yb+.36f,gogFin,Plain,{1,1});
                }
            };
            auto wallX=[&](float z,bool east,float d0,float d1){
                vec2 uvS={std::max(1.f,roundf((d1-d0)/3.2f)),1.f};
                vec2 uvW={std::max(1.f,roundf((d1-d0)/2.4f)),1.f};
                if(east) gzE(z,d0,d1,.25f,4.35f,shopCol,Curtain,uvS);
                else gzW(z,d0,d1,.25f,4.35f,shopCol,Curtain,uvS);
                for(int fi=0;fi<3;++fi){
                    float y0=6.0f+fi*4.7f, yb=4.55f+fi*4.7f;
                    if(east) gzE(z,d0,d1,y0,y0+3.0f,{.17f,.26f,.27f},Frost,uvW);
                    else gzW(z,d0,d1,y0,y0+3.0f,{.17f,.26f,.27f},Frost,uvW);
                    if(east) gzE(z,d0,d1,yb,yb+.36f,gogFin,Plain,{1,1});
                    else gzW(z,d0,d1,yb,yb+.36f,gogFin,Plain,{1,1});
                }
            };
            // gabled glass skylight, ridge parallel to the fence (z axis)
            auto skylight=[&](float d0,float d1,float z0,float z1,float eave,float ridge){
                const float dm=(d0+d1)*.5f, zc=(z0+z1)*.5f;
                egUpQuad(xyz(gpW(d0,z0),eave),xyz(gpW(d0,z1),eave),
                         xyz(gpW(dm,z1),ridge),xyz(gpW(dm,z0),ridge),glassCol,Atrium);
                egUpQuad(xyz(gpW(d1,z1),eave),xyz(gpW(d1,z0),eave),
                         xyz(gpW(dm,z0),ridge),xyz(gpW(dm,z1),ridge),glassCol,Atrium);
                for(float z:{z0,z1})
                    tri(xyz(gpW(d0,z),eave),xyz(gpW(d1,z),eave),xyz(gpW(dm,z),ridge),glassCol,Atrium);
                for(float d:{d0,d1})
                    box(gpW(d,zc),egDir({0,1}),z1-z0,.14f,eave-.14f,eave+.04f,steelCol,Steel);
                box(gpW(dm,zc),egDir({0,1}),z1-z0,.18f,ridge-.16f,ridge+.04f,steelCol,Steel);
                int nr=std::max(2,int((z1-z0)/4.4f));
                for(int i=0;i<=nr;++i){
                    float z=glm::mix(z0,z1,float(i)/nr);
                    tube(xyz(gpW(d0,z),eave),xyz(gpW(dm,z),ridge),.055f,steelCol);
                    tube(xyz(gpW(d1,z),eave),xyz(gpW(dm,z),ridge),.055f,steelCol);
                }
            };
            auto carBox=[&](float d,float zc,float y,vec3 paint){
                vec2 q=gp(d,zc), ax=egDir({0.99026f,-0.13918f});
                egBoxL(q,ax,4.35f,1.78f,y,y+.58f,paint,Plain);
                egBoxL(q,ax,2.60f,1.60f,y+.58f,y+1.06f,{.16f,.18f,.21f},Plain);
                egBoxL(q,ax,2.30f,1.50f,y+1.06f,y+1.12f,paint,Plain);
            };

            // --- phase 1 rear body (z 7..108, d 63.6..104.6, 4 levels) ---
            // courtyard atria A (z 22..48) and B (z 66..90) at d 67..91;
            // indoor street z 12..100 at d 91..99 under a glass vault.
            const float cA0=22.f, cA1=48.f, cB0=66.f, cB1=90.f, cd0=67.f, cd1=91.f;
            const float sZ0=12.f, sZ1=100.f;
            const float solids1[7][4]={
                {63.6f,67.f,7.f,108.f},{cd0,cd1,7.f,cA0},{cd0,cd1,cA1,cB0},
                {cd0,cd1,cB1,108.f},{91.f,dP1,7.f,sZ0},{91.f,dP1,sZ1,108.f},
                {99.f,dP1,sZ0,sZ1}};
            for(const auto& r:solids1){
                gb(r[0],r[1],r[2],r[3],-.05f,h1,gogBeige,Plaster);
                gb(r[0],r[1],r[2],r[3],h1,h1+.22f,roofCol,Asphalt);
            }
            // roof parapets: outer perimeter plus the courtyard and street kerbs
            auto parapet=[&](float d0,float d1,float z0,float z1,float y0,float y1){
                gb(d0,d1,z0,z1,y0,y1,gogTrim,Plain);
            };
            parapet(dP1-.32f,dP1,7.f,108.f,h1+.22f,h1+1.15f);
            parapet(63.6f,dP1,7.f,7.32f,h1+.22f,h1+1.15f);
            parapet(63.6f,dP1,107.68f,108.f,h1+.22f,h1+1.15f);
            parapet(63.6f,63.92f,7.f,108.f,h1+.22f,h1+1.15f);
            parapet(cd0,cd0+.32f,cA0,cA1,h1+.22f,h1+1.0f);
            parapet(cd0,cd1,cA0,cA0+.32f,h1+.22f,h1+1.0f);
            parapet(cd0,cd1,cA1-.32f,cA1,h1+.22f,h1+1.0f);
            parapet(cd0,cd0+.32f,cB0,cB1,h1+.22f,h1+1.0f);
            parapet(cd0,cd1,cB0,cB0+.32f,h1+.22f,h1+1.0f);
            parapet(cd0,cd1,cB1-.32f,cB1,h1+.22f,h1+1.0f);
            parapet(90.68f,91.f,sZ0,sZ1,h1+.22f,h1+.78f);
            parapet(99.f,99.32f,sZ0,sZ1,h1+.22f,h1+.78f);
            // courtyard skylights and the long indoor-street glass vault
            skylight(cd0,cd1,cA0,cA1,h1+.98f,h1+2.65f);
            skylight(cd0,cd1,cB0,cB1,h1+.98f,h1+2.65f);
            skylight(91.f,99.f,sZ0,sZ1,h1+.78f,h1+2.55f);
            // courtyard / street-facing stacked shopfront elevations
            wallZ(cd0+.05f,true,cA0+.2f,cA1-.2f);
            wallX(cA0+.05f,true,cd0+.2f,cd1-.2f);
            wallX(cA1-.05f,false,cd0+.2f,cd1-.2f);
            wallZ(cd0+.05f,true,cB0+.2f,cB1-.2f);
            wallX(cB0+.05f,true,cd0+.2f,cd1-.2f);
            wallX(cB1-.05f,false,cd0+.2f,cd1-.2f);
            wallZ(99.f-.05f,false,sZ0+.2f,sZ1-.2f);
            wallX(sZ0+.05f,true,91.1f,98.9f);
            wallX(sZ1-.05f,false,91.1f,98.9f);
            wallZ(91.f+.05f,true,sZ0+.2f,cA0-.2f);
            wallZ(91.f+.05f,true,cA1+.2f,cB0-.2f);
            wallZ(91.f+.05f,true,cB1+.2f,sZ1-.2f);
            // outer elevations of phase 1 (north, west and the exposed east return)
            wallZ(dP1+.05f,true,7.2f,107.8f);
            wallX(7.f-.05f,false,63.8f,dP1-.2f);
            wallX(108.f+.05f,true,dP2+.1f,dP1-.2f);
            // phase-1 roof: a small parking row behind the atria, plus plant boxes
            {
                const float y=h1+.225f;
                for(int i=0;i<=6;++i){
                    float z=50.f+i*2.5f;
                    egFlatPoly({gp(68.5f,z-.06f),gp(73.5f,z-.06f),gp(73.5f,z+.06f),gp(68.5f,z+.06f)},
                               y,egWhite,Paving);
                }
                carBox(71.f,51.25f,y,{.70f,.72f,.74f});
                carBox(71.f,58.75f,y,{.17f,.21f,.34f});
                gb(78.f,86.f,50.f,56.f,h1+.22f,h1+2.5f,gogTrim,Plaster);
                gb(78.3f,85.7f,56.05f,56.3f,h1+.95f,h1+2.25f,frameCol,Steel);
                gb(70.f,78.f,93.f,99.f,h1+.22f,h1+2.7f,gogTrim,Plaster);
                gb(70.3f,77.7f,99.05f,99.3f,h1+1.0f,h1+2.4f,frameCol,Steel);
                gb(80.f,89.f,102.f,106.5f,h1+.22f,h1+2.1f,{.66f,.66f,.64f},Plaster);
            }
            // tower-roof plant boxes (visible above the hotel frontage)
            gb(40.f,46.f,10.f,17.f,21.15f,23.0f,{.70f,.69f,.65f},Plaster);
            gb(48.f,54.f,19.f,25.f,21.15f,22.4f,{.66f,.66f,.64f},Plaster);

            // --- phase 2 rear body (z 108..166, d 69.6..90.6) + roof car park ---
            gb(69.6f,dP2,108.f,166.f,-.05f,r2,gogBeige,Plaster);
            // asphalt roof deck across the whole phase-2 roof
            gb(33.2f,89.8f,109.4f,164.6f,r2,r2+.22f,deckCol,Asphalt);
            // perimeter parapet
            parapet(31.6f,31.94f,108.f,166.f,r2+.22f,r2+1.28f);
            parapet(90.26f,dP2,108.f,166.f,r2+.22f,r2+1.28f);
            parapet(31.6f,dP2,165.66f,166.f,r2+.22f,r2+1.28f);
            parapet(69.6f,dP2,108.f,108.34f,r2+.22f,r2+1.28f);
            // rooftop parking rows (perpendicular bays off a wide deck aisle)
            {
                const float y=r2+.24f;
                const float rows[5][2]={{37.f,42.f},{48.f,53.f},{59.f,64.f},{75.f,80.f},{84.f,89.f}};
                for(const auto& r:rows)
                    for(int i=0;i<=13;++i){
                        float z=112.4f+i*2.55f;
                        egFlatPoly({gp(r[0],z-.06f),gp(r[1],z-.06f),gp(r[1],z+.06f),gp(r[0],z+.06f)},
                                   y,egWhite,Paving);
                    }
                carBox(39.5f,114.95f,y,{.72f,.74f,.76f});
                carBox(39.5f,125.15f,y,{.17f,.20f,.33f});
                carBox(39.5f,135.35f,y,{.80f,.81f,.80f});
                carBox(50.5f,117.50f,y,{.15f,.15f,.16f});
                carBox(50.5f,132.80f,y,{.56f,.14f,.13f});
                carBox(61.5f,112.40f,y,{.63f,.65f,.67f});
                carBox(61.5f,127.70f,y,{.13f,.14f,.15f});
                carBox(61.5f,140.45f,y,{.74f,.70f,.60f});
                carBox(77.5f,120.05f,y,{.44f,.46f,.48f});
                carBox(77.5f,137.90f,y,{.84f,.85f,.84f});
                carBox(86.5f,122.60f,y,{.22f,.23f,.25f});
                carBox(86.5f,143.00f,y,{.52f,.12f,.11f});
            }
            // rooftop plant rooms on the north half of phase 2
            auto roofPlant=[&](float d0,float d1,float z0,float z1,float top){
                gb(d0,d1,z0,z1,r2+.2f,top,gogTrim,Plaster);
                gb(d0-.15f,d1+.15f,z0-.15f,z1+.15f,top,top+.28f,{.62f,.62f,.60f},Plain);
                for(int k=0;k<3;++k){
                    float y=top-2.7f+k*.62f;
                    gq(d0-.03f,z0+.3f,z1-.3f,y,y+.34f,frameCol,Steel,
                       {std::max(1.f,roundf((z1-z0)/1.6f)),1.f});
                }
            };
            roofPlant(40.f,50.f,149.f,161.f,r2+4.0f);
            roofPlant(70.f,86.f,149.f,161.f,r2+3.4f);
            // outer elevations of phase 2 (north and east)
            wallZ(dP2+.05f,true,108.2f,165.8f);
            wallX(166.f+.05f,true,31.8f,dP2-.2f);

            // --- 8 m glazed "West Street" hall linking the two phases (z 104..112) ---
            {
                const float cz0=104.f, cz1=112.f, cd=63.6f, cdn=dP1-.3f;
                const float eave=18.4f, ridge=22.2f, czm=(cz0+cz1)*.5f;
                // glazed north gable wall and the exposed east flank above phase 2
                gqN(cdn,cz0,cz1,0.f,eave,glassCol,Curtain,{4,6});
                gzE(cz1,90.6f,cdn,0.f,eave,glassCol,Curtain,{4,6});
                // two glass roof slopes rising to a ridge along d
                egUpQuad(xyz(gpW(cd,cz0),eave),xyz(gpW(cdn,cz0),eave),
                         xyz(gpW(cdn,czm),ridge),xyz(gpW(cd,czm),ridge),glassCol,Atrium);
                egUpQuad(xyz(gpW(cdn,cz1),eave),xyz(gpW(cd,cz1),eave),
                         xyz(gpW(cd,czm),ridge),xyz(gpW(cdn,czm),ridge),glassCol,Atrium);
                // glass gable triangles at south and north ends
                for(float d:{cd,cdn}){
                    tri(xyz(gpW(d,cz0),eave),xyz(gpW(d,cz1),eave),xyz(gpW(d,czm),ridge),glassCol,Atrium);
                }
                // steel portal ribs and purlins
                int nr=std::max(2,int((cdn-cd)/4.f));
                for(int i=0;i<=nr;++i){
                    float d=glm::mix(cd,cdn,float(i)/nr);
                    tube(xyz(gpW(d,cz0),eave),xyz(gpW(d,czm),ridge),.075f,steelCol);
                    tube(xyz(gpW(d,cz1),eave),xyz(gpW(d,czm),ridge),.075f,steelCol);
                    tube(xyz(gpW(d,cz0),0.f),xyz(gpW(d,cz0),eave),.075f,steelCol);
                }
                for(float t:{.34f,.68f}){
                    float dz0=glm::mix(cz0,czm,t), dz1=glm::mix(cz1,czm,t);
                    float y=glm::mix(eave,ridge,t);
                    tube(xyz(gpW(cd,dz0),y),xyz(gpW(cdn,dz0),y),.05f,steelCol);
                    tube(xyz(gpW(cd,dz1),y),xyz(gpW(cdn,dz1),y),.05f,steelCol);
                }
            }
        }

        // small red-orange kiosk beside the parking driveway, palms along the far pavement
        egBoxL(gp(16.95f,83.5f),AX,2.6f,1.9f,0.f,2.35f,{.72f,.30f,.18f},Plaster);
        egBoxL(gp(16.95f,83.5f),AX,2.9f,2.2f,2.35f,2.55f,{.86f,.84f,.78f},Plaster);
        for(int i=0;i<6;++i) palm(gpW(16.6f,12.f+i*27.f),17+i*5,true);
    }

    // --- 12. grass bank and woodland east of the east carriageway ---------------
    for(int i=0;i<26;++i){
        float x=2.f-i*12.6f;
        float z=ef(x)+24.f+22.f*(.5f+.5f*sinf(i*2.3f));
        vec2 p=egW(x,z);
        float h=9.5f+4.f*(.5f+.5f*sinf(i*1.7f));
        limb(xyz(p,-.08f),xyz(p+direction(i*1.1f)*.42f,h*.60f),.13f,.055f,5,Bark,{.39f,.32f,.26f});
        for(int j=0;j<4;++j){
            vec2 d=direction(i*1.3f+j*1.57f);
            branch(xyz(p,h*.52f),d,h*.55f,h*.62f,vec3(.20f,.45f,.22f)*(.82f+.18f*sinf(i+j*1.7f)),0.f);
        }
    }
    for(int i=0;i<18;++i){
        float x=-4.f-i*18.f;
        float z=ef(x)+20.f+4.f*(.5f+.5f*cosf(i*1.9f));
        vec2 p=egW(x,z);
        for(int k=0;k<3;++k)
            branch(xyz(p,.05f),direction(i+k*2.1f),1.6f,.75f,vec3(.35f,.52f,.27f),.15f);
    }
}
