// Z4 north side. The two stores photographs overlap at the dark, open
// passage. Widths and setbacks are scaled to the existing residential grid.
void shops(const Building& b,bool detail) {
    vec2 u=-b.axis,n=side(u),c=b.center+n*(b.depth*.5f+.12f);
    auto at=[&](float x,float d){return c+u*x+n*d;};
    const vec3 tar{.129f,.136f,.147f},pearl{.933f,.925f,.901f},sienna{.701f,.218f,.132f};
    const vec3 dye{.949f,.681f,.169f},iron{.247f,.223f,.192f};
    struct Front {float x,w; vec3 body;};
    const Front spans[]={{-12.27f,3.84f,{.201f,.172f,.151f}},{-8.21f,4.28f,tar},
                         {-2.95f,6.24f,{.886f,.282f,.145f}},{6.94f,4.18f,tar},
                         {11.34f,4.62f,{.693f,.68f,.64f}}};
    float level=.064f;
    rect(at(-.3f,4.51f),u,37.41f,9.76f,level,{.56f,.372f,.313f},Herringbone);
    box(at(-.23f,.03f),u,28.14f,.99f,2.45f,3.24f,tar);
    for(int i=0;i<5;++i) {
        auto f=spans[i];
        float x=f.x,w=f.w;
        box(at(x,-.646f),u,w,.72f,.016f,2.6f,rubber);
        box(at(x,.36f),u,w-.006f,.64f,2.498f,3.18f,f.body);
        box(at(x,.04f),u,w,.21f,.066f,.152f,stone,Plaster);
        if(i<4) {
            auto start=at(x-w*.5f,.011f),end=at(x+w*.5f,.011f);
            if(detail) {
                panel(start,end,.153f,2.496f,tint,i==2?Retail:Atrium,{w,-1});
                frameGrid(at(x,.026f),u,w-.055f,.156f,2.481f,i==2?6:4,1,.049f);
                for(float s:{-1.f,1.f}) {
                    vec2 p=at(x+s*.128f,.206f);
                    tube(xyz(p,.877f),xyz(p,1.688f),.024f);
                    for(float y:{.901f,1.652f}) tube(xyz(p,y),xyz(p-n*.099f,y),.024f);
                }
            } else glass(at(x,.011f),u,w,.154f,2.49f,5,2);
        } else {
            // White folded steel shutters behind a deep cream fascia.
            box(at(x,.018f),u,w,.165f,.093f,2.49f,{.266f,.281f,.295f},Steel);
            if(detail) for(int j=0;j<=20;++j) {
                vec2 r=at(x+w*(j/20.f-.5f),.117f+.017f*(j%2));
                box(r,u,.116f,.105f,.105f,2.499f,pearl);
            }
            for(float h:{.066f,.884f,1.593f,2.375f}) box(at(x,.171f),u,w,.073f,h,h+.101f,pearl);
            box(at(x,.193f),u,.314f,.125f,.111f,2.501f,pearl);
            box(at(x,.253f),u,.069f,.048f,1.003f,1.252f,alloy,Steel);
        }
        box(at(x-w*.5f,.133f),u,.159f,.483f,0,2.49f,china,Mosaic);
        if(detail){
            box(at(x,.77f),u,w+.028f,.371f,3.167f,3.243f,tint,Steel);
            for(float j:{-.31f,0.f,.31f}) {
                vec2 p=at(x+w*j,.715f);
                tube(xyz(p,3.225f),xyz(p+n*.422f,3.144f),.019f,iron);
                box(p+n*.421f,u,.291f,.171f,3.101f,3.177f,iron);
                box(p+n*.409f,u,.263f,.153f,3.083f,3.105f,china,Fixture);
            }
        }
    }
    sign(at(-12.27f,.727f),u,2.645f,"中大逸仙泉",.361f,spans[0].body,{.912f,.778f,.616f});
    sign(at(-8.21f,.735f),u,2.689f,"中大校园文印中心",.313f,tar,pearl);
    sign(at(-3.917f,.73f),u,2.642f,"铭记优果  UMI",.388f,spans[2].body,pearl);
    sign(at(-1.127f,.726f),u,2.732f,"自选水果  现打果汁",.177f,spans[2].body,pearl);
    sign(at(6.94f,.768f),u,2.894f,"专业洗衣",.243f,tar,pearl);
    sign(at(6.94f,.767f),u,2.571f,"修补衣服  修鞋",.242f,tar,pearl);
    sign(at(11.34f,.727f),u,2.661f,"甜小铺",.412f,pearl,{.491f,.16f,.141f});
    // Maintain a recessed, dark opening between the fruit shop and the tailor.
    box(at(2.465f,-1.332f),u,4.712f,.19f,.074f,2.488f,{.094f,.092f,.087f});
    for(float x:{.172f,4.89f}) box(at(x,-.416f),u,.23f,2.091f,0,2.536f,tar);
    if(!detail) return;
    for(float x:{-5.48f,-4.671f}) for(int j=0;j<8;++j) {
        float h=.098f+.222f*j;
        vec2 q=at(x,.621f+.074f*sinf(j));
        vec3 color=j%4==1?iron:dye;
        box(q,u,.73f,.78f,h,h+.194f,color,Plaster);
        box(q+n*.411f,u,.749f,.044f,h+.136f,h+.206f,color);
        for(int a=-2;a<=2;++a)
            box(q+n*.393f+u*(a*.121f),u,.071f,.014f,h+.047f,h+.085f,iron);
    }
    // Display cases, long handles and two A-boards. Only the legible store
    // names are reproduced, not handwritten offers or exact price lists.
    for(float x:{-.691f,5.494f,8.603f,13.911f}) {
        bool yellow=x>2 && x<9;
        vec3 paper=yellow?dye:pearl,ink=yellow?sienna:tar;
        vec2 q=at(x,x==8.603f?2.75f:.901f);
        for(float s:{-1.f,1.f}) {
            vec2 r=q+u*s*.431f;
            tube(xyz(r+n*.12f,.069f),xyz(r,1.553f),.026f,iron);
            tube(xyz(r-n*.492f,.069f),xyz(r,1.553f),.026f,iron);
        }
        box(q,u,.841f,.117f,.245f,1.691f,iron);
        box(q+n*.067f,u,.775f,.031f,.281f,1.635f,paper);
        sign(q+n*.096f,u,1.363f,yellow?"专业洗衣":x<1?"现打果汁":"甜小铺",.134f,paper,ink);
        for(int i=0;i<6;++i)
            box(q+n*.091f,u,.501f+.121f*cosf(i*1.713f),.019f,.434f+i*.129f,.487f+i*.129f,ink);
    }
    // Perforated baskets and parked vehicles stay in the street-furniture
    // range so the public footpath is not selectable as part of the building.
}
void shopWalk(const Building& b,Path& lights) {
    vec2 u=-b.axis,n=side(u),c=b.center+n*(b.depth*.5f+.12f);
    auto at=[&](float x,float d){return c+u*x+n*d;};
    parkedScooters(at(2.451f,.953f),-u,4,.069f);
    parkedScooters(at(2.76f,3.121f),u,3,.068f);
    parkedScooters(at(-3.21f,3.004f),u,2,.068f);
    for(float x:{-13.414f,7.182f,11.44f}) {
        bike(at(x,3.43f),glm::normalize(n-u*.49f),{.049f,.545f,.639f},.068f);
    }
    for(float x:{-10.76f,3.893f,12.41f}) treeCourt(at(x,6.851f),u,1.06f,.066f);
    for(float x:{-14.85f,6.31f}) {
        vec2 p=at(x,8.431f);
        constexpr vec3 bronze{.196f,.165f,.126f};
        limb(xyz(p,.056f),xyz(p,.823f),.211f,.101f,12,Steel,bronze);
        limb(xyz(p,.813f),xyz(p,4.952f),.102f,.057f,10,Steel,bronze);
        for(float y:{.11f,.632f,.831f,3.837f,4.513f})tube(xyz(p,y),xyz(p,y+.063f),y<.6f?.197f:.13f,bronze);
        for(float sign:{-1.f,1.f}) {
            vec2 tip=p+u*sign*1.054f;
            tube(xyz(p,4.02f),xyz(tip,4.712f),.041f,bronze);
            tube(xyz(p,4.78f),xyz(tip,4.712f),.046f,bronze);
            limb(xyz(tip,4.676f),xyz(tip,4.84f),.192f,.063f,9,Steel,bronze);
            limb(xyz(tip,4.486f),xyz(tip,4.683f),.144f,.153f,9,Lamp,china);
            disc(tip,.147f,4.482f,china,Lamp,10);
            lights.push_back(tip);
        }
    }
    for(float d:{7.944f,8.759f}) rect(at(-1.23f,d),u,29.82f,.097f,.069f,stone,Plaster);
    for(float x:{-11.56f,9.64f}) drain(at(x,6.11f),u,.81f,.069f);
    fall(at(-10.76f,6.851f),.07f,2.37f,131);
    fall(at(3.893f,6.851f),.069f,2.37f,101);
}
