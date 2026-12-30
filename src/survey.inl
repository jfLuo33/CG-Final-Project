// IMG_8637 approximate family details. Survey frames identify the facade types,
// not dimensions or the room-by-room layout. Positions use the campus plan.
void residence(const Building& b,bool high) {
    const bool pink=b.id[0]=='S', metal=b.id[0]=='M';
    const vec3 tile=pink?vec3(.865f,.652f,.633f):vec3(.845f,.738f,.447f);
    const vec3 greenRail{.275f,.375f,.354f};
    float w=b.width,d=b.depth*.5f,pitch=3.15f,H=b.floors*pitch+.18f;
    const int bays=int(w/4.1f);
    const float bay=w/bays, gap=4.35f,depth=d-gap;
    courtKit(b,gap,4.27f,high);
    const bool passage=b.id=="M12";
    for(float s:{-1.f,1.f}) {
        vec2 u=b.axis*s,n=side(u),front=b.center+n*d;
        vec2 c=front-n*(depth*.5f);
        box(c,u,w-.46f,depth-3.32f,passage?3.15f:0.f,H-.09f,tile,pink?Mosaic:StripTile);
        for(float k:{-1.f,1.f}) {
            vec2 end=c+u*k*(w*.5f-.13f);
            box(end,u,.27f,depth,0,H+.43f,tile,pink?Mosaic:StripTile);
            for(int j=1;j<=b.floors;++j) {
                float y=j*pitch;
                box(end,u,.38f,depth+.03f,y-.07f,y+.16f,pink?tile:china,Mosaic);
                if(high && !pink && j%2==1) box(end+u*k*.141f,u,.04f,.36f,y-1.21f,y-.86f,tint);
            }
        }
        box(c,u,w+.38f,depth+.41f,H,H+.42f,pink?tile:china,Mosaic);
        rect(c,u,w-.72f,depth-.66f,H+.43f,stone,Roof);
        for(int j=0;j<b.floors;++j) {
            float y=.18f+j*pitch;
            box(c,u,w-.10f,depth+.05f,y-.18f,y,china,Mosaic);
            if(j) {
                if(!metal) box(front-n*.07f,u,w-.48f,.18f,y,y+.92f,tile,pink?Mosaic:StripTile);
                else box(front-n*.07f,u,w-.48f,.15f,y,y+.18f,tile,StripTile);
                box(front,u,w-.34f,.084f,y+1.04f,y+1.1f,metal?greenRail:alloy,Steel);
                box(front-n*depth,u,w-.41f,.16f,y,y+.95f,tile,pink?Mosaic:StripTile);
                if(high) {
                    vec2 r=front-n*depth;
                    box(r,u,w-.42f,.222f,y+.95f,y+1.012f,china,Mosaic);
                    tube(xyz(r-u*(w*.5f-.23f),y+1.157f),xyz(r+u*(w*.5f-.23f),y+1.157f),.039f);
                    for(int i=0;i<bays;++i) {
                        vec2 t=r+u*(bay*(i+.5f)-w*.5f);
                        tube(xyz(t,y+1),xyz(t,y+1.15f),.023f);
                    }
                }
                if(pink) box(front,u,w-.38f,.22f,y+.92f,y+.986f,china,Mosaic);
            }
            for(int k=0;k<bays;++k) {
                vec2 q=front+u*(bay*(k+.5f)-w*.5f);
                if(passage && !j && k==bays/2) continue;
                glass(q-n*1.638f,u,bay*.69f,y+.29f,y+2.55f,4,2);
                vec2 inside=q-n*(depth-1.63f);
                if(high && j) {
                    innerDoor(inside-u*1.13f-n*.047f,u,y,false);
                    glass(inside+u*.57f,-u,1.69f,y+.96f,y+2.43f,2,2);
                    if(k%2==1) box(inside-n*.83f,u,1.06f,.14f,y+2.82f,y+2.89f,china,Fixture);
                } else glass(inside,-u,bay*.59f,y+.74f,y+2.51f,3,2);
                if(!high || !j) continue;
                int mix=k*7+j*11+int(w)+int(s);
                if(metal) {
                    for(int i=0;i<11;++i) {
                        vec2 post=q+u*((i-5)*bay/12);
                        panel(post-u*.018f,post+u*.018f,y+.18f,y+1.05f,greenRail,Steel);
                    }
                    vec2 ac=q+u*(bay*.24f)+n*.28f;
                    box(ac,u,.95f,.55f,y+.24f,y+1.f,greenRail,Steel);
                    for(int slat=0;slat<5;++slat) {
                        float h=y+.26f+slat*.15f;
                        box(ac+n*.3f,u,.96f,.06f,h,h+.057f,alloy,Steel);
                    }
                } else if(mix%3==1) {
                    box(q-u*(bay*.32f)-n*.73f,u,.83f,.48f,y+1.99f,y+2.6f,stone);
                }
                dryingRack(q-n*.487f,u,y,bay,j);
            }
        }
        for(int k=1;k<bays;++k) {
            vec2 pier=front+u*(bay*k-w*.5f)-n*.68f;
            box(pier,u,.34f,1.74f,0,H,china,Mosaic);
            if(high && k%4==2) rainpipe(pier+n*.97f,u,H-.1f);
            if(!metal && !pink && k%3==1) {
                box(pier+n*.68f,u,.77f,.49f,3.33f,H,sea);
                if(high) for(int i=0;i<75;++i)
                    box(pier+n*.96f,u,.78f,.12f,3.34f+i*.244f,3.405f+i*.244f,china);
            }
        }
    }
    for(float k:{-1.f,1.f}) {
        vec2 n=b.axis*k,u=-k*side(b.axis),f=b.center+n*(w*.5f-.65f);
        if(pink) { shensiEnd(b,k,high,tile); continue; }
        box(f-n*3.56f,u,2.8f,1.23f,0,H,tint,Plaster);
        for(float t:{-1.f,1.f}) box(f+u*(t*3.84f),u,.59f,1.28f,0,H,china,Mosaic);
        for(int j=0;j<=b.floors;++j) {
            float y=j*pitch+.18f;
            box(f-n*1.79f,u,gap*2+.03f,3.62f,y-.18f,y,china,Mosaic);
            if(j==0 || j==b.floors) continue;
            box(f,u,7.68f,.22f,y,y+.95f,tile,StripTile);
            if(!metal) landing(f+n*.15f,u,2.07f,y,.97f,false);
            if(high) handrail(f-u*3.82f,f+u*3.82f,y+.94f,.2f);
        }
        if(high) sign(f+n*.11f,u,2.73f,b.name,.42f,sea);
    }
    roofline(b,high,false);
    if(b.id=="M2" || b.id=="M9" || passage) mingdeShop(b,high);
}

