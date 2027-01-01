#include "campus.hpp"
#include "eastgate.hpp"
#include "atelier.hpp"
#include "edges.hpp"
#include "inventory.hpp"
#include "simplify.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <map>
#include <fstream>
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
Path hallOutline(bool third) {
    Path shape;
    std::istringstream rows(hallPoints);
    std::string line;
    while(std::getline(rows,line)) {
        std::istringstream fields(line);
        std::string id,x,y;
        if(std::getline(fields,id,',') && id==(third?"Z11":"M11") &&
           std::getline(fields,x,',') && std::getline(fields,y))
            shape.push_back(mapPoint(std::stof(x),std::stof(y)));
    }
    if(shape.size()!=(third?7:11)) throw std::runtime_error("Incomplete hall footprint");
    return shape;
}
struct HallSide {
    vec2 c,u,n;
    HallSide(bool third,int i) {
        Path v=hallOutline(third);
        vec2 a=v.at(i),b=v.at((i+1)%v.size());
        c=(a+b)*.5f;
        u=glm::normalize(a-b);
        n=side(u);
    }
    vec2 operator()(float x,float d) const {return c+u*x+n*d;}
};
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
// The kit is indexed and expressed in local metres. Names identify reusable parts.
struct StreetKit {
    struct Face {std::string paint; int a,b,c;};
    struct Model {std::vector<vec3> points; std::vector<Face> faces;};
    std::map<std::string,Model> models;
    std::map<std::string,vec3> colors;
    StreetKit() {
        std::ifstream in(assetRoot/"street.mesh");
        std::string key;
        while (in>>key) {
            if (key=="color") {
                unsigned rgb;
                std::string name;
                if (!(in>>name>>std::hex>>rgb>>std::dec)) throw std::runtime_error("Bad palette");
                colors[name]=vec3((rgb>>16)&255,(rgb>>8)&255,rgb&255)/255.f;
                continue;
            }
            int n,m;
            if (!(in>>n>>m) || n<1 || m<1 || n>100000 || m>200000)
                throw std::runtime_error("Bad street.mesh header");
            auto& obj=models[key];
            obj.points.resize(n+1);
            for (int i=1;i<=n;++i) {
                auto& p=obj.points[i];
                if (!(in>>p.x>>p.y>>p.z)) throw std::runtime_error("Missing prop vertex");
            }
            obj.faces.resize(m);
            for (auto& f:obj.faces)
                if (!(in>>f.paint>>f.a>>f.b>>f.c) || std::min({f.a,f.b,f.c})<1 ||
                      std::max({f.a,f.b,f.c})>n) throw std::runtime_error("Invalid prop index");
        }
        if (models.size()!=3) throw std::runtime_error("Missing asset: street.mesh");
    }
};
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
            if(mat!=Asphalt) {
                rect((a+b)*.5f,axis,glm::distance(a,b),w,y,col,mat);
                continue;
            }
            // Split along the centre line and at half length. Each corner carries
            // distance to the closest kerb and end, without a seam in world-space noise.
            vec2 mid=(a+b)*.5f;
            for(float sign:{-1.f,1.f}) {
                vec2 v=side(axis)*(sign*.5f*w);
                for(vec2 edge:{a,b}) {
                    vec3 p=xyz(edge+v,y),q=xyz(mid+v,y),r=xyz(mid,y),s=xyz(edge,y);
                    vec2 span(glm::distance(edge,mid),.5f*w);
                    if(glm::dot(glm::cross(q-p,r-p),vec3(0,1,0))>0)
                        quad(p,q,r,s,col,mat,span);
                    else {
                        int first=size();
                        quad(p,s,r,q,col,mat,{span.y,span.x});
                        for(int i=first;i<size();++i) std::swap(data[i].uv.x,data[i].uv.y);
                    }
                }
            }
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
        if(span<1.85f || height<.92f) {
            quad(p-right,p+right,top+right,top-right,tint,Foliage);
            return;
        }
        // Fold both lateral sprays back from the stem. Adjacent halves share a UV seam.
        vec3 sweep=xyz(side(dir)*(.145f*span),-.071f*height);
        int i=size();
        quad(p-right+sweep,p,top,top-right+sweep,tint,Foliage,{.5f,1.f});
        quad(p,p+right+sweep,top+right+sweep,top,tint,Foliage,{.5f,1.f});
        for(int j=i+6;j<size();++j) data[j].uv.x+=.5f;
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
        const vec3 bronze{.168f,.192f,.161f}, teak{.542f,.361f,.223f};
        for (float t:{-.9f,.9f}) {
            vec2 q=p+axis*t;
            box(q,axis,.103f,.556f,.382f,.447f,bronze,Steel);
            for(float a:{-1.f,1.f}) {
                box(q+a*.219f*back,axis,.168f,.148f,.02f,.058f,bronze,Steel);
                limb(xyz(q+a*.219f*back,.036f),xyz(q+a*.178f*back,.417f),.047f,.033f,8,Steel,bronze);
            }
            tube(xyz(q+.226f*back,.38f),xyz(q+.379f*back,.966f),.032f,bronze);
            tube(xyz(q-.192f*back,.421f),xyz(q-.21f*back,.688f),.034f,bronze);
            tube(xyz(q-.21f*back,.688f),xyz(q+.304f*back,.733f),.033f,bronze);
        }
        for (int k=0;k<6;++k) {
            vec2 c=p+back*(.093f*k-.236f);
            box(c,axis,2.28f,.083f,.446f,.489f,teak*(.959f+.081f*cosf(float(11*k))));
            for(float t:{-.9f,.9f})disc(c+t*axis,.009f,.491f,bronze,Steel,6);
        }
        for (int k=0;k<4;++k)
            box(p+back*(.245f+.026f*k),axis,2.28f,.05f,.551f+.109f*k,.644f+.109f*k,teak*(1.f-.031f*k));
    }
    void bike(vec2 p,vec2 u,vec3 paint,float floor=.027f,bool high=true) {
        atelier().place(data,high?"Bike_near":"Bike_far",xyz(p,floor),u,paint);
    }
    #include "landmarks.inl"
    #include "survey.inl"
    #include "service_roofs.inl"
    #include "clinic.inl"
    #include "mingde6.inl"
    #include "mingde_shops.inl"
    #include "fieldwork.inl"
    #include "courts.inl"
    #include "residential_gardens.inl"
    #include "arbor.inl"
    #include "threshold.inl"
    void building(const Building& b,bool high) {
        if (b.kind=="hall") {
            atelier().place(data,b.id+(high?"_near":"_far"),xyz(b.center,0));
            return;
        }
        if (b.id=="M4") { clinic(b,high); return; }
        if (b.id=="M6") { mingdeSix(b,high); return; }
        if (b.id[0]=='G') {
            // G1–G3 have written evidence only. Fit the Z-type module to
            // the map envelopes, using two parallel wings for the deeper G3.
            Building module=b;
            if(b.id=="G3") {
                module.depth=b.depth*.43f;
                for(float s:{-1.f,1.f}) {
                    module.center=b.point(0,s*b.depth*.285f);
                    zhishan(module,high);
                }
            } else zhishan(module,high);
            return;
        }
        if (b.id=="Z1" || b.id=="Z2" || b.id=="Z4") { zhishan(b,high); return; }
        residence(b,high);
    }
};

