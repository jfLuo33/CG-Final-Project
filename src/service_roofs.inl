// Set-back services over the clinic and the retail wing are inferred. They
// share the same pitch and materials as their respective lower volumes.
void roofPlant(vec2 p, vec2 u, float y, int count, bool detail) {
    vec2 v=side(u);
    auto at=[&](float x,float z){return p+x*u+z*v;};
    box(p,u,2.05f*count+.13f,2.07f,y,y+.216f,stone*.743f,Plaster);
    for(int j=0;j<count;++j) {
        float x=(j-(count-1)*.5f)*2.05f;
        auto c=at(x,0);
        box(c,u,1.82f,1.78f,y+.213f,y+1.332f,alloy,Steel);
        box(c,u,1.87f,1.84f,y+1.33f,y+1.414f,china);
        disc(c,.696f,y+1.418f,window,Steel,detail?21:9);
        if(!detail)continue;
        disc(c,.19f,y+1.427f,alloy,Steel,12);
        for(int k=-6;k<=6;++k) {
            float t=.097f*k;
            box(at(x,t),u,2*sqrtf(.455f-t*t),.013f,y+1.429f,y+1.448f,alloy,Steel);
        }
        box(at(x,.894f),u,1.48f,.045f,y+.452f,y+1.126f,tint,Steel);
        for(int i=0;i<6;++i)
            box(at(x,.924f),u,1.528f,.073f,y+.445f+i*.131f,y+.489f+i*.131f,china);
        tube(xyz(at(x,-.81f),y+.541f),xyz(at(x,-1.562f),y+.541f),.067f);
    }
    box(at(0,-1.504f),u,2.05f*count,.461f,y+.335f,y+.709f,alloy,Steel);
    for(float sideSign:{-.42f,.42f})
        box(at(sideSign*2.05f*count,-1.504f),u,.353f,.527f,y,y+.35f,stone,Plaster);
}
void roofHatch(vec2 p,vec2 u,float y,vec3 tone,bool detail) {
    vec2 v=side(u);
    auto at=[&](float x,float z){return p+x*u+z*v;};
    box(p,u,6.45f,4.42f,y,y+2.44f,tone,StripTile);
    box(p,u,6.79f,4.73f,y+2.431f,y+2.624f,china,Mosaic);
    rect(p,u,6.48f,4.48f,y+2.633f,stone*.91f,Roof);
    box(at(1.74f,2.227f),u,1.411f,.117f,y+.009f,y+2.17f,sea,Steel);
    box(at(-1.334f,2.243f),u,2.27f,.093f,y+.737f,y+1.82f,tint,Steel);
    if(detail) {
        box(at(1.732f,2.516f),u,1.98f,.724f,y+2.16f,y+2.28f,alloy,Steel);
        for(int i=0;i<9;++i)
            box(at(-1.334f,2.316f),u,2.279f,.116f,y+.757f+i*.12f,y+.797f+i*.12f,alloy,Steel);
        for(float x:{-2.75f,-2.26f}) tube(xyz(at(x,-2.47f),y+.14f),xyz(at(x,-2.47f),y+2.96f),.029f);
        for(int i=1;i<=9;++i)
            tube(xyz(at(-2.75f,-2.47f),y+.31f*i),xyz(at(-2.26f,-2.47f),y+.31f*i),.024f);
        for(int i=0;i<=7;++i) rect(at(1.74f,2.67f+.581f*i),u,1.369f,.562f,y+.028f,stone*.728f,Paving);
    }
}
void serviceTop(const Building& b,bool detail) {
    auto u=b.axis,v=side(u);
    auto p=[&](float x,float z){return b.point(x,z);};
    constexpr float h=12.7f;
    float w=b.width,d=b.depth;
    for(float s:{-1.f,1.f}) {
        box(p(0,s*(d*.5f-.123f)),u,w,.265f,h-.021f,h+.492f,china,Mosaic);
        box(p(s*(w*.5f-.119f),0),v,d,.272f,h-.021f,h+.494f,china,Mosaic);
        box(p(0,s*(d*.5f-.123f)),u,w+.082f,.341f,h+.49f,h+.565f,alloy,Plaster);
        box(p(s*(w*.5f-.119f),0),v,d+.042f,.347f,h+.492f,h+.571f,alloy,Plaster);
        roofHatch(p(s*35.6f,-4.51f),u,h,{.732f,.626f,.446f},detail);
        roofPlant(p(s*25.2f,6.36f),u,h,s>0?6:4,detail);
    }
    rect(p(0,1.14f),u,77,1.83f,h+.017f,stone*.721f,Roof);
    box(p(-2.68f,-5.93f),u,19.81f,3.193f,h+.012f,h+.58f,china,Mosaic);
    for(int i=0;i<13;++i) {
        float x=-2.68f+(i-6)*1.51f;
        box(p(x,-5.93f),u,1.457f,3.09f,h+.573f,h+.691f,{.47f,.589f,.588f},Frost);
    }
    box(p(0,4.07f),u,64.93f,.768f,h+.23f,h+.731f,alloy,Steel);
    for(int i=-7;i<=7;++i)
        box(p(i*4.57f,4.07f),u,.222f,.85f,h,h+.781f,stone,Plaster);
    if(!detail)return;
    for(int k=-9;k<=9;++k)
        rect(p(k*4.604f,0),v,d-.47f,.057f,h+.039f,tint);
    for(int k=-2;k<=2;++k) {
        vec2 c=p(6.26f*k,-12.48f);
        box(c,u,1.05f,1.111f,h,h+.476f,china,Plaster);
        limb(xyz(c,h+.477f),xyz(c,h+.783f),.421f,.421f,14,Steel,tint);
        limb(xyz(c,h+.781f),xyz(c,h+.909f),.52f,.182f,14,Steel,alloy);
        disc(c,.184f,h+.908f,alloy,Steel,12);
    }
}
