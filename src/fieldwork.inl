// December field references. These are facade modules, not measured footprints.
void clippedShrub(vec2 p,float ground,float height,float radius,float phase) {
    const auto base=xyz(p,ground);
    for(int i=0;i<11;++i) {
        vec2 dir=direction(i*2.4f+phase);
        vec3 tip=base+xyz(dir*(radius*.62f),height*.71f);
        limb(base,tip,.032f,.009f,4);
        for(int j=0;j<3;++j) {
            vec3 greenTint=vec3(.59f,.89f,.51f)*(.72f+.19f*cosf(i*3.73f+j));
            vec3 q=tip+xyz(direction(i*1.9f+j*2.1f)*(.24f*radius),-.26f*height+.055f*sinf(i*2.f));
            branch(q,direction(phase+i+j*2.65f),radius*1.25f,height*.59f,greenTint,.06f);
        }
    }
}

// The single Shensi photograph identifies the type of corner, not a door number.
// Keep the two wings apart at ground level and wrap the gallery around the stair.
void shensiEnd(const Building& b,float end,bool detailed,vec3 salmon) {
    vec2 n=b.axis*end,u=-side(n),p=b.center+n*(b.width*.5f);
    auto at=[&](float x,float z){return p+u*x+n*z;};
    const float pitch=3.15f,h=pitch*b.floors+.18f;
    vec2 c=at(-2.12f,-1.82f);
    int slices=detailed?18:8;
    auto curve=[&](int i,float r){float a=pi*(float(i)/slices-.5f);return c+(u*sinf(a)+n*cosf(a))*r;};
    for(int j=0;j<=b.floors;++j) {
        float y=.18f+j*pitch;
        box(at(0,-3.48f),u,8.72f,3.42f,y-.18f,y,china,Mosaic);
        box(at(2.18f,-1.08f),u,4.38f,1.52f,y-.18f,y,china,Mosaic);
        const float top=y+(j==0?pitch-.18f:(j==b.floors?.25f:.90f));
        for(int i=0;i<slices;++i) {
            auto a=curve(i,2.19f),z=curve(i+1,2.19f);
            auto v=curve(i,2.04f),w=curve(i+1,2.04f);
            tri(xyz(c,y),xyz(a,y),xyz(z,y),stone);
            tri(xyz(c,y-.18f),xyz(z,y-.18f),xyz(a,y-.18f),china);
            panel(a,z,y-.18f,top,salmon,Mosaic);
            panel(w,v,y,top,salmon,Mosaic);
            panel(a,z,top,top+.067f,china,Mosaic);
            quad(xyz(a,top+.067f),xyz(z,top+.067f),xyz(w,top+.067f),xyz(v,top+.067f),china);
            if(j>0 && j<b.floors) {
                tube(xyz(a,top+.24f),xyz(z,top+.24f),.032f);
                if(detailed && i%3==0) tube(xyz(a,top+.07f),xyz(a,top+.24f),.022f);
            }
        }
        if(j==b.floors) break;
        if(j) {
            // Recessed opening and guard at the white tiled stair core.
            box(at(3.08f,-.21f),u,2.49f,.43f,y,y+.90f,china,Mosaic);
            box(at(3.08f,-.21f),u,2.49f,.43f,y+2.72f,y+pitch,china,Mosaic);
            glass(at(3.08f,-1.71f),u,2.38f,y+.78f,y+2.76f,3,2);
            if(detailed) {
                for(int k=0;k<12;++k) tube(xyz(at(2.16f+k*.16f,.036f),y+.89f),xyz(at(2.16f+k*.16f,.036f),y+2.11f),.02f);
                for(float l:{1.33f,1.72f,2.11f}) tube(xyz(at(2.f,.045f),y+l),xyz(at(4.09f,.045f),y+l),.026f);
            }
            box(at(.97f,-.38f),u,1.91f,.18f,y,y+.98f,salmon,Mosaic);
            box(at(.97f,-.38f),u,1.97f,.21f,y+.98f,y+1.04f,china,Mosaic);
            if(detailed) handrail(at(.02f,-.38f),at(1.92f,-.38f),y+1.04f,.20f);
        }
        for(float x:{6.51f,10.93f}) {
            vec2 win=at(x,.093f);
            box(win,u,.48f,.115f,y+1.63f,y+2.13f,china,Mosaic);
            glass(win+n*.065f,u,.38f,y+1.68f,y+2.08f,1,1);
        }
        if(detailed) for(float dy:{.32f,.55f})
            box(at(8.79f,.028f),u,8.82f,.026f,y+dy,y+dy+.031f,china);
    }
    for(float x:{1.89f,4.25f}) box(at(x,-.35f),u,.44f,.99f,0,h+.21f,china,Mosaic);
    box(at(3.11f,-.34f),u,2.31f,.19f,0,.78f,salmon,Mosaic);
    box(at(3.1f,-2.31f),u,2.43f,.26f,0,h,tint,Plaster);
    steps(at(.90f,-.32f),u,1.69f,.22f,2,false);
    if(!detailed) return;
    vec2 mount=at(4.8f,.15f);
    tube(xyz(mount,2.91f),xyz(mount+n*.45f,2.91f),.033f,china);
    box(mount+n*.38f,u,.23f,.34f,2.81f,2.98f,china);
    box(mount+n*.55f,u,.15f,.035f,2.82f,2.95f,window);
    if(b.id=="S5" && end>0) {
        // A small bed at the model viewpoint. Keep the entrance clear.
        box(at(5.28f,.25f),u,1.88f,.41f,.02f,.46f,salmon,Mosaic);
        rect(at(8.87f,3.26f),u,7.59f,6.21f,.066f,green,Grass);
        clippedShrub(at(7.9f,2.03f),.061f,1.33f,.93f,.13f);
        rect(at(.89f,2.9f),u,2.29f,5.51f,.06f,stone,Paving);
        // Irregular patch of exposed soil around the tree at the corner.
        auto edge=[&](int i) {
            float a=i*pi/17, k=1+.111f*cosf(5*a)+.06f*sinf(11*a);
            return at(4.8f+2.97f*k*cosf(a),6.7f+1.52f*k*sinf(a));
        };
        for(int i=0;i<34;++i)
            tri(xyz(at(4.8f,6.7f),.104f),xyz(edge(i),.078f),xyz(edge(i+1),.078f),{.36f,.16f,.10f},Plaster);
        for(int i=0;i<98;++i) {
            vec2 q=glm::mix(at(4.8f,6.7f),edge(i%34),sqrtf(.52f+.47f*cosf(i*8.1f)));
            vec2 axis=direction(i*1.71f);
            tri(xyz(q,.114f),xyz(q+axis*.133f,.115f),xyz(q+side(axis)*.05f,.13f),{.49f,.30f,.16f});
        }
    }
}