#include "perimeter.inl"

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

// Match the door frames used by dining.py. Walk heights are independent of
// the chosen bookmark, so a free-flight approach can also land on a gallery.
float walkingSurface(vec2 p,float eye) {
    const float feet=eye-1.7f;
    static const HallSide sw(false,10),ne(false,3),eastEntry(true,3);
    auto local=[&](const HallSide& f) {
        return vec2(glm::dot(p-f.c,f.u),glm::dot(p-f.c,f.n));
    };
    auto ramp=[](float t,float lo,float hi){return glm::clamp((t-lo)/(hi-lo),0.f,1.f);};
    auto a=local(sw);
    float x=a.x,d=-a.y;
    // M11 southwest: two storeys of stairs overlap in plan. Use the previous
    // foot elevation to distinguish the upper gallery from the street flight.
    if(x>=-8.14f && x<=1.96f && d<0 && d>=-2.78f && feet>6.815f) return 9.08f;
    if(x>=-8.105f && x<=-2.875f && d>=-8.77f && d<=-2.75f && feet>6.815f) return 9.08f;
    if(x>=-2.9f && x<=2.005f && d>=-8.66f && d<=-6.10f && feet>5.7f)
        return 6.61f+2.47f*ramp(-x,-1.1f,2.9f);
    if(x>=-.13f && x<=1.91f && d>=-6.10f && d<=-2.87f && feet>2.27f)
        return 4.55f+2.06f*ramp(-d,2.87f,6.1f);
    if(x>=-8.17f && x<=1.89f && d>=-2.94f && d<0 && feet>2.27f) return 4.55f;
    if(x>=-7.36f && x<=-.58f && d<0 && d>=-11.63f) {
        if(d< -6.79f) return .06f+2.88f*ramp(d,-11.63f,-6.79f);
        if(d< -5.73f) return 2.94f;
        return 4.55f-1.61f*ramp(-d,2.94f,5.73f);
    }
    // The opposite entrance faces a different direction. Its landing is
    // 5 cm above the dining floor, with a gentle fall inside the doorway.
    const vec2 end=local(ne);
    static const float neDoor=4.62f-glm::length(hallOutline(false)[3]-ne.c);
    const float offset=end.x-neDoor;
    if(fabsf(offset)<=4.23f && end.y<=12.92f && end.y>=-4.f) {
        if(end.y>8.56f) return .08f+2.42f*ramp(-end.y,-12.92f,-8.56f);
        if(end.y>7.32f) return 2.50f;
        if(end.y>3.58f) return 2.50f+2.10f*ramp(-end.y,-7.32f,-3.58f);
        if(end.y>=0 || (feet>2.27f && feet<6.815f))
            return 4.60f-.05f*ramp(-end.y,0,4);
    }
    static const Path annex={{0,108},{24,108},{24,127.5f},{10.59f,135.64f},{6.94f,127.94f}};
    if(feet>2.27f && d>=0 &&
       ((d<=52 && fabsf(x)<=11) || (d>=52 && d<=76 && fabsf(x)<=19) ||
        (d>=76 && d<=108 && x>=-9 && x<=19) || (d>=108 && inside(vec2(x,d),annex)))) {
        // The two indoor return stairs are identical after a half-turn.
        const float lateral=d<52 ? x-8.f : 16.f-x;
        const float run=d<52 ? d-19.f : 96.f-d;
        if(fabsf(lateral)<=2 && run>=0 && run<=5.8f) {
            float t=ramp(run,0,4.2f);
            return 4.55f+2.265f*(lateral<0?t:2.f-t);
        }
        return feet<6.815f?4.55f:9.08f;
    }
    a=local(eastEntry);
    // Z11 eastern straight runs and the northern return stair. The openings,
    // intermediate landings and finish heights match zhishan_public.py.
    x=a.x; d=-a.y;
    auto level=[&](float base){return feet<2.97f?base:feet<7.32f?5.12f:9.52f;};
    if(x>=2.44f && x<=28.1f && d>=.769f && d<4.54f)
        return .944f+2.088f*(ramp(x,3,7.25f)+ramp(x,8.65f,12.9f))+
                2.2f*(ramp(x,14.9f,19.15f)+ramp(x,20.55f,24.8f));
    static const HallSide northEntry(true,1);
    auto q=local(northEntry);
    if(q.x>=-13.43f && q.x<11.8f && q.y<=4.18f && q.y>=-5.04f) {
        if(q.y>1.32f) return .048f+.502f*ramp(4.175f-q.y,0,1.205f);
        if(q.x>=-13.13f && q.x< -8.92f && q.y<-.811f) {
            float t=ramp(-q.y,.811f,3.871f);
            if(q.x>=-11.027f)t=2.f-t;
            float lower=.55f+2.285f*t,upper=5.12f+2.2f*t;
            return fabsf(feet-lower)<fabsf(feet-upper)?lower:upper;
        }
        return level(.55f);
    }
    if(q.x>=-2.01f && q.x<=5.1f && q.y< -5.04f && x>=30 && x<=39.32f)
        return level(.55f+.394f*ramp(-q.y-5.04f,0,(8.771516f-.25547947f*q.x)/.96681448f));
    // West portico, splayed vestibule and the stair alongside it. Never
    // project the old rectangular dining floor through the inclined wall.
    static const HallSide westEntry(true,5);
    const auto w=local(westEntry);
    const float s=w.x, depth=-w.y;
    if(s>=-5.12f && s<=1.55f && depth>=-1.52f && depth<.15f)
        return .044f+.90f*ramp(depth,-1.52f,.15f);
    if(s>=-5.12f && s<=17.7f && depth>=.15f && depth<=3.821f)
        return .944f+4.176f*ramp(s,2.43f,9.76f);
    if(s>=9.9f && s<=11.98f && depth>3.82f && depth<=4.53f) return 5.12f;
    static const Path vestibule={{-5.01f,3.81f},{1.51f,3.81f},{5.65f,4.896f},{1.57f,8.59f}};
    if(d>40.90f && inside(vec2(s,depth),vestibule)) return .944f;
    if(x>=-23 && x<=30 && d>=4.54f && d<=40.91f && depth>=4.519f) return level(.944f);
    if(a.x>=-23 && a.x<=2.45f && a.y>=-36.52f && a.y<=.551f)
        return .098f+.846f*glm::clamp((.55f-a.y)/2.24f,0.f,1.f);
    static const auto blocks=loadBuildings();
    for(auto& b:blocks) if(b.kind=="dorm" && b.contains(p,0)) {
        float along=glm::dot(p-b.center,b.axis),across=glm::dot(p-b.center,side(b.axis));
        bool special=b.id=="Z1" || b.id=="Z2" || b.id=="Z4";
        float base=special?.16f:.18f;
        float fromEnd=b.width*.5f-std::abs(along);
        if(fromEnd>(special?6.74f:4.27f) && fabsf(across)<(special?5.2f:4.35f)) return .074f;
        float offset=along<0?across:-across;
        float dep=3.4f-fromEnd;
        if(((b.id=="Z1" && along<0) || (b.id=="Z2" && along>0)) &&
           dep<0 && dep>=-2.46f && std::abs(offset)<2.35f) {
            float t=glm::clamp((offset+1.315f)/2.63f,0.f,1.f);
            base+=(dep> -1.26f?t:2.f-t)*1.575f;
        }
        return glm::clamp(base+3.15f*roundf((feet-base)/3.15f),.16f,19.08f);
    }
    return underpass::surface(p,eye)+eastgate::height(p);
}

