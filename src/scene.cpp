#include "campus.hpp"
#include "inventory.hpp"
#include "simplify.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <stdexcept>

namespace campus {
namespace {
constexpr float pi=3.14159265f;
constexpr vec3 ivory{0.96f,0.91f,0.79f}, clay{0.77f,0.38f,0.23f};
constexpr vec3 window{0.20f,0.37f,0.43f}, stone{0.69f,0.69f,0.63f};
constexpr vec3 asphalt{0.38f,0.44f,0.46f}, green{0.56f,0.71f,0.39f};
const vec2 east(1,0);

Path trace(std::initializer_list<vec2> pts) {
    Path out;
    for (auto p:pts) out.push_back(mapPoint(p.x,p.y));
    return out;
}
bool inside(vec2 p,const Path& polygon) {
    bool in=false;
    vec2 a=polygon.back();
    for (vec2 b:polygon) {
        if ((a.y>p.y)!=(b.y>p.y) && p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x) in=!in;
        a=b;
    }
    return in;
}
float distanceTo(vec2 p, const Path& path) {
    float result=1e6f;
    for (size_t i=1;i<path.size();++i) {
        vec2 a=path[i-1], v=path[i]-a;
        vec2 q=a+glm::clamp(glm::dot(p-a,v)/glm::dot(v,v),0.f,1.f)*v;
        result=std::min(result,glm::length(p-q));
    }
    return result;
}
struct Mesh {
    std::vector<Vertex>& data;
    int size() const { return static_cast<int>(data.size()); }
    Range since(int begin) const { return {begin,size()-begin}; }
    void tri(vec3 a,vec3 b,vec3 c,vec3 color,Material mat=Plain) {
        vec3 n=glm::normalize(glm::cross(b-a,c-a));
        for (vec3 p:{a,b,c}) data.push_back({p,n,color,xz(p),float(mat)});
    }
    void quad(vec3 a,vec3 b,vec3 c,vec3 d,vec3 color, Material mat=Plain, vec2 uv={1,1}) {
        vec3 n=glm::normalize(glm::cross(b-a,c-a));
        Vertex va{a,n,color,{0,0},float(mat)}, vb{b,n,color,{uv.x,0},float(mat)};
        Vertex vc{c,n,color,uv,float(mat)}, vd{d,n,color,{0,uv.y},float(mat)};
        data.insert(data.end(),{va,vb,vc,va,vc,vd});
    }
    void panel(vec2 a,vec2 b,float base,float top,vec3 color, Material mat=Plain,vec2 uv={1,1}) {
        quad(xyz(a,base),xyz(b,base),xyz(b,top),xyz(a,top),color,mat,uv);
    }
    void rect(vec2 p,vec2 axis,float w,float d,float y,vec3 col,Material mat=Plain) {
        vec2 u=axis*w*.5f,v=side(axis)*d*.5f;
        quad(xyz(p-u+v,y),xyz(p+u+v,y),xyz(p+u-v,y),xyz(p-u-v,y),col,mat,{w,d});
    }
    void box(vec2 p,vec2 axis,float w,float d,float base,float top,vec3 col,Material mat=Plain) {
        vec2 u=axis*w*.5f,v=side(axis)*d*.5f;
        panel(p-u+v,p+u+v,base,top,col,mat);
        panel(p+u+v,p+u-v,base,top,col,mat);
        panel(p+u-v,p-u-v,base,top,col,mat);
        panel(p-u-v,p-u+v,base,top,col,mat);
        rect(p,axis,w,d,top,col,mat);
        quad(xyz(p-u-v,base),xyz(p+u-v,base),xyz(p+u+v,base),xyz(p-u+v,base),col);
    }
    void disc(vec2 p,float r,float y,vec3 col,Material mat=Plain,int steps=32) {
        for (int i=0;i<steps;++i)
            tri(xyz(p,y),xyz(p+r*direction(2*pi*(i+1)/steps),y),
                xyz(p+r*direction(2*pi*i/steps),y),col,mat);
    }
    // Ear clipping in map coordinates. Positive area is clockwise on the printed map.
    void fill(Path pts,float height,vec3 col,Material mat) {
        auto turn=[](vec2 a,vec2 b,vec2 c) { return glm::dot(side(b-a),c-a); };
        float area=0;
        for (size_t i=0;i<pts.size();++i)
            area+=turn(vec2(0),pts[i],pts[(i+1)%pts.size()]);
        if (area<0) std::reverse(pts.begin(),pts.end());
        while (pts.size()>2) {
            size_t n=pts.size();
            for (size_t i=0;i<n;++i) {
                vec2 a=pts[(i+n-1)%n],b=pts[i],c=pts[(i+1)%n];
                if (turn(a,b,c)<=0.0001f) continue;
                bool blocked=false;
                for (auto v:pts) {
                    if (v==a || v==b || v==c) continue;
                    if (turn(a,b,v)>=0 && turn(b,c,v)>=0 && turn(c,a,v)>=0) blocked=true;
                }
                if (blocked) continue;
                tri(xyz(a,height),xyz(c,height),xyz(b,height),col,mat);
                pts.erase(pts.begin()+i);
                break;
            }
            if (pts.size()==n) throw std::runtime_error("Invalid ground polygon");
        }
    }
    void road(const Path& path,float w,float y,vec3 col,Material mat) {
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],axis=glm::normalize(b-a);
            rect((a+b)*.5f,axis,glm::distance(a,b),w,y,col,mat);
        }
        for (vec2 p:path) disc(p,w*.5f,y,col,mat,16);
    }

