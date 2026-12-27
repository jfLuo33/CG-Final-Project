// Mingde 6. Positive x runs to the right when seen from the fence. Photo 1
// starts at that end. Keep the surveyed wing footprint and three-storey
// envelope. Only the street elevation and part of the next floor are in view.
void mingdeSix(const Building& b,bool high) {
    const vec2 u=-b.axis,n=side(u),front=b.center+n*(b.depth*.5f);
    const float w=b.width,d=b.depth,bay=w/14.f;
    const auto at=[&](float x,float z){return front+x*u+z*n;};
    const auto mid=[&](int k){return (k-6.5f)*bay;};
    constexpr float floor=.535f, level=4.76f, head=4.29f, shop=-2.48f;
    constexpr vec3 tile{.80f,.67f,.45f}, louver{.20f,.46f,.44f}, cream{.87f,.815f,.71f};
    constexpr vec3 black{.075f,.081f,.091f}, snow{.99f,.985f,.955f}, blue{.105f,.28f,.64f};
    constexpr vec3 red{.84f,.155f,.153f}, amber{.98f,.54f,.09f}, post{.045f,.405f,.255f};
    // Lower retail wall is recessed. Leave the stairwell open between the
    // shops instead of drawing stairs across a solid floor slab.
    box(at(0,-(d+5.9f)*.5f),u,w,d-5.9f,0,12.14f,tile,StripTile);
    box(at(0,-2.84f),u,w,6.28f,.01f,floor,cream,Paving);
    // The mapped perimeter road is slightly skew to the shopfront. Terminate
    // the apron under its kerb to avoid coplanar asphalt patches in long views.
    const vec2 roadA=mapPoint(1230,867),roadB=mapPoint(1317,789);
    auto curb=[&](float x){
        vec2 toward=side(glm::normalize(roadB-roadA));
        return at(x,(glm::dot(roadA-at(x,0),toward)+6.09f)/glm::dot(n,toward));
    };
    float edge=w*.5f+.31f;
    quad(xyz(curb(-edge),.076f),xyz(curb(edge),.076f),xyz(at(edge,.15f),.076f),
         xyz(at(-edge,.15f),.076f),asphalt,Asphalt,{2*edge,4.6f});
    for(int s=0;s<3;++s) {
        float z=.30f+s*.337f,y=floor-s*.153f;
        box(at(0,z+.168f),u,w,.337f,.02f,y,{.655f,.59f,.51f},Plaster);
        if(!high) continue;
        box(at(0,z+.318f),u,w,.053f,y-.028f,y+.005f,cream);
        for(int j=-32;j<=32;++j)
            rect(at(j*1.408f,z+.154f),u,.007f,.29f,y+.004f,stone*.64f);
    }
    box(at(0,-(d-.3f)*.5f),u,w+.48f,d+.62f,8.13f,8.53f,china,Mosaic);
    box(at(0,-d*.5f),u,w+.66f,d+.91f,12.14f,12.68f,china,Mosaic);
    rect(b.center,u,w-.49f,d-.64f,12.70f,stone,Roof);
    serviceTop(b,high);
    for(float s:{-1.f,1.f}) {
        vec2 end=at(s*(w*.5f+.045f),-(d+5.9f)*.5f);
        for(int j=0;j<3;++j)
            glass(end,-s*n,d-9.f,1.32f+3.97f*j,3.51f+3.97f*j,12,2);
    }
    for(int j=0;j<3;++j)
        glass(at(0,-d-.056f),-u,w-1.6f,1.23f+j*3.97f,3.47f+j*3.97f,45,2);
    for(int k=0;k<=14;++k) {
        float x=(k-7.f)*bay;
        box(at(x,-.36f),u,.61f,.72f,floor,12.24f,china,Mosaic);
        box(at(x,shop-.99f),u,.34f,2.15f,floor,head,china,Mosaic);
        if(high && k%3!=0) {
            box(at(x,.019f),u,.44f,.027f,1.54f,1.83f,snow);
            sign(at(x,.055f),u,1.675f,"温馨提示",.084f,post,snow);
            for(int j=0;j<3;++j)
                box(at(x,.036f),u,.34f-.05f*j,.006f,1.575f+j*.028f,1.588f+j*.028f,j==0?red:sea);
        }
    }
    for(int k=0;k<14;++k) {
        const float x=mid(k);
        if(k!=7) {
            box(at(x,-4.24f),u,bay-.02f,3.43f,floor,head,china,Mosaic);
            box(at(x,-2.89f),u,bay,6.44f,head,level,china,Mosaic);
            if(high) {
                box(at(x,-1.18f),u,bay-.37f,2.63f,head-.049f,head,stone*.36f);
                for(int i=-20;i<=20;++i)
                    box(at(x+i*.152f,-1.18f),u,.075f,2.60f,head-.108f,head-.049f,cream);
                for(float offset:{-1.57f,1.57f}) {
                    vec2 p=at(x+offset,-1.24f);
                    limb(xyz(p,4.148f),xyz(p,4.238f),.099f,.096f,10,Plain,black);
                    disc(p,.087f,4.15f,ivory,Fixture,10);
                }
                for(int i=0;i<2;++i)
                    box(at(x,.33f-.065f*i),u,bay-.62f,.18f,4.29f+i*.108f,4.37f+i*.108f,china);
            }
        }
        for(int j=0;j<2;++j) {
            float y=j?8.53f:level;
            bool gallery=k==7 || k==0 || k==3 || k==13;
            float z=(k==7 && j==0)?-5.8f:(gallery?-2.16f:-.48f);
            box(at(x,(z-6.f)*.5f),u,bay,6.f+z,y,y+3.65f,tile,StripTile);
            if(gallery) {
                glass(at(x,z+.04f),u,bay-.77f,y+.06f,y+3.05f,6,2);
                box(at(x,-.20f),u,bay-.46f,.31f,y,y+.42f,china,Mosaic);
                if(high) handrail(at(x-bay*.46f,-.19f),at(x+bay*.46f,-.19f),y+.42f,.72f);
                else box(at(x,-.2f),u,bay-.49f,.09f,y+1.06f,y+1.15f,alloy,Steel);
                continue;
            }
            for(float s:{-1.f,1.f}) {
                float a=x+s*bay*.23f;
                box(at(a,z+.11f),u,2.77f,.25f,y+.43f,y+3.23f,china,Mosaic);
                glass(at(a,z+.25f),u,2.43f,y+.66f,y+3.05f,3,2);
                if(high) for(float t:{-.405f,.405f})
                    box(at(a+t,z+.265f),u,.051f,.10f,y+.62f,y+3.08f,sea);
            }
            float a=x+(k%2?1.52f:-1.52f);
            box(at(a,.031f),u,2.34f,.57f,y+.1f,y+.99f,louver*.65f);
            if(high) {
                for(int r=0;r<10;++r)
                    box(at(a,.316f),u,2.34f,.096f,y+.145f+r*.086f,y+.195f+r*.086f,louver);
                for(float t:{-1.175f,0.f,1.175f})
                    box(at(a+t,.05f),u,.052f,.67f,y+.083f,y+1.025f,sea);
            }
        }
    }
    // Two flights behind the right jamb of the convenience store (photo 6).
    const float stair=mid(7),rise=(level-floor)*.5f;
    for(float s:{-1.f,1.f})
        box(at(stair+s*2.47f,-3.12f),u,bay*.5f-1.61f,5.82f,floor,level,tile,StripTile);
    box(at(stair,-5.12f),u,3.32f,1.59f,floor+rise-.16f,floor+rise,china);
    box(at(stair,.028f),u,bay,1.06f,head,level,china,Mosaic);
    box(at(stair+.85f,-1.51f),u,1.61f,.14f,floor,2.48f,louver);
    for(int i=0;i<2;++i) {
        float x=stair+(i?.84f:-.84f),h=floor+rise*i;
        auto flight=[&](float t){return at(x,-.50f-3.84f*(i?1.f-t:t));};
        for(int j=0;j<12;++j) {
            float top=h+rise*(j+1)/12.f;
            box(flight((j+.5f)/12.f),u,1.67f,.324f,top-.29f,top,cream,Plaster);
        }
        if(high) for(float s:{-.77f,.77f}) {
            auto along=[&](float t,float y){return xyz(flight(t)+u*s,h+rise*t+y);};
            for(int j=0;j<=6;++j) tube(along(j/6.f,0),along(j/6.f,1.07f),.029f);
            for(float y:{.41f,.62f,.83f,1.07f}) tube(along(0,y),along(1,y),.034f);
        }
    }
    // Numbered from the east end, looking from the road. Each of the two
    // fronts in photo 8 gets its own recess in the same structural bay.
    enum Store {Lobby,Phone,Post,Glazing,Gym,Pharmacy,Coffee,Market,Salon,
                Dessert,Hair,Optics,Photo,Entrance};
    struct Shop {int column; Store type; const char* title; vec3 fascia,ink;};
    constexpr Shop shops[]={
        {0,Lobby,"",sea,snow},{1,Phone,"替替",{.235f,.246f,.243f},snow},
        {2,Post,"中国邮政    CHINA POST",post,snow},{3,Glazing,"",sea,snow},
        {4,Gym,"鸿星健身",{.113f,.39f,.37f},ivory},{4,Pharmacy,"上药控股(广东)大药房",black,{.39f,.75f,1.f}},
        {5,Coffee,"luckin coffee | 瑞幸咖啡",black,snow},{6,Market,"",snow,post},
        {8,Salon,"Q 发屋  烫染造型",{.61f,.59f,.555f},{.115f,.21f,.31f}},
        {9,Dessert,"满忆糖水",{.789f,.59f,.18f},snow},
        {10,Hair,"L'OREAL  PROFESSIONNEL",black,snow},
        {11,Optics,"66 明镜",{.786f,.169f,.167f},red},
        {12,Photo,"六 悦 摄 影",{.049f,.285f,.223f},snow},
        {13,Entrance,"明德园 6 号",sea,ivory}
    };
    for(const auto& item:shops) {
        Store type=item.type;
        const bool split=type==Gym || type==Pharmacy;
        const float span=bay-.35f,width=span*(split?.50f:1.f);
        const float x=mid(item.column)+(type==Gym?-span*.25f:type==Pharmacy?span*.25f:0.f);
        const vec3 frame=type==Dessert?cream:(type==Post?post:black);
        if(type==Lobby || type==Glazing) {
            glass(at(x,shop),u,width,floor,4.24f,5,3);
            if(high) frameGrid(at(x,shop),u,width,floor,4.22f,5,3);
            continue;
        }
        box(at(x,shop+.131f),u,width-.018f,.34f,3.125f,4.153f,item.fascia);
        box(at(x,shop),u,width,.08f,floor,3.135f,frame);
        const float door=(type==Photo || type==Dessert)?.212f*width:0.f;
        const float half=width*.5f-.091f;
        auto pane=[&](float start,float end,float z,int count) {
            vec2 a=at(x+start,z),c=at(x+end,z);
            bool display=type==Market || type==Pharmacy, cafe=type==Coffee || type==Dessert;
            if(high && (display || cafe))
                panel(a,c,floor+.096f,3.061f,tint,display?Retail:Atrium,{end-start,-1});
            else panel(a,c,floor+.096f,3.061f,type==Dessert?sand:tint,GreenPane,{float(count),1});
            if(!high) return;
            for(int j=0;j<=count;++j)
                box(glm::mix(a,c,j/float(count))+n*.03f,u,.052f,.106f,floor,3.12f,frame);
        };
        pane(-half,door-.748f,shop+.18f,split?1:2);
        pane(door-.748f,door+.748f,shop+.071f,2);
        pane(door+.748f,half,shop+.18f,split || door>0?1:2);
        if(type==Market) {
            vec3 bands[]={red,post,amber};
            for(int j=0;j<3;++j)
                box(at(x,shop+.315f),u,width-.04f,.067f,3.201f+j*.289f,3.43f+j*.289f,bands[j]);
            box(at(x,shop+.36f),u,1.38f,.062f,3.13f,4.15f,snow);
            if(high) {
                sign(at(x,shop+.414f),u,3.42f,"7",.60f,snow,red);
                sign(at(x,shop+.443f),u,3.213f,"ELEVEN",.193f,snow,post);
            }
        }
        if(!high) continue;
        for(float s:{-.093f,.093f}) {
            vec2 p=at(x+door+s,shop+.217f);
            tube(xyz(p,1.26f),xyz(p,2.18f),.025f,type==Coffee?amber:alloy);
            for(float y:{1.32f,2.12f}) tube(xyz(p,y),xyz(p-n*.13f,y),.02f);
        }
        box(at(x,shop+.207f),u,width,.095f,3.046f,3.128f,frame);
        rect(at(x+door,shop+.57f),u,1.56f,.72f,floor+.011f,frame*.78f);
        // Fit signs to the actual ImGui glyph advances on the host machine.
        auto label=[&](float offset,float y,const char* text,float h,float span,vec3 bg,vec3 ink) {
            auto* font=ImGui::GetIO().Fonts->Fonts.back();
            float fit=span/(font->CalcTextSizeA(1.f,1000,0,text).x+1.f);
            sign(at(x+offset,shop+.362f),u,y,text,std::min(h,fit),bg,ink);
        };
        if(type==Optics) {
            label(0,3.42f,item.title,.52f,2.48f,snow,red);
            label(2.f,3.55f,"广州大学城",.204f,1.86f,red,snow);
            label(-2.f,3.55f,"验光配镜",.234f,1.62f,red,snow);
            for(float s:{-1.f,1.f}) {
                float a=x+s*(half-.16f);
                box(at(a,shop+.26f),u,.269f,.09f,1.06f,3.08f,red);
                int j=0;
                for(const char* ch:{"验","光","配","镜"})
                    sign(at(a,shop+.34f),u,2.63f-.376f*j++,ch,.144f,red,snow);
            }
        } else if(type==Hair) {
            label(0,3.61f,item.title,.353f,5.87f,black,snow);
            label(0,3.241f,"巴黎欧莱雅专业美发",.264f,4.5f,black,ivory);
        } else if(type==Phone) {
            label(-.47f,3.42f,item.title,.433f,1.64f,black,snow);
            for(int j=0;j<4;++j) {
                vec3 colors[]={red,amber,post,blue};
                label(-2.41f+j*.371f,3.4f,j%2?"i":"T",.51f,.58f,item.fascia,colors[j]);
            }
        } else if(type!=Market) {
            float h=split?.342f:(type==Coffee?.504f:.533f);
            label(type==Photo?.36f:0.f,3.424f,item.title,h,width-.12f,item.fascia,item.ink);
            if(type==Gym || type==Pharmacy)
                label(0,3.203f,type==Gym?"HONGXING WELLNESS":"SPH PHARMACY",.136f,width-.2f,item.fascia,item.ink);
        }
        // Poster and window trim sit on the glass, not on the road-facing piers.
        auto card=[&](float dx,float y,float size,vec3 c,const char* text) {
            vec2 p=at(x+dx,shop+.251f);
            box(p,u,size,.027f,y,y+size*1.27f,c);
            sign(p+n*.048f,u,y+size*.6f,text,size*.14f,c,snow);
            for(int j=0;j<4;++j)
                panel(p+n*.024f-u*(.35f*size),p+n*.024f+u*((.32f-.069f*j)*size),
                      y+.16f*size+.041f*j,y+.16f*size+.041f*j+.016f,snow*.89f);
        };
        if(type==Market) {
            card(-2.23f,1.49f,.77f,red,"7-ELEVEN");
            card(1.92f,1.09f,.62f,post,"OPEN");
            for(int j=0;j<5;++j) {
                float a=x-2.35f+j*1.167f;
                box(at(a,shop+.204f),u,.61f,.024f,2.782f,2.842f,snow,Fixture);
            }
        } else if(type==Coffee) {
            card(1.874f,1.43f,.793f,blue,"95 折");
            vec2 p=at(x-2.02f,shop+.31f);
            for(int j=0;j<24;++j) {
                auto edge=[&](int i){float a=i*pi/12;return xyz(p+u*(.372f*cosf(a)),2.55f+.372f*sinf(a));};
                tri(xyz(p,2.55f),edge(j),edge(j+1),blue);
            }
            sign(p+n*.034f,u,2.478f,"luckin",.133f,blue,snow);
        } else if(type==Post) {
            vec2 p=at(x-1.66f,-.076f);
            box(p,u,.59f,.46f,1.24f,1.96f,post);
            box(p+n*.242f,u,.44f,.031f,1.75f,1.83f,black);
            sign(p+n*.23f,u,1.43f,"POST",.121f,post,snow);
        } else if(type==Photo) {
            vec3 petals[]={red,amber,{.39f,.69f,.21f},blue,{.62f,.24f,.65f}};
            vec2 p=at(x-2.2f,shop+.339f);
            for(int j=0;j<5;++j) {
                auto point=[&](float a,float r){return xyz(p+u*(r*cosf(a)),3.641f+r*sinf(a));};
                float a=j*2*pi/5;
                tri(point(a,.043f),point(a+.18f,.377f),point(a+.84f,.244f),petals[j]);
            }
            sign(at(x-.89f,shop+.238f),u,2.236f,"照相  冲印",.266f,sea,ivory);
            for(int j=0;j<10;++j) {
                vec2 q=at(x-2.52f+j*.295f,shop+.223f);
                box(q,u,.283f,.032f,.712f,1.038f,snow);
                box(q+n*.021f,u,.216f,.016f,.759f,1.017f,petals[j%5]*.79f);
            }
        } else if(type==Salon) {
            box(at(x,shop+.274f),u,width-.09f,.018f,1.62f,1.716f,blue);
        } else if(type==Optics) card(-1.65f,1.274f,.743f,red,"30");
        else if(type==Hair) {
            for(int i=-5;i<=5;++i) for(int j=-5;j<=5;++j) {
                float a=.21f*i,c=.21f*j,t=a*a+c*c-.86f;
                if(t*t*t>a*a*c*c*c) continue;
                vec2 q=at(x-1.88f+.097f*i,shop+.24f);
                box(q,u,.088f,.017f,1.79f+j*.105f,1.89f+j*.105f,(i+j)%3?cream:tint);
            }
        }
        if(type==Hair || type==Salon) {
            vec2 p=at(x-half+.04f,shop+.417f);
            for(int j=0;j<11;++j) {
                float y=1.88f+.076f*j;
                vec3 bands[]={red,snow,blue,snow};
                limb(xyz(p,y),xyz(p,y+.076f),.095f,.095f,10,Plain,bands[j%4]);
            }
            for(float y:{1.76f,2.713f})
                limb(xyz(p,y),xyz(p,y+.133f),.121f,.121f,10,Steel,alloy);
        }
        if(type==Dessert || type==Photo || type==Gym || type==Pharmacy) {
            vec2 p=at(x+(type==Photo?2.57f:-half+.41f),-1.71f);
            vec3 c=type==Pharmacy?blue:(type==Dessert?cream:amber);
            box(p,u,.57f,.106f,floor,floor+.964f,c);
            box(p,u,.644f,.426f,floor,floor+.048f,black);
            sign(p+n*.095f,u,1.12f,type==Dessert?"Opening":"OPEN",.103f,c,black);
        }
    }
    if(!high) return;
    // Street furniture stops short of the kerb. The existing carriageway
    // already has a drain opposite the pharmacy.
    rect(at(0,1.51f),u,w-.18f,.073f,.086f,ivory);
    for(float x:{-12.2f,-6.81f,-5.84f,-4.21f}) {
        int first=size();
        bike(at(x,2.59f),glm::normalize(.24f*u-n),{.051f,.579f,.831f});
        for(int i=first;i<size();++i) data[i].pos.y+=.049f;
    }
    parkedScooters(at(-2.32f,2.636f),u,2,.077f);
    parkedScooters(at(-10.41f,2.58f),u,1,.077f);
    kit("scooter",xyz(at(17.54f,2.044f),.077f),-u,amber);
    manhole(at(34.44f,6.07f));
    manhole(at(-9.61f,5.38f));
    for(auto segment:{vec2(-34.5f,-26.5f),vec2(-19.f,-13.8f),vec2(6.72f,15.22f),vec2(20.f,41.25f)}) {
        int count=int((segment.y-segment.x)/3.5f+.5f);
        auto marker=[&](float t){return at(glm::mix(segment.x,segment.y,t),1.797f+.087f*sinf(t*9.f));};
        for(int i=0;i<=count;++i) {
            vec2 p=marker(float(i)/count);
            box(p,u,.443f,.424f,.076f,.132f,blue);
            for(int j=0;j<7;++j) {
                float r=.207f-j*.023f,h=.132f+j*.092f;
                limb(xyz(p,h),xyz(p,h+.092f),r,r-.023f,10,Plain,j==6?blue:j%2?snow:red);
            }
            disc(p,.046f,.777f,blue,Plain,10);
            if(i==count) continue;
            auto tape=[&](float t,float dh){return xyz(marker((i+t)/count),.709f-.291f*sinf(t*pi)+dh);};
            for(int j=0;j<18;++j) {
                float t=j/18.f,t1=(j+1)/18.f;
                quad(tape(t,0),tape(t1,0),tape(t1,.047f),tape(t,.047f),j%2?snow:red);
            }
        }
    }
}