void fence() {
    vec2 u=direction(glm::radians(137.f)),n=side(u);
    vec2 c=mapPoint(1274,851)+n*34.f;
    for(int j=0;j<=22;++j) {
        vec2 p=c+u*((j-11)*4.02f);
        box(p,u,.56f,.55f,0,2.81f,terracotta,StripTile);
        box(p,u,.74f,.68f,2.81f,2.94f,sand);
        if(j==22) break;
        vec2 q=p+u*2.01f;
        box(q,u,3.49f,.32f,0,.34f,stone,Plaster);
        for(float h:{.47f,2.25f}) box(q,u,3.52f,.08f,h,h+.08f,window,Steel);
        for(int i=-9;i<=9;++i) box(q+u*(i*.18f),u,.047f,.055f,.32f,2.43f,tint,Steel);
        for(int t=-5;t<=5;++t) box(q+u*(t*.34f),u,.33f,.83f,2.49f,2.57f+.045f*std::abs(t),sea);
    }
    rect(c-n*1.76f,u,89,3.7f,.053f,stone,Paving);
    rect(c-n*2.83f,u,89,.105f,.087f,china);
    for(float a:{-26.f,-14.f,-2.f,10.f,22.f,34.f})
        parkedScooters(c+u*a-n*1.46f,-u,6,.076f);
}
void palm(vec2 p,int seed,bool high) {
    float h=16.3f+1.44f*sinf(seed*6.73f);
    auto trunk=[&](float y){return xyz(p+vec2(.017f,-.013f)*y*sinf(seed*2.6f),y);};
    vec3 grey{.49f,.474f,.43f};
    limb(trunk(.22f),trunk(1.3f),.55f,.39f,12,Plaster,grey);
    limb(trunk(1.3f),trunk(h-2.1f),.39f,.26f,12,Plaster,grey);
    limb(trunk(h-2.1f),trunk(h),.27f,.19f,12,Plain,{.41f,.51f,.265f});
    if(high) for(float y=1.43f;y<h-2.12f;y+=.29f) {
        float r=.408f-.13f*(y-1.3f)/(h-3.4f);
        limb(trunk(y),trunk(y+.044f),r,r-.009f,9,Plain,grey*.71f);
    }
    for(int i=0;i<17;++i) {
        float f=i/16.f;
        vec2 dir=direction(seed*1.82f+i*2.399f),across=side(dir);
        auto mid=[&](float t) {
            return trunk(h)+xyz(dir*((4.43f-2.31f*f*f)*t),t*(2.72f+2.53f*f)-t*t*(5.05f-3.42f*f));
        };
        vec3 col=glm::mix(vec3(.115f,.265f,.112f),vec3(.44f,.59f,.206f),.16f+.67f*f+.15f*sinf(i*2.1f));
        if(!high) {blade(mid(0),mid(1),xyz(across*.55f,0),col);continue;}
        for(int seg=0;seg<6;++seg) limb(mid(seg/6.f),mid((seg+1)/6.f),.06f-.008f*seg,.052f-.008f*seg,4,Plain,col);
        for(int k=2;k<22;++k) for(float s:{-1.f,1.f}) {
            float t=(k+s*.22f)/22,wide=.89f*sinf(t*2.92f);
            vec3 a=mid(t);
            blade(a,a+xyz(dir*.48f+across*s*wide,-.34f-.65f*wide+.09f*cosf(k*2.53f)),
                  xyz(dir*.109f,.014f),col*(1+.14f*cosf(k*1.4f)));
        }
    }
}
void manhole(vec2 q) {
    disc(q,.435f,.079f,{.21f,.216f,.213f},Steel);
    disc(q,.39f,.082f,{.33f,.34f,.33f},Steel);
    for(int k=0;k<34;++k) {
        vec2 u=direction(k*pi/17);
        rect(q+u*.32f,u,.072f,.027f,.086f,tint,Steel);
    }
    disc(q,.249f,.089f,{.22f,.22f,.21f},Steel);
    disc(q,.235f,.092f,{.38f,.37f,.36f},Steel);
}
void parking(vec2 center,vec2 u,int count) {
    vec2 v=side(u);
    float w=1.06f*count;
    vec3 stripe{.92f,.775f,.38f};
    rect(center,u,w+.16f,2.3f,.079f,asphalt,Asphalt);
    for(float s:{-1.f,1.f}) rect(center+v*s*1.1f,u,w,.075f,.091f,stripe);
    for(int i=0;i<=count;++i) rect(center+u*(i*1.06f-w*.5f),u,.065f,2.21f,.092f,stripe);
    parkedScooters(center,u,count-1,.084f);
}
// The December clip shows a hedge, yellow bay lines, pale separation panels
// and green charging pedestals. Their spacing and this street assignment are estimates.
void palmLane(vec2 a,vec2 u) {
    vec2 v=side(u);
    auto at=[&](float x,float z){return a+u*x+v*z;};
    constexpr vec3 mint{.076f,.535f,.336f}, light{.865f,.904f,.917f};
    box(at(28,0),u,63,4.8f,0,.28f,stone,Plaster);
    rect(at(28,0),u,62.56f,4.4f,.294f,green,Grass);
    rect(at(27.72f,8.91f),u,64.15f,12.94f,.077f,asphalt,Asphalt);
    for(int i=0;i<7;++i) {
        float x=i*9.24f;
        parking(at(x,3.95f),-u,8);
        if(i!=2 && i!=5) parking(at(x,13.62f),u,8);
        for(int j=-4;j<=4;++j) {
            vec2 q=at(x+j*.99f,1.42f);
            for(int r=0;r<3;++r) branch(xyz(q-v*(r*.29f),.259f),u,2.21f,1.15f,
                vec3(.64f,.74f,.416f)*(.92f+.16f*cosf(j+i*.81f)),.21f);
        }
        // Slender, double-sided panels located between rows, outside the moving lane.
        if(i>0 && i<6 && i%2==1) {
            vec2 p=at(x+4.62f,3.82f);
            box(p,u,.09f,2.76f,.095f,1.96f,light,Plaster);
            box(p,u,.108f,2.79f,1.96f,2.01f,alloy,Steel);
            for(float s:{-1.f,1.f}) {
                box(p+v*s*1.34f,u,.128f,.11f,.081f,2.02f,alloy,Steel);
                box(p+v*s*1.34f,u,.44f,.24f,.081f,.132f,stone,Plaster);
            }
        }
        for(float t:{-2.17f,1.01f}) {
            vec2 q=at(x+t,2.59f);
            box(q,u,.356f,.318f,.09f,1.34f,light);
            box(q,u,.383f,.341f,1.28f,1.46f,mint);
            box(q+v*.176f,u,.264f,.04f,1.04f,1.206f,tint,Steel);
            box(q+v*.199f,u,.193f,.013f,1.115f,1.169f,light,Fixture);
            for(float s:{-1.f,1.f}) {
                vec3 prev=xyz(q+u*(s*.129f)+v*.18f,.994f);
                for(int j=1;j<=10;++j) {
                    float f=.1f*j;
                    vec3 next=xyz(q+u*(s*(.127f+.24f*f))+v*(.18f+.39f*f),.994f-.60f*sinf(f*pi)-.08f*f);
                    tube(prev,next,.013f,rubber);
                    prev=next;
                }
            }
        }
    }
    for(float x:{-.99f,56.41f}) {
        vec2 q=at(x,2.09f);
        tube(xyz(q,.26f),xyz(q,2.11f),.035f);
        sign(q,u,1.66f,"P  充电停车区",.197f,{.07f,.382f,.59f},light);
        vec2 r=at(x+.84f,2.61f);
        box(r,u,.48f,.32f,.08f,.74f,{.74f,.106f,.071f});
        box(r+v*.18f,u,.34f,.059f,.18f,.656f,window,Glass);
        for(float sideSign:{-1.f,1.f}) {
            vec2 p=r+u*(sideSign*.09f)+v*.213f;
            limb(xyz(p,.177f),xyz(p,.52f),.072f,.066f,9,Plain,{.811f,.144f,.08f});
            tube(xyz(p,.52f),xyz(p,.58f),.019f,rubber);
        }
    }
    for(int j=0;j<12;++j)
        rect(at(-3.f+j*5.32f,8.87f),u,.012f,7.47f,.081f,vec3(.244f,.249f,.257f));
    rect(at(27.7f,8.635f),u,64.f,.016f,.082f,{.30f,.31f,.31f});
}
