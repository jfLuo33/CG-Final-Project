// Mesh builders for the photographed sites. Dimensions are in approximate metres.
// A facade is parameterized by its right vector u and outward normal side(u).
static constexpr vec3 china{.88f,.87f,.83f}, sand{.72f,.55f,.39f}, terracotta{.65f,.415f,.36f};
static constexpr vec3 sea{.16f,.34f,.315f}, tint{.255f,.354f,.365f}, alloy{.60f,.635f,.635f};
void tube(vec3 a,vec3 b,float r=.032f,vec3 col=alloy) {
    limb(a,b,r,r,6,Steel,col);
}
void handrail(vec2 a,vec2 b,float y,float height=.95f) {
    int posts=std::max(1,int(glm::length(b-a)/1.65f));
    for (int i=0;i<=posts;++i) {
        vec2 p=glm::mix(a,b,float(i)/posts);
        tube(xyz(p,y),xyz(p,y+height),.028f);
    }
    for (float k:{.5f,1.f}) tube(xyz(a,y+height*k),xyz(b,y+height*k),k==1.f?.045f:.021f);
}
void glass(vec2 c,vec2 u,float w,float bottom,float top,float bays,float rows) {
    vec2 d=u*(w*.5f);
    panel(c-d,c+d,bottom,top,tint,GreenPane,{bays,rows});
}
void steps(vec2 top,vec2 u,float width,float rise,int count,bool rails) {
    vec2 v=side(u);
    for (int i=0;i<count;++i) {
        float h=rise*(1-float(i)/count);
        box(top+v*(i*.32f+.16f),u,width,.322f,0,h,{.59f,.515f,.45f},Plaster);
    }
    if (!rails) return;
    for (float s:{-.48f,0.f,.48f}) {
        vec2 p=top+u*(s*width);
        auto at=[&](float f,float h){return xyz(p+v*(f*count*.32f),rise*(1-f)+h);};
        for (int i=0;i<=5;++i) tube(at(i*.2f,0),at(i*.2f,1.f),.04f);
        for (int i=1;i<=4;++i) tube(at(0,i*.25f),at(1,i*.25f),i==4?.052f:.025f);
    }
}
// Build the curved fascia, horizontal landings and open railing as separate surfaces.
void landing(vec2 c,vec2 u,float radius,float y,float height,bool detail) {
    int n=detail?24:10;
    auto arc=[&](int i){float a=pi*(float(i)/n-.5f);return c+radius*(sinf(a)*u+cosf(a)*side(u));};
    for (int i=0;i<n;++i) {
        auto a=arc(i),b=arc(i+1);
        panel(a,b,y-.12f,y+height,china,Mosaic);
        tri(xyz(c,y),xyz(a,y),xyz(b,y),stone);
        tri(xyz(c,y-.12f),xyz(b,y-.12f),xyz(a,y-.12f),china);
        vec2 ai=glm::mix(a,c,.06f),bi=glm::mix(b,c,.06f);
        panel(bi,ai,y,y+height,china,Mosaic);
        quad(xyz(a,y+height),xyz(b,y+height),xyz(bi,y+height),xyz(ai,y+height),china);
        if (detail && height<1.3f) {
            for (float z:{.12f,.25f}) tube(xyz(a,y+height+z),xyz(b,y+height+z),.027f);
            if (i%4==0) tube(xyz(a,y+height),xyz(a,y+height+.25f),.024f);
        }
    }
}
void dormEnd(const Building& b,float signEnd,bool entry,bool detail) {
    vec2 normal=b.axis*signEnd,u=-signEnd*side(b.axis);
    vec2 front=b.center+normal*(b.width*.5f);
    vec2 c=front-normal*3.4f;
    const float pitch=3.15f, gap=5.2f;
    box(c-normal*2.5f,u,2.75f,2.45f,.02f,22.08f,{.39f,.35f,.31f},StripTile);
    for (int j=0;j<=7;++j) {
        float h=j*pitch+.16f;
        box(c-normal*1.65f,u,2*gap,3.4f,h-.16f,h,china,Mosaic);
        if (j<7) {
            box(c-normal*3.25f,u,2*gap,.21f,h,h+.93f,sand,StripTile);
            if (detail) handrail(c-normal*3.25f-u*gap,c-normal*3.25f+u*gap,h+.93f,.23f);
            if (j) {
                for (float s:{-1.f,1.f}) {
                    vec2 p=c+u*s*3.74f;
                    box(p,u,3.f,.21f,h,h+.93f,sand,StripTile);
                    if (detail) handrail(p-u*1.5f,p+u*1.5f,h+.93f,.23f);
                }
                box(c-normal*1.14f,u,2.2f,.18f,h,h+2.94f,{.19f,.19f,.18f});
                glass(c-normal*1.03f,u,1.1f,h,h+2.24f,1,2);
            }
        }
        if (entry) {
            landing(c,u,2.36f,h,j==0?3.f:(j==7?.08f:.94f),detail);
            if(j>0) {
                for(float t:{-1.f,1.f}) {
                    box(c+u*t*2.31f,u,.18f,.46f,h-pitch,h,china,Mosaic);
                    box(c+u*t*4.96f,u,.35f,.71f,h-pitch,h,china,Mosaic);
                }
                disc(c+side(u)*1.55f,.19f,h-.14f,stone);
            }
        }
    }
    if (!entry) return;
    float hand=b.id=="Z1"?-1.f:1.f;
    vec2 door=c+u*(3.62f*hand);
    box(door,u,3.18f,.37f,0,3.08f,sea);
    glass(door+normal*.2f,u,2.87f,.34f,2.76f,4,2);
    steps(door+normal*.23f,u,3.2f,.41f,3,false);
    box(door+normal*.85f,u,3.74f,2.2f,2.76f,3.55f,china,Mosaic);
    sign(door+normal*2.06f,u,2.98f,b.id=="Z1"?"至善园 ① 号":"至善园 ② 号",.39f,china,sea);
}
void shops(const Building& b) {
    vec2 u=side(b.axis),n=-b.axis,c=b.center+n*(b.width*.5f+.12f);
    const char* names[]={"中大逸仙泉","中大校园文印中心","铭记优果  UMI","专业洗衣  修补衣服","小铺"};
    vec3 colors[]={{.33f,.145f,.09f},{.12f,.16f,.18f},{.88f,.25f,.086f},{.16f,.17f,.175f},{.73f,.62f,.5f}};
    box(c-n*.54f,u,26,1.05f,0,3.4f,{.092f,.10f,.105f});
    for (int i=0;i<5;++i) {
        vec2 p=c+u*(-10.49f+4.62f*i+(i>2?2.56f:0.f));
        glass(p+n*.04f,u,4.55f,.18f,2.52f,5,2);
        box(p+n*.19f,u,4.58f,.47f,2.51f,3.28f,colors[i]);
        sign(p+n*.53f,u,2.66f,names[i],.42f,colors[i]);
        box(p-u*2.26f+n*.14f,u,.13f,.34f,0,2.52f,china,Mosaic);
        if (i==2 || i==3) for (float k:{-1.f,1.f}) {
            box(p+n*.30f+u*k*1.72f,u,.68f,.16f,0,1.93f,i==2?terracotta:sand);
            for(int j=0;j<6;++j) box(p+n*.4f+u*k*1.72f,u,.53f,.02f,.35f+j*.23f,.43f+j*.23f,china);
        }
    }
    rect(c+n*1.45f,u,27,3.6f,.057f,terracotta,WalkBrick);
}
void zhishan(const Building& b,bool detail) {
    float w=b.width,depth=b.depth*.5f;
    vec2 axis=b.axis;
    int bays=int(w/4.2f);
    const float pitch=3.15f;
    for (float s:{-1.f,1.f}) {
        vec2 u=axis*s,n=side(u);
        vec2 p=b.center+n*((depth+5.2f)*.5f);
        // The habitable strip stays behind two walkable balcony edges.
        box(p,u,w,depth-8.3f,0,22.1f,{.59f,.51f,.43f},StripTile);
        for (int j=0;j<=7;++j) {
            float y=.16f+j*pitch;
            box(p,u,w,depth-5.18f,y-.16f,y,china,Mosaic);
            if (j==7) continue;
            vec2 outer=b.center+n*(depth-.09f),inner=b.center+n*5.3f;
            if (j) {
                box(outer,u,w,.20f,y,y+.99f,sand,StripTile);
                box(inner,u,w,.20f,y,y+.99f,sand,StripTile);
                if (detail) for (auto a:{outer,inner})
                    handrail(a-u*w*.5f,a+u*w*.5f,y+1.f,.20f);
            }
            for (int k=0;k<bays;++k) {
                vec2 a=u*(w*((k+.5f)/bays-.5f));
                vec2 q=outer+a-n*1.40f,r=inner+a+n*1.40f;
                glass(q,u,3.31f,y+.29f,y+2.64f,4,2);
                if (!detail) continue;
                box(r-u*1.15f,u,1.f,.12f,y,y+2.38f,{.17f,.20f,.18f});
                glass(r+u*.52f,-u,1.64f,y+.95f,y+2.43f,2,2);
                if ((j+k)%3==1) box(r-n*.16f+u*1.42f,u,.89f,.39f,y+2.14f,y+2.79f,china,Plaster);
                if (j>0 && (7*k+5*j)%4<2) {
                    vec3 fabric[]={{.25f,.32f,.42f},{.84f,.76f,.62f},{.35f,.26f,.30f},{.59f,.68f,.72f}};
                    box(q+n*.72f+u*.76f,u,.58f,.045f,y+1.17f,y+2.2f,fabric[(k+2*j)%4]);
                }
            }
        }
        for(int k=0;k<=bays;++k) {
            vec2 r=b.center+u*(w*(float(k)/bays-.5f));
            bool vent=k>0 && k<bays && k%3==0;
            box(r+n*(depth-.59f),u,vent?1.02f:.38f,1.27f,0,22.23f,china,Mosaic);
            if (vent && detail) {
                box(r+n*(depth+.06f),u,.74f,.11f,3.23f,22.05f,sea);
                for (int t=0;t<81;++t) box(r+n*(depth+.17f),u,.79f,.15f,3.3f+t*.23f,3.36f+t*.23f,china);
            }
            if (k%3==0) limb(xyz(r+n*5.55f,0),xyz(r+n*5.55f,22.12f),.20f,.20f,10,Mosaic,china);
        }
        for(float end:{-1.f,1.f}) {
            vec2 e=p+axis*end*(w*.5f-.015f);
            for(int j=0;j<7;++j) {
                float y=.16f+j*pitch;
                box(e,u,.15f,depth-5.16f,y,y+1.08f,sand,StripTile);
                box(e,u,.17f,depth-5.16f,y+1.08f,y+3.f,china,Mosaic);
            }
        }
    }
    dormEnd(b,-1,b.id=="Z1",detail);
    dormEnd(b,1,b.id=="Z2",detail);
    if (b.id=="Z4") {
        shops(b);
        for(int j=1;j<7;++j) {
            vec2 q=b.center-axis*(w*.5f+.095f);
            box(q,side(axis),26,.2f,j*pitch+.16f,j*pitch+1.14f,sand,StripTile);
            if (detail) handrail(q-side(axis)*12.94f,q+side(axis)*12.94f,j*pitch+1.14f,.19f);
        }
    }
    if (detail) {
        rect(b.center,axis,w-14,10.38f,.06f,terracotta,WalkBrick);
        vec3 p=xyz(b.center,0);
        limb(p,p+vec3(.27f,5.72f,0),.24f,.14f);
        for (int k=0;k<22;++k) {
            vec2 u=direction(k*2.4f);
            vec3 base=p+vec3(.27f,5.65f,0);
            vec3 end=base+xyz(u*2.18f,1.2f+sinf(k*1.85f));
            limb(base,end,.046f,.012f,5);
            for(int f=-6;f<=6;++f) {
                vec3 tip=end+xyz(direction(atan2f(u.y,u.x)+f*.18f)*1.25f,-.61f);
                tri(end,tip,tip+xyz(side(u)*.23f,.02f),{.27f,.42f,.16f});
            }
        }
    }
}
void southDrum(bool high) {
    vec2 c=mapPoint(1413.8f,1065);
    int n=high?36:16;
    for (int i=0;i<n;++i) {
        vec2 d=direction(-2*pi*i/n),e=direction(-2*pi*(i+1)/n);
        vec2 a=c+d*8.15f,b=c+e*8.15f;
        for(int j=0;j<3;++j) {
            float y=j*4.6f;
            panel(a,b,y,y+1.22f,sea,Mosaic);
            panel(a,b,y+1.22f,y+4.6f,tint,GreenPane,{high?1.f:2.f,3});
            if(high) tube(xyz(a,y+1.22f),xyz(a,y+4.6f),.062f,sea);
        }
        panel(a,b,13.8f,14.94f,sea,Mosaic);
        if(high) handrail(a,b,14.94f);
        panel(c+d*9.9f,c+e*9.9f,0,.74f,terracotta,StripTile);
    }
    disc(c,9.9f,.74f,green,Grass,n);
    for (int k=0;k<18;++k) {
        vec2 u=direction(.16f+.155f*k);
        branch(xyz(c+9.15f*u,.72f),side(u),2.f,.54f,green,.22f);
    }
    disc(c,8.15f,14.94f,stone,Roof,n);
}
void hall(const Building& b,bool high) {
    bool third=b.id=="Z11";
    Path shape=third?
        trace({{1366,1016},{1370,1012},{1412,998},{1416,1000},{1420,1063},
               {1408,1063},{1367,1023}}):
        trace({{1332,970},{1360,941},{1397,938},{1397,942},{1416,941},{1418,959},
               {1385,965},{1377,972},{1364,970},{1347,984},{1339,983}});
    vec3 wall=third?terracotta:sand;
    float top=13.8f;
    fill(shape,top,stone,Roof);
    for (int i=0;i<int(shape.size());++i) {
        vec2 a=shape[i],d=shape[(i+1)%shape.size()];
        float w=glm::length(d-a);
        vec2 u=(a-d)/w,v=side(u),p=(a+d)*.5f;
        auto at=[&](float x,float out){return p+u*x+v*out;};
        panel(d,a,0,top,wall,StripTile);
        box(p,u,w+.18f,.42f,top-.36f,top+.36f,third?terracotta:china,StripTile);
        if (w<10 || (third && i==4)) continue;
        int count=std::max(1,int(w/5.8f));
        float bay=w/count;
        bool north=third && i==1,eastEntry=third && i==3,terrace=!third && i==5;
        bool stairs=!third && (i==10 || i==4);
        float entrance=eastEntry?-12.f:0.f;
        for(int k=0;k<count;++k) {
            float x=(k+.5f)*bay-w*.5f;
            if ((north && fabsf(x)<13) || (eastEntry && (fabsf(x-entrance)<18 || (x>11 && x<37))) ||
                (third && i==5 && fabsf(x)<10) || (stairs && fabsf(x)<5)) continue;
            for (int j=0;j<3;++j) {
                float y=j*4.6f;
                float width=third?bay*.71f:bay*.83f;
                float base=y+(third?1.52f:.9f);
                glass(at(x,.08f),u,width,base,y+3.86f,third?4.f:5.f,2);
                if(high) {
                    box(at(x,.1f),u,width+.2f,.32f,base-.14f,base,third?terracotta:china,Mosaic);
                    if (!third && i==0 && !j) for(int m=-6;m<=6;++m)
                        box(at(x+width*m/14.f,.15f),u,.04f,.07f,base,y+3.86f,alloy,Steel);
                }
            }
            if(high && !third && i!=0) box(at(x-bay*.5f,.05f),u,.26f,.27f,0,13.7f,china,Mosaic);
        }
        if(!third) for(int j=1;j<=2;++j) box(p,u,w,.64f,j*4.6f-.32f,j*4.6f+.11f,china,Mosaic);
        if(north || eastEntry) {
            float span=north?22.f:30.f;
            vec2 mid=at(entrance,.24f);
            glass(mid,u,span,.3f,13.44f,span,10);
            for(int j=1;j<3;++j) {
                float h=4.6f*j;
                float len=north?4.6f:.48f;
                box(mid+v*(len*.5f),u,span,len,h-.29f,h+.21f,sea,Mosaic);
                box(mid+v*(len-.19f),u,span,.41f,h+.16f,h+1.32f,north?china:sea,Mosaic);
                if (north || j==1)
                    sign(mid+v*(len+.12f),u,h+.34f,j==1?"中山大学东校园第三食堂":"中山大学东校园第四食堂",
                         .68f,north?china:sea,north?sea:china);
            }
            box(mid+v*1.8f,u,span+1,4.9f,13,13.87f,terracotta,StripTile);
            for(float k:{-1.f,1.f}) {
                vec2 q=mid+u*span*.41f*k+v*3.5f;
                if(north) limb(xyz(q,.02f),xyz(q,13.38f),.53f,.53f,18,Mosaic,china);
                else box(q,u,.88f,.88f,0,13.35f,china,Mosaic);
            }
            steps(mid+v*.3f,u,span-.4f,.88f,5,false);
            if(high) {
                for(int k=-3;k<=3;++k) {
                    vec2 q=mid+u*float(k)*2.36f+v*.17f;
                    box(q,u,2.28f,.29f,.8f,3.79f,sea);
                    glass(q+v*.17f,u,2.15f,.88f,3.69f,2,2);
                    for (float t:{-.12f,.12f}) box(q+u*t+v*.23f,u,.048f,.07f,1.57f,2.4f,alloy,Steel);
                }
                if (eastEntry) {
                    for(int k=0;k<19;++k) {
                        float x=12+k*1.26f;
                        box(at(x,.23f),u,.38f,1.72f,3.3f+.19f*k,13.75f,china,Mosaic);
                    }
                    sign(at(6,.27f),u,3.4f,"至善学生活动中心",.49f,sea);
                }
            }
        }
        if (third && i==5) {
            box(at(0,2.15f),u,23,4.86f,7.3f,7.58f,alloy,Steel);
            if(high) for(int j=-6;j<=6;++j)
                box(at(j*1.77f,2.12f),u,.1f,4.82f,7.04f,7.32f,sea);
            for(int j=0;j<26;++j) box(at(j*.325f-4,1.58f),u,.33f,2.8f,0,(j+1)*4.6f/26,terracotta,StripTile);
            for(float k:{.32f,2.85f}) tube(xyz(at(-4,k),1.11f),xyz(at(4.25f,k),5.53f),.055f);
        }
        if (stairs || terrace) {
            float width=stairs?9.6f:25.f;
            vec2 mid=at(0,2.18f);
            box(mid,u,width,4.75f,4.08f,4.6f,china,Mosaic);
            box(mid,u,width,5.08f,terrace?8.2f:13.36f,terrace?8.37f:13.94f,terrace?sea:china);
            for(int k:{-1,1}) box(mid+u*(width*.465f*k)+v*1.97f,u,.46f,.57f,.06f,terrace?8.2f:13.45f,china,Mosaic);
            if(stairs) {
                steps(at(0,4.55f),u,8.f,4.6f,22,true);
                rect(at(0,10.8f),u,12.5f,4.1f,.085f,ivory,Paving);
                if (high) {
                    for(int j=-3;j<=3;++j)
                        box(at(j*1.3f,2.28f),u,.135f,4.8f,13.12f,13.38f,china);
                    for(int j=-1;j<=1;++j)
                        box(at(0,2.3f+j*1.55f),u,9.4f,.14f,13.12f,13.38f,china);
                    for(int j=0;j<5;++j)
                        box(at(-2.86f+j*1.45f,.6f),u,.084f,.16f,4.6f,8.68f,sea);
                    handrail(at(-3.99f,4.22f),at(-3.99f,.57f),4.6f);
                    handrail(at(3.99f,4.22f),at(3.99f,.57f),4.6f);
                }
                sign(at(0,4.88f),u,13.37f,"中山大学东校园第五食堂",.66f,sea,{.98f,.8f,.38f});
                glass(at(0,.46f),u,7.7f,4.6f,8.86f,8,3);
            } else {
                if(high) handrail(at(-12.38f,4.48f),at(12.38f,4.48f),4.6f);
                for(int j=-6;j<=6;++j) box(at(j*1.97f,2.3f),u,.11f,4.9f,8.34f,8.54f,china);
                sign(at(0,4.72f),u,4.07f,"中山大学东校园第五食堂",.53f,sea);
                glass(at(-17,.54f),u,8.9f,.1f,13.f,7,9);
            }
        }
    }
    if(third) southDrum(high);
    box(b.center,b.axis,15,9,top,top+1.7f,wall,StripTile);
    box(b.center,b.axis,16,10,top+1.7f,top+1.91f,china);
}
