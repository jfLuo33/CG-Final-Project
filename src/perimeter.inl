// Peripheral scenery. The reference plan fixes the main axes. Visible structures
// follow IMG_8637, while buildings and tree cover beyond it are generic massing.
struct Perimeter {
    Mesh& m;
    Scene& scene;
    std::mt19937 rng{86237};
    using V=std::vector<vec3>;
    const vec3 pale{.878f,.87f,.823f}, tile{.773f,.617f,.523f}, zinc{.49f,.535f,.54f},
        charcoal{.195f,.226f,.222f}, yellow{.9f,.694f,.283f}, red{.745f,.176f,.115f},
        jade{.17f,.315f,.244f};
    float unit(){return std::generate_canonical<float,24>(rng);}
    // Subtract the ramp rectangles from just the ground triangles. The overhead
    // pavement remains intact. Clipping here also removes the ground in shadow maps.
    void excavate(int first,float lo,float hi) {
        V src;
        for(int k=first;k<m.size();++k) src.push_back(m.data[k].pos);
        auto material=m.data[first].material;
        auto color=m.data[first].color;
        m.data.resize(first);
        auto emit=[&](const V& v){
            for(size_t j=2;j<v.size();++j) {
                auto a=v[0],b=v[j-1],c=v[j];
                if(glm::length(glm::cross(b-a,c-a))>.00005f) m.tri(a,b,c,color,Material(int(material)));
            }
        };
        for(size_t i=0;i<src.size();i+=3) {
            V shape{src[i],src[i+1],src[i+2]};
            for(int plane=0;plane<4 && !shape.empty();++plane) {
                auto distance=[&](vec3 v){
                    vec2 p=underpass::local(xz(v));
                    return plane==0?p.x-lo:plane==1?hi-p.x:plane==2?underpass::half+p.y:underpass::half-p.y;
                };
                V keep,cut;
                vec3 a=shape.back();
                for(auto b:shape) {
                    float u=distance(a),v=distance(b);
                    if((u<0)!=(v<0)) {
                        vec3 mid=glm::mix(a,b,u/(u-v));
                        keep.push_back(mid); cut.push_back(mid);
                    }
                    (v<0?keep:cut).push_back(b);
                    a=b;
                }
                emit(keep);
                shape.swap(cut);
            }
        }
    }
    template<class Build> void batch(vec2 center,float r,Build build,bool detail=false,bool outside=true) {
        Object obj;
        obj.center=xyz(center,6);obj.radius=r;obj.outside=outside;
        int start=m.size();
        build(true);
        obj.high=m.since(start);
        if(detail) {
            start=m.size();build(false);obj.low=m.since(start);
        } else obj.low=obj.high;
        if(obj.high.count) scene.objects.push_back(obj);
    }
    void gooseneck(vec2 p,vec2 u,float y,bool bright) {
        vec3 a=xyz(p,y);
        m.limb(a,a+vec3(0,7,0),.109f,.064f,8,Steel,pale);
        m.limb(a,a+vec3(0,.49f,0),.178f,.132f,9,Steel,zinc);
        vec3 last=a+vec3(0,5.29f,0);
        for(int k=1;k<=7;++k){
            float t=k/7.f;
            auto next=a+xyz(u*(3.14f*t*t),5.29f+4.34f*t-2.12f*t*t);
            m.tube(last,next,.058f,pale);
            last=next;
        }
        m.tube(a+vec3(0,6.92f,0),a+xyz(u*.64f,6.8f),.034f,pale);
        m.box(p+u*3.21f,u,1.18f,.39f,y+7.34f,y+7.53f,zinc,Steel);
        m.box(p+u*3.21f,u,1.07f,.33f,y+7.28f,y+7.35f,pale,Lamp);
        if(bright) scene.lamps.push_back(p+u*3.21f);
    }
    void ramp(bool inner){
        using namespace underpass;
        auto at=[](float t,float v,float dy=0.f){return xyz(point(t,v),height(t)+dy);};
        auto strip=[&](float t,float end,float left,float right,float dy,vec3 color,Material mat=Plain){
            m.quad(at(t,right,dy),at(end,right,dy),at(end,left,dy),at(t,left,dy),
                color,mat,{end-t,right-left});
        };
        // Looking out of the portal at 00:00–00:30, and back from the bridge at 07:06.
        for(auto span:{vec2(north,bridge),vec2(bridge,0),vec2(0,south)}) {
            float t=span.x,end=span.y;
            if(inner!=(t==0.f)) continue;
            bool covered=t==bridge;
            strip(t,end,-half,half,0,asphalt,Asphalt);
            strip(t,end,-half,-3.64f,.081f,stone,Paving);
            strip(t,end,6.72f,half,.105f,stone,Paving);
            strip(t,end,6.4f,6.52f,.028f,yellow);
            for(float s:{-1.f,1.f}) {
                float v=s*half;
                auto a=at(t,v),b=at(end,v);
                float cap=covered?-.53f:.73f;
                if(s>0) std::swap(a,b);
                m.quad(a,b,xyz(xz(b),cap),xyz(xz(a),cap),covered?pale:tile,covered?Mosaic:StripTile);
                if(!covered) {
                    vec2 center=point((t+end)*.5f,v+s*.24f);
                    m.box(center,axis,end-t,.49f,-.24f,.72f,tile,StripTile);
                    m.box(center,axis,end-t,.56f,.72f,.85f,pale,Mosaic);
                    m.handrail(point(t,v),point(end,v),.85f,.39f);
                }
                float inset=v-s*.06f;
                m.quad(at(t,inset,.055f),at(end,inset,.055f),at(end,inset,.34f),at(t,inset,.34f),pale,Plaster);
                m.quad(at(t,v,.34f),at(end,v,.34f),at(end,inset,.34f),at(t,inset,.34f),stone,Plaster);
                if(!covered) for(float i=t+8;i<end-1;i+=7.5f) {
                    if(height(i)>-1.17f) continue;
                    vec2 q=point(i,v-s*.05f);
                    float y=height(i)+1.03f;
                    m.box(q,axis,.5f,.09f,y-.19f,y+.19f,{.29f,.54f,.79f},Steel);
                    for(float sign:{-1.f,1.f}) {
                        float d=v-s*.101f;
                        m.quad(at(i+.13f*s,d,1.03f),at(i-.033f*s,d,1.03f+sign*.134f),
                               at(i-.124f*s,d,1.03f+sign*.134f),at(i+.039f*s,d,1.03f),pale,Fixture);
                    }
                }
                for(float i=t+5;i<end-1;i+=9) {
                    if(height(i)>-1.5f) continue;
                    vec2 q=point(i,v-s*.11f);
                    m.box(q,axis,.53f,.19f,height(i)+1.68f,height(i)+1.96f,zinc,Steel);
                    m.box(q-s*across*.105f,axis,.41f,.07f,height(i)+1.72f,height(i)+1.91f,pale,Fixture);
                }
            }
            // A separate pedestrian lane, white crash rail and repeated vertical bars.
            int n=int(std::ceil((end-t)/2.62f));
            for(int k=0;k<n;++k) {
                float a=glm::mix(t,end,float(k)/n),b=glm::mix(t,end,float(k+1)/n);
                m.box(point(a,-3.66f),axis,.35f,.46f,height(a),height(a)+.135f,charcoal);
                m.box(point(a,-3.66f),axis,.084f,.084f,height(a)+.13f,height(a)+1.03f,pale,Steel);
                for(float y:{.31f,.94f}) m.tube(at(a,-3.66f,y),at(b,-3.66f,y),.043f,pale);
                for(int j=1;j<13;++j) {
                    float x=glm::mix(a,b,float(j)/13);
                    m.box(point(x,-3.66f),axis,.029f,.041f,height(x)+.31f,height(x)+.94f,pale,Steel);
                }
                if(k%3==0) m.box(point(a,-3.61f),axis,.075f,.027f,height(a)+.65f,height(a)+.81f,red);
            }
        }
        if(!inner) m.box(point(bridge*.5f),axis,-bridge,15.f,-.68f,-.31f,stone,Plaster);
        for(float t:{bridge,0.f}) {
            if(inner!=(t==0.f)) continue;
            m.box(point(t),axis,.68f,15.22f,-.76f,.578f,{.664f,.375f,.303f},StripTile);
            m.box(point(t),axis,.73f,15.3f,.578f,.84f,pale,Mosaic);
            if(!inner) m.handrail(point(t,-half),point(t,half),.84f,.41f);
            for(float s:{-1.f,1.f}) {
                m.box(point(t,s*half),axis,.72f,.43f,-depth,.83f,pale,Mosaic);
                for(int k=0;k<7;++k)
                    m.box(point(t,s*(half-.26f)),axis,.79f,.14f,-depth+k*.29f,-depth+(k+1)*.29f,k%2?yellow:charcoal);
            }
        }
        if(!inner){
            vec2 end=point(north),bend=mapPoint(1188,777);
            m.rect((bend+end)*.5f,glm::normalize(bend-end),glm::distance(end,bend),12,-.164f,asphalt,Asphalt);
            m.road({bend,mapPoint(1179,757)},12,-.164f,asphalt,Asphalt);
            for(float t=firstLight;t<0;t+=lightSpacing) {
                m.box(point(t),axis,.58f,half*2,-.88f,-.68f,pale,Plaster);
                for(float s:{-1.f,1.f}) {
                    vec2 q=point(t,3.42f*s);
                    m.box(q,axis,.44f,2.f,-.94f,-.88f,pale,Steel);
                    m.rect(q,axis,.39f,1.92f,-.944f,pale,Fixture);
                }
            }
            return;
        }
        // New bridge photograph: parapet with a white tiled cap, a paved
        // sidewalk with narrow stone dividers and the lane marking beyond.
        m.rect(point(-9.04f),axis,12.27f,31,.080f,asphalt,Asphalt);
        m.rect(point(-1.63f),axis,2.56f,31,.171f,Mesh::terracotta,Herringbone);
        m.rect(point(-3.39f),axis,.11f,31,.091f,pale);
        for(int j=-15;j<=15;++j)
            m.box(point(-2.93f,float(j)),axis,.235f,.989f,.05f,.19f,stone,Plaster);
        for(int k:{-1,1}) for(float s:{-.14f,.14f})
            m.rect(point(-1.59f,k*3.56f+s),axis,2.42f,.111f,.179f,stone,Plaster);
        m.sign(point(-.406f,1.25f),across,.661f,"禁止吸烟",.087f,pale,red);
        for(int j=-7;j<=7;++j)
            m.tube(xyz(point(0,float(j)),.84f),xyz(point(0,float(j)),1.25f),.034f,zinc);
        for(float y:{.912f,1.256f})
            m.tube(xyz(point(0,-half),y),xyz(point(0,half),y),.045f,zinc);
        m.rect(point(-.53f),axis,.32f,15.45f,.178f,zinc,Plaster);
        for(float s:{-1.f,1.f}) m.rect(point(-7.65f,s*7.95f),axis,15.28f,.16f,.088f,pale);
        for(float t:{12.f,49.f,91.f}) {
            strip(t,t+.39f,-3.55f,6.69f,.017f,charcoal,Steel);
            for(int j=0;j<116;++j) strip(t,t+.39f,j*.088f-3.55f,j*.088f-3.514f,.033f,zinc,Steel);
        }
        for(float t:{18.f,56.f,97.f}){
            strip(t,t+2.58f,1.14f,1.37f,.023f,pale);
            m.tri(at(t+2.43f,.39f,.027f),at(t+2.43f,2.12f,.027f),at(t+4.25f,1.25f,.027f),pale);
        }
        for(float i:{77.f,98.f,117.f}) {
            for(int j=-2;j<=2;++j) strip(i+j*.235f,i+j*.235f+.074f,-3.49f,6.29f,.022f,stone);
        }
        for(float t:{18.f,49.f,80.f,111.f}) gooseneck(point(t,-8.44f),across,.02f,true);
        m.road(exitPath,exitWidth,.067f,asphalt,Asphalt);
        for(int j=-5;j<=5;++j) m.rect(point(south+4,j*.966f),axis,3.63f,.49f,.114f,pale);
        for(float s:{-1.f,1.f}) {
            m.rect(point(south+.83f,2.96f*s),axis,.29f,5.67f,.108f,pale);
            for(float t:{south+1.6f,south+6.6f}) {
                vec2 base=point(t,6.23f*s);
                for(int k=0;k<5;++k) m.box(base,axis,.136f,.136f,.03f+k*.16f,.19f+k*.16f,k%2?pale:red);
            }
        }
    }

