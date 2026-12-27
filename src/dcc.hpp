#pragma once
#include "campus.hpp"
#include <imgui.h>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <cstdint>
#include <stdexcept>

// Intermediate stream for tools/atelier/campus.py. Metres, Z up, +Y north.
// Each record is 3 XYZ + 2 UV floats, 3 sRGB bytes and one material ID.
namespace campus {
inline void exportDcc(const Scene& scene) {
    std::filesystem::create_directories("dcc");
    std::ofstream out("dcc/geometry.bin",std::ios::binary);
    std::ofstream info("dcc/parts.csv"),trees("dcc/grove.csv");
    if(!out || !info || !trees) throw std::runtime_error("Cannot open scene export");
    struct Sample {float x,y,z,u,v; std::uint8_t r,g,b,m;};
    static_assert(sizeof(Sample)==24 && MaterialCount<256);
    auto channel=[](float c){return std::uint8_t(std::round(glm::clamp(c,0.f,1.f)*255));};
    info<<"group,item,triangles,origin_x,origin_y,mesh\n"<<std::fixed<<std::setprecision(5);
    trees<<"east,north,height\n"<<std::fixed<<std::setprecision(4);
    // Keep the site file compact without losing tree roots and boughs at
    // the actual pedestrian viewpoints. All numbers below are plan pixels.
    const vec2 approaches[]={mapPoint(1394,980),mapPoint(1429,1046),mapPoint(1479,1089),
        mapPoint(1429,1094),mapPoint(1455,989),mapPoint(1429,1002),mapPoint(1371,969),
        mapPoint(1335,986),mapPoint(1414,1069),mapPoint(1247,883)};
    int canopyCount=0;
    // Rasterize only the faces used by signs, leaving the rest of the UI atlas blank.
    // stbi's vertical flip matches the unchanged letter UVs in Blender.
    unsigned char* tex; int w,h;
    ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&tex,&w,&h);
    std::vector<unsigned char> signs(size_t(w)*h,0);
    auto copyGlyph=[&](vec2 uv,vec2 end) {
        vec2 lo=glm::min(uv,end),hi=glm::max(uv,end);
        int x=std::clamp(int(lo.x*w+.5f),0,w),y=std::clamp(int(lo.y*h+.5f),0,h);
        int stop=std::clamp(int(hi.x*w+.5f),0,w);
        for(int j=y;j<std::min(h,int(hi.y*h+.5f));++j)
            std::copy(tex+j*w+x,tex+j*w+stop,signs.data()+j*w+x);
    };
    std::vector<Sample> chunk;
    chunk.reserve(3*8192);
    auto flush=[&]{
        if(!chunk.empty()) out.write(reinterpret_cast<char*>(chunk.data()),chunk.size()*sizeof(Sample));
        chunk.clear();
    };
    for(size_t i=0;i<scene.objects.size();++i) {
        const auto& o=scene.objects[i];
        if(o.outside) continue;  // the study ends at the residential boundary
        auto name=o.id?scene.buildings.at(o.id-1).id:std::to_string(i);
        auto group=o.id?"building":i==0?"ground":o.grove?"trees":"public";
        bool high=true;
        if(o.grove) {
            // scene.canopies also contains distant shadow proxies. Export one
            // workbench crown per exported tree, never detached background ones.
            trees<<o.center.x<<','<<-o.center.z<<','<<o.radius<<'\n';
            ++canopyCount;
            high=false;
            for(vec2 p:approaches) if(glm::distance(p,xz(o.center))<36.f) {high=true;break;}
        }
        Range r=high?o.high:o.low;
        int count=0;
        for(int j=r.start;j<r.start+r.count;j+=3) {
            auto& v=scene.vertices[j];
            if(v.pos.y<-10.1f) continue; // infinite background under the site
            if(v.material==Letter) copyGlyph(v.uv,scene.vertices[j+2].uv);
            for(int t=j;t<j+3;++t) {
                auto& a=scene.vertices[t];
                vec3 p=a.pos;
                chunk.push_back({p.x,-p.z,p.y,a.uv.x,a.uv.y,channel(a.color.r),channel(a.color.g),
                                 channel(a.color.b),std::uint8_t(a.material)});
            }
            if(chunk.size()>=8192*3) flush();
            ++count;
        }
        if(count>0) info<<group<<','<<name<<','<<count<<','<<o.center.x<<','<<-o.center.z
                        <<','<<(high?"near":"far")<<'\n';
    }
    // The seven avenue palms have their own trunk and fronds in the site layer.
    if(canopyCount+7!=scene.trees) throw std::runtime_error("Inconsistent exported tree count");
    flush();
    if(!out.flush() || !info.flush() || !trees.flush() ||
       !stbi_write_png("dcc/signs.png",w,h,1,signs.data(),w))
        throw std::runtime_error("Failed to export campus data");
}
}
