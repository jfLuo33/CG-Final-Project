// M4, East Campus outpatient clinic. Local +X is east and +Z south.
// The west elevation resolves three floors. Depths, the roof and the unobserved
// south windows are estimates constrained by the existing M4 site envelope.
void clinic(const Building& b,bool high) {
    const vec2 x=b.axis,z=side(x);
    auto p=[&](float a,float d){return b.point(a,d);};
    constexpr vec3 tile{.846f,.647f,.403f}, joint{.44f,.323f,.238f};
    constexpr vec3 jade{.227f,.493f,.466f}, scarlet{.75f,.088f,.085f};
    constexpr float H=12.24f;
    // The two end wings stand proud of the recessed west doors. On the east
    // the ground floor extends under a white mosaic fascia, enclosing a lawn.
    box(p(-3.5f,0),x,24.f,16,0,H,tile,StripTile);
    box(p(10.65f,0),x,4.3f,16,0,4.15f,tile,StripTile);
    box(p(10.71f,0),x,4.42f,16,3.23f,4.43f,china,Mosaic);
    box(p(10.79f,0),x,4.58f,16,4.43f,4.53f,tile,StripTile);
    box(p(-3.5f,0),x,26.2f,16,H,H+.26f,china,Mosaic);
    rect(p(-3.5f,0),x,25.65f,16,H+.27f,stone,Roof);
    roofHatch(p(-4.61f,-1.81f),x,H+.27f,tile,high);
    roofPlant(p(6.72f,12.761f),x,H+.27f,3,high);
    roofPlant(p(-9.2f,-12.46f),-x,H+.27f,2,high);

    // Glazing is inset behind the projecting frames and transoms. The small
    // air intakes are modelled with individual angled fins in the near mesh.
    auto panes=[&](vec2 c,vec2 u,float w,float y,float h,int divisions,bool bars=false) {
        vec2 n=side(u);
        glass(c+n*.034f,u,w,y,y+h,float(divisions),1);
        if(!high) return;
        for(int j=0;j<=divisions;++j)
            box(c+u*(w*(float(j)/divisions-.5f))+n*.067f,u,.065f,.123f,y,y+h,sea,Steel);
        for(float f:{0.f,.76f,1.f})
            box(c+n*.062f,u,w+.075f,.115f,y+h*f-.033f,y+h*f+.033f,sea,Steel);
        if(!bars) return;
        for(float i=.08f;i<w;i+=.15f)
            box(c+u*(i-w*.5f)+n*.157f,u,.017f,.021f,y,y+h,alloy,Steel);
        for(float f:{.36f,.74f})
            box(c+n*.158f,u,w,.022f,y+h*f,y+h*f+.025f,alloy,Steel);
    };
    auto vent=[&](vec2 c,vec2 u,float w,float y,float h) {
        vec2 n=side(u);
        box(c+n*.065f,u,w,.145f,y,y+h,high?enamel:jade,Steel);
        if(!high) return;
        for(float s:{-.49f,0.f,.49f})
            box(c+n*.154f+u*w*s,u,.054f,.071f,y,y+h,jade,Steel);
        for(float a=.024f;a<h-.064f;a+=.103f) {
            vec2 l=c-u*(.5f*w)+n*.186f,r=l+u*w;
            quad(xyz(l,y+a),xyz(r,y+a),xyz(r-n*.047f,y+a+.069f),
                 xyz(l-n*.047f,y+a+.069f),jade,Steel);
        }
    };
    for(float s:{-1.f,1.f}) {
        float mid=s*12.4f;
        box(p(0,mid),x,36,8.8f,0,8.25f,tile,StripTile);
        // Open top-floor corner loggia, visible to the right of the main doors.
        box(p(1.65f,mid),x,32.7f,8.8f,8.25f,H,tile,StripTile);
        box(p(-16.35f,mid),x,3.3f,8.8f,8.25f,9.27f,tile,StripTile);
        box(p(-16.35f,mid),x,3.3f,8.8f,11.91f,H,china,Mosaic);
        for(int k=-1;k<=1;++k)
            box(p(-17.74f,mid+k*4.14f),x,.52f,.52f,9.27f,11.91f,china,Mosaic);
        panes(p(-14.7f,mid),z,6.9f,9.33f,2.11f,5);
        box(p(0,mid+s*.55f),x,38.16f,9.9f,H,H+.26f,china,Mosaic);
        rect(p(0,mid+s*.43f),x,37.53f,9.66f,H+.27f,stone,Roof);

        // North photograph: continuous green window ribbons interrupted by
        // white tiled pilasters. The plaque and AC brackets face the lawn.
        vec2 u=x*s,n=side(u);
        for(int k=-3;k<=3;++k) {
            vec2 q=p(k*4.86f,s*16.8f);
            for(int j=0;j<3;++j) {
                if(j==2 && k==-3) continue;
                float y=j*4.08f;
                panes(q,u,4.39f,y+1.43f,2.29f,5,j==0 && s<0 && k==-3);
                if(j<2) vent(q,u,2.1f,y+(j==1?.53f:.26f),j==1?.82f:.94f);
            }
            if(k<3) {
                float top=k==-3?9.25f:H;
                box(q+x*2.43f+n*.05f,u,.435f,.143f,0,top,china,Mosaic);
            }
            if(!high || s>0 || (k!=-3 && k!=1)) continue;
            for(float a:{-1.65f,1.65f}) {
                vec2 base=q+u*a+n*.28f;
                kit("unit",xyz(base,.43f),u);
                for(float t:{-.31f,.31f})
                    box(base+u*t,u,.05f,.56f,.375f,.43f,alloy,Steel);
                tube(xyz(base,.84f),xyz(base-n*.34f,.84f),.035f,china);
            }
        }
        if(high) rainpipe(p(12.16f,s*17.02f),u,H-.47f);

        // Warm blank gables have fine horizontal joints. The west sides have
        // a barred window; the eastern sides have small exhaust grilles instead.
        vec2 west=p(-18,mid),back=p(18,mid);
        box(west-x*.022f,z,3.56f,.067f,.98f,3.62f,china,Mosaic);
        panes(west-x*.065f,z,3.32f,1.1f,2.4f,4,true);
        panes(back,-z,7.3f,9.45f,2.1f,7);
        if(high) {
            for(float a:{-2.22f,2.22f}) {
                vec2 q=back+z*a;
                vent(q,-z,.54f,3.94f,.32f);
                box(q+x*.01f,z,.025f,.032f,0,9.42f,joint);
                box(west+z*a-x*.01f,z,.025f,.032f,0,9.26f,joint);
            }
            for(float h:{4.07f,8.21f}) for(float end:{-1.f,1.f})
                box(p(end*18.01f,mid),z,8.79f,.025f,h,h+.032f,joint);
        }
        // Inner returns, facing the side ramp and waiting area.
        for(int k=0;k<3;++k) {
            panes(p(16.35f,s*8.f),-s*x,1.16f,1.12f+4.11f*k,2.05f,2);
            if(k>0) panes(p(11.32f,s*8.f),-s*x,2.19f,1.12f+4.11f*k,2.05f,2);
        }
        panes(p(13.79f,s*8.f),-s*x,1.26f,.45f,2.16f,2);
    }
    sign(p(-14.52f,-16.93f),-x,4.02f,"明德园 4号",.245f,alloy,enamel);

    for(int i=0;i<6;++i) {
        float d=(i-2.5f)*(16.f/6);
        for(int k=0;k<2;++k) {
            float y=4.99f+k*4.08f;
            panes(p(-15.5f,d),z,2.16f,y,2.13f,2);
            panes(p(8.5f,d),-z,2.26f,y,2.14f,2);
        }
        if(i==5) continue;
        float a=d+8.f/6;
        box(p(-15.54f,a),z,.416f,.127f,4.95f,H,china,Mosaic);
        box(p(8.54f,a),z,.416f,.127f,4.53f,H,china,Mosaic);
    }

    // West outpatient entrance. The canopy runs past the doors and over the
    // pair of small vents. A thin lattice leaves visible gaps between braces.
    vec2 door=p(-15.5f,-3.58f);
    box(door-x*.052f,z,7.95f,.17f,0,3.93f,enamel);
    panes(door-x*.155f,z,6.84f,.56f,2.69f,6);
    sign(door-x*.38f,z,1.72f,"中大东校园门诊部",.176f,sea);
    sign(p(-15.65f,.97f),z,2.37f,"东校园门诊部",.147f,{.17f,.345f,.56f});
    for(float d:{4.f,6.47f}) vent(p(-15.5f,d),z,1.48f,2.87f,1.06f);
    steps(door-x*.94f,z,8.76f,.56f,4,false);
    box(door-x*.47f,z,8.76f,.95f,0,.56f,stone,Plaster);
    box(p(-16.54f,0),z,15.61f,2.13f,4.33f,4.39f,alloy,Steel);
    if(high) {
        box(door-x*.259f,z,1.09f,.073f,3.43f,3.77f,scarlet);
        box(door+z*2.67f-x*.282f,z,.49f,.104f,3.29f,3.56f,jade);
        for(float s:{-1.f,1.f}) {
            box(door+z*(s*3.6f)-x*.245f,z,.245f,.089f,.6f,3.39f,scarlet);
            for(int i=-1;i<=1;++i) {
                vec2 q=door+z*(i*2.28f+s*.142f)-x*.326f;
                tube(xyz(q,1.12f),xyz(q,2.19f),.026f,alloy);
                for(float h:{1.2f,2.11f}) tube(xyz(q,h),xyz(q+x*.13f,h),.02f,alloy);
            }
        }
        // Only the lower character is unobstructed in the source photograph.
        // The abbreviated name here follows the legible glass-door text.
        int line=0;
        for(const char* ch:{"门","诊","部"})
            sign(p(-18.043f,-9.17f),z,6.66f-(line++)*1.11f,ch,.88f,tile,{.98f,.865f,.55f});
        for(int i=-5;i<=5;++i) {
            float d=i*1.48f;
            box(p(-16.58f,d),z,.08f,2.24f,4.19f,4.37f,china,Steel);
            box(p(-15.58f,d),z,.17f,.19f,3.86f,4.35f,china,Steel);
            tube(xyz(p(-15.64f,d),3.91f),xyz(p(-17.19f,d),4.25f),.056f,china);
            if(i%2==0) box(p(-16.48f,d+.24f),z,.185f,.93f,4.305f,4.34f,ivory,Fixture);
        }
        for(int k=0;k<7;++k)
            box(p(-15.68f-k*.32f,0),z,15.63f,.055f,4.26f,4.34f,alloy,Steel);
    }

    // The grass court recesses between the wings. Two gently sloped paths
    // connect the flush eastern apron to the raised landing at the side doors.
    for(float d:{-6.21f,-2.91f,2.91f,6.21f}) {
        panes(p(12.8f,d),-z,2.93f,1.37f,1.85f,3);
        vent(p(12.8f,d),-z,1.71f,.63f,.64f);
    }
    panes(p(12.8f,0),-z,2.03f,.46f,2.35f,2);
    box(p(13.77f,0),x,1.94f,16,0,.46f,stone,Paving);
    for(float s:{-1.f,1.f}) {
        float d=s*6.84f;
        auto ramp=[&](float t,float off,float dy) {
            return xyz(p(14.74f+t*6.37f,d+off),.46f-.42f*t+dy);
        };
        quad(ramp(0,1.11f,0),ramp(1,1.11f,0),ramp(1,-1.11f,0),ramp(0,-1.11f,0),
             stone,Paving,{6.37f,2.22f});
        float off=-s*1.04f;
        for(float a:{-1.11f,1.11f}) {
            vec3 start=ramp(0,a,0),end=ramp(1,a,0);
            vec3 low=xyz(xz(start),.005f),toe=xyz(xz(end),.005f);
            if(a>0) quad(low,toe,end,start,stone);
            else quad(toe,low,start,end,stone);
        }
        if(high) {
            for(float h:{.53f,.92f}) tube(ramp(0,off,h),ramp(1,off,h),.034f);
            for(int j=0;j<=4;++j) tube(ramp(j*.25f,off,0),ramp(j*.25f,off,.92f),.028f);
        }
    }
    rect(p(23.08f,0),x,4.f,16,.04f,stone,Paving);
    rect(p(27.35f,0),x,4.56f,33,.034f,asphalt,Asphalt);
    rect(p(-26.05f,0),x,16.36f,33.71f,.058f,asphalt,Asphalt);
    rect(p(-16.72f,0),x,2.51f,16,.055f,asphalt,Asphalt);
    rect(p(-28,-23.7f),x,6.45f,13.91f,.035f,asphalt,Asphalt);
    if(!high) return;
    handrail(p(14.66f,-5.8f),p(14.66f,5.8f),.46f,.92f);
    // Small repairs and fire standpipe on the north-east corner.
    box(p(18.013f,-10.78f),z,2.44f,.034f,1.81f,3.91f,{.856f,.712f,.56f},StripTile);
    box(p(18.013f,-10.23f),z,1.22f,.034f,.83f,1.81f,{.864f,.751f,.622f},StripTile);
    vec2 riser=p(18.24f,-8.77f);
    tube(xyz(riser,.18f),xyz(riser,1.26f),.068f,scarlet);
    for(float h:{.29f,1.16f}) {
        tube(xyz(riser-x*.29f,h),xyz(riser+x*.16f,h),.067f,scarlet);
        tube(xyz(riser+x*.13f,h),xyz(riser+x*.21f,h),.093f,alloy);
    }
    parkedScooters(p(25.64f,5.52f),-z,3,.034f);
    bike(p(25.66f,3.14f),glm::normalize(x+z*.46f),{.07f,.665f,.795f});
    bike(p(-20.22f,-9.01f),glm::normalize(-x+z*.42f),{.08f,.59f,.759f});
    for(float a:{-1.f,1.f}) {
        vec2 tree=door+z*(a*4.83f)-x*(a<0?3.73f:1.56f);
        limb(xyz(tree,.05f),xyz(tree,1.32f),.073f,.042f);
        for(int k=0;k<12;++k) {
            vec2 d=direction(k*2.4f);
            branch(xyz(tree+d*.33f,.75f+.36f*sinf(k*2.13f)),side(d),1.26f,1.26f,
                   {.83f,1.05f,.74f},.29f);
        }
    }
    // North-facing clusters of dwarf palms. Each stem has a different lean,
    // with leaflets drooping on either side of the curved rachis.
    for(int clump=0;clump<4;++clump) {
        vec2 base=p(-6.9f+clump*5.53f,-19.18f+.28f*sinf(4.f*clump));
        for(int stem=0;stem<3;++stem) {
            float phase=stem*2.095f+clump*.92f;
            vec2 d=direction(phase);
            vec3 root=xyz(base+d*.22f,0),tip=xyz(base+d*.68f,3.53f+.77f*sinf(phase*1.4f));
            limb(root,tip,.072f,.044f,6,Plain,{.4f,.372f,.223f});
            for(int i=0;i<9;++i) {
                vec2 u=direction(i*2.4f+phase),n=side(u);
                auto mid=[&](float t) {
                    return tip+xyz(u*((1.41f-i*.053f)*t),t*(1.75f+.06f*i)-t*t*(2.55f-.16f*i));
                };
                vec3 col=glm::mix(vec3(.17f,.328f,.142f),vec3(.45f,.55f,.25f),i*.119f);
                for(int k=0;k<4;++k)
                    limb(mid(k*.25f),mid((k+1)*.25f),.018f-.003f*k,.015f-.003f*k,4,Plain,col);
                for(int j=1;j<12;++j) for(float s:{-1.f,1.f}) {
                    float t=(j+.23f*s)/12.f,reach=.27f*sinf(t*2.94f);
                    vec3 a=mid(t);
                    blade(a,a+xyz(u*.19f+n*s*reach,-.13f-reach*.71f),xyz(u*.053f,.013f),col);
                }
            }
        }
    }

    // Low, parked saloons bracket the clear pedestrian approach in the
    // western view. Each body is lofted across the axle stations; no plates.
    auto car=[&](float position,vec3 paint,float facing) {
        vec2 c=p(-21.54f,position),u=x*facing,n=side(u);
        auto pt=[&](float a,float w,float h){return xyz(c+u*a+n*w,.058f+h);};
        struct Slice {float a,waist,w,h;};
        const Slice shape[]={{-2.29f,.68f,.77f,.71f},{-2.06f,.78f,.87f,.84f},
            {-1.13f,.86f,.86f,.91f},{-.44f,.89f,.695f,1.46f},{.69f,.92f,.69f,1.47f},
            {1.49f,.96f,.805f,1.01f},{2.18f,.89f,.83f,.94f},{2.26f,.74f,.77f,.82f}};
        for(int k=0;k<7;++k) {
            auto l=shape[k],r=shape[k+1];
            bool windshield=k==2 || k==4;
            quad(pt(l.a,l.w,l.h),pt(r.a,r.w,r.h),pt(r.a,-r.w,r.h),pt(l.a,-l.w,l.h),
                 windshield?tint:paint,windshield?GreenPane:Steel);
            for(float s:{1.f,-1.f}) {
                auto a=pt(l.a,.895f*s,l.waist),d=pt(r.a,.895f*s,r.waist);
                auto m=pt(l.a,l.w*s,l.h),v=pt(r.a,r.w*s,r.h);
                auto j=pt(l.a,.852f*s,.246f),f=pt(r.a,.852f*s,.246f);
                if(s<0) { std::swap(a,d);std::swap(m,v);std::swap(j,f); }
                bool pane=k>=2 && k<=4;
                quad(j,f,d,a,paint,Steel);
                quad(a,d,v,m,pane?tint:paint,pane?GreenPane:Steel);
                if(pane) tube(m,v,.036f,paint);
                if(windshield) {
                    bool rises=(s>0)==(k==2);
                    tube(rises?a:d,rises?v:m,.038f,paint);
                }
            }
        }
        for(float s:{-1.f,1.f}) {
            auto end=shape[s<0?0:7];
            box(c+u*(end.a-s*.041f),n,1.741f,.098f,.29f,end.h+.058f,paint,Steel);
            box(c+u*(end.a+s*.036f),n,1.63f,.09f,.352f,.463f,rubber);
            for(float a:{-1.f,1.f}) {
                box(c+u*(end.a+s*.037f)+n*a*.61f,n,.412f,.044f,.594f,.705f,s<0?ivory:scarlet);
                vec3 hub=pt(1.43f*a,.858f*s,.318f),rim=hub+xyz(n*s*.125f,0);
                limb(hub-xyz(n*s*.103f,0),rim,.318f,.318f,16,Plain,rubber);
                for(int k=0;k<16;++k) {
                    auto radial=[&](int i,float r) {
                        float theta=i*s*pi/8;
                        return rim+xyz(u*(r*cosf(theta)),r*sinf(theta));
                    };
                    quad(radial(k,.209f),radial(k,.318f),radial(k+1,.318f),radial(k+1,.209f),rubber);
                    tri(rim,radial(k,.209f),radial(k+1,.209f),k%2?alloy:enamel,Steel);
                }
            }
            tube(pt(.16f,s*.9f,.91f),pt(.16f,s*.697f,1.46f),.047f,rubber);
            box(c+n*s*.982f-u*.86f,u,.16f,.242f,1.047f,1.161f,paint,Steel);
            rect(c+n*s*1.29f,u,5.02f,.062f,.066f,{.84f,.712f,.39f});
        }
    };
    car(-14.86f,scarlet,1);
    car(-10.72f,{.135f,.155f,.175f},1);
    car(6.29f,{.196f,.241f,.321f},-1);
    car(11.76f,china,1);
}
