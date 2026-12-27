// The paired white half-round towers and peach tile returns come from
// photos 1–6 in 至善园. Treads and service fittings are parametric estimates.
void stairReturn(vec2 origin,vec2 u,float level,bool detailed,int floor) {
    vec2 v=side(u);
    auto p=[&](float x,float d) {return origin+u*x+v*d;};
    // Two parallel runs, with a short landing and a gap for the inner rail.
    for(float sideSign:{1.f,-1.f}) {
        float y=level+(sideSign>0?.0f:1.575f);
        vec2 a=p(-sideSign*1.315f,(sideSign>0?-.64f:-1.886f));
        auto q=[&](float f,float off){return a+u*(2.63f*f*sideSign)+v*off;};
        vec3 underside{.49f,.47f,.425f};
        quad(xyz(q(0,-.6f),y-.202f),xyz(q(1,-.6f),y+1.372f),
             xyz(q(1,.6f),y+1.372f),xyz(q(0,.6f),y-.202f),underside);
        for(float s:{-.579f,.579f}) {
            auto pt=[&](float f,float dh) {return xyz(q(f,s),y+dh+f*1.575f);};
            quad(pt(0,-.201f),pt(1,-.201f),pt(1,.121f),pt(0,.121f),stone,Plaster);
            if(!detailed) continue;
            for(float t:{0.f,.5f,1.f}) tube(pt(t,.024f),pt(t,.893f),.023f);
            for(float h:{.424f,.87f}) tube(pt(0,h),pt(1,h),.027f);
        }
        if(detailed) {
            for(int i=0;i<9;++i) {
                float h=y+1.575f*(i+1)/9;
                box(q((i+.5f)/9,0),u,.294f,1.16f,h-.204f,h,stone,Plaster);
            }
        }
    }
    box(p(1.83f,-1.25f),u,1.052f,2.44f,level+1.39f,level+1.575f,stone,Plaster);
    box(p(-1.834f,-1.25f),u,1.056f,2.44f,level-.177f,level,stone,Plaster);
    if(!detailed) return;
    box(p(-1.747f,.173f),u,.081f,.061f,level,level+3.12f,china,Mosaic);
    if(floor>0){
        box(p(-1.741f,.211f),u,.291f,.081f,level+1.54f,level+1.897f,sea);
        sign(p(-1.741f,.227f),u,level+1.611f,std::to_string(floor+1),.19f,sea,china);
    }
}
void balconyCheek(const Building& b,vec2 c,vec2 u,float h,float s,int j,bool detail) {
    vec2 normal=side(u);
    auto at=[&](float x,float d){return c+u*x*s+normal*d;};
    vec3 strip={.734f,.549f,.383f};
    auto wall=[&](vec2 a,vec2 z){
        if(s<0) std::swap(a,z);
        panel(a,z,h,h+1.064f,strip,StripTile);
        panel(a,z,h+1.064f,h+2.994f,china,Mosaic);
        panel(a,z,h+2.994f,h+3.145f,stone,Mosaic);
    };
    int steps=detail?8:3;
    vec2 q=at(5.08f,2.815f);
    if(j>0) {
        vec2 inside=at(5.08f,.01f);
        box(at(5.164f,1.39f),u,.16f,2.85f,h,h+1.052f,strip,StripTile);
        if(detail)handrail(inside+normal*.021f,q,h+1.073f,.231f);
    }
    else wall(at(5.08f,.017f),q);
    for(int k=1;k<=steps;++k) {
        float a=k*1.57079633f/steps;
        vec2 z=at(5.79f-.71f*cosf(a),2.815f+.71f*sinf(a));
        wall(q,z);
        q=z;
    }
    wall(q,at(b.depth*.5f,3.525f));
    if(!detail) return;
    if(j) {
        // Tile coping, a second stainless rail, and a shadow gap at the slab.
        box(at(3.736f,.035f),u,2.97f,.24f,h+.912f,h+.977f,china,Mosaic);
        box(at(3.736f,.041f),u,2.97f,.226f,h-.086f,h+.01f,china,Mosaic);
        box(at(3.736f,.01f),u,2.98f,.258f,h-.116f,h-.087f,{.356f,.329f,.282f});
    }
    if(j==0) {
        vec2 p=at(5.076f,1.42f);
        glass(p-u*s*.081f,s*normal,1.96f,h+.861f,h+2.379f,3,2);
        frameGrid(p-u*s*.082f,s*normal,1.93f,h+.861f,h+2.39f,3,2,.042f);
        box(p-u*s*.11f,u,.31f,2.14f,h+.799f,h+.885f,china,Mosaic);
    }
}
void towerEntrance(const Building& b,vec2 c,vec2 u,float hand) {
    vec2 v=side(u);
    auto at=[&](float x,float d){return c+u*x+v*d;};
    vec2 door=at(hand*3.62f,.234f);
    frameGrid(door,u,2.87f,.34f,2.756f,4,1,.087f);
    for(float s:{-1.f,1.f}) {
        vec2 p=door+u*s*.107f+v*.16f;
        tube(xyz(p,1.03f),xyz(p,1.913f),.022f,alloy);
        for(float h:{1.061f,1.854f}) tube(xyz(p,h),xyz(p-v*.141f,h),.018f,alloy);
        box(door+u*s*.738f+v*.012f,u,.372f,.044f,1.71f,2.134f,china);
        for(int i=0;i<4;++i)
            box(door+u*s*.738f+v*.044f,u,.271f,.014f,1.81f+i*.057f,1.827f+i*.057f,tint);
    }
    for(int i=0;i<2;++i) {
        vec2 p=door+v*1.171f+u*(i-.5f)*1.467f;
        disc(p,.142f,2.744f,alloy,Steel,16);
        disc(p,.117f,2.732f,china,Fixture,16);
    }
    box(door+v*1.728f,u,3.7f,.217f,2.701f,2.759f,stone,Plaster);
    box(door+v*1.878f,u,3.31f,.049f,2.911f,3.445f,{.434f,.491f,.473f},Steel);
    box(door+v*1.903f,u,3.26f,.038f,2.935f,3.421f,china,Mosaic);
    // Wall-mounted access control on the open side, behind the round tower.
    vec2 control=at(-hand*4.765f,-.058f);
    box(control,u,.32f,.21f,1.32f,1.91f,sea,Steel);
    box(control+v*.111f,u,.24f,.031f,1.637f,1.856f,rubber);
    box(control+v*.12f,u,.11f,.03f,1.442f,1.498f,{.25f,.77f,.524f},Fixture);
    box(at(-hand*3.63f,.39f),u,2.89f,.108f,2.47f,2.603f,stone,Steel);
    box(at(-hand*3.63f,.393f),u,2.214f,.096f,2.442f,2.471f,china,Fixture);
    if(b.id!="Z1" && b.id!="Z2") return;
    // Keep the porch and stair clear and park parallel to the opposite kerb.
    rect(at(0,2.8f),u,10.16f,5.64f,.061f,stone,Paving);
    for(float x:{-2.718f,2.718f})
        drain(at(x,4.94f),u,.746f,.065f);
    parkedScooters(at(-hand*3.627f,2.808f),hand*u,2,.065f);
    kit("scooter",xyz(at(-hand*1.335f,4.086f),.064f),-v,tint);
    kit("bin",xyz(at(-hand*4.161f,.801f),.066f),u,{.184f,.298f,.291f});
    kit("bin",xyz(at(-hand*3.411f,.801f),.066f),u,{.221f,.259f,.246f});
    vec2 notice=at(-hand*2.011f,2.182f);
    box(notice,u,.691f,.106f,.186f,1.301f,sea,Steel);
    box(notice+v*.06f,u,.597f,.019f,.247f,1.102f,china);
    for(int j=0;j<5;++j)
        box(notice+v*.072f,u,.389f+.041f*cosf(j),.011f,.422f+.089f*j,.457f+.089f*j,tint);
    for(float s:{-.281f,.281f})
        tube(xyz(notice+u*s,.059f),xyz(notice+u*s,.219f),.036f);
}

