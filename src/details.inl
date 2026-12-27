void kit(const char* name,vec3 origin,vec2 u,vec3 paint={.23f,.37f,.43f}) {
    static const StreetKit library;
    const auto& model=library.models.at(name);
    std::vector<vec3> pts;
    pts.reserve(model.points.size());
    for (vec3 p:model.points) pts.push_back(origin+xyz(u*p.x+side(u)*p.y,p.z));
    for (const auto& f:model.faces) {
        vec3 col=f.paint=="paint"?paint:library.colors.at(f.paint);
        tri(pts[f.a],pts[f.c],pts[f.b],col,f.paint=="steel"?Steel:
            f.paint=="paint"?BodyPaint:Plain);
    }
}
// Reusable architectural and landscape details. u is the facade tangent.
// Heights and distances in this file are approximate metres.
static constexpr vec3 enamel{.14f,.25f,.22f}, rubber{.092f,.112f,.112f};
void frameGrid(vec2 c,vec2 u,float width,float bottom,float top,int cols,int rows,float bar=.063f) {
    vec2 v=side(u);
    for(int i=0;i<=cols;++i) {
        vec2 p=c+u*(width*(float(i)/cols-.5f));
        box(p+v*.044f,u,bar,.118f,bottom,top,enamel);
        box(p+v*.108f,u,bar*.47f,.018f,bottom,top,sea);
    }
    for(int j=0;j<=rows;++j) {
        float h=bottom+(top-bottom)*float(j)/rows;
        box(c+v*.03f,u,width,.105f,h-.029f,h+.029f,enamel);
    }
}
void drain(vec2 p,vec2 u,float w,float y) {
    box(p,u,w,.347f,y,y+.013f,{.17f,.18f,.18f});
    for (float d:{-.155f,.155f})
        box(p+side(u)*d,u,w,.034f,y+.013f,y+.028f,alloy,Steel);
    int n=int(w/.064f);
    for (int j=0;j<n;++j)
        box(p+u*(w*((j+.5f)/n-.5f)),u,.032f,.28f,y+.013f,y+.023f,{.38f,.39f,.39f},Steel);
}
void rainpipe(vec2 p,vec2 u,float h) {
    vec2 v=side(u);
    tube(xyz(p,.065f),xyz(p,h),.068f,{.6f,.57f,.51f});
    for(float y=.68f;y<h-.2f;y+=3.15f) {
        tube(xyz(p,y),xyz(p,y+.082f),.088f,{.39f,.38f,.36f});
        box(p-v*.07f,u,.19f,.075f,y+.01f,y+.07f,alloy,Steel);
    }
    tube(xyz(p,h),xyz(p-v*.33f,h+.24f),.069f);
}
void corridorBay(vec2 r,vec2 u,float y,int j,int k) {
    vec2 n=side(u);
    auto at=[&](float x,float d){return r+u*x-n*d;};
    vec2 door=at(-1.15f,.084f);
    box(door,u,1.07f,.094f,y,y+2.47f,enamel);
    box(door-n*.062f,u,.923f,.065f,y+.025f,y+2.18f,{.31f,.33f,.30f});
    glass(door-n*.061f,-u,.89f,y+2.21f,y+2.39f,3,1);
    box(door+u*.32f-n*.112f,u,.052f,.047f,y+.95f,y+1.12f,alloy,Steel);
    box(door+u*.24f-n*.155f,u,.19f,.045f,y+1.07f,y+1.107f,alloy,Steel);
    box(door-n*.11f,u,.32f,.023f,y+1.56f,y+1.69f,sea);
    frameGrid(at(.52f,0),-u,1.64f,y+.95f,y+2.43f,2,2);
    box(at(.52f,.094f),u,1.8f,.26f,y+.88f,y+.95f,china,Mosaic);
    if ((j+k)%3==1) {
        // Outdoor condenser and brackets, mounted under the slab.
        kit("unit",xyz(at(1.39f,.29f),y+2.15f),-u);
        for(float x:{1.08f,1.7f})
            box(at(x,.245f),u,.042f,.49f,y+2.097f,y+2.15f,alloy,Steel);
        tube(xyz(at(1.92f,.18f),y+2.39f),xyz(at(1.92f,.18f),y+2.91f),.029f,china);
        tube(xyz(at(1.92f,.18f),y+2.39f),xyz(at(1.74f,.18f),y+2.39f),.029f,china);
    }
    if(k%5==1) {
        box(at(-.29f,.115f),u,.55f,.24f,y+.65f,y+1.63f,{.77f,.09f,.065f});
        box(at(-.29f,.242f),u,.445f,.023f,y+.74f,y+1.54f,{.36f,.061f,.04f});
        box(at(-.29f,.26f),u,.32f,.021f,y+1.22f,y+1.33f,china);
    }
    if(k%2==0) {
        box(at(.05f,.81f),u,1.16f,.15f,y+2.873f,y+2.971f,alloy);
        box(at(.05f,.81f),u,1.09f,.116f,y+2.847f,y+2.874f,china,Fixture);
    }
}
void galleryCorner(vec2 c,vec2 u,vec2 v,float y) {
    auto corner=[&](int i,float radius) {
        float a=pi*.5f*i/10;
        return c+radius*(u*cosf(a)+v*sinf(a));
    };
    for(int i=0;i<10;++i) {
        vec2 a=corner(i,1.42f),b=corner(i+1,1.42f);
        tri(xyz(c,y),xyz(a,y),xyz(b,y),stone,Paving);
        panel(a,b,y-.14f,y+.96f,sand,StripTile);
        vec2 ai=corner(i,1.25f),bi=corner(i+1,1.25f);
        panel(bi,ai,y,y+.96f,china,Mosaic);
        quad(xyz(ai,y+.96f),xyz(a,y+.96f),xyz(b,y+.96f),xyz(bi,y+.96f),china);
        tube(xyz(a,y+1.18f),xyz(b,y+1.18f),.036f);
        if(i%3==0) tube(xyz(a,y+.93f),xyz(a,y+1.18f),.025f);
    }
}