// A cluster of short, arching pinnate palms. Each crown has its own lean,
// separate tapered rachises and paired leaflets, distinct from the tall avenue palms.
void islandPalms(vec2 root,float phase,bool detailed) {
    for(int stem=0;stem<3;++stem) {
        vec2 lean=direction(phase+stem*2.1f);
        float height=2.27f+.55f*sinf(phase+stem*4.12f);
        vec3 a=xyz(root+lean*.26f,.21f),head=xyz(root+lean*1.03f,height);
        limb(a,head,.16f,.093f,7);
        for(int j=0;j<14;++j) {
            float f=float(j)/13;
            vec2 dir=direction(phase+2.4f*j+stem*.43f),v=side(dir);
            auto spine=[&](float t) {
                return head+xyz(dir*((2.32f-1.26f*f*f)*t),t*(1.36f+2.f*f)-t*t*(2.55f-1.07f*f));
            };
            vec3 col=glm::mix(vec3(.135f,.31f,.115f),vec3(.50f,.63f,.23f),.12f+f*.68f+.11f*sinf(j));
            if(!detailed) {blade(head,spine(1),xyz(v*.36f,0),col);continue;}
            for(int i=0;i<5;++i) limb(spine(i*.2f),spine((i+1)*.2f),.029f-i*.005f,.024f-i*.005f,4,Plain,col);
            for(int i=2;i<16;++i) for(float s:{-1.f,1.f}) {
                float t=(i+.19f*s)/16,span=.51f*sinf(t*2.99f);
                vec3 base=spine(t);
                blade(base,base+xyz(dir*.26f+v*(span*s),-.07f-.72f*span),xyz(dir*.067f,.01f),col*(1+.09f*cosf(i*2.1f)));
            }
        }
    }
}

void islandWalk(vec2 center) {
    // Red curb inside the sidewalk. Openings at either end of the path.
    for(int k=0;k<132;++k) {
        vec2 r=direction(k*pi/66);
        if(fabsf(r.y)>.067f) box(center+r*19.98f,side(r),.944f,.16f,.187f,.298f,terracotta,StripTile);
    }
    // Two slatted benches along the path, above the island's 21 cm raised lawn.
    for(float x:{-7.25f,5.4f}) {
        int start=size();
        bench(center+vec2(x,1.68f),-east);
        for(int i=start;i<size();++i) data[i].pos.y+=.204f;
    }
    // The two additional viewpoints show the path as well as seats facing the road.
    for(float x:{-4.8f,5.32f}) {
        int start=size();
        bench(center+vec2(x,17.71f),-east);
        for(int i=start;i<size();++i) data[i].pos.y+=.21f;
    }
    vec2 lamp=center+vec2(.66f,2.42f);
    tube(xyz(lamp,.21f),xyz(lamp,6.88f),.089f,china);
    tube(xyz(lamp,.21f),xyz(lamp,.84f),.147f,stone);
    for(int j=0;j<4;++j) {
        vec2 r=direction(pi*.5f*j+.34f),c=lamp+r*.67f;
        tube(xyz(lamp,6.27f),xyz(c,6.99f),.043f,china);
        box(c,r,.68f,.41f,6.98f,7.12f,china,Steel);
        box(c,r,.59f,.355f,6.957f,6.98f,ivory,Lamp);
    }
    vec3 amber{.89f,.709f,.309f};
    for(int k=0;k<38;++k) {
        vec2 d=direction(1.24f+.032f*k);
        rect(center+d*29.32f,side(d),.952f,.102f,.153f,amber);
        if(k>14 && k<26 && k%2==0) rect(center+d*30.14f,direction(1.24f+.032f*k+.38f),1.8f,.118f,.154f,amber);
    }
}
void islandHedges(vec2 center) {
    for(int j=-12;j<=12;++j) {
        if(j==0 || j==1 || (j>=4 && j<=6) || (j>=-8 && j<=-6)) continue;
        for(float d:{-1.f,1.f}) clippedShrub(center+vec2(j*.97f,d*2.14f),.21f,.70f,.58f,j*2.4f+d);
    }
    for(int i=0;i<240;++i) {
        float f=i*2.39996f;
        vec2 pos=center+direction(f)*(17.3f+2.46f*fabsf(sinf(i*7.91f)));
        if(fabsf(pos.y-center.y)<1.17f) continue;
        vec2 a=direction(f*17.5f);
        tri(xyz(pos,.224f),xyz(pos+a*.132f,.22f),xyz(pos+side(a)*.07f,.247f),{.53f,.32f,.18f});
    }
}
