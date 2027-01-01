// East gate district rebuilt from the 2027-01-01 survey (round 2).
// Fences hug the dorm walls; pavements and carriageways lie just outside the
// fences; the gate sits on the Mingde fence line between M11 and Z11, facing +z.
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
// Rebuilt east gate cluster, fences, boundary roads and GOGO block
// ---------------------------------------------------------------------------
void eastGate(){
    auto zf=[](float x){return eastgate::mingdeFenceZ(x);};   // Mingde east fence
    auto ef=[](float x){return eastgate::eastFenceZ(x);};     // Zhishan east fence
    const vec2 gS{eastgate::gateSX,eastgate::gateSZ}, gC{eastgate::gateCX,eastgate::gateCZ};
    const vec2 gMid=(gS+gC)*.5f;

    // --- 1. base earth of the whole rebuilt district ----------------------------
    egFlatPoly({{-102.f,zf(-102.f)-.4f},{352.f,zf(352.f)-.4f},{352.f,zf(352.f)+21.6f},{-102.f,zf(-102.f)+21.6f}},
               -.031f,egBase,Paving);
    egFlat(-66.f,34.f,-25.5f,172.5f,-.027f,egBase,Paving);
    egFlatPoly({{-335.f,ef(-335.f)-2.f},{-8.f,ef(-8.f)-2.f},{-8.f,ef(-8.f)+62.f},{-335.f,ef(-335.f)+62.f}},
               -.029f,egBase,Paving);

    // --- 2. gate platform, inner ramp and outer pavement ramp -------------------
    egPatch(-61.3f,-46.5f,-44.f,-15.2f,.03f,egPave,WalkBrick,1.1f,1.4f);
    egPatch(-61.3f,-46.5f,-15.2f,-12.f,.03f,egWalk,Paving,1.1f,1.0f);
    // dark stone inlay bands across the platform (from 121955)
    for(float x:{-58.6f,-56.4f})
        egPatch(x,x+1.15f,-21.5f,-15.8f,.036f,{.68f,.66f,.61f},Paving,1.f,1.2f);
    // manholes and pale slabs on the platform / forecourt
    for(auto q:{vec2(-56.2f,-19.4f),vec2(-51.3f,-19.9f),vec2(-54.6f,-10.9f),vec2(-56.8f,-13.6f)}){
        float y=egH(q)+.042f; vec2 p=egW(q);
        disc(p,.43f,y,{.23f,.235f,.225f},Steel,18);
        disc(p,.33f,y+.004f,{.31f,.31f,.295f},Steel,18);
        disc(p,.22f,y+.008f,{.24f,.245f,.235f},Steel,18);
    }
    for(auto q:{vec2(-57.6f,-18.2f),vec2(-50.2f,-17.5f),vec2(-55.2f,-13.4f)})
        egPatch(q.x-.95f,q.x+.95f,q.y-.62f,q.y+.62f,.045f,{.75f,.74f,.71f},Paving,1.8f,1.3f);

    // --- 3. Mingde east side: outer pavement, carriageway, far pavement --------
    egFlatPoly({{-102.f,zf(-102.f)+.35f},{-58.5f,zf(-58.5f)+.35f},{-58.5f,zf(-58.5f)+3.55f},{-102.f,zf(-102.f)+3.55f}},
               .052f,egWalk,Paving);
    egFlatPoly({{-49.27f,zf(-49.27f)+.35f},{352.f,zf(352.f)+.35f},{352.f,zf(352.f)+3.55f},{-49.27f,zf(-49.27f)+3.55f}},
               .052f,egWalk,Paving);
    // carriageway: south of Zhishan 2 and north of the gate corner C
    egFlatPoly({{-102.f,zf(-102.f)+3.55f},{-75.4f,zf(-75.4f)+3.55f},{-75.4f,zf(-75.4f)+15.55f},{-102.f,zf(-102.f)+15.55f}},
               .030f,egRoad,Asphalt);
    egFlatPoly({{-47.4f,zf(-47.4f)+3.55f},{352.f,zf(352.f)+3.55f},{352.f,zf(352.f)+15.55f},{-47.4f,zf(-47.4f)+15.55f}},
               .030f,egRoad,Asphalt);
    auto westFar=[&](float x0,float x1){
        egFlatPoly({{x0,zf(x0)+15.55f},{x1,zf(x1)+15.55f},{x1,zf(x1)+18.55f},{x0,zf(x0)+18.55f}},.054f,egWalk,Paving);
        egFlatPoly({{x0,zf(x0)+18.55f},{x1,zf(x1)+18.55f},{x1,zf(x1)+21.4f},{x0,zf(x0)+21.4f}},.048f,{.37f,.50f,.27f},Grass);
    };
    westFar(-102.f,-75.4f);
    westFar(-47.4f,352.f);
    // forecourt in front of Zhishan 2 (between the gate bay and the dorm wall)
    egFlatPoly({{-76.f,zf(-76.f)+3.55f},{-49.4f,zf(-49.4f)+3.55f},{-49.4f,-10.0f},{-76.f,-6.3f}},.02f,egPave,WalkBrick);
    // centre line dashes along the carriageway
    auto dashX=[&](float x,float len){
        egFlatPoly({{x,zf(x)+9.45f},{x+len,zf(x+len)+9.45f},{x+len,zf(x+len)+9.63f},{x,zf(x)+9.63f}},.061f,egWhite,Paving);
    };
    for(float x=-100.f;x<-79.f;x+=8.f) dashX(x,3.5f);
    for(float x=-42.f;x<348.f;x+=8.f) dashX(x,3.5f);

    // --- 4. Zhishan north side: forecourt, pavement, carriageway, far pavement --
    auto fore=[&](vec2 a,vec2 b){
        egFlatPoly({a,b,vec2(-26.7f,b.y),vec2(-26.7f,a.y)},.018f,egPave,WalkBrick);
    };
    fore(gC,vec2(-38.24f,62.f));
    fore(vec2(-38.24f,62.f),vec2(-35.55f,74.08f));
    fore(vec2(-35.55f,74.08f),vec2(-29.18f,146.85f));
    egFlat(-29.2f,-26.7f,146.85f,168.f,.02f,egWalk,Paving);
    egFlat(-62.f,-26.7f,-24.f,-16.48f,.016f,egPave,WalkBrick);
    egFlat(-26.7f,-24.7f,-24.f,170.f,.052f,egWalk,Paving);
    egFlat(-24.7f,-12.7f,-24.f,170.f,.030f,egRoad,Asphalt);
    egFlat(-12.7f,-10.5f,-24.f,170.f,.054f,egWalk,Paving);
    for(float z=-22.f;z<138.f;z+=8.f)
        egFlat(-18.79f,-18.61f,z,z+3.5f,.061f,egWhite,Paving);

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

    // --- 6. white median rails on the three boundary roads ---------------------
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
    whiteRail({-100.f,zf(-100.f)+9.55f},{-79.f,zf(-79.f)+9.55f});
    whiteRail({-42.f,zf(-42.f)+9.55f},{-27.5f,zf(-27.5f)+9.55f});
    whiteRail({-10.5f,zf(-10.5f)+9.55f},{350.f,zf(350.f)+9.55f});
    whiteRail({-18.7f,1.f},{-18.7f,138.f});
    whiteRail({-327.f,ef(-327.f)+8.8f},{-27.f,ef(-27.f)+8.8f});

    // --- 7. boundary fences hugging the dorm walls ------------------------------
    auto fenceRun=[&](vec2 a,vec2 b,float maxBay=3.9f){
        float L=glm::distance(a,b); if(L<.8f) return;
        int bays=std::max(1,int(L/maxBay)); float st=L/bays;
        vec2 d=(b-a)/L;
        for(int i=0;i<=bays;++i){
            vec2 p=a+d*(i*st);
            egFencePillar(p,.56f,true,2.42f);
            if(i<bays) egFenceBay(p,p+d*st,.38f,2.28f);
        }
    };
    fenceRun({351.85f,-35.65f},{308.10f,-52.75f});
    fenceRun({308.10f,-52.75f},gS);
    // gate bay gS..gC handled in section 8
    fenceRun(gC,{-38.24f,62.f});
    fenceRun({-38.24f,62.f},{-35.55f,74.08f});
    fenceRun({-35.55f,74.08f},{-29.18f,146.85f});
    fenceRun({-29.18f,146.85f},{-331.50f,174.02f});

    // --- 8. gate cluster: pillars, iron leaves, canopy, emblem, gatehouse --------
    egFencePillar(gS,.92f,true,2.86f);
    egFencePillar(gC,.92f,true,2.86f);
    {
        vec2 d=glm::normalize(gC-gS);
        egFenceBay(gS+d*.55f,gMid-d*.16f,.06f,2.56f);
        egFenceBay(gMid+d*.16f,gC-d*.55f,.06f,2.56f);
        for(float s:{-1.f,1.f}){
            vec2 q=gMid+d*(s*.18f);
            box(egW(q),egDir(d),.10f,.09f,egH(q)+.09f,egH(q)+2.64f,egIron,Steel);
        }
        box(egW(gMid),egDir(d),.34f,.15f,egH(gMid)+1.12f,egH(gMid)+1.28f,{.42f,.42f,.39f},Steel);
    }
    // dark-green canopy over the inner platform, white round emblem on its outer eave
    {
        float gBase=egH(eastgate::gateX,-18.f);
        float y1=gBase+3.55f, yr=gBase+4.35f;
        for(float x:{-59.2f,-48.4f}) for(float z:{-21.6f,-17.0f}){
            vec3 foot=xyz(egW(x,z),egH(x,z));
            tube(foot,foot+vec3(0,3.55f,0),.065f,egDark);
            tube(foot+vec3(0,2.85f,0),xyz(egW(x,z-.55f),egH(x,z)+3.4f),.032f,egDark);
        }
        vec2 A=egW(-60.0f,-22.2f),B=egW(-47.6f,-22.2f),C=egW(-47.6f,-16.6f),D=egW(-60.0f,-16.6f);
        vec2 R1=egW(-57.4f,-19.6f),R2=egW(-50.2f,-19.6f);
        auto V=[&](vec2 p,float y){return xyz(p,y);};
        egUpQuad(V(A,y1),V(B,y1),V(R2,yr),V(R1,yr),egCanopy,Plain);
        egUpQuad(V(D,y1),V(C,y1),V(R2,yr),V(R1,yr),egCanopy,Plain);
        egUpTri(V(A,y1),V(D,y1),V(R1,yr),egCanopy,Plain);
        egUpTri(V(C,y1),V(B,y1),V(R2,yr),egCanopy,Plain);
        // eave fascia bands
        box(egW(gMid.x,-16.6f),egDir({1,0}),12.5f,.14f,y1-.08f,y1+.10f,egCanopy*.86f,Plain);
        box(egW(gMid.x,-22.2f),egDir({1,0}),12.5f,.14f,y1-.08f,y1+.10f,egCanopy*.86f,Plain);
        // white circular emblem on the outer (+z, road-facing) eave
        vec3 emblem=xyz(egW(eastgate::gateX,-16.5f),y1+.01f);
        vec3 emShift=vec3(eastgate::n.x,0.f,eastgate::n.y);
        egDisc(emblem,eastgate::n,.44f,egWhite,Plain,26);
        egDisc(emblem+emShift*.012f,eastgate::n,.34f,egCanopy,Plain,26);
        egDisc(emblem+emShift*.024f,eastgate::n,.20f,egWhite,Plain,26);
    }
    // red-brick flat-roofed gatehouse beside the gate bay (north of pillar C)
    {
        vec2 c{-45.0f,-20.2f};
        float g=egH(c);
        egBoxL(c,{0,1},4.6f,3.0f,0.f,3.15f,egBrick,StripTile);
        egBoxL(c,{0,1},4.9f,3.3f,3.15f,3.34f,{.70f,.69f,.65f},Plaster);
        for(int i=0;i<=7;++i){
            float z=c.y-2.2f+i*4.4f/7.f;
            tube(xyz(egW(c.x-1.36f,z),g+3.34f),xyz(egW(c.x-1.36f,z),g+3.82f),.024f,egDark);
        }
        tube(xyz(egW(c.x-1.36f,c.y-2.2f),g+3.80f),xyz(egW(c.x-1.36f,c.y+2.2f),g+3.80f),.032f,egDark);
        // door / window / plates on the gate-facing (-x) wall
        egBoxL({c.x-1.56f,-21.2f},{0,1},1.15f,.08f,.05f,2.12f,{.20f,.30f,.27f},Plain);
        egBoxL({c.x-1.60f,-20.0f},{0,1},1.40f,.08f,1.10f,2.22f,{.17f,.31f,.33f},Windows);
        egBoxL({c.x-1.63f,-20.0f},{0,1},1.52f,.05f,1.05f,1.12f,{.78f,.79f,.76f},Plaster);
        egBoxL({c.x-1.63f,-20.0f},{0,1},1.52f,.05f,2.20f,2.27f,{.78f,.78f,.76f},Plaster);
        egBoxL({c.x-1.58f,-22.0f},{0,1},.46f,.035f,1.48f,1.78f,egWhite,Plain);
        egBoxL({c.x-1.60f,-22.0f},{0,1},.32f,.03f,1.58f,1.68f,{.38f,.39f,.37f},Plain);
    }

    // --- 9. red "中山大学" hoarding along the Mingde carriageway edge -----------
    {
        auto zEdge=[&](float x){return zf(x)+3.66f;};
        vec2 a{-45.f,zEdge(-45.f)}, b{35.f,zEdge(35.f)};
        vec2 mid=(a+b)*.5f; float len=glm::distance(a,b);
        vec2 d=glm::normalize(b-a);
        box(egW(mid),egDir(d),len,.12f,.03f,2.42f,egRedBoard,Steel);
        box(egW(mid),egDir(d),len+.15f,.16f,2.42f,2.55f,egWhite,Steel);
        box(egW(mid),egDir(d),len+.15f,.18f,.03f,.18f,{.50f,.20f,.14f},Steel);
        vec2 su=egDir({1,0});
        sign(egW(mid.x-17.f,zEdge(mid.x-17.f)+.10f),su,.80f,"中山大学",.66f,egRedBoard,egWhite);
        sign(egW(mid.x+17.f,zEdge(mid.x+17.f)+.10f),su,.80f,"中山大学",.66f,egRedBoard,egWhite);
    }

    // --- 10. blue road name sign on the Zhishan north forecourt ------------------
    {
        vec2 p{-35.f,40.f};
        vec3 foot=xyz(egW(p),0.f);
        tube(foot,foot+vec3(0,3.25f,0),.075f,{.42f,.44f,.45f});
        vec2 u=egDir({0,-1}); // readable from the carriageway (+x local)
        sign(egW(p),u,2.62f,"广外西路 Guangwai Rd. W",.22f,egBlue,egWhite);
        sign(egW(p),u,2.06f,"中大东二路 Zhongdaer Rd. E.",.22f,egBlue,egWhite);
    }

    // --- 11. GOGO commercial block across the north carriageway ------------------
    {
        const float frontX=-10.5f;
        // main 4-storey block and KTV/hotel wing
        egBoxL({5.5f,69.f},{0,1},102.f,32.f,-.05f,16.3f,egGogoCream,Plaster);
        egBoxL({5.5f,69.f},{0,1},104.f,34.f,16.3f,17.35f,egGogoCornice,Plaster);
        egBoxL({8.5f,143.f},{0,1},44.f,38.f,-.05f,18.6f,{.84f,.80f,.69f},Plaster);
        egBoxL({8.5f,143.f},{0,1},46.f,40.f,18.6f,19.55f,egGogoCornice,Plaster);
        // tall entrance canopy over the central glass podium
        egBoxL({-13.3f,69.f},{0,1},44.f,7.8f,4.55f,5.22f,egGogoCornice,Plaster);
        // square colonnade columns along the shopfronts
        for(float z=22.f;z<118.f;z+=8.f){
            if(z>48.f&&z<90.f) continue;
            egBoxL({-11.9f,z},{0,1},.95f,.95f,0.f,4.55f,{.82f,.79f,.71f},Plaster);
        }
        for(float z=53.f;z<88.f;z+=9.6f) egBoxL({-13.1f,z},{0,1},.82f,.82f,0.f,4.55f,egGogoCornice,Plaster);
        // facade colour panels, curtain wall and entrance glazing
        panel(egW(frontX-.02f,49.f),egW(frontX-.02f,89.f),5.30f,15.9f,egPink,Plain,{1,1});
        panel(egW(frontX-.02f,21.f),egW(frontX-.02f,48.6f),5.30f,16.1f,{.74f,.43f,.33f},Plain,{1,1});
        panel(egW(frontX-.02f,90.f),egW(frontX-.02f,117.f),5.30f,16.1f,{.82f,.79f,.71f},Plain,{1,1});
        panel(egW(frontX-.05f,49.f),egW(frontX-.05f,89.f),.25f,4.55f,{.18f,.30f,.30f},Curtain,{12,2});
        panel(egW(frontX-.10f,60.f),egW(frontX-.10f,78.f),5.45f,12.3f,{.30f,.16f,.25f},Frost,{3,2});
        panel(egW(frontX+.02f,122.f),egW(frontX+.02f,164.f),.4f,4.3f,{.20f,.32f,.31f},Curtain,{10,1});
        for(float z:{24.f,41.f,48.5f,61.f,76.f,89.2f,101.f,117.f})
            egBoxL({frontX-.18f,z},{0,1},.42f,.30f,5.25f,16.25f,egGogoCornice,Plaster);
        // GOGO signs
        vec2 su=egDir({0,1});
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
        // small red-orange kiosk and palm trees on the pavement in front of the mall
        egBoxL({-11.6f,38.f},{0,1},2.6f,1.9f,0.f,2.35f,{.72f,.30f,.18f},Plaster);
        egBoxL({-11.6f,38.f},{0,1},2.9f,2.2f,2.35f,2.55f,{.86f,.84f,.78f},Plaster);
        for(int i=0;i<5;++i) palm(egW(-11.8f,28.f+i*29.f),17+i*5,true);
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