// A seeded understory follows the existing island. The short path and benches stay open.
void blade(vec3 root,vec3 tip,vec3 across,vec3 col) {
    vec3 bend=glm::mix(root,tip,.58f)+vec3(0,glm::length(tip-root)*.13f,0);
    vec3 normal=glm::normalize(glm::cross(across,tip-root));
    auto leaf=[&](vec3 p,float f) {return Vertex{p,normal,col,{0,f},Blade};};
    Vertex a=leaf(root-across,0),b=leaf(root+across,0),c=leaf(bend+across*.61f,.46f),
           d=leaf(bend-across*.61f,.46f),e=leaf(tip,1);
    data.insert(data.end(),{a,b,c,a,c,d,d,c,e});
}
void islandGarden(vec2 center) {
    std::mt19937 seed(491);
    auto rand01=[&]{return std::generate_canonical<float,24>(seed);};
    for(int i=0;i<18300;++i) {
        vec2 p=direction(rand01()*pi*2.f)*sqrtf(rand01())*19.91f;
        if (fabsf(p.y)<1.16f || p.x>18.87f || (p.y>16.8f && p.x>-8.f && p.x<8.f)) continue;
        float variation=.5f+.25f*sinf(p.x*1.53f)+.25f*cosf(p.y*1.8f);
        vec3 col=glm::mix(vec3(.21f,.33f,.12f),vec3(.56f,.60f,.28f),variation*.69f+.31f*rand01());
        for(int k=0;k<3;++k) {
            vec2 u=direction(rand01()*pi*2.f);
            float h=.066f+rand01()*.155f;
            vec3 base=xyz(center+p+u*.054f,.206f);
            blade(base,base+xyz(u*h*.55f,h),xyz(side(u)*.017f,0),col);
        }
    }
    for(int i=0;i<144;++i) {
        float a=2*pi*i/144;
        vec2 p=center+direction(a)*(18.55f+.55f*rand01());
        if (fabsf(p.y-center.y)<2.1f || p.x-center.x>16.4f || p.y-center.y>12.f) continue;
        for(int k=0;k<11;++k) {
            vec2 d=direction((k+rand01())*.571f);
            vec3 b=xyz(p+d*.24f,.21f);
            vec3 col=glm::mix(vec3(.135f,.315f,.14f),vec3(.52f,.65f,.23f),rand01());
            blade(b,b+xyz(d*(.33f+.42f*rand01()),.22f+.61f*rand01()),xyz(side(d)*.094f,0),col);
        }
    }
    for(float a:{-.75f,.045f,.92f,1.94f,2.75f,3.79f,4.8f}) {
        vec2 u=direction(a),p=center+u*24.2f;
        drain(p,side(u),.92f,.142f);
    }
    vec2 p=center+vec2(25.6f,5.4f);
    disc(p,.416f,.145f,rubber,Plain,36);
    disc(p,.38f,.15f,{.26f,.255f,.24f},Steel,36);
    for(int j=-6;j<=6;++j) {
        float y=j*.049f;
        rect(p+vec2(0,y),east,2*sqrtf(.1156f-y*y),.015f,.156f,rubber);
    }
    // Bicycle parking stripe, street bins and short bollards.
    for(int j=0;j<14;++j) {
        vec2 d=direction(.328f+.032f*j);
        rect(center+d*31.84f,side(d),.94f,.074f,.134f,ivory);
    }
    for(int j=0;j<3;++j) {
        vec3 colors[]={{.14f,.39f,.44f},{.21f,.38f,.22f},{.33f,.32f,.30f}};
        kit("bin",xyz(center+vec2(21.f,-3.2f-.77f*j),.194f),vec2(0,-1),colors[j]);
    }
    for(float y:{-1.25f,1.25f}) {
        vec2 c=center+vec2(22.25f,y);
        tube(xyz(c,.2f),xyz(c,.93f),.082f);
        disc(c,.082f,.93f,alloy,Steel);
        for(float h:{.71f,.81f}) tube(xyz(c,h),xyz(c,h+.045f),.085f,{.71f,.2f,.1f});
    }
}
void scooterExtras(vec2 p,vec2 front,float y,vec3 paint,unsigned type) {
    vec2 u=side(front);
    auto at=[&](float x,float v) {return p+x*front+u*v;};
    vec3 trim{.097f,.106f,.104f};
    // A separate rack, cushion or top case above the pillion seat.
    if(type%5==1 || type%5==2) {
        for(float v:{-.142f,.142f})
            tube(xyz(at(-.58f,v),y+.742f),xyz(at(-.77f,v),y+.921f),.022f,trim);
        if(type%5==1) {
            box(at(-.764f,0),u,.327f,.091f,y+.85f,y+1.019f,trim);
            box(at(-.819f,0),u,.21f,.026f,y+.883f,y+.932f,paint);
        } else {
            box(at(-.722f,0),u,.412f,.391f,y+.823f,y+1.033f,trim);
            box(at(-.722f,0),u,.421f,.398f,y+1.033f,y+1.083f,paint,BodyPaint);
            box(at(-.924f,0),u,.351f,.016f,y+.982f,y+1.018f,{.616f,.095f,.077f});
        }
    }
    if((type>>6)%5<2) {
        // The dome rests on the saddle. A dark half visor faces the handlebar.
        vec2 c=at(-.304f,.036f);
        vec3 shell=(type&8)?china:(type&16)?paint:vec3(.736f,.464f,.149f);
        constexpr int n=10;
        auto point=[&](int k,int band) {
            constexpr float radius[]={.89f,1.f,1.013f,.82f,.49f};
            constexpr float hc[]={.795f,.838f,.935f,1.007f,1.047f};
            float a=k*2*pi/n;
            return xyz(c+radius[band]*(.151f*cosf(a)*front+.132f*sinf(a)*u),y+hc[band]);
        };
        for(int k=0;k<n;++k) {
            for(int j=0;j<4;++j) {
                bool visor=j==1 && (k<=1 || k>=8);
                quad(point(k,j),point(k+1,j),point(k+1,j+1),point(k,j+1),
                     j==0 || visor?trim:shell,visor?Steel:BodyPaint);
            }
            tri(point(k,4),point(k+1,4),xyz(c,y+1.063f),shell,BodyPaint);
        }
    }
    box(at(-.815f,0),u,.187f,.024f,y+.424f,y+.519f,{.753f,.783f,.659f});
}
void parkedScooters(vec2 origin,vec2 u,int count,float h) {
    constexpr vec3 paints[]={{.82f,.785f,.67f},{.14f,.165f,.18f},{.41f,.55f,.58f},{.56f,.14f,.12f},
        {.21f,.28f,.32f},{.562f,.655f,.625f},{.133f,.159f,.164f},{.826f,.838f,.802f},
        {.238f,.322f,.417f},{.593f,.541f,.473f}};
    unsigned seed=address(origin);
    for(int i=0;i<count;++i) {
        unsigned key=stir(seed+1297u*(i+1));
        float t=float(key%191u);
        vec2 p=origin+u*((i-(count-1)*.5f)*1.06f)+side(u)*(.166f*cosf(t*2.f));
        vec2 forward=glm::normalize(side(u)+u*(.31f+.174f*sinf(t*2.6f)));
        if((key>>1)%8==1) forward=-forward;
        auto paint=paints[(key>>11)%10];
        kit("scooter",xyz(p,h),forward,paint);
        scooterExtras(p,forward,h,paint,key);
    }
}
