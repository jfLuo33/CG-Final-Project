// Mingde ground floors from the three labelled shop photographs. Their width
// follows the dorm grid. The long side facing the canteen is a placement estimate.
void mingdeShop(const Building& b,bool high) {
    const bool family=b.id=="M2", repair=b.id=="M12";
    const float d=b.depth*.5f,bay=b.width/int(b.width/4.1f);
    vec2 u=b.axis,n=side(u);
    auto at=[&](float x,float z) { return b.point(x,d+z); };
    constexpr vec3 white{.965f,.973f,.958f},red{.78f,.074f,.121f},wine{.63f,.074f,.168f};
    constexpr vec3 blue{.07f,.286f,.59f},aqua{.026f,.655f,.74f},jade{.056f,.524f,.308f};
    constexpr vec3 tile{.845f,.738f,.447f};
    const float apron=.093f;
    // Glazing is set behind the outside face of the piers. Extend the slab
    // to form a shallow canopy, giving the light boxes real depth at the sides.
    auto storefront=[&](float x,float span,bool entry) {
        box(at(x,-.87f),u,span-.25f,1.67f,.18f,3.15f,enamel);
        if(high && !repair) {
            vec2 a=at(x,-.025f),t=u*(span-.37f)*.5f;
            panel(a-t,a+t,.23f,2.58f,tint,family || (x>=0 && x<1.1f*bay)?Retail:Atrium,{span-.37f,-1});
        } else glass(at(x,-.025f),u,span-.37f,.23f,2.58f,4,1);
        box(at(x,.255f),u,span,.66f,2.994f,3.145f,china,Mosaic);
        if(!high) return;
        frameGrid(at(x,-.015f),u,span-.39f,.23f,2.55f,4,1,.048f);
        if(entry) {
            for(float s:{-1.f,1.f}) {
                vec2 p=at(x+s*.135f,.16f);
                tube(xyz(p,.87f),xyz(p,1.53f),.023f);
                for(float height:{.9f,1.5f})
                    tube(xyz(p,height),xyz(p-n*.12f,height),.018f);
            }
        }
        box(at(x,.245f),u,span-.39f,.15f,2.33f,2.384f,white,Fixture);
    };
    auto rack=[&](float x,float z,float floor) {
        // The old shop display, now placed by the matching shop windows.
        vec2 p=at(x,z);
        box(p,u,1.20f,.19f,floor,floor+1.59f,sea,Steel);
        const vec3 stock[]={ivory,sea,clay,sand,jade,white,red,blue};
        for(int j=0;j<4;++j) {
            float y=floor+.09f+j*.35f;
            box(p+n*.21f,u,1.2f,.38f,y,y+.05f,china);
            for(int k=-3;k<=3;++k)
                box(p+u*(k*.16f)+n*.23f,u,.139f,.21f,y+.05f,y+.29f,stock[(k+4+j*3)%8]);
        }
    };
    auto cycles=[&](float x,float z,int count) {
        int first=size();
        for(int i=0;i<count;++i)
            bike(at(x+(i-(count-1)*.5f)*.79f,z+.105f*sinf(i*5.f)),
                 glm::normalize(-n+u*(.29f+.08f*cosf(i*4.f))),{.069f,.57f,.761f});
        for(int i=first;i<size();++i) data[i].pos.y+=apron-.027f;
    };
    auto badge=[&](float x,float z,float y,float r,vec3 color) {
        auto point=[&](int k) {
            return xyz(at(x+r*cosf(k*pi/12),z),y+r*sinf(k*pi/12));
        };
        for(int k=0;k<24;++k) tri(xyz(at(x,z),y),point(k),point(k+1),color);
    };
    if(repair) {
        // Rebuild both ground-floor cores on either side of the through bay.
        // The two slab edges line up with the piers in residence().
        float wingDepth=d-4.35f,halfOpening=bay*.5f,halfWidth=b.width*.5f-.23f;
        for(float sideSign:{-1.f,1.f}) {
            float z=sideSign*(d-wingDepth*.5f);
            for(float signX:{-1.f,1.f})
                box(b.point(signX*(halfOpening+halfWidth)*.5f,z),u,
                    halfWidth-halfOpening,wingDepth-3.32f,.18f,3.15f,tile,StripTile);
            box(b.point(0,sideSign*(d-.09f)),u,bay+.27f,.58f,2.85f,3.38f,china,Mosaic);
            // Continue the passage floor through the open courtyard.
            vec2 f=b.point(0,sideSign*d),outward=n*sideSign;
            vec2 left=f-u*(sideSign*1.54f),right=f+u*(sideSign*1.54f);
            quad(xyz(left+outward*1.06f,apron+.004f),xyz(right+outward*1.06f,apron+.004f),
                 xyz(right,.186f),xyz(left,.186f),stone,Plaster);
        }
        box(b.center,u,bay,8.71f,0,.177f,stone,Paving);
        rect(at(3.1f,4.62f),u,29.5f,9.24f,apron,terracotta,WalkBrick);
        storefront(bay,bay,true);
        box(at(bay,.23f),u,bay-.35f,.4f,1.58f,3.098f,white);
        sign(at(bay+.47f,.46f),u,1.99f,"台铃",.747f,white,{.53f,.05f,.067f});
        // Red open shield with a central T-shaped stem.
        float logo=bay-.98f;
        for(float s:{-1.f,1.f}) {
            auto mark=[&](float x,float h){return xyz(at(logo+s*x,.48f),h);};
            for(int k=0;k<6;++k) {
                auto arc=[&](float t){return mark(.37f*sinf(t*1.42f),2.f+.51f*t);};
                tube(arc(k/6.f),arc((k+1)/6.f),.044f,wine);
            }
            tube(mark(.32f,2.605f),mark(0,2.653f),.053f,wine);
        }
        box(at(logo,.484f),u,.097f,.064f,2.157f,2.657f,wine);
        for(int i=2;i<=4;++i) {
            float x=bay*i;
            box(at(x,-.785f),u,bay-.3f,1.76f,.18f,3.15f,{.79f,.66f,.49f},StripTile);
            glass(at(x,.115f),u,2.61f,.93f,2.64f,3,1);
            box(at(x,.16f),u,2.78f,.24f,.825f,.921f,sand,StripTile);
            if(!high) continue;
            frameGrid(at(x,.143f),u,2.62f,.92f,2.66f,14,2,.028f);
            kit("unit",xyz(at(x-.72f,.424f),.151f),u);
            box(at(x-.72f,.424f),u,.88f,.43f,apron,.15f,stone);
        }
        vec2 palmBase=at(7.19f,5.46f);
        disc(palmBase,.73f,apron+.005f,green,Grass,24);
        limb(xyz(palmBase,apron),xyz(palmBase,.29f),.55f,.547f,12,Plaster,stone);
        palm(palmBase,3,high);
        if(!high) return;
        for(float signZ:{-1.f,1.f}) {
            vec2 p=b.point(0,signZ*(d-3.4f));
            box(p,u,1.16f,.18f,3.07f,3.14f,white,Fixture);
        }
        for(int i=0;i<3;++i) {
            float y=.18f+.43f*i;
            box(at(-1.49f,-2.31f),u,.76f,.64f,y,y+.43f,{.64f,.475f,.324f});
            box(at(-1.49f,-1.982f),u,.084f,.019f,y,y+.43f,sand);
            box(at(-1.47f,-3.f-i*.34f),u,.6f,.18f,.18f,.98f+i*.24f,stone);
        }
        kit("scooter",xyz(at(1.25f,-1.96f),.18f),n,tint);
        for(float x:{bay-.97f,bay+.98f}) {
            box(at(x,.155f),u,1.41f,.18f,.158f,1.48f,enamel);
            for(int j=0;j<3;++j) {
                float h=.26f+j*.389f;
                box(at(x,.35f),u,1.4f,.36f,h,h+.045f,stone);
                for(int k=-2;k<=2;++k)
                    box(at(x+k*.261f,.34f),u,.2f,.21f,h+.045f,h+.244f,k%2?sand:tint);
            }
        }
        parkedScooters(at(-4.01f,3.05f),-u,5,apron);
        parkedScooters(at(4.15f,2.27f),-u,5,apron);
        parkedScooters(at(3.69f,5.27f),u,5,apron);
        parkedScooters(at(10.43f,4.69f),-u,4,apron);
        cycles(13.95f,4.48f,3);
        return;
    }
    if(family) {
        rect(at(0,2.34f),u,31.f,4.68f,apron,{.612f,.493f,.41f},WalkBrick);
        for(int k=-3;k<3;++k) {
            float x=(k+.5f)*bay;
            storefront(x,bay,k==0 || k==-2);
            if(high) box(at(x,.114f),u,bay-.32f,.033f,1.01f,1.079f,jade);
        }
        // The lit strip continues behind two separate bilingual shop signs.
        box(at(0,.416f),u,6*bay,.39f,2.43f,3.194f,white);
        for(int k=0;k<2;++k) {
            float x=(k-.5f)*2*bay+bay;
            box(at(x,.634f),u,2*bay-.025f,.055f,2.45f,3.191f,white);
            box(at(x,.673f),u,2*bay-.025f,.031f,3.086f,3.191f,jade);
            box(at(x,.673f),u,2*bay-.025f,.031f,2.45f,2.479f,blue);
            sign(at(x,.691f),u,2.574f,"全家 FamilyMart",.408f,white,blue);
        }
        // The opposite verge bends around a paved corner. Build only the
        // visible return, without inferring another street across the lawn.
        auto edge=[&](int i) {
            const float angle=(i/12.f)*pi*.5f;
            return at(-1.94f-4.1f*cosf(angle),17.44f-4.1f*sinf(angle));
        };
        for(int i=0;i<12;++i) {
            vec2 a=edge(i),c=edge(i+1);
            tri(xyz(at(-6.04f,13.34f),.054f),xyz(a,.054f),xyz(c,.054f),stone,Plaster);
            box((a+c)*.5f,glm::normalize(c-a),glm::length(c-a)-.005f,.25f,0,.164f,stone,Plaster);
        }
        for(int i=0;i<20;++i)
            box(edge(12)+u*((i+.5f)*.647f),u,.641f,.25f,0,.164f,stone,Plaster);
        if(!high) return;
        std::mt19937 grass(217);
        auto random=[&](){return std::generate_canonical<float,24>(grass);};
        for(int i=0;i<600;++i) {
            float x=-5.84f+15.8f*random(),z=13.5f+4.12f*random();
            if(x<-1.94f && glm::distance(at(x,z),at(-1.94f,17.44f))>3.95f) continue;
            vec3 root=xyz(at(x,z),0);
            for(int j=0;j<3;++j) {
                vec2 drift=direction(2*pi*random());
                blade(root,root+xyz(drift*.11f,.084f+random()*.21f),
                      xyz(side(drift)*.017f,0),vec3(.48f,.611f,.282f)*(.8f+random()*.35f));
            }
        }
        for(float x:{-10.13f,-.78f,5.62f,10.16f}) rack(x,.29f,apron);
        parkedScooters(at(-10.38f,2.85f),-u,6,apron);
        cycles(-3.54f,2.9f,8);
        parkedScooters(at(5.97f,3.01f),u,4,apron);
        cycles(11.62f,2.92f,7);
        kit("unit",xyz(at(13.96f,.46f),apron),u);
        return;
    }

    // M9, left to right: coffee counter, Tianfu, airline bakery.
    // The wider middle shop has a red fascia with rounded ends.
    for(int k=-1;k<=2;++k) storefront(k*bay,bay,k>=0);
    const float start=-1.5f*bay,coffee=bay,market=bay*1.54f,bakery=3*bay-market;
    const float c=start+coffee*.5f,t=start+coffee+market*.5f,a=start+coffee+market+bakery*.5f;
    box(at(c,.41f),u,coffee,.52f,2.365f,3.19f,red);
    sign(at(c-.5f,.698f),u,2.497f,"幸运咖",.583f,red,white);
    sign(at(c+.96f,.698f),u,2.662f,"现磨",.26f,red,white);
    sign(at(c+.96f,.698f),u,2.36f,"咖啡",.26f,red,white);
    box(at(t,.44f),u,market,.48f,2.358f,3.201f,white);
    box(at(t,.655f),u,market-.81f,.16f,2.462f,3.098f,wine);
    for(float s:{-1.f,1.f}) badge(t+s*(market*.5f-.405f),.733f,2.78f,.318f,wine);
    badge(t-.839f,.749f,2.78f,.314f,white);
    sign(at(t+.62f,.752f),u,2.567f,"天福  Tianfu",.42f,wine,white);
    box(at(a,.39f),u,bakery,.55f,2.353f,3.194f,white);
    box(at(a,.681f),u,bakery-.36f,.113f,2.373f,2.456f,aqua);
    badge(a-1.61f,.686f,2.799f,.211f,aqua);
    badge(a-1.61f,.696f,2.799f,.11f,red);
    sign(at(a-.31f,.675f),u,2.579f,"南航空厨",.413f,white,blue);
    rect(at(1.2f,4.48f),u,25.38f,8.96f,apron,high?vec3(.31f,.28f,.265f):vec3(.674f,.54f,.47f));
    if(!high) return;
    for(int i=-27;i<27;++i) for(int j=0;j<19;++j) {
        float value=.96f+.043f*sinf(2.41f*i+5.85f*j);
        rect(at(1.2f+.47f*(i+.5f),.47f*(j+.5f)),u,.464f,.464f,apron+.004f,
             vec3(.689f,.555f,.485f)*value);
    }
    rect(at(2.72f,5.74f),n,6.38f,.83f,apron+.009f,stone);
    drain(at(2.72f,5.74f),n,6.38f,apron+.01f);
    // Stylized cup and house symbols; the small-print posters are omitted.
    box(at(c+1.679f,.692f),u,.296f,.074f,2.519f,2.922f,white);
    box(at(c+1.679f,.702f),u,.373f,.084f,2.917f,2.978f,white);
    box(at(c+1.679f,.752f),u,.301f,.046f,2.711f,2.793f,wine);
    for(float s:{-1.f,1.f}) {
        tube(xyz(at(t-.839f,.771f),2.98f),xyz(at(t-.839f+s*.196f,.771f),2.805f),.038f,wine);
        box(at(t-.839f+s*.115f,.772f),u,.058f,.045f,2.607f,2.883f,wine);
    }
    box(at(c,.39f),u,coffee-.43f,.62f,apron,1.05f,sand,StripTile);
    box(at(c,.43f),u,coffee-.38f,.74f,1.05f,1.13f,china);
    for(int i=-1;i<=1;++i)
        box(at(c+i*1.13f,.133f),u,1.06f,.049f,1.73f,2.28f,ivory,Fixture);
    for(float s:{-1.f,1.f}) rack(t+s*(market*.5f-.71f),.3f,apron);
    sign(at(t-.851f,.26f),u,1.81f,"6元",.345f,wine,ivory);
    for(int i=0;i<11;++i) {
        float x=-9.35f+2.04f*i;
        if(i==7) continue;
        box(at(x,2.513f),u,.347f,.229f,apron,1.37f,white);
        box(at(x,2.513f),u,.359f,.242f,1.32f,1.47f,jade);
        box(at(x,2.64f),u,.295f,.034f,.64f,1.173f,jade);
        for(int j=0;j<3;++j)
            box(at(x,2.668f),u,.20f,.017f,.962f+j*.052f,.983f+j*.052f,white);
        if(i%3!=0) kit("scooter",xyz(at(x-.81f,3.097f),apron+.004f),-n,tint);
    }
    cycles(10.063f,4.665f,3);
    // White cargo tricycle. The rear wheels and load box are wider than
    // the front fork and handlebars; it faces into the parking row.
    float x=4.46f,z=4.24f;
    for(int i=-1;i<=1;++i) {
        vec2 center=at(x+.542f*i,z+(i==0?-1.18f:.451f));
        for(float s:{-1.f,1.f}) {
            vec3 hub=xyz(center,.384f);
            limb(hub,hub+xyz(s*u,0)*.073f,.284f,.284f,18,Plain,rubber);
            for(int k=0;k<18;++k) {
                auto rim=[&](int a){return hub+xyz(s*u,0)*.073f+xyz(n*(.284f*cosf(a*pi/9)),.284f*sinf(a*pi/9));};
                tri(hub+xyz(s*u,0)*.079f,rim(k),rim(k+1),rubber);
            }
            tube(hub,hub+xyz(s*u,0)*.084f,.131f,alloy);
        }
    }
    box(at(x,z-.37f),u,1.09f,1.987f,.458f,.604f,tint,Steel);
    box(at(x,z-.89f),u,.49f,.41f,.602f,.904f,rubber);
    tube(xyz(at(x,z-1.18f),.385f),xyz(at(x,z-1.15f),1.18f),.041f,tint);
    tube(xyz(at(x-.43f,z-1.15f),1.18f),xyz(at(x+.43f,z-1.15f),1.18f),.038f,rubber);
    box(at(x,z),u,1.332f,1.308f,.608f,1.856f,white);
    for(float s:{-1.f,1.f}) {
        box(at(x+s*.623f,z+.661f),u,.064f,.033f,.611f,1.856f,alloy,Steel);
        box(at(x+s*.457f,z+.672f),u,.154f,.047f,.632f,.725f,wine);
        for(float k:{-1.f,1.f}) {
            vec2 corner=at(x+s*.618f,z+k*.613f);
            tube(xyz(corner,1.853f),xyz(corner,1.99f),.019f,white);
        }
        tube(xyz(at(x+s*.618f,z-.613f),1.99f),xyz(at(x+s*.618f,z+.613f),1.99f),.02f,white);
        tube(xyz(at(x-.618f,z+s*.613f),1.99f),xyz(at(x+.618f,z+s*.613f),1.99f),.02f,white);
    }
}
