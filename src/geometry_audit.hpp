#pragma once
#include "campus.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace campus::audit {
// Write the same plan coordinates and mesh measurements used by the application.
// The drawing and the building register are both generated from these files.
inline void writePlan(const Scene& scene) {
    std::ofstream buildings("asset-metrics.csv"),roads("roads.csv"),outline("boundary.csv");
    buildings<<"id,map_x,map_y,axis_deg,width_m,depth_m,levels,max_y_m,near_triangles,far_triangles\n"
             <<std::fixed<<std::setprecision(3);
    auto toMap=[](vec2 pt){return pt/scale+vec2(1360,979);};
    for(size_t i=0;i<scene.buildings.size();++i) {
        const auto& b=scene.buildings[i];
        const auto& o=scene.objects.at(i+1);
        if(int(i+1)!=o.id || o.high.count<3 || o.low.count<3)
            throw std::runtime_error("Missing building mesh for "+b.id);
        float top=0;
        for(int j=o.high.start;j<o.high.start+o.high.count;++j)
            top=std::max(top,scene.vertices.at(j).pos.y);
        auto p=toMap(b.center);
        buildings<<b.id<<','<<p.x<<','<<p.y<<','<<glm::degrees(std::atan2(b.axis.y,b.axis.x))
                 <<','<<b.width<<','<<b.depth<<','<<b.floors<<','<<top
                 <<','<<o.high.count/3<<','<<o.low.count/3<<'\n';
    }
    outline<<"point,map_x,map_y\n"<<std::fixed<<std::setprecision(4);
    for(size_t i=0;i<scene.boundary.size();++i) {
        auto p=toMap(scene.boundary[i]);
        outline<<i+1<<','<<p.x<<','<<p.y<<'\n';
    }
    roads<<"road,point,map_x,map_y,width_m\n"<<std::fixed<<std::setprecision(4);
    for(size_t i=0;i<scene.roads.size();++i)
        for(size_t j=0;j<scene.roads[i].size();++j) {
            auto p=toMap(scene.roads[i][j]);
            roads<<i+1<<','<<j+1<<','<<p.x<<','<<p.y<<','<<scene.roadWidths.at(i)<<'\n';
        }
    if(!buildings.flush() || !roads.flush() || !outline.flush())
        throw std::runtime_error("Cannot write plan data");
}
// Test the actual imported meshes, including landings, ramps and protruding
// handrails. The input centreline plus its radius is a union of capsules.
inline float turn(vec2 a,vec2 b,vec2 p) {return glm::dot(side(b-a),p-a);}
inline bool insideFace(vec2 p,vec2 a,vec2 b,vec2 c) {
    float x=turn(a,b,p),y=turn(b,c,p),z=turn(c,a,p);
    return (x>0 && y>0 && z>0) || (x<0 && y<0 && z<0);
}
inline float pointLine(vec2 p,vec2 a,vec2 b) {
    vec2 d=b-a;
    float len=glm::dot(d,d);
    float t=len<1.e-11f?0.f:glm::clamp(glm::dot(d,p-a)/len,0.f,1.f);
    return glm::distance(p,a+t*d);
}
inline float edgeDistance(vec2 a,vec2 b,vec2 c,vec2 d) {
    if(turn(a,b,c)*turn(a,b,d)<0 && turn(c,d,a)*turn(c,d,b)<0) return 0;
    return std::min({pointLine(a,c,d),pointLine(b,c,d),pointLine(c,a,b),pointLine(d,a,b)});
}
inline int footprintGaps(const Scene& scene) {
    std::vector<Path> shapes;
    for(const auto& b:scene.buildings) shapes.push_back(scene.footprint(b));
    auto inPolygon=[](vec2 p,const Path& path) {
        bool inside=false;
        vec2 a=path.back();
        for(auto b:path) {
            if((a.y>p.y)!=(b.y>p.y) && p.x<a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y))
                inside=!inside;
            a=b;
        }
        return inside;
    };
    std::ofstream csv("footprint-gaps.csv");
    csv<<"a,b,gap_m\n"<<std::fixed<<std::setprecision(4);
    int pairs=0;
    for(size_t i=0;i<shapes.size();++i) for(size_t j=0;j<i;++j) {
        const auto& a=shapes[i];
        const auto& b=shapes[j];
        float gap=1e6f;
        for(size_t s=0;s<a.size();++s) for(size_t t=0;t<b.size();++t)
            gap=std::min(gap,edgeDistance(a[s],a[(s+1)%a.size()],b[t],b[(t+1)%b.size()]));
        const auto& id1=scene.buildings[i].id;
        const auto& id2=scene.buildings[j].id;
        csv<<id1<<','<<id2<<','<<gap<<'\n';
        if(gap<.01f || inPolygon(a.front(),b) || inPolygon(b.front(),a))
            throw std::runtime_error("Overlapping footprints: "+id1+" and "+id2);
        ++pairs;
    }
    if(!csv.flush()) throw std::runtime_error("Unable to export footprint gaps");
    return pairs;
}
inline void hallMesh(const Scene& scene) {
    std::ofstream csv("hall-geometry.csv");
    if(!csv) throw std::runtime_error("Cannot write hall-geometry.csv");
    csv<<"building,level,triangles,low_faces,road_clearance_m,mesh_radius_m,bound_radius_m\n";
    int halls=0;
    for(size_t i=0;i<scene.buildings.size();++i) {
        auto& item=scene.buildings.at(i);
        if(item.kind!="hall") continue;
        auto& object=scene.objects.at(i+1);
        if(object.id!=int(i+1) || object.low.count<=0 || object.low.count*2>=object.high.count)
            throw std::runtime_error("Missing architectural LOD for "+item.id);
        ++halls;
        for(auto r:{object.high,object.low}) {
            float clearance=1.e6f,reach=0;
            int faces=0;
            for(int k=r.start;k<r.start+r.count;k+=3) {
                vec3 p=scene.vertices.at(k).pos,q=scene.vertices.at(k+1).pos,t=scene.vertices.at(k+2).pos;
                for(auto pt:{p,q,t}) reach=std::max(reach,glm::distance(pt,object.center));
                if(std::min({p.y,q.y,t.y})>3.75f) continue;
                ++faces;
                vec2 a=xz(p),b=xz(q),c=xz(t);
                vec2 lo=glm::min(a,glm::min(b,c)),hi=glm::max(a,glm::max(b,c));
                for(size_t road=0;road<scene.roads.size();++road) {
                    float radius=scene.roadWidths.at(road)*.5f;
                    auto& path=scene.roads[road];
                    for(size_t j=1;j<path.size();++j){
                        vec2 u=path[j-1],v=path[j];
                        float limit=radius+clearance;
                        if(glm::any(glm::lessThan(hi+limit,glm::min(u,v))) ||
                           glm::any(glm::greaterThan(lo-limit,glm::max(u,v)))) continue;
                        float d=insideFace(u,a,b,c)||insideFace(v,a,b,c)?0.f:
                            std::min({edgeDistance(u,v,a,b),edgeDistance(u,v,b,c),edgeDistance(u,v,c,a)});
                        clearance=std::min(clearance,d-radius);
                    }
                }
            }
            csv<<item.id<<','<<(r.start==object.high.start?"near":"far")<<','<<r.count/3<<','
               <<faces<<','<<clearance<<','<<reach<<','<<object.radius<<std::endl;
            if(faces==0 || clearance<.15f || reach>object.radius+.001f)
                throw std::runtime_error("Check road clearance and culling bounds for "+item.id);
        }
    }
    if(halls!=2) throw std::runtime_error("Missing hall geometry");
}
}