    void limb(vec3 from,vec3 to,float radius,float endRadius,int steps=7,
              Material material=Bark,vec3 color={.6f,.42f,.2f}) {
        vec3 up=glm::normalize(to-from);
        vec3 u=glm::normalize(glm::cross(up,vec3(.92f,.1f,.08f))),v=glm::cross(up,u);
        auto rim=[&](int i) { float a=i*2*pi/steps; return u*cosf(a)+v*sinf(a); };
        for (int i=0;i<steps;++i) {
            vec3 a=rim(i),b=rim(i+1);
            quad(from+radius*a,from+radius*b,to+endRadius*b,to+endRadius*a,
                 color,material,{.25f,glm::distance(from,to)*.36f});
        }
    }
    void branch(vec3 p,vec2 dir,float span,float height,vec3 tint,float tilt) {
        vec3 right=xyz(dir,0)*span*.5f;
        vec3 top=p+xyz(side(dir)*tilt,height);
        quad(p-right,p+right,top+right,top-right,tint,Foliage);
    }
    void sign(vec2 center,vec2 u,float y,const std::string& text,float height,
              vec3 board={.035f,.23f,.20f},vec3 ink=ivory) {
        auto* font=ImGui::GetIO().Fonts->Fonts.back();
        float width=font->CalcTextSizeA(height,1000,0,text.c_str()).x;
        box(center,u,width+height,.18f,y-height*.23f,y+height*1.23f,board);
        vec2 origin=center+side(u)*.106f-u*(width*.5f);
        const char* ptr=text.c_str();
        while (*ptr) {
            unsigned code;
            ptr+=ImTextCharFromUtf8(&code,ptr,nullptr);
            auto glyph=font->FindGlyph(ImWchar(code));
            float s=height/font->FontSize;
            vec2 a=origin+u*(s*glyph->X0),b=origin+u*(s*glyph->X1);
            float top=y+height-glyph->Y0*s,bottom=y+height-glyph->Y1*s;
            vec3 n=xyz(side(u),0);
            Vertex tl{xyz(a,top),n,ink,{glyph->U0,glyph->V0},Letter};
            Vertex tr{xyz(b,top),n,ink,{glyph->U1,glyph->V0},Letter};
            Vertex bl{xyz(a,bottom),n,ink,{glyph->U0,glyph->V1},Letter};
            Vertex br{xyz(b,bottom),n,ink,{glyph->U1,glyph->V1},Letter};
            data.insert(data.end(),{bl,br,tr,bl,tr,tl});
            origin+=u*(glyph->AdvanceX*s);
        }
    }
    void bench(vec2 p,vec2 axis) {
        vec2 back=side(axis);
        for (float t:{-.84f,.84f})
            box(p+axis*t,axis,.13f,.62f,.02f,.48f,stone,Plaster);
        for (int k=0;k<5;++k)
            box(p+back*(.112f*k-.22f),axis,2.28f,.10f,.48f,.555f,{.45f,.29f,.19f});
        for (int k=0;k<3;++k)
            box(p+back*.29f,axis,2.28f,.09f,.56f+.15f*k,.694f+.15f*k,{.5f,.32f,.19f});
    }
    void bike(vec2 p,vec2 u,vec3 paint) {
        constexpr vec3 rubber{.104f,.104f,.115f},metal{.53f,.55f,.55f};
        auto point=[&](float x,float y,float z=0.f) {return xyz(p+u*x+side(u)*z,.027f+y);};
        auto pipe=[&](vec3 a,vec3 b,float r,vec3 c){limb(a,b,r,r,5,Plain,c);};
        for (float x:{-.52f,.52f}) {
            auto rim=[&](int i){return point(x+.32f*cosf(i*pi/10),.34f+.32f*sinf(i*pi/10));};
            for (int i=0;i<20;++i) {
                pipe(rim(i),rim(i+1),.022f,rubber);
                if (i%2==0) pipe(point(x,.34f),rim(i),.005f,metal);
            }
        }
        vec3 rear=point(-.52f,.34f),crank=point(0,.31f),seat=point(-.14f,.79f),fork=point(.39f,.75f);
        pipe(rear,crank,.018f,paint);
        pipe(rear,seat,.016f,paint);
        pipe(seat,crank,.024f,paint);
        pipe(crank,fork,.028f,paint);
        pipe(seat,fork,.015f,paint);
        pipe(point(.52f,.34f),fork,.019f,paint);
        pipe(fork,point(.34f,1.05f),.022f,metal);
        pipe(point(.34f,1.05f,-.27f),point(.34f,1.05f,.27f),.022f,rubber);
        pipe(seat,point(-.17f,.9f),.022f,metal);
        box(p-u*.17f,u,.24f,.15f,.924f,.99f,rubber);
        box(p+u*.575f,u,.32f,.345f,.82f,1.02f,paint);
        box(p+u*.575f,u,.28f,.312f,1.02f,1.034f,rubber);
        box(p-u*.30f,u,.68f,.092f,.3f,.42f,paint);
        for (int j=0;j<10;++j) {
            auto guard=[&](int k){return point(-.52f+.37f*cosf(k*pi/10),.34f+.37f*sinf(k*pi/10));};
            pipe(guard(j),guard(j+1),.042f,paint);
        }
    }
    void wing(vec2 p,vec2 axis,float w,float d,int levels,vec3 wall,bool detail) {
        const float h=levels*3.3f+0.5f;
        box(p,axis,w,d,0,h,wall,Brick);
        box(p,axis,w+.8f,d+.8f,h,h+.55f,ivory,Plaster);
        rect(p,axis,w-.7f,d-.7f,h+.56f,{.53f,.58f,.58f},Roof);
        int bays=std::max(2,int(w/3.85f));
        for (float sign:{-1.f,1.f}) {
            vec2 u=sign*axis,v=side(u);
            vec2 q=p+v*(d*.5f+.055f);
            vec2 offset=u*(w*.5f-.72f);
            panel(q-offset,q+offset,.5f,h,wall,levels>3?Dorm:Windows,{float(bays),float(levels)});
            vec2 end=p+u*(w*.5f+.05f);
            panel(end+v*1.55f,end-v*1.55f,.6f,h-.2f,window,Glass,{2,levels*1.f});
            if (!detail) continue;
            for (int j=1;j<levels;++j) {
                float y=.5f+j*3.3f;
                box(q+v*.28f,u,w-.5f,.91f,y-.1f,y+.065f,ivory,Plaster);
                box(q+v*.68f,u,w-.95f,.055f,y+.86f,y+.92f,window);
            }
            for (int k=0;k<=bays;++k) {
                float t=(w-1.44f)*(float(k)/bays-.5f);
                box(q+u*t+v*.23f,u,.28f,.66f,.5f,h,wall,Brick);
            }
            for (float offsetSign:{-1.f,1.f}) {
                vec2 pipe=end+v*offsetSign*(d*.5f-.55f)+u*.11f;
                limb(xyz(pipe,0.f),xyz(pipe,h),.10f,.1f);
                for (int j=1;j<levels;++j) {
                    vec2 ac=end+v*offsetSign*2.25f+u*.21f;
                    float y=3.3f*j+1.f;
                    box(ac,v,1.03f,.5f,y,y+.71f,ivory,Plaster);
                    box(ac+u*.26f,v,.72f,.04f,y+.07f,y+.62f,window);
                    for (int f=0;f<6;++f)
                        box(ac+u*.29f,v,.78f,.05f,y+.1f+f*.092f,y+.134f+f*.092f,stone);
                }
            }
        }
        box(p+axis*(w*.28f),axis,4.8f,d*.6f,h+.5f,h+2.3f,ivory);
        box(p+axis*(w*.28f),axis,5.2f,d*.65f,h+2.3f,h+2.55f,stone);
    }

