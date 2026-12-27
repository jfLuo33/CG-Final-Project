#pragma once
#include "campus.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <map>
#include <stdexcept>

namespace campus {
// Blender exports Y-up OBJ. Assimp triangulates and joins the independent
// position/normal/UV indices offline. No import library or Python on demo PCs.
class Atelier {
    std::map<std::string, std::vector<Vertex>> parts;
    static void require(bool b) {
        if (!b) throw std::runtime_error("Invalid or incompatible assets/atelier.mesh");
    }
    template<class T> static T read(std::ifstream& in) {
        T value{};
        require(bool(in.read(reinterpret_cast<char*>(&value),sizeof(T))));
        return value;
    }
    template<size_t N> static std::string key(std::ifstream& in) {
        auto s=read<std::array<char,N>>(in);
        return {s.begin(),std::find(s.begin(),s.end(),char(0))};
    }
public:
    Atelier() {
        static const std::map<std::string,Material> types={
            {"Plain",Plain},{"Mosaic",Mosaic},{"Steel",Steel},{"Roof",Roof},
            {"StripTile",StripTile},{"Plaster",Plaster},{"Fixture",Fixture},
            {"Atrium",Atrium},{"Curtain",Curtain},{"Retail",Retail},{"Frost",Frost},
            {"Paint",BodyPaint},{"Bark",Bark},{"Paving",Paving}
        };
        std::ifstream in(assetRoot/"atelier.mesh",std::ios::binary);
        if (!in) throw std::runtime_error("Missing asset: atelier.mesh");
        using U=std::uint32_t;
        require(key<8>(in)=="SYSUOBJ1");
        U count=read<U>(in);
        require(count>0 && count<=16);
        size_t total=0;
        for (U part=0;part<count;++part) {
            auto name=key<16>(in);
            auto& out=parts[name];
            U batches=read<U>(in);
            require(!name.empty() && out.empty() && batches>0 && batches<4096);
            for (U batch=0;batch<batches;++batch) {
                auto kind=types.find(key<16>(in));
                U rgb=read<U>(in),n=read<U>(in),indices=read<U>(in);
                total+=indices;
                require(kind!=types.end() && rgb<=0xffffff && n>0 && n<=500000 &&
                        indices && indices%3==0 && total<=3600000);
                const vec3 color=vec3((rgb>>16)&255,(rgb>>8)&255,rgb&255)/255.f;
                std::vector<Vertex> vertices(n);
                for(auto& v:vertices) {
                    auto a=read<std::array<float,8>>(in);
                    v={{a[0],a[1],a[2]},{a[3],a[4],a[5]},color,{a[6],a[7]},float(kind->second)};
                    float l=glm::dot(v.normal,v.normal);
                    require(l>.97f && l<1.03f && std::abs(a[0])<120.f && std::abs(a[2])<120.f &&
                            a[1]>-.5f && a[1]<28.f && std::isfinite(a[6]+a[7]));
                }
                std::vector<U> ids(indices);
                require(bool(in.read(reinterpret_cast<char*>(ids.data()),indices*sizeof(U))));
                for(U i:ids) { require(i<n); out.push_back(vertices[i]); }
            }
        }
        require(in.peek()==std::ifstream::traits_type::eof());
    }
    void place(std::vector<Vertex>& target,const std::string& key,vec3 origin,
               vec2 u={1,0},vec3 paint={1,1,1}) const {
        const auto& src=parts.at(key);
        vec2 n=side(u);
        auto rotate=[&](vec3 v) { return xyz(u*v.x+n*v.z,v.y); };
        for(auto a:src) {
            a.pos=origin+rotate(a.pos);
            a.normal=rotate(a.normal);
            if(a.material==BodyPaint) a.color=paint;
            target.push_back(a);
        }
    }
};
inline const Atelier& atelier() {
    static const Atelier library;
    return library;
}
}