    std::vector<Path> arteries;
    std::vector<float> widths;
    struct Plot {vec2 p,u;float w,d;};
    std::vector<Plot> plots;
    bool occupied(vec2 p,float r) const {
        if(eastgate::wide(p,r)) return true;
        if(glm::distance(p,mapPoint(1437,959))<10.f+r) return true;
        for(auto& b:plots) if(std::abs(glm::dot(b.u,p-b.p))<b.w*.5f+r &&
                                  std::abs(glm::dot(side(b.u),p-b.p))<b.d*.5f+r) return true;
        for(size_t i=0;i<arteries.size();++i)
            if(distanceTo(p,arteries[i])<widths[i]*.5f+r) return true;
        return underpass::exposed(p,r+1.4f);
    }
    void boulevard(Path path,float w) {
        // The two carriageways, central paint and paved shoulders have separate depths.
        arteries.push_back(path); widths.push_back(w);
        m.road(path,w+6.8f,-.194f,stone,Paving);
        m.road(path,w,-.148f,asphalt,Asphalt);
        for(size_t j=1;j<path.size();++j){
            vec2 p=path[j-1],u=glm::normalize(path[j]-p),n=side(u);
            float len=glm::distance(path[j],p);
            for(float s:{-1.f,1.f}) {
                m.rect(p+u*len*.5f+n*(s*.146f),u,len,.116f,-.118f,yellow);
                m.rect(p+u*len*.5f+n*(s*(w*.5f-.41f)),u,len,.15f,-.119f,pale);
                if(w>15) for(float t=2;t<len-2;t+=8.5f)
                    m.rect(p+u*t+n*(s*w*.25f),u,3.51f,.13f,-.117f,pale);
                if(w>12 && j%2 && len>38) for(int k=0;k<int(w*.49f);++k)
                    m.rect(p+u*12.f+n*(s*(k+.4f)),u,4.12f,.49f,-.108f,pale);
            }
        }
    }
    void network(){
        int start=m.size();
        m.rect({},east,7800,7800,-.23f,green,Grass);
        excavate(start,underpass::north,underpass::bridge);
        excavate(start,0,underpass::south);
        boulevard(trace({{820,1210},{1060,994},{1110,945},{1190,860},{1270,790},{1347,735},
                         {1401,713},{1445,697},{1515,684},{1596,684},{1655,702},{1806,783},{2135,930}}),21);
        boulevard(trace({{935,756},{1015,831},{1109,938},{1232,1099},{1361,1241},{1462,1201},
                         {1566,1187},{1636,1194},{1708,1015},{1724,969},{1697,854},{1655,702},{1638,574},{1670,383}}),14);
        boulevard(trace({{1545,957},{1579,957},{1630,971},{1708,1015},{1840,1077},{2050,1167}}),11);
        boulevard(trace({{1130,1210},{1232,1099}}),11);
        boulevard(trace({{1361,1241},{1150,1460},{1045,1600}}),12);
        boulevard(trace({{1179,757},{1182,686},{1192,654},{1290,580},{1372,557},{1484,552},{1638,574}}),9);
        boulevard(trace({{1015,831},{967,746},{984,659},{1043,581},{1156,490},{1292,399},{1439,302}}),10);
        boulevard(trace({{984,659},{1064,683},{1211,598},{1331,488},{1482,404},{1670,383}}),8);
        boulevard(trace({{1015,831},{876,958},{754,1042},{606,1045}}),12);
        boulevard(trace({{1232,1099},{1063,1262},{987,1341},{784,1517}}),12);
        boulevard(trace({{953,1086},{1063,1262},{1150,1460},{1580,1555}}),12);
        boulevard(trace({{1636,1194},{1785,1296},{2011,1408}}),12);
        boulevard(trace({{1747,752},{1877,702},{2066,636}}),10);
        // Gently join the internal streets to the outer pavement at the gates.
        for(auto path:{trace({{1140,956},{1110,945}}),trace({{1234,1074},{1232,1099}}),
                       trace({{1534,958},{1546,958}}),trace({{1375,1214},{1361,1241}}),
                       trace({{1546,1167},{1566,1187}}),trace({{1404,740},{1401,713}})}) {
            m.road(path,10.1f,.072f,asphalt,Asphalt);
            arteries.push_back(path);widths.push_back(10.1f);
        }
        // A winding channel and the trees visible north of the residential belt.
        auto water=trace({{1058,880},{1101,871},{1147,845},{1171,807},{1173,746},{1168,716},
                          {1142,685},{1090,684},{1064,670},{1048,640},{1080,618},{1187,542},{1275,478},{1438,372}});
        m.road(water,25,-.218f,stone,Plaster);
        m.road(water,20,-.208f,{.15f,.32f,.34f},Water);
        arteries.push_back(water);widths.push_back(22.f);
    }
    // A tiled pier, a dark picket panel and green caps, as at 06:37 and 06:50.
    void wall(vec2 a,vec2 b,bool close){
        vec2 u=glm::normalize(b-a);
        int count=std::max(1,int(glm::distance(a,b)/4.f));
        float step=glm::distance(a,b)/count;
        for(int k=0;k<=count;++k) {
            vec2 q=a+u*(k*step);
            if(worksite::driveway(q,1.92f)) continue;
            m.box(q,u,.56f,.53f,-.24f,2.59f,tile,StripTile);
            m.box(q,u,.73f,.69f,2.59f,2.75f,pale,Plaster);
            if(k==count) break;
            q+=u*step*.5f;
            m.box(q,u,step-.48f,.29f,-.24f,.31f,zinc,Plaster);
            m.box(q,u,step-.46f,.36f,.31f,.4f,stone,Plaster);
            m.box(q,u,step-.48f,.09f,2.29f,2.37f,charcoal,Steel);
            m.box(q,u,step-.45f,.51f,2.44f,2.55f,jade,Steel);
            int bars=close?21:9;
            for(int i=0;i<bars;++i) {
                vec2 post=q+u*((step-.49f)*((i+.5f)/bars-.5f));
                if(close) m.box(post,u,.045f,.046f,.37f,2.48f,charcoal,Steel);
                else m.panel(post-u*.048f,post+u*.048f,.36f,2.47f,charcoal,Steel);
            }
        }
    }
    void walls(){
        for(size_t j=0;j<scene.boundary.size();++j) {
            vec2 a=scene.boundary[j],b=scene.boundary[(j+1)%scene.boundary.size()];
            if(j==1) continue; // M6 already has a measured frontage and railing.
            if(j==5 || j==6) continue; // rebuilt East Gate fence (threshold.inl).
            float length=glm::distance(a,b);
            vec2 u=(b-a)/length;
            float trim= j==2?7.f:13.f;
            if(length<2*trim+3) continue;
            int blocks=1+int(length/65.f);
            for(int k=0;k<blocks;++k){
                vec2 l=a+u*(trim+(length-2*trim)*k/blocks);
                vec2 r=a+u*(trim+(length-2*trim)*(k+1)/blocks);
                if(k>0) l+=u*.55f;
                batch((l+r)*.5f,42,[&](bool close){wall(l,r,close);},true);
            }
        }
        vec2 u=direction(glm::radians(137.f)),n=side(u);
        vec2 gate=mapPoint(1274,851)+n*34.f+u*51.7f;
        batch(gate,17,[&](bool) {
            for(float s:{-1.f,1.f}){
                m.box(gate+u*5.55f*s,u,1.04f,2.2f,-.24f,4.8f,tile,StripTile);
                m.box(gate+u*5.55f*s,u,1.22f,2.34f,4.72f,4.93f,pale);
            }
            m.box(gate,u,13.78f,2.54f,4.25f,5.32f,tile,StripTile);
            m.box(gate,u,14.1f,2.83f,5.32f,5.52f,stone);
            for(float s:{-1.f,1.f}) m.box(gate+u*s*3.2f,u,1.24f,.29f,4.15f,4.25f,pale,Lamp);
            m.road({gate-n*8.f,gate+n*25.f},9,.059f,asphalt,Asphalt);
            for(int i=-2;i<=2;++i) for(int j=0;j<5;++j)
                m.box(gate+u*(i*1.75f),u,.119f,.119f,.05f+.19f*j,.24f+.19f*j,j%2?pale:red);
        });
    }

