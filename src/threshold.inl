// East gate district rebuilt from the 2027-01-01 survey (round 3).
// Fences hug the dorm walls; pavements and carriageways lie just outside them.
// The gate sits at the fence elbow C(-49.27,-16.48) on the Zhishan north fence
// and faces +x (north), opening straight onto the north pavement, the 12 m
// carriageway and the GOGO block opposite. Local frame and unified height field
// live in eastgate.hpp.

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
    const vec2 gW{eastgate::gateWX,eastgate::gateWZ}, gE{eastgate::gateEX,eastgate::gateEZ};
    const vec2 gMid=(gW+gE)*.5f;
    // Rotated frame along the north fence: d = perpendicular distance outward (north),
    // z = reference coordinate along the fence (same origin as local z at d=0).
    auto gp=[&](float d,float z){return vec2(nf(z)+.99026f*d,z-.13918f*d);};
    auto gpW=[&](float d,float z){return egW(gp(d,z));};
    const vec2 AX{.13918f,.99026f};

    // --- 1. base earth of the whole rebuilt district ----------------------------
    egFlatPoly({{-60.f,zf(-60.f)-.4f},{352.f,zf(352.f)-.4f},{352.f,zf(352.f)+21.6f},{-60.f,zf(-60.f)+21.6f}},
               -.031f,egBase,Paving);
    egFlatPoly({gp(-2.f,-20.f),gp(74.f,-20.f),gp(74.f,172.f),gp(-2.f,172.f)},-.031f,egBase,Paving);
    egFlatPoly({{-335.f,ef(-335.f)-2.f},{-8.f,ef(-8.f)-2.f},{-8.f,ef(-8.f)+62.f},{-335.f,ef(-335.f)+62.f}},
               -.029f,egBase,Paving);

    // --- 2. gate terrace: 22 m inner brick ramp, platform and 3.2 m outer apron --
    egPatch(-59.f,-44.f,-44.f,-9.9f,.03f,egPave,WalkBrick,1.2f,1.0f);
    {
        // grey pavement apron over the outer ramp, wrapping the fence corner
        auto apron=[&](float d0,float d1,float z0,float z1){
            auto P=[&](float d,float z){vec2 q=gp(d,z);return xyz(egW(q),egH(q)+.042f);};
            egUpQuad(P(d0,z0),P(d1,z0),P(d1,z1),P(d0,z1),egWalk,Paving);
        };
        const float ds[]={0.f,1.6f,3.3f};
        const float zs[]={-16.3f,-15.f,-13.6f,-12.2f,-10.8f,-10.4f,-9.9f};
        for(int i=0;i+1<3;++i)
            for(int j=0;j+1<7;++j)
                apron(ds[i],ds[i+1],zs[j],zs[j+1]);
    }
    // dark stone inlay bands across the terrace (from 121955)
    for(float x:{-54.6f,-51.6f})
        egPatch(x,x+1.0f,-20.4f,-11.6f,.036f,{.68f,.66f,.61f},Paving,1.f,1.2f);
    // manholes and pale slabs on the terrace
    for(auto q:{vec2(-55.2f,-18.6f),vec2(-50.6f,-18.8f),vec2(-54.2f,-12.4f),vec2(-50.6f,-15.4f)}){
        float y=egH(q)+.042f; vec2 p=egW(q);
        disc(p,.43f,y,{.23f,.235f,.225f},Steel,18);
        disc(p,.33f,y+.004f,{.31f,.31f,.295f},Steel,18);
        disc(p,.22f,y+.008f,{.24f,.245f,.235f},Steel,18);
    }
    for(auto q:{vec2(-53.2f,-17.2f),vec2(-51.8f,-13.2f),vec2(-49.8f,-19.2f)})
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
    // Mingde fence ends at pillar C (gate west pillar).
    fenceRun({308.10f,-52.75f},gW,3.9f,true,true);
    // Zhishan north fence starts at the gate east pillar E and runs east.
    fenceRun(gE,{-38.24f,62.f},3.9f,true);
    fenceRun({-38.24f,62.f},{-35.55f,74.08f},3.9f,true);
    fenceRun({-35.55f,74.08f},{-29.18f,146.85f},3.9f,true);
    fenceRun({-29.18f,146.85f},{-331.50f,174.02f},3.9f,true);

    // --- 8. gate cluster: pillars, open leaves, canopy, emblem, gatehouse -------
    egFencePillar(gW,.92f,true,2.86f);
    egFencePillar(gE,.92f,true,2.86f);
    // brick base under the east gate pillar, reaching below the terrace bevel
    egBoxL(gE,{0,1},1.06f,1.06f,-.95f,0.f,{.545f,.535f,.505f},Plaster);
    {
        // Double iron leaves are modelled open inward (-x) so the 5.2 m clear
        // gateway reads from both the terrace and the outer pavement apron.
        vec2 d=glm::normalize(gE-gW);
        float leaf=(glm::distance(gW,gE)-.92f)*.5f;
        vec2 nIn=glm::normalize(vec2(-d.y,d.x)); // toward campus interior (-x)
        vec2 hW=gW+d*.46f, hE=gE-d*.46f;
        egGateLeaf(hW,hW+nIn*leaf);
        egGateLeaf(hE,hE+nIn*leaf);
    }
    // dark-green hip canopy over the gateway, white round emblem on the north eave
    {
        const float eave=4.52f, ridge=5.35f;
        auto V=[&](float x,float z,float y){return xyz(egW(x,z),y);};
        // posts (foot sampled on the terrace/apron)
        for(auto q:{vec2(-45.9f,-16.9f),vec2(-45.9f,-10.0f),vec2(-51.3f,-16.9f),vec2(-51.3f,-10.0f)}){
            vec3 foot=xyz(egW(q),egH(q));
            tube(foot,foot+vec3(0,eave-egH(q),0),.065f,egDark);
            tube(foot+vec3(0,eave-egH(q)-.7f,0),xyz(egW(q.x+(q.x<-48.f?-.5f:.5f),q.y),eave-.05f),.03f,egDark);
        }
        // hipped roof: eave rectangle x -51.6..-45.6, z -17.2..-9.7; ridge x=-48.6
        float x0=-51.6f,x1=-45.6f,z0=-17.2f,z1=-9.7f,r1z=-15.4f,r2z=-11.5f,rx=-48.6f;
        egUpQuad(V(x1,z0,eave),V(x1,z1,eave),V(rx,r2z,ridge),V(rx,r1z,ridge),egCanopy,Plain);
        egUpQuad(V(x0,z1,eave),V(x0,z0,eave),V(rx,r1z,ridge),V(rx,r2z,ridge),egCanopy,Plain);
        egUpTri(V(x0,z0,eave),V(x1,z0,eave),V(rx,r1z,ridge),egCanopy,Plain);
        egUpTri(V(x1,z1,eave),V(x0,z1,eave),V(rx,r2z,ridge),egCanopy,Plain);
        // eave fascia bands
        box(egW(-48.6f,z0),egDir({1,0}),6.2f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(-48.6f,z1),egDir({1,0}),6.2f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(x0,-13.45f),egDir({0,1}),7.7f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        box(egW(x1,-13.45f),egDir({0,1}),7.7f,.14f,eave-.34f,eave+.04f,egCanopy*.86f,Plain);
        // white circular emblem on the north (+x, outward) eave
        vec3 emblem=xyz(egW(x1-.03f,-13.44f),4.34f);
        vec3 emShift=vec3(eastgate::u.x,0.f,eastgate::u.y);
        egDisc(emblem,eastgate::u,.42f,egWhite,Plain,26);
        egDisc(emblem+emShift*.012f,eastgate::u,.32f,egCanopy,Plain,26);
        egDisc(emblem+emShift*.024f,eastgate::u,.19f,egWhite,Plain,26);
    }
    // red-brick flat-roofed gatehouse on the terrace, left of the gateway when leaving
    {
        vec2 c{-51.6f,-19.5f};
        float g=egH(c);
        egBoxL(c,{1,0},4.6f,4.8f,0.f,3.15f,egBrick,StripTile);
        egBoxL(c,{1,0},4.9f,5.1f,3.15f,3.34f,{.70f,.69f,.65f},Plaster);
        for(int i=0;i<=7;++i){
            float z=c.y-2.3f+i*4.6f/7.f;
            tube(xyz(egW(c.x+2.32f,z),g+3.34f),xyz(egW(c.x+2.32f,z),g+3.82f),.024f,egDark);
        }
        tube(xyz(egW(c.x+2.32f,c.y-2.3f),g+3.80f),xyz(egW(c.x+2.32f,c.y+2.3f),g+3.80f),.032f,egDark);
        // door on the +x (terrace-facing) wall, window on the +z (gate-facing) wall
        egBoxL({c.x+2.30f,-20.4f},{0,1},1.15f,.08f,.05f,2.12f,{.20f,.30f,.27f},Plain);
        egBoxL({c.x,-17.08f},{1,0},1.50f,.08f,1.10f,2.22f,{.17f,.31f,.33f},Windows);
        egBoxL({c.x,-17.10f},{1,0},1.62f,.05f,1.05f,1.12f,{.78f,.79f,.76f},Plaster);
        egBoxL({c.x,-17.10f},{1,0},1.62f,.05f,2.20f,2.27f,{.78f,.78f,.76f},Plaster);
        egBoxL({c.x+2.30f,-18.6f},{0,1},.46f,.035f,1.48f,1.78f,egWhite,Plain);
        egBoxL({c.x+2.32f,-18.6f},{0,1},.32f,.03f,1.58f,1.68f,{.38f,.39f,.37f},Plain);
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

        // main 4-storey block and KTV/hotel wing, parallel to the north fence
        egBoxL(gp(front+16.f,gc),AX,gl,32.f,-.05f,16.3f,egGogoCream,Plaster);
        egBoxL(gp(front+16.f,gc),AX,gl+2.f,34.f,16.3f,17.35f,egGogoCornice,Plaster);
        egBoxL(gp(front+19.f,137.f),AX,58.f,38.f,-.05f,18.6f,{.84f,.80f,.69f},Plaster);
        egBoxL(gp(front+19.f,137.f),AX,60.f,40.f,18.6f,19.55f,egGogoCornice,Plaster);
        // entrance canopy over the central glass podium
        egBoxL(gp(front-1.3f,gc),AX,40.f,2.6f,6.10f,6.75f,egGogoCornice,Plaster);
        // square colonnade columns along the shopfronts
        for(float z=g0+4.f;z<g1-2.f;z+=8.f){
            if(z>gc-20.f&&z<gc+20.f) continue;
            egBoxL(gp(front-1.35f,z),AX,.95f,.95f,0.f,4.55f,{.82f,.79f,.71f},Plaster);
        }
        for(float z=gc-16.f;z<gc+18.f;z+=9.6f)
            egBoxL(gp(front-1.35f,z),AX,.82f,.82f,0.f,4.55f,egGogoCornice,Plaster);
        // facade colour panels, curtain wall and entrance glazing
        panel(gpW(front-.02f,g0+2.f),gpW(front-.02f,g0+33.f),5.30f,16.1f,{.74f,.43f,.33f},Plain,{1,1});
        panel(gpW(front-.02f,g0+33.f),gpW(front-.02f,g0+71.f),5.30f,15.9f,egPink,Plain,{1,1});
        panel(gpW(front-.02f,g0+71.f),gpW(front-.02f,g0+98.f),5.30f,16.1f,{.82f,.79f,.71f},Plain,{1,1});
        panel(gpW(front-.05f,g0+2.f),gpW(front-.05f,g0+31.f),.30f,4.55f,{.18f,.30f,.30f},Curtain,{8,2});
        panel(gpW(front-.05f,g0+33.f),gpW(front-.05f,g0+71.f),.25f,4.55f,{.18f,.30f,.30f},Curtain,{12,2});
        panel(gpW(front-.05f,g0+73.f),gpW(front-.05f,g0+98.f),.30f,4.55f,{.18f,.30f,.30f},Curtain,{7,2});
        panel(gpW(front-.10f,g0+41.f),gpW(front-.10f,g0+62.f),5.45f,12.3f,{.30f,.16f,.25f},Frost,{3,2});
        panel(gpW(front+.02f,112.f),gpW(front+.02f,163.f),.4f,4.3f,{.20f,.32f,.31f},Curtain,{10,1});
        // west end wall facing the Mingde road / east gate: cladding, glazing and signs
        panel(gpW(63.58f,g0+.02f),gpW(31.62f,g0+.02f),.35f,4.50f,{.18f,.30f,.30f},Curtain,{12,1});
        panel(gpW(63.58f,g0+.02f),gpW(48.f,g0+.02f),5.30f,15.9f,{.82f,.79f,.71f},Plain,{1,1});
        panel(gpW(48.f,g0+.02f),gpW(31.62f,g0+.02f),5.30f,15.9f,egPink,Plain,{1,1});
        panel(gpW(57.f,g0+.06f),gpW(37.f,g0+.06f),6.0f,11.4f,{.30f,.16f,.25f},Frost,{3,2});
        {
            vec2 suW=egDir({-.99026f,.13918f}); // faces west, readable from the gate / Mingde road
            sign(gpW(43.f,g0+.12f),suW,12.55f,"GOGO 星园",1.55f,egGogoCornice,{.88f,.32f,.55f});
            sign(gpW(43.f,g0+.12f),suW,5.08f,"GOGO",.82f,{.62f,.30f,.48f},egWhite);
        }
        for(float z:{g0+5.f,g0+20.f,g0+36.f,g0+52.f,g0+68.f,g0+84.f,g0+96.f})
            egBoxL(gp(front-.18f,z),AX,.42f,.30f,5.25f,16.25f,egGogoCornice,Plaster);
        // GOGO signs facing the road (south-west)
        vec2 su=egDir(AX);
        auto gs=[&](float z,float y,const char* text,float h,vec3 board,vec3 ink){
            sign(gpW(front-.16f,z),su,y,text,h,board,ink);
        };
        gs(g0+53.f,14.75f,"GOGO",1.30f,egGogoCornice,{.88f,.32f,.55f});
        gs(g0+77.f,14.15f,"GOGO 星园",.68f,egGogoCornice,{.86f,.32f,.55f});
        gs(g0+53.f,12.55f,"GOGO 星园",.78f,{.62f,.30f,.48f},egWhite);
        gs(g0+42.f,5.15f,"McDonald's",.56f,{.60f,.14f,.10f},egWhite);
        gs(g0+30.f,5.55f,"manfen 满纷面包",.46f,{.12f,.32f,.62f},egWhite);
        gs(g0+30.f,4.78f,"蛋糕 面包",.28f,{.12f,.32f,.62f},egWhite);
        gs(137.f,11.35f,"YBOX KTV",.80f,egYellow,{.10f,.10f,.09f});
        gs(137.f,4.40f,"BANANA FUN HOTEL",.48f,{.90f,.88f,.78f},{.82f,.63f,.18f});
        gs(137.f,13.7f,"GOGO",.72f,{.84f,.80f,.69f},{.72f,.55f,.18f});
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