    #include "landmarks.inl"
    void building(const Building& b,bool high) {
        if (b.kind=="hall") { hall(b,high); return; }
        if (b.id=="Z1" || b.id=="Z2" || b.id=="Z4") { zhishan(b,high); return; }
        float w=b.width,d=b.depth;
        vec3 brick=b.id[0]=='Z'?vec3(.86f,.54f,.35f):vec3(.81f,.46f,.30f);
        if (b.kind=="dorm" || b.kind=="residence") {
            int n=b.kind=="residence"?4:2;
            for (int j=0;j<n;++j) {
                float z=d*((j+.5f)/n-.5f);
                float width=(n==4 && (j==1 || j==3))?w*.8f:w;
                wing(b.point(0,z),b.axis,width,d*.71f/n,b.floors,brick,high);
            }
            for (float x:{-.37f,.37f})
                box(b.point(w*x,0),b.axis,4.5f,d*.77f,0,b.floors*3.3f,ivory,Plaster);
        } else if (b.kind=="staff") {
            for (int i=-1;i<=1;++i)
                wing(b.point(i*w*.325f,0),side(b.axis),d,w*.24f,b.floors,ivory,high);
            box(b.center,b.axis,w*.86f,5,0,b.floors*3.3f,clay);
        } else {
            wing(b.center,b.axis,w,d,b.floors,ivory,high);
            if (b.kind=="clinic") {
                auto p=b.point(0,d*.5f+.3f);
                box(p,b.axis,4,.35f,6,7.1f,clay);
                box(p,b.axis,1.1f,.38f,4.6f,8.5f,clay);
            }
        }
        vec2 door=b.point(0,d*.5f-.5f);
        box(door,b.axis,5.2f,3.4f,0,3.25f,window,Glass);
        box(door,b.axis,7,5,3.25f,3.6f,ivory);
        sign(door+side(b.axis)*2.51f,b.axis,3.38f,b.name,.76f);
        if (high && b.kind=="dorm") {
            for (float end:{-1.f,1.f}) {
                vec2 u=-end*side(b.axis);
                sign(b.point(end*(w*.5f+.21f),-d*.25f),u,4.45f,b.name,.68f);
            }
        }
    }
};

