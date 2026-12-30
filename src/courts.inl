// The bases of all four forecourts are tied to the Blender wall frames in
// halls.csv. Dimensions are estimated, including kerb and paving setbacks.
void swanLight(vec2 p,vec2 along,Path& lights,float h=6.2f) {
    vec2 arm=side(along);
    vec3 pole{.695f,.714f,.70f};
    box(p,along,.333f,.333f,.035f,.197f,stone,Plaster);
    limb(xyz(p,.17f),xyz(p,.71f),.122f,.093f,10,Steel,pole);
    limb(xyz(p,.67f),xyz(p,h*.63f),.082f,.061f,9,Steel,pole);
    auto point=[&](float t){
        return xyz(p+arm*(1.58f*t*t),h*(.626f+.373f*sinf(1.45f*t)));
    };
    for(int i=0;i<8;++i)
        limb(point(i*.125f),point(i*.125f+.125f),.063f-.003f*i,.06f-.003f*i,7,Steel,pole);
    vec2 tip=xz(point(1))+arm*.234f;
    box(tip,along,.295f,.771f,h-.093f,h+.036f,tint,Steel);
    box(tip,along,.226f,.65f,h-.121f,h-.086f,china,Lamp);
    tube(xyz(p,.71f),xyz(p,.767f),.096f,alloy);
    lights.push_back(tip);
}
void courtPaving(Path& lights) {
    const HallSide gate(true,1),eastHall(true,3),west(true,5),end(true,4);
    const HallSide plaza(false,3),south(false,5),stairs(false,10);
    vec3 stoneWarm{.68f,.631f,.55f},stoneCool{.59f,.612f,.59f};
    rect(gate(0,8),gate.u,68,17.f,.049f,stoneCool,Paving);
    rect(west(0,5.98f),west.u,88.81f,12.79f,.048f,{.575f,.425f,.337f},WalkBrick);
    rect(end(.15f,6.f),end.u,32.6f,15.78f,.053f,{.582f,.406f,.33f},WalkBrick);
    fill({end(-14,7),end(-9,16.1f),end(5,26),end(12,29),end(12,7)},.046f,stoneWarm,Paving);
    rect(eastHall(0,1.58f),eastHall.u,96,3.4f,.051f,stoneCool,Paving);
    rect(eastHall(-17.f,12.32f),eastHall.u,57.83f,3.77f,.043f,{.58f,.455f,.39f},WalkBrick);
    rect(plaza(0,9.2f),plaza.u,31.53f,19.1f,.049f,stoneWarm,Paving);
    rect(stairs(.53f,6.01f),stairs.u,24.51f,12.93f,.048f,stoneWarm,Paving);
    fill({south(-26,-.5f),south(26,-.5f),south(26,6.32f),south(-26,19.22f)},.048f,stoneWarm,Paving);
    fill({south(-18,27),south(15,21.87f),south(15,26.5f),south(-18,36.5f)},.061f,terracotta,WalkBrick);
    for(float dx:{-11.8f,11.8f})
        rect(gate(dx,8.54f),gate.u,.274f,16.7f,.056f,{.412f,.447f,.427f},Plaster);
    for(float d:{4.87f,14.42f}) {
        rect(gate(0,d),gate.u,23.8f,.25f,.057f,{.412f,.447f,.427f},Plaster);
        rect(eastHall(-12,1.08f+(d>5.f?.897f:0)),eastHall.u,26.18f,.104f,.103f,tint,Steel);
    }
    swanLight(west(-6.66f,10.35f),west.u,lights);
    swanLight(west(-27.41f,9.37f),west.u,lights);
    swanLight(eastHall(-20.71f,2.498f),eastHall.u,lights);
    swanLight(eastHall(13.98f,2.214f),eastHall.u,lights);
    swanLight(end(-6.17f,15.08f),end.u,lights);
    swanLight(south(-16.71f,14.43f),south.u,lights);
    swanLight(plaza(11.35f,17.63f),plaza.u,lights);
    // Soft light escaping the real openings is separate from the lamp heads.
    for (vec2 p:{gate(-6,1.4f),gate(4.3f,1.4f),eastHall(-16,-2),eastHall(-8,-2),
                 south(-2,1),south(13.4f,4.31f),plaza(-10,2),stairs(-3.6f,5.4f)})
        lights.push_back(p);
}
// Bed of lilyturf. Each plant is a distinct seedling with diverging arching leaves.
void lilyturf(vec2 p,float y,float size,unsigned seed) {
    float phase=seed*2.39996f;
    vec3 leaf=glm::mix(vec3(.159f,.285f,.073f),vec3(.417f,.549f,.147f),.47f+.43f*cosf(phase));
    for(int i=0;i<8;++i) {
        vec2 dir=direction(phase+i*2.4f);
        float a=(i+.5f)/8;
        float reach=size*(.22f+1.08f*a);
        auto b=xyz(p+dir*.029f,y);
        blade(b,b+xyz(dir*reach,size*(1.18f-.91f*a)),xyz(side(dir)*(.19f*size),0),
              leaf*(.92f+.181f*cosf(phase+i)));
    }
}
void stripGarden(vec2 p,vec2 u,float length,float w,float y,int seed) {
    rect(p,u,length,w,y,{.239f,.266f,.118f},Grass);
    for(int j=0;j<2;++j)
        for(int i=0;i<int(length/.182f);++i) {
            float a=2.74f*i+.37f*seed+j;
            vec2 q=p+u*(-.5f*length+.182f*i+.09f*j)+side(u)*w*((j-.5f)*.46f+.09f*sinf(a));
            lilyturf(q,y-.028f,.182f+.081f*sinf(a*2.62f)+.07f*j,2*i+seed+j);
        }
}
void treeCourt(vec2 p,vec2 u,float size,float y) {
    vec2 v=side(u);
    rect(p,u,2*size,2*size,y+.015f,{.314f,.243f,.159f},Plaster);
    for(auto a:{u,v,-u,-v})
        box(p+side(a)*size,a,2*size+.08f,.12f,y-.014f,y+.09f,{.414f,.388f,.329f},Plaster);
    for(int i=0;i<21;++i) {
        vec2 a=direction(i*2.39996f);
        if(i%4) lilyturf(p+a*(size*(.55f+.194f*cosf(i*3.8f))),y+.014f,.219f+.038f*cosf(i*1.93f),i);
        else {
            limb(xyz(p,.621f),xyz(p+a*size*.54f,y+.066f),.175f,.068f,7,Bark);
            limb(xyz(p+a*size*.54f,y+.066f),xyz(p+a*size*.92f,y+.003f),.074f,.012f,6,Bark);
        }
    }
}
// Loose, dry leaf litter follows the tree beds instead of a uniform lawn decal.
void fall(vec2 c,float high,float reach,unsigned seed) {
    std::mt19937 gen(seed);
    auto r=[&]{return std::generate_canonical<float,24>(gen);};
    for(int i=0;i<177;++i) {
        vec2 p=c+direction(6.283f*r())*(1.1f+r()*r()*reach);
        vec2 a=direction(6.283f*r())*(.028f+r()*.055f),b=side(a)*.411f;
        vec3 col=glm::mix(vec3(.302f,.201f,.069f),vec3(.761f,.527f,.207f),r());
        vec3 mid=xyz(p,high+.018f);
        tri(xyz(p-a,high),mid+xyz(b,.006f),xyz(p+a,high+.003f),col);
        tri(xyz(p+a,high+.003f),mid-xyz(b,.013f),xyz(p-a,high),col*.814f);
    }
}
void trafficPost(vec2 p) {
    limb(xyz(p,.077f),xyz(p,.15f),.142f,.128f,10,Plain,rubber);
    limb(xyz(p,.14f),xyz(p,.796f),.061f,.055f,9,Plain,{.742f,.079f,.045f});
    for(float y:{.33f,.558f}) tube(xyz(p,y),xyz(p,y+.114f),.062f,china);
    disc(p,.056f,.797f,china,Plain,10);
}
void eastCourt() {
    HallSide f(true,3);
    // Kerbside parking in the photos occupies only the narrow strip closest
    // to the stairs. Leave both the centreline and the ramp landing open.
    for(auto q : {vec2(-26.9f,4.41f),vec2(.4f,4.13f),vec2(8.6f,3.98f),vec2(28.62f,3.84f)}) {
        int count=q.x<0?3:q.x>20?4:5;
        parkedScooters(f(q.x,q.y),-f.u,count,.076f);
        for(float e:{-1.f,1.f})
            rect(f(q.x+e*count*.526f,q.y),f.u,.072f,1.993f,.082f,ivory);
    }
    for(int i=0;i<3;++i)
        kit("scooter",xyz(f(-11+1.31f*i,12.26f+.19f*sinf(3.75f*i)),.046f),-f.n,
            i?vec3(.194f,.238f,.212f):vec3(.584f,.432f,.42f));
    for(float x:{-24.f,-8.6f,.2f,19.8f})
        drain(f(x,1.72f),f.u,.62f,x<2.f?.096f:.053f);
    stripGarden(f(-35.16f,.603f),f.u,15.826f,.95f,.702f,71);
    // Paired freestanding signs tucked behind the column, on the landing.
    for(int j=0;j<2;++j) {
        vec2 q=f(-3.78f+1.03f*j,-2.39f);
        box(q,f.u,.86f,.21f,.95f,2.97f,j?vec3(.058f,.348f,.53f):sea);
        box(q+f.n*.116f,f.u,.78f,.041f,1.264f,2.318f,china);
        for(int k=0;k<5;++k)
            box(q+f.n*.138f,f.u,.51f+.14f*cosf(k*1.36f),.014f,1.63f+.104f*k,1.657f+.104f*k,tint);
    }
}
void westCourt() {
    HallSide f(true,5);
    stripGarden(f(30.81f,.64f),f.u,20.31f,1.16f,.723f,2);
    stripGarden(f(-24.87f,.68f),f.u,28.16f,1.096f,.694f,44);
    for(float x:{-11.8f,19.2f,31.4f})
        drain(f(x,5.15f),f.u,.752f,.049f);
    for(int j=0;j<4;++j) trafficPost(f(-9.83f-3.73f*j,11.17f-.15f*j));
    vec2 p=f(-16.55f,10.78f);
    tube(xyz(p,.062f),xyz(p,2.69f),.032f);
    box(p,f.n,.56f,.064f,1.83f,2.71f,alloy,Steel);
    fall(f(24.03f,8.2f),.052f,2.76f,3);
}
void northCourt() {
    HallSide f(true,1);
    // Hinged double-sided display frames and satin kick rails. Real boards are
    // visible only from behind, so no personal or transitory notices are copied.
    vec2 u=glm::normalize(f.n+f.u*.071f),n=side(u);
    for(int i=0;i<7;++i) {
        vec2 p=f(8.62f+.111f*i,6.2f+1.33f*i);
        vec3 bronze{.534f,.443f,.302f};
        for(float sign:{-1.f,1.f}) {
            auto at=[&](float x,float y){return xyz(p+u*x+n*(sign*(1.87f-y)*.231f),y);};
            for(float x:{-.625f,.625f}){
                tube(at(x,.059f),at(x,1.875f),.018f,bronze);
                tube(at(x,.691f),at(x,.773f),.024f,alloy);
            }
            for(float y:{.593f,1.818f}) tube(at(-.63f,y),at(.63f,y),.018f,bronze);
            quad(at(-.619f,.593f),at(.619f,.593f),at(.619f,1.827f),at(-.619f,1.827f),
                 sign>0?vec3(.3f,.345f,.31f):vec3(.263f,.308f,.317f),Plaster);
            if(sign<0) {
                vec3 bias=xyz(n*-.012f,0);
                quad(at(-.536f,.69f)+bias,at(.536f,.69f)+bias,at(.536f,1.48f)+bias,at(-.536f,1.48f)+bias,china);
                for(int j=0;j<5;++j) {
                    float h=.779f+.091f*j;
                    vec3 o=2.f*bias;
                    quad(at(-.421f,h)+o,at(.414f,h)+o,at(.414f,h+.023f)+o,at(-.421f,h+.023f)+o,tint);
                }
            }
        }
    }
    for(float x:{-9.11f,9.11f,15.11f}) drain(f(x,5.48f),f.u,.799f,.056f);
    treeCourt(mapPoint(1399,996),f.u,1.825f,.05f);
    treeCourt(mapPoint(1376,1001),f.u,2.55f,.05f);
    fall(mapPoint(1399,996),.054f,4.65f,14);
    fall(mapPoint(1376,1001),.054f,7.18f,131);
}
void drumCourt() {
    HallSide f(true,4);
    // Keep the low planting inside the half-ellipse of the brick seat wall.
    for(int i=0;i<124;++i) {
        float a=pi*((i+.5f)/124.f-.5f);
        vec2 q=vec2(sinf(a),.784f*cosf(a));
        float inner=6.047f/glm::length(q);
        for(int j=0;j<6;++j) {
            float w=inner+(8.97f-inner)*((j+.3f+.23f*sinf(i*3.15f+j))/6.f);
            vec2 p=f(-.22f,3.07f)+w*q;
            if(fabsf(w*q.x)>6.13f && w*q.y<2.41f) continue;
            lilyturf(p,.948f,.177f+.046f*sinf(2.57f*i+j*.47f),i*3+j);
        }
    }
    kit("scooter",xyz(f(-7.93f,12.02f),.054f),east,vec3(.13f,.152f,.17f));
    fall(f(-8.59f,13.07f),.056f,2.7f,61);
}
void terraceCourt() {
    HallSide f(false,5);
    for(float x:{-12.9f,6.7f,17.6f}) drain(f(x,8.47f-.153f*x),f.u,.931f,.049f);
    treeCourt(mapPoint(1416.73f,962.47f),f.u,.942f,.052f);
    fall(mapPoint(1416.73f,962.47f),.052f,3.f,92);
    treeCourt(mapPoint(1383,972),f.u,1.57f,.049f);
    fall(mapPoint(1383,972),.052f,4.f,203);
    for(int j=0;j<3;++j) {
        vec3 color=j==0?vec3(.16f,.38f,.46f):j==1?vec3(.195f,.412f,.203f):vec3(.31f,.312f,.29f);
        kit("bin",xyz(f(5.24f+j*.72f,1.91f),.049f),f.u,color);
    }
}
