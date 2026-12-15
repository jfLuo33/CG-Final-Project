#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <array>
#include <algorithm>
#include <limits>

namespace campus {
// Recompute quadrics per collapse. The input is one small, closed crown prototype.
struct Crown {
    using Face = std::array<int,3>;
    std::vector<glm::vec3> points;
    std::vector<Face> faces;
    Crown() {
        points = {{0,1,0},{0,-1,0}};
        constexpr int segments = 10;
        for (int ring=1; ring<=4; ++ring) {
            float a = ring * 3.14159265f / 5;
            for (int k=0; k<segments; ++k) {
                float b = (k + 0.5f*(ring%2)) * 6.2831853f / segments;
                points.push_back({sinf(a)*cosf(b),cosf(a),sinf(a)*sinf(b)});
            }
        }
        for (int i=0; i<segments; ++i) {
            int j = (i+1)%segments;
            faces.push_back({0,2+j,2+i});
            faces.push_back({1,32+i,32+j});
            for (int base : {2,12,22}) {
                int a=base+i, b=base+j, c=a+segments, d=b+segments;
                if (base==12) {
                    faces.push_back({a,b,c});
                    faces.push_back({b,d,c});
                } else {
                    faces.push_back({a,b,d});
                    faces.push_back({a,d,c});
                }
            }
        }
    }
    static bool degenerate(Face f) { return f[0]==f[1] || f[1]==f[2] || f[2]==f[0]; }
    void simplify(size_t goal) {
        using namespace glm;
        while (faces.size()>goal) {
            std::vector<mat4> q(points.size(),mat4(0));
            for (auto f:faces) {
                vec3 a=points[f[0]], b=points[f[1]], c=points[f[2]];
                vec3 n=normalize(cross(b-a,c-a));
                vec4 p(n,-dot(n,a));
                for (int v:f) q[v]+=outerProduct(p,p);
            }
            float best=std::numeric_limits<float>::max();
            int keep=-1, remove=-1;
            vec3 replacement{};
            for (auto face:faces) for (int k=0; k<3; ++k) {
                int i=face[k], j=face[(k+1)%3];
                if (i>j) continue;
                vec4 v((points[i]+points[j])*0.5f,1);
                float cost=dot(v,(q[i]+q[j])*v);
                if (cost>=best) continue;
                // Keep every surviving triangle oriented away from the crown centre.
                bool valid=true;
                for (auto f:faces) {
                    for (auto& a:f) if (a==j) a=i;
                    if (degenerate(f)) continue;
                    auto point=[&](int a) { return a==i?vec3(v):points[a]; };
                    vec3 a=point(f[0]), b=point(f[1]), c=point(f[2]);
                    if (dot(cross(b-a,c-a),a)<1e-5f) { valid=false; break; }
                }
                if (valid) { best=cost; keep=i; remove=j; replacement=vec3(v); }
            }
            if (keep<0) break;
            points[keep]=replacement;
            for (auto& f:faces) for (int& a:f) if (a==remove) a=keep;
            faces.erase(std::remove_if(faces.begin(),faces.end(),degenerate),faces.end());
        }
    }
};
}