    void field(vec2 p){
        plots.push_back({p,east,121.f,175.f});
        const vec2 y(0,1);
        // Raised concourse, fence with gates and planting beds at the track edge.
        m.rect(p,y,182,126,-.192f,stone,Paving);
        for(float s:{-1.f,1.f}){
            for(int j=-14;j<=14;++j) {
                if(std::abs(j)<2) continue;
                vec2 q=p+vec2(s*60.6f,6.f*j);
                m.box(q,y,5.88f,.32f,-.23f,.32f,zinc,Plaster);
                m.box(q,y,.099f,.099f,.28f,3.57f,jade,Steel);
                for(float h:{.49f,1.8f,3.48f})
                    m.box(q,y,6.04f,.067f,h,h+.075f,jade,Steel);
                for(int k=-4;k<=4;++k)
                    m.box(q+y*(.634f*k),y,.035f,.041f,.31f,3.51f,jade,Steel);
            }
            for(int j=-8;j<=8;++j){
                vec2 q=p+vec2(j*6.f,s*89.3f);
                m.box(q,east,6.f,2.12f,-.2f,.18f,tile,StripTile);
                for(int k=-3;k<=3;k++){
                    vec3 a=xyz(q+east*(k*.81f),.12f);
                    m.branch(a,east,1.99f,1.31f,green,.16f);
                    m.branch(a,y,1.95f,1.13f,green,-.38f);
                }
            }
        }

        auto stadium=[&](float radius,float z,vec3 col){
            m.rect(p,y,72,2*radius,z,col);
            for(float s:{-1.f,1.f}) m.disc(p+y*(36.f*s),radius,z,col,Plain,80);
        };
        const vec3 rubber{.68f,.31f,.255f};
        stadium(50,-.15f,stone);
        stadium(48.4f,-.118f,rubber);
        for(int k=0;k<9;++k) {
            float r=47.85f-1.21f*k;
            stadium(r,-.09f+k*.012f,pale);
            stadium(r-.078f,-.084f+k*.012f,rubber);
        }
        stadium(37.84f,.032f,{.33f,.534f,.233f});
        for(int i=0;i<14;++i) {
            m.rect(p+y*(7.f*i-45.5f),east,61,7,.053f,i%2?vec3(.291f,.515f,.235f):vec3(.34f,.57f,.26f));
        }
        auto line=[&](float x,float d,float w,float h){
            m.rect(p+vec2(x,d),east,w,h,.076f,pale);
        };
        line(0,0,61,.13f);
        for(float s:{-1.f,1.f}){
            line(0,49*s,61,.15f); line(30.5f*s,0,.15f,98);
            for(float r:{5.5f,16.5f}) {
                float half=r+3.66f;
                line(0,s*(49-r),half*2,.135f);
                for(float sign:{-1.f,1.f}) line(sign*half,s*(49-r*.5f),.13f,r);
            }
            vec2 g=p+y*s*49.f;
            for(float f:{-1.f,1.f}) {
                vec2 post=g+east*3.66f*f;
                m.tube(xyz(post,.04f),xyz(post,2.48f),.074f,pale);
                m.tube(xyz(post+y*s*1.55f,.04f),xyz(post,2.48f),.045f,pale);
            }
            m.tube(xyz(g-east*3.66f,2.48f),xyz(g+east*3.66f,2.48f),.074f,pale);
            for(float f:{-1.f,1.f}) {
                vec2 q=p+vec2(s*48,f*52);
                m.limb(xyz(q,-.18f),xyz(q,18),.23f,.127f,10,Steel,zinc);
                m.box(q,east,4.8f,.5f,17.53f,19.34f,charcoal);
                for(int a=-3;a<=3;++a) for(int j=0;j<3;++j)
                    m.box(q+vec2(.63f*a,-f*.33f),east,.56f,.24f,17.65f+j*.55f,18.12f+j*.55f,pale,Fixture);
            }
        }
        for(int i=0;i<56;++i) m.rect(p+direction(2*pi*i/56)*9.15f,side(direction(2*pi*i/56)),1.04f,.14f,.079f,pale);
        for(int i=0;i<8;++i)
            m.box(p-east*(51.3f+i*.69f),y,81,.71f,-.22f,.34f+i*.38f,i%2?stone:zinc,Plaster);
        m.box(p-east*54.5f,y,85,10,6.36f,6.66f,pale,Steel);
        for(int i=-5;i<=5;++i) m.box(p-east*56.7f+y*(i*8.f),east,.34f,.48f,0,6.37f,stone);
    }
    void courts(vec2 p,int nx,int ny) {
        plots.push_back({p,east,nx*21.f,ny*35.f});
        for(int x=0;x<nx;++x) for(int y=0;y<ny;++y) {
            vec2 c=p+vec2((x-(nx-1)*.5f)*21.f,(y-(ny-1)*.5f)*35.f);
            m.rect(c,east,20.84f,34.93f,-.145f,{.23f,.405f,.34f});
            m.rect(c,east,15,28,-.102f,{.68f,.398f,.284f});
            for(int k=-1;k<=1;++k) m.rect(c+vec2(0,k*14),east,15.2f,.11f,-.05f,pale);
            for(float s:{-1.f,1.f}) {
                m.rect(c+east*7.5f*s,east,.13f,28,-.05f,pale);
                m.rect(c+vec2(0,s*11.65f),east,5,4.6f,-.065f,{.312f,.476f,.45f});
                m.box(c+vec2(0,14.8f*s),east,.15f,.15f,-.2f,3.75f,jade);
                m.box(c+vec2(0,14.8f*s),east,1.87f,.16f,2.98f,4.1f,pale);
            }
        }
    }
    // Simplified adjacent blocks use separate window bands, parapets and plant rooms.
    // They carry no building IDs and are excluded from the coursework inventory.
    void block(vec2 p,vec2 u,float w,float d,int floors,int style) {
        vec3 palette[]={{.75f,.658f,.559f},{.74f,.735f,.68f},{.645f,.46f,.385f},{.806f,.746f,.57f},{.565f,.64f,.653f}};
        vec3 face=palette[style%5];
        float h=floors*3.32f+.65f;
        vec2 n=side(u);
        m.box(p,u,w,d,-.26f,h,face,Plaster);
        m.box(p,u,w+.57f,d+.68f,h,h+.45f,pale);
        m.rect(p,u,w-.77f,d-.72f,h+.49f,zinc,Roof);
        m.box(p+u*w*.19f,u,w*.27f,d*.48f,h+.41f,h+2.86f,face,Plaster);
        m.box(p+u*w*.19f,u,w*.28f,d*.49f,h+2.86f,h+3.08f,pale);
        for(float s:{-1.f,1.f}) {
            vec2 v=u*s,front=p+n*(s*(d*.5f+.045f));
            float span=w-2.42f;
            m.panel(front-v*(span*.5f),front+v*(span*.5f),.6f,h-.53f,tintGlass(),Windows,
                    {std::round(span/3.71f),float(floors)});
            vec2 end=p+v*(w*.5f+.05f),r=-side(v);
            m.panel(end-r*(d*.24f),end+r*(d*.24f),1.f,h-.42f,tintGlass(),Windows,
                    {std::max(2.f,std::round(d/6)),float(floors)});
            for(int k=0;k<floors;++k) {
                float y=3.32f*k+3.32f;
                m.box(front,v,w-.73f,.65f,y,y+.286f,k%3==2?pale:face);
            }
            int cols=std::max(2,int(w/7.f));
            for(int j=1;j<cols;++j)
                m.box(front+v*(span*(j/float(cols)-.5f)),v,j%3?.4f:1.67f,.86f,0,h,j%3?pale:face);
        }
    }
    vec3 tintGlass() const {return {.29f,.37f,.39f};}
    void neighbors(){
        auto house=[&](float x,float y,float w,float d,int floors,float angle,int style) {
            vec2 p=mapPoint(x,y),u=direction(glm::radians(angle));
            plots.push_back({p,u,w+6,d+6});
            batch(p,.5f*w+.6f*d+floors*3.4f,[&](bool){block(p,u,w,d,floors,style);});
        };
        house(1454,613,65,69,4,0,2);
        house(1538,606,29,103,3,0,1);
        house(1327,608,75,37,4,0,0);
        house(1458,492,78,68,6,0,2);
        house(1152,652,73,19,5,-27,2);
        house(1181,629,66,22,6,-27,2);
        house(1008,686,76,19,6,0,2);
        house(1016,719,76,21,6,0,2);
        house(1014,649,74,21,6,0,0);
        house(1090,590,63,19,5,-32,2);
        // Set back unobserved blocks well behind the foreground tree belt.
        for(int i=0;i<24;++i){
            float theta=i*2.39996f;
            vec2 center=direction(theta)*((i%3)*168.f+788.f+unit()*142.f);
            vec2 u=direction(.21f*std::round(theta/.21f)+.27f);
            int levels=int(5+unit()*14);
            for(int k=0;k<4;++k){
                vec2 p=center+u*(k%2?43.f:-43.f)+side(u)*(k/2?32.f:-32.f);
                if(occupied(p,30.f)) continue;
                int floors=levels+int(unit()*3);
                float w=35.f+unit()*22.f,d=17.f+unit()*7.f;
                plots.push_back({p,u,w,d});
                batch(p,82,[&](bool){block(p,u,w,d,floors,(i+k/3)%5);});
            }
        }
    }