std::vector<Building> loadBuildings() {
    std::vector<Building> result;
    std::istringstream rows(inventory);
    std::string row;
    std::getline(rows,row);
    while (std::getline(rows,row)) {
        if (row.empty()) continue;
        std::istringstream s(row);
        Building b;
        auto field=[&] { std::string v; std::getline(s,v,','); return v; };
        b.id=field(); b.name=field(); b.use=field(); b.kind=field();
        float x=std::stof(field()), y=std::stof(field());
        b.center=mapPoint(x,y);
        b.width=std::stof(field())*scale;
        b.depth=std::stof(field())*scale;
        b.axis=direction(glm::radians(std::stof(field())));
        b.floors=std::stoi(field());
        result.push_back(b);
    }
    return result;
}
} // namespace

bool Building::contains(vec2 p,float margin) const {
    vec2 delta=p-center;
    return std::abs(glm::dot(delta,axis))<width*.5f+margin &&
           std::abs(glm::dot(delta,side(axis)))<depth*.5f+margin;
}
bool Scene::clear(vec2 p,float margin) const {
    return std::none_of(buildings.begin(),buildings.end(),
        [&](const Building& b){ return b.contains(p,margin); });
}
void Object::choose(float distance,bool lod) {
    const float threshold=id?155.f:115.f;
    detailed=!lod || distance<threshold+(detailed?18.f:0.f);
}
Scene::Scene():buildings(loadBuildings()) {
    ImGui::GetIO().Fonts->Build();
    vertices.reserve(1200000);
    Mesh mesh{vertices};
    boundary=trace({{1130,955},{1227,861},{1312,782},{1360,752},{1407,732},
        {1430,958},{1541,952},{1561,1170},{1464,1182},{1376,1218},{1240,1080}});
    mesh.fill(boundary,0,green,Grass);
    for (size_t i=0;i<boundary.size();++i) {
        vec2 a=boundary[i],b=boundary[(i+1)%boundary.size()];
        mesh.panel(b,a,-10,0,{.65f,.60f,.47f});
        mesh.panel(b,a,-1.1f,0,{.33f,.48f,.27f});
    }
    mesh.rect({},east,8000,8000,-10.2f,{.88f,.90f,.86f});
    auto street=[&](Path path,float width,bool marked=false) {
        mesh.road(path,width+4.2f,.04f,ivory,Paving);
        mesh.road(path,width,.075f,asphalt,Asphalt);
        roads.push_back(path);
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],u=glm::normalize(b-a);
            for (float edge:{-1.f,1.f}) {
                vec2 v=side(u)*edge;
                float length=glm::distance(a,b);
                for (float t=3;t<length-3;t+=2.6f)
                    mesh.box(a+u*t+v*(width*.5f+.09f),u,2.57f,.23f,.045f,.19f,stone,Plaster);
                for (float t=14;t<length-9;t+=35) {
                    vec2 p=a+u*t+v*(width*.5f+1.7f);
                    if (clear(p,1.5f) && glm::distance(p,mapPoint(1429,1094))>36.f &&
                        glm::distance(p,mapPoint(1481,989))>14.f) mesh.bench(p,u*edge);
                }
            }
        }
        if (!marked) return;
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],u=glm::normalize(b-a);
            for (float j=4;j<glm::length(b-a)-3;j+=8)
                mesh.rect(a+u*j,u,3.9f,.21f,.105f,ivory);
        }
    };
    street(trace({{1139,955},{1230,867},{1317,789},{1361,760},{1401,741},{1427,964},
        {1536,958},{1555,1165},{1476,1175},{1378,1211},{1237,1070},{1139,955}}),12,true);
    street(trace({{1237,1070},{1282,1035},{1342,998},{1395,978},{1427,964}}),14,true);
    street(trace({{1230,867},{1252,911},{1282,946},{1312,968},{1342,998}}),9,true);
    street(trace({{1312,968},{1352,931},{1382,929},{1423,926}}),7);
    street(trace({{1364,761},{1370,804},{1375,843},{1379,882},{1383,929}}),7);
    street(trace({{1300,805},{1325,809},{1370,804}}),6);
    street(trace({{1418,972},{1425,1067},{1430,1094},{1446,1133},{1450,1183}}),8);
    street(trace({{1342,998},{1429,1094},{1501,1088},{1548,1084}}),8);
    street(trace({{1480,961},{1485,1012},{1490,1054},{1496,1089},{1506,1170}}),6);
    street(trace({{1283,1035},{1325,1083},{1361,1124},{1410,1198}}),6);
    street(trace({{1300,1132},{1380,1073}}),5);
    street(trace({{1429,1094},{1340,1169}}),5);
    street(trace({{1162,983},{1245,898}}),5);
    street(trace({{1209,1036},{1290,952}}),5);
    constexpr vec3 terracotta=Mesh::terracotta;
    vec2 circle=mapPoint(1429,1094);
    mesh.disc(circle,35,.128f,terracotta,WalkBrick,96);
    mesh.disc(circle,31,.14f,asphalt,Asphalt,96);
    mesh.disc(circle,23,.19f,terracotta,WalkBrick,96);
    mesh.disc(circle,20,.21f,green,Grass,96);
    mesh.rect(circle,east,40,2.2f,.225f,terracotta,WalkBrick);
    for (int i=0;i<112;++i) {
        float a=i*2*pi/112;
        vec2 axis=side(direction(a));
        mesh.box(circle+direction(a)*22.96f,axis,1.29f,.26f,.14f,.31f,stone,Plaster);
        if(i>1 && i<13) {
            vec2 p=circle+direction(a)*34.6f;
            mesh.box(p,axis,1.97f,1.18f,0,1.05f,terracotta,StripTile);
            mesh.branch(xyz(p,.88f),axis,2.84f,.75f,green,.11f);
        }
    }
    mesh.bench(circle+vec2(19.54f,4),side(east));
    mesh.bench(circle+vec2(19.54f,-4),side(east));
    mesh.box(circle+vec2(20.12f,-1.5f),east,.32f,.45f,.18f,2.45f,{.33f,.63f,.78f});
    mesh.box(circle+vec2(20.12f,-1.5f),east,.41f,.5f,2.45f,2.54f,ivory);
    vec2 hydrant=circle+vec2(32.5f,3.2f);
    mesh.limb(xyz(hydrant,.14f),xyz(hydrant,.8f),.113f,.091f,12,Plain,clay);
    mesh.limb(xyz(hydrant,.75f),xyz(hydrant,.87f),.14f,.065f,12,Plain,clay);
    mesh.limb(xyz(hydrant-vec2(0,.2f),.61f),xyz(hydrant+vec2(0,.2f),.61f),.073f,.073f,10,Plain,clay);
    // Footpaths, plaza aprons and road furniture.
    for (const auto& b:buildings) {
        if (b.kind=="hall") continue;
        mesh.rect(b.center,b.axis,b.width+5,b.depth+6,.024f,stone,Paving);
        vec2 front=b.point(0,b.depth*.5f);
        mesh.rect(front+side(b.axis)*4.f,b.axis,5,8,.035f,ivory,Paving);
    }
    mesh.fill(trace({{1322,970},{1357,935},{1419,932},{1420,962},{1343,991}}),.03f,stone,Paving);
    mesh.fill(trace({{1356,1013},{1366,1002},{1414,989},{1422,1074},{1409,1076}}),.03f,stone,Paving);
    mesh.rect(mapPoint(1390,1002),direction(-.32f),51.f,17.f,.034f,stone,Paving);
    mesh.rect(mapPoint(1481,989),direction(1.48f),25.f,14.f,.052f,stone,Paving);
    mesh.road(trace({{1260,1090},{1309,1055},{1355,1025}}),4,.04f,ivory,Paving);
    mesh.road(trace({{1308,1070},{1353,1105},{1394,1156}}),3.8f,.045f,ivory,Paving);
    for (auto p:{mapPoint(1388,1070),mapPoint(1372,820),mapPoint(1417,980),
                 mapPoint(1316,1012),mapPoint(1495,1089),mapPoint(1260,920)}) {
        for (int j=-3;j<=3;++j) mesh.rect(p+east*float(j),east,.5f,6,.145f,ivory);
    }
    for (size_t k=0;k<roads.size();++k) {
        auto& path=roads[k];
        for (size_t i=1;i<path.size();++i) {
            vec2 start=path[i-1],end=path[i],u=glm::normalize(end-start);
            for (float t=11;t<glm::distance(start,end)-6;t+=32) {
                vec2 p=start+u*t+side(u)*(k<2?8.6f:5.6f);
                if (!clear(p,1) || glm::distance(p,circle)<35 || glm::distance(p,mapPoint(1481,989))<16) continue;
                mesh.box(p,u,.2f,.2f,0,5.3f,window);
                mesh.box(p-side(u)*.7f,u,.3f,1.6f,5.2f,5.4f,window);
                mesh.box(p-side(u)*1.3f,u,.65f,1.4f,5,5.24f,ivory,Lamp);
                lamps.push_back(p-side(u)*1.3f);
            }
        }
    }
    Range ground=mesh.since(0);
    objects.push_back({ground,ground});
    for (const auto& b:buildings) {
        Object o;
        o.center=xyz(b.center,10);
        o.radius=glm::length(vec3(b.width*.5f,20,b.depth*.5f))+5;
        o.id=int(objects.size());
        int start=mesh.size();
        mesh.building(b,true);
        o.high=mesh.since(start);
        start=mesh.size();
        mesh.building(b,false);
        o.low=mesh.since(start);
        objects.push_back(o);
    }
    // Short, staggered rows leave the centre of each entrance unobstructed.
    auto rack=[&](vec2 p,float angle,int count) {
        Object o;
        o.center=xyz(p,1);
        o.radius=count*.51f+2;
        int start=mesh.size();
        constexpr vec3 paints[]={{.96f,.63f,.08f},{.07f,.53f,.78f},{.17f,.19f,.23f},{.15f,.63f,.54f}};
        vec2 axis=direction(glm::radians(angle));
        for (int i=0;i<count;++i) {
            vec2 q=p+axis*((i-(count-1)*.5f)*.92f)+side(axis)*(.21f*sinf(i*5.3f));
            mesh.bike(q,direction(glm::radians(angle-72+12*sinf(i*2.f))),paints[(i*3+i/3)%4]);
        }
        o.high=mesh.since(start);
        objects.push_back(o);
    };
    rack(mapPoint(1355,984),-20,9);
    rack(mapPoint(1373,977),-20,7);
    rack(mapPoint(1476,1080),-5,8);
    rack(mapPoint(1458,1082),-5,6);
    rack(mapPoint(1371.5f,876),84,6);
    rack(mapPoint(1382.5f,865),84,4);
    rack(mapPoint(1430,1035),85,8);
    rack(mapPoint(1405,1071),-25,6);
    rack(mapPoint(1478,994),82,5);
    rack(mapPoint(1447,1083),62,8);
    rack(mapPoint(1445,1079),52,8);
    rack(mapPoint(1483,993),84,7);
    rack(mapPoint(1478,983),82,6);
    rack(mapPoint(1421,1045),86,10);
    rack(mapPoint(1398,1058),46,12);
    for(int i=0;i<11;++i) {
        float a=.36f+i*.036f;
        int start=mesh.size();
        vec2 q=circle+direction(a)*33.1f;
        mesh.bike(q,-direction(a+.32f),{.01f,.69f,.60f});
        Object o;
        o.center=xyz(q,.8f);
        o.radius=2;
        o.high=mesh.since(start);
        objects.push_back(o);
    }
    rack(mapPoint(1447,1105),122,8);
    rack(mapPoint(1443,1109),140,7);
    Crown full, reduced=full;
    reduced.simplify(20);
    if (reduced.faces.size()!=20) throw std::runtime_error("Crown simplification failed");
    std::mt19937 rng(42);
    auto random=[&]{ return std::generate_canonical<float,24>(rng); };
    auto plant=[&](vec2 p,float h,bool surveyed=false) {
        if (!surveyed) {
        if (!inside(p,boundary) || !clear(p,4.f) || glm::length(p-circle)<11) return;
        for (size_t i=0;i<roads.size();++i)
            if (distanceTo(p,roads[i])<(i<2?9.f:5.8f)) return;
        }
        vec3 tint=glm::mix(vec3(.55f,.76f,.56f),vec3(1.30f,1.05f,.65f),random());
        float rotation=random()*pi*2;
        if (random()<.04f) tint={2.3f,.68f,.47f};
        // Entrance setback and clear pedestrian paths at the surveyed sites.
        if (!surveyed && (glm::distance(p,mapPoint(1414,1071))<18 ||
            glm::distance(p,mapPoint(1326,982))<13 ||
            glm::distance(p,mapPoint(1481,989))<12)) return;
        Object tree;
        tree.center=xyz(p,h*.57f);
        tree.radius=h;
        canopies.emplace_back(p,h);
        auto make=[&](const Crown& crown,bool close) {
            int start=mesh.size();
            vec3 fork=xyz(p+direction(rotation)*.35f,h*.32f);
            mesh.limb(xyz(p,-.1f),fork,h*.027f,h*.019f);
            mesh.limb(fork,xyz(p,h*.78f),h*.024f,.06f);
            if (close) {
                for (int j=0;j<7;++j) {
                    vec2 u=direction(rotation+j*2.4f);
                    mesh.branch(xyz(p+u*(.8f+.37f*(j%3)),.02f),side(u),1.65f,
                                .52f+.17f*(j%4),tint*.75f,.42f);
                }
            }
            // Sample the simplified crown for the orientation of the outer sprays.
            for (size_t i=0;i<crown.faces.size();i+=close?3:2) {
                auto f=crown.faces[i];
                vec3 anchor=(crown.points[f[0]]+crown.points[f[1]]+crown.points[f[2]])/3.f;
                vec2 dir=direction(atan2f(anchor.z,anchor.x)+rotation);
                vec2 offset=dir*(.29f*h*glm::length(xz(anchor)));
                vec3 base=xyz(p+offset,h*(.52f+.23f*anchor.y));
                if (close && i%6==0)
                    mesh.limb(fork,base+vec3(0,h*.17f,0),h*.013f,.04f,5);
                float variation=sinf(rotation*3.f+float(i)*5.7f);
                mesh.branch(base,side(dir),h*(close?.58f:.83f),h*(.39f+.065f*variation),
                            tint*(.80f+.17f*anchor.y+.075f*variation),-h*(.15f+.088f*variation));
            }
            // Break up the crossed cards at the centre with smaller, offset leaf clusters.
            int clusters=close?8:3;
            for (int k=0;k<clusters;++k) {
                vec2 u=direction(rotation+k*2.4f);
                float phase=sinf(3.7f*k+rotation);
                float size=close?.57f:.87f;
                mesh.branch(xyz(p+u*(h*.085f),h*(.34f+.10f*phase)),
                            side(u),h*size,h*(.89f*size+.08f*phase),
                            tint*(.78f+.09f*phase),h*(.13f+.08f*phase));
            }
            return mesh.since(start);
        };
        tree.high=make(full,true);
        tree.low=make(reduced,false);
        objects.push_back(tree);
        ++trees;
    };
    for (float x=1139;x<1559;x+=8.f) for (float y=738;y<1217;y+=8.f) {
        vec2 p=mapPoint(x+random()*4,y+random()*4);
        bool grove=glm::length((p-mapPoint(1302,899))/vec2(60,77))<1;
        bool lawn=glm::length((p-mapPoint(1321,1069))/vec2(76,50))<1;
        if (grove || (!lawn && random()<.51f)) plant(p,6+random()*6);
    }
    // Large shade trees on both sides of the pedestrian approaches.
    for (int i=0;i<8;++i) plant(circle+direction(i*pi/4+.4f)*15.7f,9.5f+1.3f*sinf(i*3.8f));
    for (const auto& path:roads) {
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],u=glm::normalize(b-a);
            for (float j=9;j<glm::distance(a,b);j+=16.f)
                for (float sideSign:{-1.f,1.f}) plant(a+u*j+side(u)*sideSign*10.4f,8+random()*5);
        }
    }
    // Keep the central grove on the island side of the path.
    for(int j=0;j<2;++j) for(int k=-2;k<=2;++k) {
        vec2 p=circle+vec2(k*6.4f,j==0?-8.f:7.4f);
        if(glm::length(p-circle)>11) plant(p,13.5f+.6f*k);
    }
    // The perimeter road is clockwise. Its outer verge softens the skyline at eye level.
    const auto& ring=roads.front();
    for (size_t i=1;i<ring.size();++i) {
        vec2 a=ring[i-1],b=ring[i],u=glm::normalize(b-a);
        for (float j=3;j<glm::distance(a,b);j+=8.5f)
            plant(a+u*j-side(u)*9.2f,9+random()*5);
    }
    // Reference trees at the edge of the photographed entrances and central island.
    for (vec2 q:{vec2(11,8),vec2(-8,4),vec2(-2,-7),vec2(4,-9),vec2(14,-8)})
        plant(circle+q,14.f+.24f*q.x,true);
    for (auto p: {mapPoint(1329,990),mapPoint(1321,978),mapPoint(1383,972),
                  mapPoint(1406,970),mapPoint(1402,1074),mapPoint(1399,996),mapPoint(1376,1001)})
        plant(p,13.6f,true);
}
} // namespace campus
