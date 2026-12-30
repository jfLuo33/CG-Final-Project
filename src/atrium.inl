// Field set 3. A common courtyard kit, fitted between the existing end galleries.
// Compact wings keep their own elevations. Only the documented court gets
// full-detail parking and the photographed upper-floor door.
void courtKit(const Building& b,float gap,float inset,bool detail) {
    const float length=b.width-2*inset;
    const vec2 u=b.axis,n=side(u);
    const bool sample=b.id=="Z1";
    vec3 yellow{.84f,.683f,.368f};
    rect(b.center,u,length+.25f,gap*2,.074f,{.672f,.374f,.349f},Herringbone);
    for(float s:{-1.f,1.f}) {
        vec2 q=b.point(length*.222f*s,0);
        int seed=s<0?4:6;
        int start=size();
        palm(q,seed,detail && sample);
        // Slimmer, shorter trees than the palms on the central avenue.
        for(int j=start;j<size();++j) {
            auto& p=data[j].pos;
            p=xyz(q+(xz(p)-q)*.721f,.082f+(p.y-.22f)*(.68f+.057f*s));
        }
        rect(q,u,1.49f,1.49f,.086f,{.292f,.188f,.125f});
        for(vec2 a:{u,-u,n,-n})
            box(q+side(a)*.789f,a,1.664f,.098f,.076f,.138f,stone,Plaster);
        if(!detail) continue;
        rect(b.point(0,s*(gap-.26f)),u,length,.501f,.081f,stone,Plaster);
        rect(b.point(0,s*(gap-.589f)),u,length,.153f,.089f,yellow);
        for(float x:{.046f,.436f})
            rect(b.point(length*x*s,0),u,.161f,2*gap-1.24f,.087f,yellow);
        for(int i=-2;i<=2;++i) {
            vec2 p=b.point(i*length*.215f,s*(gap-.265f));
            rect(p,u,.59f,.414f,.094f,rubber);
            for(int k=-4;k<=4;++k) rect(p+u*(k*.064f),u,.021f,.397f,.098f,alloy,Steel);
        }
    }
}
void openParking(const Building& b,vec2 u,float mid,float half,bool detail) {
    vec2 n=side(u);
    auto at=[&](float x,float d){return b.center+u*x+n*d;};
    rect(at(0,mid),u,half*2,7.66f,.173f,stone,Plaster);
    for(int i=-4;i<=4;++i) {
        float x=i*half*.228f;
        box(at(x,mid),u,.59f,.59f,.16f,3.16f,china,Mosaic);
        box(at(x,mid),u,.45f,7.92f,2.72f,3.15f,china,Plaster);
        if(!detail) continue;
        box(at(x+1.63f,mid-2.45f),u,1.33f,.13f,2.816f,2.907f,china,Fixture);
        if(i==0 || i==4) continue;
        if(b.id=="Z1") {
            // Keep the central crossing and the gallery edge clear.
            rect(at(x+3.f,mid-1.64f),u,5.7f,.052f,.18f,china);
            for(int k=0;k<=5;++k)
                rect(at(x+.26f+k*1.096f,mid+.488f),n,4.28f,.042f,.18f,china);
        }
        parkedScooters(at(x+2.97f,mid+1.86f),u,5,.175f);
        if(b.id=="Z1") for(int k=0;k<4;++k) {
            vec2 q=at(x+1.48f+1.04f*k,mid-.43f);
            bike(q,glm::normalize(n+u*(.13f*sinf(k+x))),k%2?tint:sea,.177f,false);
        }
    }
    if(detail) for(int k=0;k<3;++k) {
        vec2 p=at(0,mid-2.54f-.27f*k);
        tube(xyz(p-u*half,2.56f),xyz(p+u*half,2.56f),k==0?.085f:.046f,k==0?clay:alloy);
    }
}
// Field set 3, 7931 at 23–25 s and 32bd at 4–9 s. These bays take
// the place of the repeated dorm doors, facing the open courtyard.
void courtServiceBay(vec2 wall,vec2 u,float y,int level,float width,int bay) {
    vec2 n=side(u);
    auto at=[&](float x,float d){return wall+u*x+n*d;};
    if(bay==1) {
        const vec3 steel{.61f,.604f,.572f};
        box(at(0,.018f),u,width-.024f,.092f,y,y+2.986f,china,Plaster);
        box(at(0,.079f),u,1.65f,.068f,y,y+2.377f,alloy,Steel);
        box(at(0,.12f),u,1.419f,.032f,y,y+2.222f,rubber);
        for(float s:{-1.f,1.f}) {
            box(at(.351f*s,.143f),u,.688f,.042f,y+.023f,y+2.21f,steel,Steel);
            box(at(.758f*s,.165f),u,.105f,.061f,y,y+2.349f,alloy,Steel);
        }
        box(at(0,.19f),u,1.51f,.138f,y+.002f,y+.022f,alloy,Steel);
        box(at(-1.024f,.084f),u,.154f,.052f,y+1.06f,y+1.582f,alloy,Steel);
        box(at(-1.024f,.119f),u,.113f,.021f,y+1.402f,y+1.538f,rubber);
        for(int j=0;j<2;++j)
            box(at(-1.024f,.122f),u,.061f,.023f,y+1.129f+.131f*j,y+1.19f+.131f*j,
                j?vec3(.31f,.72f,.93f):china,j?Fixture:Steel);
        sign(at(-1.196f,.095f),u,y+1.781f,std::to_string(level+1)+"F",.173f,sea,china);
        vec2 pier=at(width*.5f-.223f,.206f);
        limb(xyz(pier,y),xyz(pier,y+2.99f),.196f,.196f,16,Mosaic,china);
        box(at(0,.596f),u,1.11f,.242f,y+2.924f,y+2.981f,china,Fixture);
    } else {
        float w=width-.098f;
        if(bay==2) {
            box(at(-1.354f,.02f),u,1.318f,.119f,y,y+2.604f,enamel);
            glass(at(-1.354f,.092f),u,1.122f,y+.184f,y+2.51f,2,2);
            frameGrid(at(-1.354f,.095f),u,1.122f,y+.184f,y+2.51f,2,2,.039f);
            sign(at(-1.353f,.057f),u,y+2.634f,"文化室",.15f,sea,china);
            w-=1.411f;
        }
        float x=bay==2?.7055f:0.f;
        glass(at(x,.025f),u,w,y+.903f,y+2.568f,4,2);
        frameGrid(at(x,.028f),u,w,y+.903f,y+2.568f,4,2,.054f);
        for(int j=0;j<16;++j)
            box(at(x+w*((j+.5f)/16.f-.5f),.123f),u,.014f,.022f,y+.9f,y+2.57f,sea,Steel);
        box(at(x,.072f),u,w+.036f,.232f,y+.823f,y+.906f,enamel);
    }
}
void innerDoor(vec2 p,vec2 u,float y,bool ornate) {
    vec2 n=side(u);
    vec3 wood{.505f,.245f,.156f},edge{.302f,.144f,.098f};
    box(p,u,1.09f,.113f,y,y+2.61f,edge);
    box(p-n*.067f,u,.943f,.043f,y+.02f,y+2.105f,wood);
    box(p-n*.073f,u,.916f,.027f,y+2.219f,y+2.52f,{.55f,.61f,.557f},Frost);
    box(p-n*.102f-u*.34f,u,.067f,.045f,y+.854f,y+1.128f,alloy,Steel);
    box(p-n*.149f-u*.27f,u,.186f,.06f,y+1.009f,y+1.049f,alloy,Steel);
    if(!ornate) return;
    for(float s:{-1.f,1.f}) {
        box(p+u*.368f*s-n*.094f,u,.025f,.018f,y+.208f,y+1.71f,edge);
        box(p+u*.771f*s-n*.048f,u,.374f,.128f,y+1.924f,y+2.369f,enamel);
        for(int j=0;j<6;++j)
            box(p+u*.771f*s-n*.121f,u,.349f,.046f,y+1.951f+j*.067f,y+1.974f+j*.067f,tint);
    }
    auto crest=[&](int j) {
        float t=(j-6)/6.f;
        return xyz(p+u*(.368f*t)-n*.094f,y+1.71f+.14f*(1-t*t));
    };
    for(int j=0;j<12;++j) tube(crest(j),crest(j+1),.013f,edge);
    box(p-n*.094f,u,.736f,.018f,y+.201f,y+.231f,edge);
}