    // The work area is a temporary arrangement based on 04:30–04:55.
    void works(vec2 p,vec2 u,bool close){
        vec2 n=side(u);
        auto at=[&](float x,float d){return p+x*u+d*n;};
        auto v=[&](float x,float d,float h){return xyz(at(x,d),h);};
        // Low shoulder and a short access road in front of the hoarding.
        m.road({at(-55,-8.f),at(55,-8.f)},13.83f,-.132f,asphalt,Asphalt);
        m.road({at(6,-45),at(6,-18)},13.f,.082f,asphalt,Asphalt);
        for(float s:{-1.f,1.f}) {
            m.rect(at(6+s*.16f,-39.6f),n,10.25f,.12f,.109f,yellow);
            m.rect(at(6+s*3.44f,-34.76f),n,.33f,5.55f,.11f,pale);
        }
        for(int j=-6;j<=6;++j)
            m.rect(at(6+.935f*j,-31.28f),n,4.1f,.49f,.118f,pale);
        for(int i=-14;i<14;++i)
            m.rect(at(3.95f*i,-8.34f),u,2.27f,.11f,-.086f,pale);
        for(int i=-5;i<=5;++i)
            m.rect(at(6+.94f*i,-10.f),n,4.7f,.46f,-.079f,pale);
        for(float s:{-1.f,1.f}) {
            vec2 q=at(6+s*11,-29.6f);
            m.limb(xyz(q,-.23f),xyz(q,5.68f),.103f,.077f,8,Steel,zinc);
            m.tube(xyz(q,5.56f),xyz(q-u*s*3.79f,5.56f),.068f,zinc);
            m.box(q-u*s*3.56f,u,.39f,.39f,4.48f,5.58f,charcoal);
            for(int i=0;i<3;++i){
                vec3 lamp=xyz(q-u*s*3.56f-n*.21f,5.36f-i*.327f);
                vec3 center=lamp-xyz(n*.05f,0);
                for(int j=0;j<16;++j){
                    auto rim=[&](int a){float angle=pi*a/8.f;return center+xyz(u*(.117f*cosf(angle)),.117f*sinf(angle));};
                    m.tri(center,rim(j),rim(j+1),i==0?vec3(1.f,.16f,.075f):vec3(.18f,.23f,.21f),i==0?Fixture:Plain);
                }
            }
        }
        m.rect(at(0,31),u,110,62,-.142f,{.62f,.5f,.39f},Plaster);
        for(int k=0;k<44;++k) {
            float t=-53.75f+2.5f*k;
            vec2 q=at(t,0);
            m.box(q,u,2.485f,.11f,-.22f,2.44f,{.73f,.748f,.744f},Steel);
            m.box(q-u*1.24f,u,.083f,.22f,-.22f,2.54f,zinc,Steel);
            m.box(q,u,2.51f,.19f,2.4f,2.52f,pale,Steel);
            m.box(q,u,2.51f,.33f,-.23f,.35f,charcoal);
            if(close){
                for(int i=-4;i<=4;++i)
                    m.box(at(t+i*.256f,-.063f),u,.03f,.017f,.34f,2.38f,{.71f,.726f,.72f},Steel);
                for(int i=0;i<4;++i) {
                    float x=t-1.24f+i*.625f;
                    m.quad(v(x,-.17f,-.16f),v(x+.27f,-.17f,-.16f),v(x+.53f,-.17f,.34f),v(x+.26f,-.17f,.34f),yellow);
                }
            }
        }
        for(float s:{-1.f,1.f}) m.box(at(55*s,31),u,.17f,62,-.22f,2.46f,zinc,Steel);
        m.box(at(0,62),u,110,.16f,-.22f,2.43f,zinc,Steel);
        for(int i=0;i<10;++i){
            float x=-18.f+i*4.18f;
            int floors=i<7?2:3;
            for(int j=0;j<floors;++j) {
                float h=j*3.12f;
                m.box(at(x,13),u,4.16f,7.8f,h-.17f,h+2.97f,{.95f,.98f,1.f},Plaster);
                if(close && j>0) {
                    m.box(at(x,9.01f),u,2.f,.22f,h+.79f,h+.88f,pale);
                    m.box(at(x,8.95f),u,2.11f,.39f,h+2.21f,h+2.29f,zinc);
                    if(i%3==1) {
                        m.box(at(x+1.47f,8.85f),u,.89f,.49f,h+.52f,h+1.15f,pale);
                        for(int k=0;k<6;++k) m.box(at(x+1.41f,8.593f),u,.56f,.05f,h+.61f+.077f*k,h+.65f+.077f*k,zinc);
                    }
                }
                m.box(at(x-2.05f,9.07f),u,.095f,.13f,h-.16f,h+2.98f,zinc,Steel);
                m.box(at(x,13),u,4.21f,8.46f,h+2.72f,h+2.94f,j==floors-1?red:zinc,Steel);
                m.glass(at(x,9.054f),-u,1.77f,h+.88f,h+2.08f,3,2);
                if(close) m.frameGrid(at(x,9.054f),-u,1.77f,h+.88f,h+2.08f,3,2);
            }
        }
        for(int k=0;k<5;++k) {
            vec2 q=at(10.f+k*2.6f,-5.32f);
            m.box(q,u,2.5f,.71f,-.2f,.18f,red);
            m.box(q,u,2.42f,.41f,.16f,.95f,red);
            m.box(q-n*.212f,u,2.1f,.027f,.52f,.68f,pale);
            for(float s:{-1.f,1.f}) m.box(q+u*(s*.85f),u,.36f,.32f,.95f,1.02f,red);
        }
        for(int j=0;j<8;++j) {
            vec2 q=at(-35.f+4.27f*j,-1.14f);
            m.box(q,u,.48f,.48f,-.23f,-.10f,charcoal);
            for(int i=0;i<5;++i) {
                float h=i*.17f-.1f;
                m.limb(xyz(q,h),xyz(q,h+.17f),.21f-.034f*i,.176f-.034f*i,8,Plain,i%2?pale:red);
            }
        }
        // Lattice tower, jib, trolley, counterweight and stationary hook.
        vec3 orange{.914f,.579f,.19f};
        auto rod=[&](vec3 a,vec3 b,float r){m.limb(a,b,r,r,5,Steel,orange);};
        for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f})
            rod(v(-15+a,32+b,-.2f),v(-15+a,32+b,40),.132f);
        for(int k=0;k<16;++k) for(float s:{-1.f,1.f}){
            float h=k*2.5f,d=k%2?-1.f:1.f;
            rod(v(-16,32+s,h),v(-14,32+s,h),.078f);
            rod(v(-15-d,32+s,h),v(-15+d,32+s,h+2.5f),.077f);
            rod(v(-15+s,32-d,h),v(-15+s,32+d,h+2.5f),.077f);
        }
        for(float s:{-1.f,1.f}) {
            rod(v(-28,32+s,40),v(34,32+s,40),.145f);
            rod(v(-15+s,32,40),v(-15,32,48),.14f);
            for(int k=0;k<31;++k) {
                float t=-28+2.f*k;
                rod(v(t,32+s,40),v(t+1,32,41.8f),.069f);
                rod(v(t+1,32,41.8f),v(t+2,32+s,40),.069f);
            }
        }
        rod(v(-27,32,41.8f),v(33,32,41.8f),.14f);
        for(float x:{-27.f,5.f,31.f}) m.tube(v(-15,32,48),v(x,32,41.8f),.059f,charcoal);
        m.box(at(-25,32),u,5,2.6f,37.55f,39.93f,zinc);
        m.box(at(-12.7f,32),u,2.11f,2,37.56f,40.1f,orange);
        m.glass(at(-12.7f,30.97f),-u,1.83f,38.12f,39.93f,2,1);
        m.tube(v(13,32,40),v(13,32,25),.045f,charcoal);
        m.box(at(13,32),u,.53f,.51f,24.29f,25.02f,yellow);
    }
    // Keep the background trees cheaper than the close dormitory courtyards.
    void tree(vec2 p,float height,float angle,bool close,float ground=-.23f) {
        vec3 tint=glm::mix(vec3(.565f,.73f,.51f),vec3(1.05f,1.04f,.785f),.5f+.46f*cosf(angle*13.2f));
        if(close && glm::length(p)<530.f) scene.canopies.emplace_back(p,height*.68f);
        vec3 root=xyz(p,ground);
        vec3 fork=root+xyz(direction(angle)*.34f,height*.36f);
        m.limb(root,fork,height*.022f,height*.016f,close?7:4);
        m.limb(fork,root+vec3(0,height*.71f,0),height*.016f,.062f,close?6:4);
        for(int j=0;j<(close?11:5);++j) {
            float a=angle+2.4f*j;
            vec2 d=direction(a);
            float f=.5f+.49f*cosf(a*3.75f);
            vec3 base=root+xyz(d*(height*(.087f+.211f*f)),height*(.429f+.21f*sinf(a*3.2f)*.62f));
            if(close) {
                vec3 joint=glm::mix(fork,base,.55f)+vec3(0,height*.035f,0);
                m.limb(fork,joint,height*.012f,height*.008f,5);
                m.limb(joint,base+xyz(d*(height*.03f),height*.085f),height*.008f,.034f,4);
            }
            m.branch(base,side(d),height*(.73f-.23f*f),height*(.51f-.11f*f),tint*(.8f+f*.19f),-height*.195f);
        }
    }
    // Low wooded knoll within the bend of the channel. The elevation is illustrative.
    void knoll(vec2 p) {
        const float rx=82.f,rz=89.f;
        auto at=[&](float r,float a){
            vec2 xy=direction(a)*vec2(rx,rz)*r;
            float dome=1.f-r*r;
            return xyz(p+xy,-.33f+(19.8f+2.6f*r*sinf(4*a)+2.4f*r*cosf(7*a))*dome*dome);
        };
        for(int i=0;i<52;++i){
            float a=i*2*pi/52.f,b=(i+1)*2*pi/52.f;
            for(int j=0;j<16;++j) {
                float r=j/16.f,s=(j+1)/16.f;
                m.tri(at(r,a),at(s,b),at(s,a),green,Grass);
                if(j) m.tri(at(r,a),at(r,b),at(s,b),green,Grass);
            }
        }
        for(int i=0;i<176;++i){
            vec3 base=at(std::sqrt(unit())*.97f,2*pi*unit());
            float h=6.f+unit()*13.f,a=unit()*pi;
            tree(xz(base),h,a,false,base.y-.52f);
        }
    }
    void landscape(){
        // Roadside trees and lamp posts alternate on both sides of the carriageway.
        for(size_t k=0;k<arteries.size();++k) {
            auto& path=arteries[k];float w=widths[k];
            for(size_t j=1;j<path.size();++j) {
                vec2 p=path[j-1],u=glm::normalize(path[j]-p);
                float len=glm::distance(p,path[j]);
                for(float s:{-1.f,1.f}) {
                    vec2 n=side(u)*s;
                    for(float t=7;t<len-4;t+=11.4f){
                        vec2 q=p+u*t+n*(w*.5f+4.02f);
                        if(inside(q,scene.boundary)||occupied(q,1.65f)) continue;
                        float h=8.3f+unit()*6.8f,a=unit()*6.28f;
                        batch(q,17,[&](bool high){tree(q,h,a,high);},true);
                        if(int(t/11.4f)%3==1 && k<5) {
                            vec2 post=q-n*2.8f+u*2.8f;
                            if(!underpass::exposed(post,1.f))
                                batch(post,11,[&](bool high){gooseneck(post,-n,-.21f,high && glm::length(post)<496.f);});
                        }
                    }
                }
            }
        }
        // Rows on the upper verges frame the sunken lane but never grow through it.
        for(float s:{-1.f,1.f}) for(int j=0;j<12;++j) {
            if(s>0 && (j==0 || j==4 || j==5 || j==8 || j==9 || j==11)) continue;
            vec2 q=underpass::point(4+j*10.3f+unit()*3.f,s*(10.5f+unit()*2.4f));
            float h=8.f+unit()*10.f,a=unit()*6.28f;
            batch(q,19,[&](bool high){tree(q,h,a,high,.01f);},true,false);
        }
        // Variable canopy bands in map space soften gaps between buildings.
        for(int i=-8;i<=8;++i) for(int j=-8;j<=8;++j) {
            vec2 c(i*126.f,j*126.f);
            if(glm::length(c)>1090.f) continue;
            batch(c,116,[&](bool) {
                for(int k=0;k<44;++k){
                    vec2 p=c+vec2(unit()-.5f,unit()-.5f)*126.f;
                    if(inside(p,scene.boundary) || occupied(p,5.f)) continue;
                    if(glm::length(p)>575.f && unit()<.69f) continue;
                    if(sinf(p.x*.027f)*cosf(p.y*.031f)<-.15f && k%4)continue;
                    float h=7.2f+unit()*13.f;
                    vec3 color=glm::mix(vec3(.47f,.676f,.436f),vec3(1.15f,.996f,.741f),unit());
                    float a=unit()*pi;
                    for(int r=0;r<3;++r)
                        m.branch(xyz(p,-.32f),direction(a+r*1.065f),h*(.88f+.15f*r),h*(1.f-.113f*r),color,h*.16f);
                }
            });
        }
    }
    void build(){
        batch({},0,[&](bool){network();});
        batch(underpass::point(-107),126,[&](bool){ramp(false);});
        batch(underpass::point(65),119,[&](bool){ramp(true);},false,false);
        arteries.push_back({underpass::point(underpass::north),mapPoint(1188,777),mapPoint(1179,757)});
        widths.push_back(12.f);
        walls();
        plots.push_back({worksite::point(0,22),worksite::axis,114,84});
        plots.push_back({worksite::point(6,-31),worksite::axis,18,34});
        batch(worksite::point(0,12),95,[&](bool detail){works(worksite::center,worksite::axis,detail);},true);
        vec2 hill=mapPoint(1090,775);
        plots.push_back({hill,east,165,178});
        batch(hill,113,[&](bool){knoll(hill);});
        batch(mapPoint(1241,705),118,[&](bool){field(mapPoint(1241,705));});
        batch(mapPoint(1580,590),118,[&](bool){field(mapPoint(1580,590));});
        batch(mapPoint(1351,665),89,[&](bool){courts(mapPoint(1351,665),6,2);});
        batch(mapPoint(1380,594),66,[&](bool){courts(mapPoint(1380,594),3,2);});
        neighbors();
        landscape();
    }
};
