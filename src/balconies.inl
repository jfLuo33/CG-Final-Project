// Local, seeded variation for the residential balconies. Nothing is placed on
// exterior walkways. The suspended line sits within the recess behind the rail.
static unsigned stir(unsigned h) {
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}
static unsigned address(vec2 p) {
    return stir(unsigned(int(p.x*93.7f))*0x9e3779b1u ^ unsigned(int(p.y*113.2f)));
}
void dryingRack(vec2 center,vec2 u,float y,float pitch,int floor) {
    constexpr vec3 fabrics[]={
        {.825f,.798f,.72f},{.307f,.383f,.479f},{.217f,.264f,.296f},{.635f,.699f,.736f},
        {.833f,.831f,.81f},{.665f,.455f,.392f},{.298f,.412f,.437f},{.588f,.602f,.589f},
        {.294f,.25f,.282f},{.769f,.69f,.649f},{.488f,.538f,.635f},{.892f,.868f,.8f}};
    unsigned seed=stir(address(center)^unsigned(floor));
    if(seed%12u>=7u) return;
    const float height=y+2.59f+.096f*cosf(float(seed%71));
    const int count=1+int((seed>>8)%3u);
    vec2 n=side(u);
    // Two small straps and a round-ended rail. Flattened straps keep the
    // geometry budget independent of window count in the distant LOD.
    float span=std::min(1.21f,pitch*.323f);
    for(float x:{-span,span}) {
        vec2 p=center+x*u;
        panel(p-u*.019f,p+u*.019f,height,y+3.f,alloy,Steel);
    }
    panel(center-span*u,center+span*u,height-.014f,height+.014f,alloy,Steel);
    for(int j=0;j<count;++j) {
        unsigned key=stir(seed+4231u*(1+j));
        float t=float(key%201u)*.01f-1;
        vec2 c=center+u*((j-.5f*(count-1))*.646f+t*.063f);
        vec2 a=glm::normalize(u+n*(t*.52f)),b=side(a);
        float w=.225f+.021f*t;
        vec3 cloth=fabrics[(key>>7)%12u];
        int kind=(key>>4)%5u;
        float fall=(kind==0?1.215f:kind==1?1.08f:.711f)+.109f*t;
        float top=height-(kind==0?0:.186f);
        if(kind) {
            vec3 apex=xyz(c,height),left=xyz(c-a*w,top),right=xyz(c+a*w,top);
            quad(left,apex,apex-vec3(0,.018f,0),left-vec3(0,.018f,0),stone,Steel);
            quad(apex,right,right-vec3(0,.018f,0),apex-vec3(0,.018f,0),stone,Steel);
        }
        auto drape=[&](float x,float f) {
            float crease=.021f*cosf(x*7.31f+t*3.2f)+.013f*sinf(11*x+f*.7f);
            return xyz(c+a*(x*w*(1+.094f*f)+t*.05f*f)+b*(crease+f*t*.042f),
                       top-f*fall-.022f*sinf(x*2.9f+3*t)*f);
        };
        for(int i=0;i<6;++i) {
            float l=i/3.f-1,r=(i+1)/3.f-1;
            if(kind==1) {
                // Split below the waist into two legs.
                quad(drape(l,.227f),drape(r,.227f),drape(r,0),drape(l,0),cloth);
                quad(drape(l+(i==3?.113f:0),1),drape(r-(i==2?.113f:0),1),
                     drape(r,.227f),drape(l,.227f),cloth);
            } else {
                quad(drape(l,1),drape(r,1),drape(r,0),drape(l,0),cloth);
                if(!kind) {
                    vec3 offset=xyz(b*.007f,0);
                    quad(drape(l,.867f)+offset,drape(r,.867f)+offset,
                         drape(r,.827f)+offset,drape(l,.827f)+offset,cloth*.62f);
                }
            }
        }
        if(kind>=2) for(float s:{-1.f,1.f}) {
            vec3 edge=drape(s,0);
            vec3 cuff=edge+xyz(s*a*.122f+b*.057f,kind==2?-.345f:-.167f);
            quad(drape(s,.31f),cuff+xyz(a*(-s*.066f),-.092f),cuff,edge,cloth*.94f);
            tri(edge,drape(0,0),xyz(c+s*a*.071f,top+.105f),cloth);
        }
    }
}
