// Export the study areas as separate metre-scale meshes. Runtime-only
// text atlas quads are omitted. OBJ + MTL keeps groups editable in DCC tools.
#pragma once
#include "campus.hpp"
#include <map>
#include <fstream>
#include <stdexcept>
#include <cmath>
#include <iomanip>

namespace campus {
inline void exportStudy(const Scene& scene) {
    std::filesystem::create_directories("study");
    std::filesystem::copy_file(assetRoot/"leaves.png","study/leaves.png",
                               std::filesystem::copy_options::overwrite_existing);
    auto write=[&](const std::string& name,vec3 pivot,const std::vector<Range>& pieces) {
        std::ofstream obj("study/"+name+".obj"),mat("study/"+name+".mtl");
        obj<<std::fixed<<std::setprecision(5)<<"mtllib "<<name<<".mtl\n";
        std::map<std::array<int,4>,int> swatches;
        int previous=-1,offset=0,part=0;
        for (auto r:pieces) {
            obj<<"o "<<name<<"_"<<++part<<"\n";
            std::map<std::array<float,5>,int> index;
            for(int i=r.start;i<r.start+r.count;i+=3) {
                const auto& a=scene.vertices.at(i);
                int kind=int(a.material);
                if(kind==Letter) continue;
                vec3 col=glm::clamp(a.color,vec3(0),vec3(1));
                std::array<int,4> key{kind,int(col.r*31),int(col.g*31),int(col.b*31)};
                auto [found,isNew]=swatches.emplace(key,int(swatches.size()));
                int swatch=found->second;
                if(isNew) {
                    col=glm::pow(col,vec3(2.2f));
                    mat<<"newmtl m"<<swatch<<"\nKd "<<col.x<<" "<<col.y<<" "<<col.z<<"\n";
                    if(kind==Steel) mat<<"Ks 0.7 0.7 0.7\nNs 250\n";
                    if(kind==GreenPane) mat<<"Ks 0.38 0.42 0.46\nNs 180\n";
                    if(kind==Foliage) mat<<"map_Kd leaves.png\nmap_d -imfchan m leaves.png\n";
                }
                if(swatch!=previous) {obj<<"usemtl m"<<swatch<<"\n"; previous=swatch;}
                int ids[3];
                for(int k=0;k<3;++k) {
                    const auto& v=scene.vertices.at(i+k);
                    vec3 p=v.pos-pivot;
                    vec2 uv=kind==Foliage?v.uv:vec2(0);
                    std::array<float,5> tuple{p.x,p.y,p.z,uv.x,uv.y};
                    auto [it,added]=index.emplace(tuple,offset+1);
                    ids[k]=it->second;
                    if(added) {
                        ++offset;
                        obj<<"v "<<p.x<<" "<<p.y<<" "<<p.z<<"\nvt "<<uv.x<<" "<<uv.y<<"\n";
                    }
                }
                obj<<"f";
                for(int id:ids) obj<<" "<<id<<"/"<<id;
                obj<<"\n";
            }
        }
        if(!obj.flush() || !mat.flush()) throw std::runtime_error("Study export failed");
    };
    std::vector<Range> park{scene.islandBase};
    vec2 center=mapPoint(1429,1094);
    for (auto& o:scene.objects) {
        if(o.id) {
            auto& b=scene.buildings.at(o.id-1);
            if(b.id=="M11" || b.id=="Z11" || b.id=="Z1" || b.id=="M4" || b.id=="M6" ||
               b.id=="M2" || b.id=="M9" || b.id=="M12" || b.id=="S5" || b.id=="G1") write(b.id,xyz(b.center,0),{o.high});
        } else if(o.radius && glm::distance(xz(o.center),center)<34.f) park.push_back(o.high);
    }
    write("Island",xyz(center,0),park);
}
}