bool Building::contains(vec2 p,float margin) const {
    vec2 delta=p-center;
    return std::abs(glm::dot(delta,axis))<width*.5f+margin &&
           std::abs(glm::dot(delta,side(axis)))<depth*.5f+margin;
}
bool Scene::clear(vec2 p,float margin) const {
    return std::none_of(buildings.begin(),buildings.end(),
        [&](const Building& b){ return b.contains(p,margin); });
}
Path Scene::footprint(const Building& b) const {
    if(b.kind=="hall") return hallOutline(b.id=="Z11");
    float w=b.width*.5f,d=b.depth*.5f;
    return {b.point(-w,-d),b.point(w,-d),b.point(w,d),b.point(-w,d)};
}
// The rectangular map envelopes extend into the street at both halls.
// Test the walls themselves, plus the round corners, with 25 cm sampling.
void Scene::checkStreets() const {
    for(auto tree:canopies)
        if(distanceTo(vec2(tree),underpass::exitPath)<underpass::exitWidth*.5f)
            throw std::runtime_error("Tree in underpass exit");
    Path third=hallOutline(true),fifth=hallOutline(false);
    third.push_back(third.front());
    fifth.push_back(fifth.front());
    for(size_t i=0;i<roads.size();++i) {
        const auto& path=roads[i];
        float margin=roadWidths.at(i)*.5f+.125f;
        auto fail=[&](std::string id) {
            throw std::runtime_error("Road "+std::to_string(i)+" intersects "+id);
        };
        for(size_t j=1;j<path.size();++j) {
            int n=int(glm::distance(path[j-1],path[j])/.25f)+1;
            for(int k=0;k<=n;++k) {
                vec2 c=glm::mix(path[j-1],path[j],float(k)/n);
                for(auto& b:buildings)
                    if(b.kind!="hall" && b.contains(c,margin)) fail(b.id);
                if(distanceTo(c,third)<margin || inside(c,third) ||
                   glm::distance(c,mapPoint(1374,1019))<14.6f+margin ||
                   glm::distance(c,mapPoint(1413.8f,1065))<9.9f+margin) fail("Z11");
                if(distanceTo(c,fifth)<margin || inside(c,fifth)) fail("M11");
            }
        }
    }
}
void Object::choose(float distance,bool lod) {
    const float threshold=id?155.f:115.f;
    detailed=!lod || distance<threshold+(detailed?18.f:0.f);
}
Scene::Scene():buildings(loadBuildings()) {
    ImGui::GetIO().Fonts->Build();
    vertices.reserve(24200000);
    Mesh mesh{vertices};
    boundary=trace({{1130,955},{1227,861},{1312,782},{1360,750},{1413,729},
        {1436,956},{1541,952},{1561,1170},{1464,1182},{1372,1222},{1228,1079}});
    Perimeter outer{mesh,*this};
    mesh.fill(boundary,0,green,Grass);
    outer.excavate(0,0,underpass::south);
    for (size_t i=0;i<boundary.size();++i) {
        vec2 a=boundary[i],b=boundary[(i+1)%boundary.size()];
        mesh.panel(b,a,-.27f,0,{.33f,.48f,.27f});
    }
    mesh.rect({},east,8000,8000,-10.2f,{.88f,.90f,.86f});
    auto street=[&](Path path,float width,bool marked=false) {
        mesh.road(path,width+4.2f,.04f,ivory,Paving);
        mesh.road(path,width,.075f,asphalt,Asphalt);
        roads.push_back(path);
        roadWidths.push_back(width);
        if (!marked) return;
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],u=glm::normalize(b-a);
            for (float j=4;j<glm::length(b-a)-3;j+=8)
                if(!(roads.size()==2 && i==4) && glm::distance(a+u*j,mapPoint(1262,838))>51.f)
                    mesh.rect(a+u*j,u,3.9f,.21f,.105f,ivory);
        }
    };
    // Round 2: the north-east three segments of the ring are gone. The eastern
    // boundary is rebuilt outside the dorm fences in threshold.inl; r1 and r3
    // stop just inside the new Mingde fence with small turning bulbs.
    street(trace({{1555,1165},{1476,1175},{1375,1214},{1234,1075},{1139,955},
        {1230,867},{1317,789},{1361,757},{1406,737}}),12,true);
    street(trace({{1234,1075},{1282,1035},{1342,998},{1395,978},{1417.2f,967.8f}}),14,true);
    street(trace({{1230,867},{1252,911},{1282,946},{1312,968},{1342,998}}),9,true);
    street(trace({{1312,968},{1352,931},{1382,929},{1415.35f,926.45f}}),7);
    // New 8 m connector from the inner East Gate ramp toe to r6 and the old r1 end.
    street(trace({{1407.6f,990.8f},{1408.6f,988.3f},{1411.5f,983.7f},{1414.4f,979.2f},
        {1416.0f,974.7f},{1417.2f,967.8f}}),8);
    // Turning bulbs at the two truncated road ends.
    mesh.disc(mapPoint(1417.2f,967.8f),8.8f,.079f,asphalt,Asphalt,28);
    mesh.disc(mapPoint(1415.35f,926.45f),4.6f,.079f,asphalt,Asphalt,28);
    street(trace({{1364,761},{1372,804},{1376,843},{1380,882},{1384,929}}),7);
    street(trace({{1300,805},{1325,809},{1370,804}}),6);
    street(trace({{1418,972},{1425,1067},{1430,1094},{1446,1133},{1450,1183}}),8);
    street(trace({{1342,998},{1353,1021},{1398,1068},{1429,1094},{1501,1088},{1548,1084}}),8);
    street(trace({{1480,961},{1481,989},{1485,1012},{1491,1054},{1496,1089},{1505,1170}}),6);
    street(trace({{1283,1035},{1357,1114},{1366,1130},{1376.4f,1145.6f},{1401.7f,1180},{1415,1197}}),5.6f);
    street(trace({{1300,1132},{1380,1073}}),5);
    street(trace({{1429,1094},{1408,1102},{1366,1130},{1317,1163}}),5);
    street(trace({{1165,988},{1247,901}}),5);
    street(trace({{1211,1046},{1295,955}}),5);
    // The 03:52 shot looks west from the cross lane, toward the fins of Z11.
    street(trace({{1421,1018},{1485,1012}}),6.2f);
    street(trace({{1346,1190},{1390,1161},{1443,1125}}),5);
    vec2 palmAxis=glm::normalize(mapPoint(1501,1088)-mapPoint(1429,1094));
    vec2 firstPalm=mapPoint(1429,1094)+palmAxis*42.f-side(palmAxis)*8.77f;
    vec2 arcadeAxis=direction(glm::radians(137.f));
    vec2 fenceCenter=mapPoint(1274,851)+side(arcadeAxis)*34.f;
    const auto entry=std::find_if(buildings.begin(),buildings.end(),[](const auto& b){return b.id=="M4";});
    if(entry==buildings.end()) throw std::runtime_error("Missing clinic in campus inventory");
    const auto& clinic=*entry;
    auto clinicLocal=[&](vec2 p) {
        return vec2(glm::dot(p-clinic.center,clinic.axis),glm::dot(p-clinic.center,side(clinic.axis)));
    };
    auto frontage=[&](vec2 p) {
        vec2 local=clinicLocal(p);
        return (local.x>-40 && local.x<31 && local.y>-22 && local.y<18) ||
               glm::distance(p,mapPoint(1352,803))<12 || glm::distance(p,mapPoint(1404,921))<13 ||
               glm::distance(p,mapPoint(1367,924))<12;
    };
    // Curbs must stop where the next carriageway crosses the sidewalk.
    for(size_t road=0;road<roads.size();++road) {
        const auto& path=roads[road];
        float width=roadWidths[road];
        auto junction=[&](vec2 p,float margin) {
            if(distanceTo(p,underpass::exitPath)<underpass::exitWidth*.5f+margin) return true;
            for(size_t j=0;j<roads.size();++j)
                if(j!=road && distanceTo(p,roads[j])<roadWidths[j]*.5f+margin) return true;
            return false;
        };
        for (size_t i=1;i<path.size();++i) {
            vec2 a=path[i-1],b=path[i],u=glm::normalize(b-a);
            for (float edge:{-1.f,1.f}) {
                vec2 v=side(u)*edge;
                float length=glm::distance(a,b);
                for(float t=3;t<length-3;t+=2.6f) {
                    vec2 p=a+u*t+v*(width*.5f+.09f);
                    // The island has its own circular curb. A radial curb jutting
                    // across the ring would stand above the asphalt.
                    if(glm::distance(p,mapPoint(1429,1094))<36.35f) continue;
                    vec2 local=clinicLocal(p);
                    if(road==0 && glm::distance(p,mapPoint(1435,961))<8.35f) continue;
                    if(road==5 && local.x>-33 && local.x<-23 && local.y>-32 && local.y<-24) continue;
                    if(road==0 && glm::distance(p,fenceCenter)<48 && glm::dot(p-fenceCenter,side(arcadeAxis))<-10) continue;
                    if(road==7 && glm::dot(p-firstPalm,palmAxis)>-4 &&
                       glm::dot(p-firstPalm,palmAxis)<60 && fabsf(glm::dot(p-firstPalm,side(palmAxis))-8.77f)<5) continue;
                    if(worksite::driveway(p,.8f) || junction(p,1.29f)) continue;
                    float tone=.89f+.06f*sinf(t*1.9f+edge*4.f);
                    for(int slab=0;slab<3;++slab) {
                        vec2 c=p+u*((slab-1)*.8667f);
                        float value=tone+.045f*cosf(p.x*.92f+slab*3.1f);
                        mesh.box(c,u,.857f,.23f,.043f,.206f,stone*value,Plaster);
                    }
                    if(road>=3 && int(t/2.6f)%8==4 && glm::distance(p,mapPoint(1429,1094))>36) {
                        vec2 grate=p-v*.31f;
                        mesh.rect(grate,u,.74f,.34f,.081f,{.18f,.18f,.17f},Steel);
                        for(int k=-5;k<=5;++k)
                            mesh.rect(grate+u*(k*.063f),u,.029f,.285f,.086f,{.39f,.39f,.36f},Steel);
                    }
                }
                for (float t=14;t<length-9;t+=35) {
                    vec2 p=a+u*t+v*(width*.5f+1.7f);
                    if (!frontage(p) && !worksite::driveway(p,1.1f) && road!=4 && road!=9 && road!=14 && !junction(p,1.1f) &&
                        glm::distance(p,fenceCenter)>53 && glm::distance(p,mapPoint(1369,925))>18 &&
                        glm::distance(p,firstPalm+palmAxis*28.f)>38 && clear(p,1.5f) && glm::distance(p,mapPoint(1429,1094))>36.f &&
                        glm::distance(p,mapPoint(1481,989))>14.f) mesh.bench(p,u*edge);
                }
            }
        }
    }
    constexpr vec3 terracotta=Mesh::terracotta;
    vec2 circle=mapPoint(1429,1094);
    int islandStart=mesh.size();
    mesh.disc(circle,35,.128f,terracotta,Herringbone,96);
    mesh.disc(circle,31,.14f,asphalt,Asphalt,96);
    mesh.disc(circle,23,.19f,terracotta,Herringbone,96);
    mesh.disc(circle,20,.21f,green,Grass,96);
    mesh.rect(circle,east,40,2.2f,.225f,terracotta,WalkBrick);
    for (int i=0;i<112;++i) {
        float a=i*2*pi/112;
        vec2 axis=side(direction(a));
        mesh.box(circle+direction(a)*22.96f,axis,1.29f,.26f,.14f,.31f,stone,Plaster);
        if(i>1 && i<13) {
            vec2 p=circle+direction(a)*34.6f;
            mesh.box(p,axis,1.97f,1.18f,0,.45f,terracotta,StripTile);
            mesh.branch(xyz(p,.39f),axis,2.12f,.33f,green,.11f);
        }
    }
    int benchStart=mesh.size();
    mesh.bench(circle+vec2(19.54f,4),side(east));
    mesh.bench(circle+vec2(19.54f,-4),side(east));
    for(int i=benchStart;i<mesh.size();++i) vertices[i].pos.y+=.20f;
    mesh.box(circle+vec2(20.12f,-1.5f),east,.32f,.45f,.18f,2.45f,{.33f,.63f,.78f});
    mesh.box(circle+vec2(20.12f,-1.5f),east,.41f,.5f,2.45f,2.54f,ivory);
    vec2 hydrant=circle+vec2(32.5f,3.2f);
    mesh.limb(xyz(hydrant,.14f),xyz(hydrant,.8f),.113f,.091f,12,Plain,clay);
    mesh.limb(xyz(hydrant,.75f),xyz(hydrant,.87f),.14f,.065f,12,Plain,clay);
    mesh.limb(xyz(hydrant-vec2(0,.2f),.61f),xyz(hydrant+vec2(0,.2f),.61f),.073f,.073f,10,Plain,clay);
    mesh.islandWalk(circle);
    lamps.push_back(circle+vec2(.66f,2.42f));
    islandBase=mesh.since(islandStart);
    // Footpaths, plaza aprons and road furniture.
    for (const auto& b:buildings) {
        if (b.kind=="hall" || b.id=="M4") continue;
        mesh.rect(b.center,b.axis,b.width+5,b.depth+6,.024f,stone,Paving);
        vec2 front=b.point(0,b.depth*.5f);
        mesh.rect(front+side(b.axis)*4.f,b.axis,5,8,.035f,ivory,Paving);
        if(b.id=="G1") mesh.forecourt(b.point(.5f*b.width,-3.43f),b.axis,39.1f,lamps);
        if(b.id=="G2") mesh.forecourt(b.point(.5f*b.width,-3.43f),b.axis,5.45f,lamps);
        if(b.id=="G3") {
            for(float t:{-1.f,1.f}) {
                mesh.forecourt(b.point(.5f*b.width,t*b.depth*.285f-3.43f),b.axis,t>0?28.5f:30.f,lamps);
                mesh.rect(b.point(t*b.width*.248f,0),b.axis,b.width*.433f,5.81f,.042f,green,Grass);
            }
        }
    }
    mesh.fill(trace({{1322,970},{1357,935},{1419,932},{1420,962},{1343,991}}),.03f,stone,Paving);
    mesh.fill(trace({{1356,1013},{1366,1002},{1414,989},{1422,1074},{1409,1076}}),.03f,stone,Paving);
    mesh.courtPaving(lamps);
    mesh.rect(mapPoint(1481,989),direction(1.48f),25.f,14.f,.052f,stone,Paving);
    mesh.road(trace({{1260,1090},{1309,1055},{1355,1025}}),4,.04f,ivory,Paving);
    vec2 approach=glm::normalize(mapPoint(1398,1068)-mapPoint(1353,1021));
    for(int i=-4;i<=4;++i)
        mesh.rect(mapPoint(1355,1023)+side(approach)*(.93f*i),approach,3.64f,.46f,.103f,Mesh::china);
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
                if (glm::distance(p,mapPoint(1407,931))<25.f ||
                    frontage(p) || glm::distance(p,firstPalm+palmAxis*28.f)<33.f || worksite::driveway(p,.6f) || distanceTo(p,underpass::exitPath)<6.5f || (k==14 && glm::distance(p,mapPoint(1450,1016))<19.f) ||
                    glm::distance(p,fenceCenter)<47.f || !clear(p,1) || glm::distance(p,circle)<35 || glm::distance(p,mapPoint(1481,989))<16) continue;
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
        // The surveyed halls are irregular. Include overhangs and extended
        // stairs in the culling sphere, as well as the nominal map envelope.
        if(b.kind=="hall")
            for(int i=o.high.start;i<mesh.size();++i)
                o.radius=std::max(o.radius,.6f+glm::distance(vertices[i].pos,o.center));
        objects.push_back(o);
    }
    auto streetscape=[&](vec2 p,float radius,auto build) {
        Object o;
        o.center=xyz(p,1);
        o.radius=radius;
        int start=mesh.size();
        build();
        o.high=mesh.since(start);
        // Streetscape batches have a single level of detail; keep it visible at any range.
        o.low=o.high;
        objects.push_back(o);
    };
    for(int i=0;i<7;++i) {
        vec2 p=firstPalm+palmAxis*(i*9.24f);
        Object o;
        o.center=xyz(p,10);
        o.radius=13;
        auto build=[&](bool high) {
            int start=mesh.size();
            mesh.palm(p,i,high);
            return mesh.since(start);
        };
        o.high=build(true);
        o.low=build(false);
        objects.push_back(o);
        ++trees;
    }
    for(vec2 p:{mapPoint(1361.6f,1122),mapPoint(1382,911),mapPoint(1461,1014),
                mapPoint(1438.6f,1017),mapPoint(1273,832),mapPoint(1471,1091)}) {
        streetscape(p,1.5f,[&]{mesh.manhole(p);});
    }
    streetscape(firstPalm+palmAxis*28.f,39.f,[&]{mesh.palmLane(firstPalm,palmAxis);});
    streetscape(fenceCenter,49.f,[&]{mesh.fence();});
    streetscape(mapPoint(1450,1016),36.f,[&]{
        for(const auto& b:buildings) if(b.id=="Z4") mesh.shopWalk(b,lamps);
        vec2 axis=direction(glm::radians(-5.f));
        for(int k:{-1,0,1}) mesh.parking(mapPoint(1451,1010.95f)+axis*(k*15.f),axis,8);
        for(float k:{-1.f,1.f}) {
            vec2 q=mapPoint(1428,1017.35f)+side(axis)*k*1.36f;
            for(int i=0;i<5;++i) mesh.limb(xyz(q,.08f+i*.19f),xyz(q,.27f+i*.19f),.08f,.08f,8,Plain,i%2?Mesh::china:clay);
        }
    });
    streetscape(mapPoint(1366,1130),27.f,[&]{
        mesh.parking(mapPoint(1358,1132.5f),direction(-.591f),9);
        mesh.parking(mapPoint(1378,1125.1f),direction(2.55f),8);
    });
    // Short rows on the shaded road through Mingde, with a gap at every entrance.
    vec2 north=direction(-1.663f);
    for(int j=0;j<4;++j) {
        vec2 p=mapPoint(1382.9f-.87f*j*3.75f,915-35.f*j);
        streetscape(p,26.f,[&]{
            for(float sign:{-1.f,1.f}) {
                vec2 q=p+side(north)*sign*3.34f;
                for(float along:{-12.f,12.f}) mesh.parking(q+north*along,sign*north,6);
            }
        });
    }
    streetscape(mapPoint(1356,1113),20.f,[&]{
        mesh.parking(mapPoint(1359.5f,1113.9f),direction(-2.09f),7);
        mesh.parking(mapPoint(1351.25f,1110),direction(1.05f),5);
    });
    streetscape(circle,38.f,[&]{mesh.islandGarden(circle);mesh.islandHedges(circle);});
    for(vec2 q:{vec2(-10,11),vec2(8,8),vec2(1,-12)}) {
        int start=mesh.size();
        mesh.islandPalms(circle+q,q.x,true);
        auto high=mesh.since(start);
        start=mesh.size();
        mesh.islandPalms(circle+q,q.x,false);
        objects.push_back({high,mesh.since(start),xyz(circle+q,2),6});
    }
    streetscape(mapPoint(1459,950),390.f,[&]{mesh.eastGate();});
    streetscape(mapPoint(1418,1031),56.f,[&]{mesh.eastCourt();});
    streetscape(mapPoint(1391,1005),39.f,[&]{mesh.northCourt();});
    streetscape(mapPoint(1387,1043),54.f,[&]{mesh.westCourt();});
    streetscape(mapPoint(1414,1066),18.f,[&]{mesh.drumCourt();});
    streetscape(mapPoint(1401,963),36.f,[&]{mesh.terraceCourt();});
    // Short, staggered rows leave the centre of each entrance unobstructed.
    auto rack=[&](vec2 p,vec2 axis,int count,float y,float pitch=.89f,int palette=0) {
        Object o;
        o.center=xyz(p,1);
        o.radius=count*pitch*.53f+2;
        constexpr vec3 colors[]={{.042f,.66f,.597f},{.025f,.562f,.75f},{.165f,.19f,.19f},
            {.108f,.69f,.62f},{.026f,.601f,.586f},{.038f,.513f,.754f},{.962f,.637f,.047f}};
        auto build=[&](bool high) {
            int start=mesh.size();
            for (int i=0;i<count;++i) {
                float shift=float(i+palette*5);
                vec2 q=p+axis*((i-(count-1)*.5f)*pitch)+side(axis)*(.154f*sinf(shift*5.3f));
                vec2 toward=glm::normalize(-side(axis)+axis*(.277f+.24f*sinf(shift*2.57f)));
                int color=(i*3+i/3+palette)%7;
                mesh.bike(q,toward,colors[color],y,high);
            }
            return mesh.since(start);
        };
        o.high=build(true);
        o.low=build(false);
        objects.push_back(o);
    };
    const HallSide west(true,5),south(true,4),gate(true,1),eastHall(true,3),plaza(false,3),garden(false,5);
    rack(mapPoint(1355,984),direction(-.35f),9,.033f);
    rack(mapPoint(1373,977),direction(-.35f),7,.033f);
    rack(plaza(-10.6f,15.27f),plaza.u,2,.052f,1.34f,3);
    rack(plaza(4.15f,11.7f),-plaza.u,1,.052f,.9f,6);
    rack(plaza(9.51f,7.2f),plaza.u,4,.052f,1.12f,1);
    rack(plaza(1.15f,1.38f),plaza.u,1,.052f,.9f,2);
    rack(garden(-20.26f,12.f),-garden.u,5,.051f,.91f,1);
    rack(garden(9.27f,26.26f),garden.u,7,.063f,.84f,3);
    rack(eastHall(-34.f,13.06f),-eastHall.u,5,.045f,.94f,1);
    rack(eastHall(5.72f,12.57f),eastHall.u,6,.045f,.94f,2);
    // Keep both the west doors and the first stair run clear of handlebars.
    rack(west(9.45f,3.35f),west.u,7,.051f,.835f,1);
    rack(west(15.11f,3.56f),west.u,5,.051f,.834f,4);
    rack(west(-9.91f,3.38f),west.u,10,.051f,.874f,1);
    rack(west(-26.55f,3.55f),west.u,6,.051f,.88f,0);
    rack(west(27.94f,3.11f),west.u,5,.051f,.86f,3);
    rack(gate(17.17f,6.9f),gate.u,4,.054f,.875f,2);
    rack(south(-12.41f,9.46f),-south.u,4,.055f,.99f,1);
    rack(mapPoint(1484.37f,992.35f),direction(1.465f),5,.054f,.957f,2);
    rack(mapPoint(1477.8f,982.07f),direction(-1.66f),6,.053f,.85f,4);
    rack(mapPoint(1444.4f,1079),direction(.91f),8,.13f);
    for(int i=0;i<11;++i) {
        float a=.36f+i*.036f;
        vec2 q=circle+direction(a)*33.1f;
        rack(q,-side(direction(a)),1,.131f,.9f,i%7);
    }
    rack(mapPoint(1447,1105),direction(2.13f),8,.13f);
    rack(mapPoint(1443,1109),direction(2.44f),7,.13f);
    for(const auto& b:buildings) {
        if(b.kind=="hall" || b.kind=="clinic" || b.kind=="service" ||
           b.id=="M2" || b.id=="M9" || b.id=="M12" || b.id=="Z4") continue;
        auto addBed=[&](vec2 p,vec2 u,float length) {
            if(glm::distance(p,circle)<38.f) return;
            for(int k=-3;k<=3;++k) {
                vec2 q=p+u*(length*k/6.f);
                if(!clear(q,1.12f) || underpass::exposed(q,1.5f)) return;
                for(size_t i=0;i<roads.size();++i)
                    if(distanceTo(q,roads[i])<roadWidths[i]*.5f+2.76f) return;
                if(distanceTo(q,underpass::exitPath)<underpass::exitWidth*.5f+2.76f) return;
            }
            Object o;
            o.center=xyz(p,.52f); o.radius=length*.5f+1.44f;
            for(bool high:{true,false}) {
                int start=mesh.size();
                mesh.plantingBed(p,u,length,Mesh::address(p),high);
                (high?o.high:o.low)=mesh.since(start);
            }
            objects.push_back(o);
        };
        for(float row:{-1.f,1.f}) for(float t:{-1.f,1.f}) {
            if(b.id=="Z5" && row>0) continue;
            float half=.5f*b.width;
            int beds=std::max(1,int((half-4)/10.55f));
            float pitch=(half-5.1f)/beds;
            for(int k=0;k<beds;++k) {
                vec2 p=b.point(t*(3.6f+(k+.5f)*pitch),row*(b.depth*.5f+3.44f));
                addBed(p,b.axis,std::min(pitch-2.41f,9.58f));
            }
        }
        if(b.id=="G1") for(float v:{-9.14f,6.74f})
            addBed(b.point(.5f*b.width+3.82f,v),side(b.axis),v<0?5.13f:9.52f);
    }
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
        vec3 tint=glm::mix(vec3(.58f,.86f,.64f),vec3(1.17f,1.09f,.69f),random());
        float rotation=random()*pi*2;
        if (random()<.04f) tint={1.41f,.97f,.55f};
        // The rebuilt East Gate plaza and boundary roads are hardscape, not woodland.
        if(!surveyed && eastgate::inDistrict(p)) return;
        // Entrance setback and clear pedestrian paths at the surveyed sites.
        if (!surveyed && (glm::distance(p,mapPoint(1414,1071))<18 ||
            glm::distance(p,mapPoint(1326,982))<13 ||
            glm::distance(p,mapPoint(1481,989))<12)) return;
        // Discard generated trunks on the annular carriageway after drawing
        // the random parameters, so all other locations keep their seeds.
        if(!surveyed && frontage(p)) return;
        if(underpass::exposed(p,2.2f) || worksite::driveway(p,3.f) ||
           distanceTo(p,underpass::exitPath)<underpass::exitWidth*.5f+2.1f) return;
        if(!surveyed && (glm::distance(p,mapPoint(1374,1019))<21 ||
            glm::distance(p,mapPoint(1356,1021))<13 ||
            glm::distance(p,mapPoint(1371,925))<12 ||
            glm::distance(p,mapPoint(1356,1114))<15 ||
            glm::distance(p,mapPoint(1450,1018))<12)) return;
        vec2 off=p-firstPalm;
        if(std::abs(glm::dot(off,palmAxis)-28.f)<33.f && std::abs(glm::dot(off,side(palmAxis))-5.f)<11.f) return;
        off=p-fenceCenter;
        if(std::abs(glm::dot(off,arcadeAxis))<46.f && std::abs(glm::dot(off,side(arcadeAxis))+3.f)<5.f) return;
        float radial=glm::distance(p,circle);
        if(radial>19.7f && radial<35.35f) return;
        Object tree;
        tree.grove=true;
        tree.center=xyz(p,h*.57f);
        tree.radius=h;
        if (radial<19.7f) tint*=vec3(.88f,1.03f,.91f);
        canopies.emplace_back(p,h);
        const bool streetTree=surveyed && radial>35.f;
        auto make=[&](const Crown& crown,bool close) {
            int start=mesh.size();
            if(close && (surveyed || radial<19.7f)) {
                mesh.spreadingTree(p,h,rotation,tint,radial<19.7f);
                return mesh.since(start);
            }
            vec3 fork=xyz(p+direction(rotation)*.35f,h*.32f);
            if(close)
                mesh.bough({{xyz(p,-.08f),.038f*h},{xyz(p+direction(rotation+1.f)*.18f,h*.089f),.024f*h},
                            {fork,.018f*h}},7,rotation);
            else mesh.limb(xyz(p,-.1f),fork,h*(streetTree?.021f:.027f),h*(streetTree?.013f:.019f));
            mesh.limb(fork,xyz(p,h*.78f),h*(streetTree?.014f:.024f),.06f);
            if (close) {
                for (int j=0;j<7;++j) {
                    vec2 u=direction(rotation+j*2.4f);
                    mesh.branch(xyz(p+u*(.8f+.37f*(j%3)),.02f),side(u),1.65f,
                                .52f+.17f*(j%4),tint*.75f,.42f);
                }
            }
            // Stagger branches on the trunk and attach sprays to their closest fork.
            std::array<vec3,6> joints{};
            if(close && radial>19.7f) {
                for(int j=0;j<6;++j) {
                    float angle=rotation+j*(2*pi/6)+.23f*cosf(j*1.83f+rotation);
                    float level=.24f+.2f*sinf(rotation+j*2.4f);
                    vec3 root=glm::mix(fork,xyz(p,h*.78f),level);
                    joints[j]=root+xyz(direction(angle)*h*(.138f+.048f*cosf(j+rotation)),h*(.115f+.061f*level));
                    mesh.limb(root,joints[j],h*.01f,h*.0067f,6);
                }
            }
            // Sample the simplified crown for the orientation of the outer sprays.
            for (size_t i=0;i<crown.faces.size();i+=close?3:2) {
                auto f=crown.faces[i];
                vec3 anchor=(crown.points[f[0]]+crown.points[f[1]]+crown.points[f[2]])/3.f;
                vec2 dir=direction(atan2f(anchor.z,anchor.x)+rotation);
                float phase=rotation+float(i)*2.641f;
                float reach=.31f+.089f*sinf(phase)+.041f*sinf(phase*1.72f);
                vec2 offset=dir*(reach*h*glm::length(xz(anchor)));
                vec3 base=xyz(p+offset,h*(.57f+.186f*anchor.y+.053f*cosf(phase)));
                if(close && radial<19.7f && i%6==0) {
                    vec3 joint=glm::mix(fork,base,.5f)+vec3(0,-h*.048f,0);
                    mesh.limb(fork,joint,h*.015f,h*.011f,7);
                    mesh.limb(joint,base+vec3(0,h*.095f,0),h*.011f,.033f,6);
                    for(float sign:{-1.f,1.f}) {
                        vec3 tip=base+xyz(side(dir)*(sign*h*.146f),h*.14f);
                        mesh.limb(joint,tip,h*.006f,.022f,5);
                        mesh.branch(tip,dir,h*.25f,h*.21f,tint*.89f,h*.081f);
                    }
                }
                if(close && radial>19.7f) {
                    vec3 joint=joints.front();
                    for(auto candidate:joints)
                        if(glm::length(candidate-base)<glm::length(joint-base)) joint=candidate;
                    vec3 branchTip=base+vec3(0,h*.068f,0);
                    mesh.limb(joint,branchTip,h*.0055f,.021f,4);
                    if(i%12==0)
                        mesh.branch(branchTip,side(dir),h*.33f,h*.21f,tint*.86f,-h*.12f);
                }
                float variation=sinf(rotation*3.f+float(i)*5.7f);
                float span=close?.335f+.059f*variation:.69f;
                vec2 sweep=direction(atan2f(dir.y,dir.x)+1.57f+.93f*sinf(phase));
                mesh.branch(base,sweep,h*span,h*span*(.62f+.14f*variation),
                            tint*(.83f+.10f*anchor.y+.093f*variation),-h*(.138f+.073f*variation));
                if(close) {
                    vec3 elbow=base+xyz(dir*(.09f*h),.112f*h);
                    vec2 tipDir=direction(atan2f(dir.y,dir.x)+.71f*cosf(phase));
                    vec3 tip=elbow+xyz(tipDir*(.009f*h),-.047f*h);
                    mesh.branch(tip,side(tipDir),h*(.208f+.041f*variation),
                                h*(.055f+.073f*variation),tint*(.95f+.12f*variation),-h*.125f);
                    if(i%9==0) mesh.limb(base,tip,.034f,.012f,4);
                }
            }
            // Break up the crossed cards at the centre with smaller, offset leaf clusters.
            int clusters=close?8:3;
            for (int k=0;k<clusters;++k) {
                vec2 u=direction(rotation+k*2.4f);
                float phase=sinf(3.7f*k+rotation);
                float size=close?.404f:.74f;
                mesh.branch(xyz(p+u*(h*.105f),h*(.41f+.078f*phase)),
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
    for (auto p: {mapPoint(1327.29f,991.18f),mapPoint(1316.16f,977.64f),mapPoint(1383,972),
                  mapPoint(1416.73f,962.47f),mapPoint(1402,1074),mapPoint(1399,996),mapPoint(1376,1001)})
        plant(p,13.6f,true);

    // Taller shade trees beside the lanes seen at 01:50, 03:52 and 06:00.
    for(int i=0;i<13;++i) {
        vec2 p=mapPoint(1383.25f-i*1.08f,920-11.3f*i);
        for(float s:{-1.f,1.f}) {
            vec2 q=p+side(north)*s*4.74f+north*s*2.15f;
            if(clear(q,.75f)) plant(q,13.8f+1.7f*sinf(i*2.8f+s),true);
        }
    }
    for(auto p:{mapPoint(1358.4f,1110),mapPoint(1351.8f,1114),mapPoint(1355,1103),
                mapPoint(1363,1117),mapPoint(1360,1126),mapPoint(1345,1108),
                mapPoint(1430,1020),mapPoint(1437,1019.3f),mapPoint(1463,1017),mapPoint(1470,1016.4f),
                mapPoint(1483,1083),mapPoint(1492,1081),mapPoint(1501,1083)})
        if(clear(p,.8f)) plant(p,12.8f+1.3f*sinf(p.x),true);
    for(const auto& b:buildings) if(b.id=="S5") plant(b.point(39.f,-.34f),13.6f,true);
    for(const auto& b:buildings) if(b.id=="Z4")
        for(float x:{-10.76f,3.893f,12.41f})
            plant(b.point(-x,-b.depth*.5f-6.971f),12.34f+1.23f*sinf(x),true);
    for(int k=-3;k<=3;++k) {
        vec2 p=mapPoint(1552.32f+.46f*k,1084+5.f*k);
        if(inside(p,boundary)) plant(p,14.3f+1.36f*cosf(k*2.7f),true);
    }
    for(auto p:{mapPoint(1361.4f,1014),mapPoint(1358.3f,1011)})
        plant(p,6.42f+.43f*cosf(p.x),true);
    plant(clinic.point(-26,-12.7f),11.5f,true);
    plant(clinic.point(22.8f,10.9f),10,true);
    plant(clinic.point(23,-11),10.5f,true);
    for(auto p:{garden(-14.36f,11.59f),garden(13.f,26.5f),plaza(-17.16f,13.87f),
                west(13.1f,21.72f),west(-11.23f,21.38f),eastHall(-29.18f,15.48f),
                eastHall(1.17f,15.07f),mapPoint(1482.66f,981.09f)}) {
        bool safe=true;
        for(size_t j=0;j<roads.size();++j)
            if(distanceTo(p,roads[j])<roadWidths[j]*.5f+.61f) safe=false;
        for(auto tree:canopies) if(glm::distance(p,vec2(tree))<3.65f) safe=false;
        if(safe) plant(p,12.65f+1.13f*cosf(.51f*p.x+p.y),true);
    }
    outer.build();
    roads.push_back(underpass::exitPath);
    roadWidths.push_back(underpass::exitWidth);
}
} // namespace campus
