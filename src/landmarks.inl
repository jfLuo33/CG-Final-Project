// Mesh builders for the photographed sites. Dimensions are in approximate metres.
// A facade is parameterized by its right vector u and outward normal side(u).
static constexpr vec3 china{.88f,.87f,.83f}, sand{.72f,.55f,.39f}, terracotta{.65f,.415f,.36f};
static constexpr vec3 sea{.16f,.34f,.315f}, tint{.255f,.354f,.365f}, alloy{.60f,.635f,.635f};
void tube(vec3 a,vec3 b,float r=.032f,vec3 col=alloy) {
    limb(a,b,r,r,6,Steel,col);
}
#include "details.inl"
#include "balconies.inl"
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
#include "residential_detail.inl"
void dormEnd(const Building& b,float signEnd,bool entry,bool detail) {
    vec2 normal=b.axis*signEnd,u=-signEnd*side(b.axis);
    vec2 front=b.center+normal*(b.width*.5f);
    vec2 c=front-normal*3.4f;
    const float pitch=3.15f, gap=5.2f;
    for(float s:{-1.f,1.f}) {
        box(c+u*s*2.572f-normal*2.792f,u,.348f,.344f,.02f,22.08f,china,Mosaic);
        if(detail) rainpipe(c+u*s*4.58f-normal*2.776f,u,21.93f);
    }
    for (int j=0;j<=7;++j) {
        float h=j*pitch+.16f;
        if(entry && j>0 && j<7) {
            // Cut out the stairwell. The inner gallery remains continuous.
            box(c-normal*2.917f,u,2*gap,.864f,h-.16f,h,china,Mosaic);
            for(float s:{-1.f,1.f})
                box(c+u*s*3.771f-normal*1.211f,u,2.858f,2.544f,h-.16f,h,china,Mosaic);
        } else box(c-normal*1.65f,u,2*gap,3.4f,h-.16f,h,china,Mosaic);
        if (j<7) {
            box(c-normal*3.25f,u,2*gap,.21f,h,h+.93f,sand,StripTile);
            box(c-normal*3.25f,u,2*gap,.26f,h+.93f,h+1.007f,china,Mosaic);
            if (detail) handrail(c-normal*3.25f-u*gap,c-normal*3.25f+u*gap,h+.93f,.23f);
            if (j) {
                for (float s:{-1.f,1.f}) {
                    vec2 p=c+u*s*3.74f;
                    box(p,u,3.f,.21f,h,h+.93f,sand,StripTile);
                    if (detail) handrail(p-u*1.5f,p+u*1.5f,h+.93f,.23f);
                }
                if (!entry) {
                    box(c,u,5.03f,.213f,h,h+.941f,sand,StripTile);
                    if(detail) handrail(c-2.45f*u,c+2.45f*u,h+.95f,.2f);
                }
            }
            if (entry) {
                stairReturn(c,u,h,detail,j);
                for(float s:{-1.f,1.f}) balconyCheek(b,c,u,h,s,j,detail);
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
                if(detail) {
                    disc(c+normal*1.55f,.135f,h-.154f,china,Fixture,18);
                    for(float s:{-1.f,1.f})
                        box(c+u*s*2.27f+normal*.349f,u,.161f,.47f,h-.225f,h-.124f,china,Mosaic);
                }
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
    if(detail) towerEntrance(b,c,u,hand);
    sign(door+normal*2.166f,u,3.023f,b.id[0]=='G'?b.name:(b.id=="Z1"?"至善园 ① 号":"至善园 ② 号"),.339f,china,sea);
}
#include "zhishan_shops.inl"
void zhishan(const Building& b,bool detail) {
    float w=b.width,depth=b.depth*.5f;
    vec2 axis=b.axis;
    int bays=int(w/4.2f);
    const float pitch=3.15f;
    const vec3 straw{.82f,.704f,.46f};
    for (float s:{-1.f,1.f}) {
        vec2 u=axis*s,n=side(u);
        vec2 p=b.center+n*((depth+5.2f)*.5f);
        // The habitable strip stays behind two walkable balcony edges.
        box(p,u,w,depth-8.3f,0,22.1f,{.59f,.51f,.43f},StripTile);
        for (int j=0;j<=7;++j) {
            float y=.16f+j*pitch;
            box(p,u,w,depth-5.18f,y-.16f,y,china,Mosaic);
            if (j==7) {
                box(b.center+n*(depth-.13f),u,w,.26f,y,y+.45f,china,Mosaic);
                box(b.center+n*5.34f,u,w,.22f,y,y+.45f,china,Mosaic);
                continue;
            }
            vec2 outer=b.center+n*(depth-.09f),inner=b.center+n*5.3f;
            if(detail) {
                for (float t:{.43f,.61f}) {
                    vec2 conduit=inner+n*t;
                    tube(xyz(conduit-u*(w*.5f),y+2.86f),xyz(conduit+u*(w*.5f),y+2.86f),.039f,
                         t<.5f?vec3(.59f,.24f,.16f):stone);
                }
                if (j) {
                    box(inner,u,w,.245f,y+.94f,y+1.0f,china,Mosaic);
                    for(float e:{-1.f,1.f})
                        galleryCorner(inner+u*e*(w*.5f-6.65f),-e*u,-n,y);
                }
            }
            if (j) {
                box(outer,u,w,.20f,y,y+.99f,straw,StripTile);
                box(inner,u,w,.20f,y,y+.94f,straw,StripTile);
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
                corridorBay(r,u,y,j,k);
                if (j>0) dryingRack(q+n*.736f,u,y,w/bays,j);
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
            if((end<0 && b.id=="Z1") || (end>0 && (b.id=="Z2" || b.id[0]=='G'))) continue;
            vec2 e=p+axis*end*(w*.5f-.015f);
            for(int j=0;j<7;++j) {
                float y=.16f+j*pitch;
                box(e,u,.15f,depth-5.16f,y,y+1.08f,sand,StripTile);
                box(e,u,.17f,depth-5.16f,y+1.08f,y+3.f,china,Mosaic);
            }
        }
    }
    dormEnd(b,-1,b.id=="Z1",detail);
    dormEnd(b,1,b.id=="Z2" || b.id[0]=='G',detail);
    roofline(b,detail,true);
    if (b.id=="Z4") {
        shops(b,detail);
        for(int j=1;j<7;++j) {
            vec2 q=b.center-axis*(w*.5f+.095f);
            box(q,side(axis),26,.2f,j*pitch+.16f,j*pitch+1.14f,sand,StripTile);
            if (detail) handrail(q-side(axis)*12.94f,q+side(axis)*12.94f,j*pitch+1.14f,.19f);
        }
    }
    if (detail) {
        rect(b.center,axis,w-14,10.38f,.06f,terracotta,WalkBrick);
        // A fan palm with ribbed, drooping leaf fans and an open soil bed.
        vec3 p=xyz(b.center,0);
        box(b.center,axis,3.3f,3.3f,.06f,.42f,terracotta,StripTile);
        box(b.center,axis,3.42f,3.42f,.42f,.51f,stone,Plaster);
        rect(b.center,axis,3.06f,3.06f,.517f,{.245f,.186f,.134f});
        limb(p,p+vec3(.27f,6.48f,0),.24f,.14f,12);
        for(int j=1;j<37;++j) {
            vec3 q=p+vec3(.0075f*j,.52f+j*.162f,0);
            float radius=.265f-j*.0026f;
            limb(q,q+vec3(0,.046f,0),radius,radius*.98f,10);
        }
        for (int k=0;k<30;++k) {
            float ang=k*2.4f,level=float(k)/29;
            vec2 u=direction(ang);
            vec3 base=p+vec3(.27f,5.83f+level*.6f,0);
            vec3 end=base+xyz(u*(1.97f-level*.75f),-.5f+level*2.5f);
            limb(base,end,.049f,.017f,6,Plain,{.34f,.39f,.17f});
            for(int f=-12;f<=12;++f) {
                float t=f/12.f;
                vec2 dir=direction(ang+t*1.19f);
                vec3 tip=end+xyz(dir*(1.64f-.37f*t*t),-.99f+level*1.81f+.11f*sinf(21.f*t));
                vec3 mid=glm::mix(end,tip,.57f)+vec3(0,.35f,0);
                vec3 rib=xyz(side(dir)*.06f,0);
                vec3 color=glm::mix(vec3(.14f,.29f,.11f),vec3(.49f,.61f,.19f),level*.75f+.19f*cosf(ang));
                blade(glm::mix(end,mid,.52f),tip,rib*1.25f,color);
                tri(end,mid-rib,mid+rib,color);
            }
        }
        for(int i=0;i<112;++i) {
            vec2 d=direction(i*2.4f);
            vec3 a=p+xyz(d*(.33f+.88f*fabsf(sinf(i*3.71f))),.515f);
            blade(a,a+xyz(d*.31f,.29f+.14f*sinf(i*.63f)),xyz(side(d)*.081f,0),{.28f,.45f,.18f});
        }
        for(float s:{-1.f,1.f}) {
            vec2 v=side(axis)*s;
            vec2 q=b.center+v*4.65f;
            rect(q,axis,w-14.f,1.06f,.068f,stone,Paving);
            for(int j=0;j<3;++j) {
                vec2 c=b.center+axis*s*(w*.5f-7.34f-1.3f*j);
                box(c,axis,.125f,10.7f,22.f,22.29f,china,Steel);
            }
        }
    }
}