// Roof silhouettes are approximate. Keep additions within the two wings.
// Service enclosures, coping and vent caps survive the far LOD so that the
// building remains legible in the campus overview.
void roofline(const Building& b,bool close,bool corridor) {
    const float half=b.width*.5f,depth=b.depth*.5f;
    const float inside=corridor?5.2f:4.35f;
    const float top=b.floors*3.15f+(corridor?.16f:.61f);
    const bool pink=b.id[0]=='S';
    const vec3 warm=pink?vec3(.773f,.581f,.54f):vec3(.73f,.635f,.449f);
    float seed=b.center.x*.22f+b.center.y*.17f;
    for(float s:{-1.f,1.f}) {
        vec2 u=b.axis*s,v=side(u);
        float mid=(depth+inside)*.5f;
        auto at=[&](float x,float d){return b.center+x*u+d*v;};
        float shift=cosf(seed+s*2.1f);
        vec3 concrete=vec3(.643f,.627f,.588f)*(.9f+.087f*shift);
        rect(at(0,mid),u,b.width-.4f,depth-inside-.41f,top+.027f,concrete,Roof);
        for(float d:{depth-.12f,inside+.118f}) {
            if(!corridor)
                box(at(0,d),u,b.width,.21f,top-.08f,top+.46f,pink?warm:china,Mosaic);
            box(at(0,d),u,b.width+.092f,.288f,top+.449f,top+.534f,concrete,Plaster);
        }
        for(float t:{-1.f,1.f})
            box(at(t*(half-.137f),mid),u,.24f,depth-inside-.2f,top,top+.513f,concrete,Mosaic);
        float head=half-(5.48f+.91f*shift);
        float height=top+1.98f+.26f*shift;
        box(at(head,mid),u,4.16f,3.28f,top,height,china,Mosaic);
        box(at(head,mid),u,4.31f,3.43f,height-.27f,height,warm,StripTile);
        box(at(head,mid),u,4.57f,3.65f,height,height+.19f,concrete,Roof);
        box(at(head,mid-1.64f),u,1.37f,.126f,top+.054f,height-.27f,tint,Steel);
        box(at(head,mid+1.644f),u,2.23f,.068f,top+.64f,height-.433f,sea,Steel);
        for(int k=0;k<4;++k) {
            float x=half*(.365f-.382f*k)+.6f*shift;
            vec2 p=at(x,inside+1.279f);
            box(p,u,1.01f,1.117f,top+.015f,top+.524f,concrete,Plaster);
            box(p,u,.851f,.861f,top+.518f,top+.749f,tint,Steel);
            box(p,u,1.061f,1.161f,top+.741f,top+.871f,china,Plaster);
        }
        // Seams and an aggregate-coated path to the stair head.
        rect(at(0,mid+.2f),u,b.width-2.f,1.41f,top+.049f,concrete*.799f,Roof);
        if(!close)continue;
        for(float t=-half+4.12f;t<half-1;t+=5.1f)
            rect(at(t,mid),u,.039f,depth-inside-.421f,top+.057f,concrete*.51f,Plaster);
        for(int k=0;k<7;++k) {
            float y=top+.672f+k*.107f;
            box(at(head,mid+1.703f),u,2.24f,.097f,y,y+.042f,alloy,Steel);
        }
        for(float d:{depth-1.02f,depth-1.32f}) {
            tube(xyz(at(-half+1.3f,d),top+.241f),xyz(at(half-1.43f,d),top+.241f),.068f,alloy);
            for(float x=-half+1.7f;x<half-1.55f;x+=4.73f)
                box(at(x,d),u,.129f,.196f,top+.02f,top+.207f,concrete,Plaster);
        }
        auto run=at(head-2.177f,mid+.723f);
        tube(xyz(run,top+.25f),xyz(run,height),.074f,alloy);
        tube(xyz(run,top+.241f),xyz(at(head-2.177f,depth-1.02f),top+.241f),.074f,alloy);
        // A few light roof vents, spaced by the bay grid rather than by a texture.
        for(int j=0;j<int(b.width/7.2f);++j) {
            vec2 p=at(-half+3.4f+j*7.2f,depth-2.29f);
            limb(xyz(p,top),xyz(p,top+.663f),.094f,.094f,7,Steel,alloy);
            limb(xyz(p,top+.618f),xyz(p,top+.73f),.163f,.061f,8,Steel,china);
            disc(p,.063f,top+.731f,alloy,Steel,8);
        }
    }
}
