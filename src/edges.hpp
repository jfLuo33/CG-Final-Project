#pragma once
#include "campus.hpp"
namespace campus {
// Dimensions in metres. The video gives two views of the same type of ramp,
// not georeferenced measurements. Keep both portals and the walking surface together.
namespace underpass {
inline const vec2 origin=mapPoint(1244,876);
inline const vec2 axis=glm::normalize(vec2(.638f,.77f)),across=side(axis);
constexpr float half=7.2f,depth=5.15f,north=-154.f,bridge=-95.f,south=128.f;
constexpr float lightSpacing=9.5f,firstLight=bridge+4.f;
inline vec2 point(float t,float v=0) {return origin+axis*t+across*v;}
inline const Path exitPath{point(south),point(south+8.f),mapPoint(1305,959),mapPoint(1312,968)};
constexpr float exitWidth=12.f;
inline vec2 local(vec2 p) {p-=origin;return {glm::dot(p,axis),glm::dot(p,across)};}
inline float height(float t) {
    if(t<bridge) return glm::mix(-.19f,-depth,glm::clamp((t-north)/(bridge-north),0.f,1.f));
    return glm::mix(-depth,.025f,glm::clamp(t/south,0.f,1.f));
}
inline bool exposed(vec2 p,float margin) {
    vec2 q=local(p);
    return std::abs(q.y)<half+margin && ((q.x>north-margin && q.x<bridge+margin) ||
                                         (q.x>-margin && q.x<south+margin));
}
inline float surface(vec2 p,float eye) {
    vec2 q=local(p);
    if (std::abs(q.y)>half || q.x<north || q.x>south) return 0;
    if (q.x>=bridge && q.x<=0 && eye>=0) return 0; // walk above or below the bridge
    return height(q.x);
}
}
namespace worksite {
inline const vec2 center=mapPoint(1189,1063);
inline const vec2 axis=glm::normalize(vec2(122,161));
inline vec2 point(float x,float d){return center+axis*x+side(axis)*d;}
inline bool driveway(vec2 p,float margin) {
    vec2 q=p-center;
    float d=glm::dot(q,side(axis));
    return std::abs(glm::dot(q,axis)-6.f)<7.f+margin && d>=-46.f-margin && d<=0.f;
}
}
struct EdgeView {const char* name; vec2 position,aim; float eye,focus,fov;};
inline const std::array<EdgeView,6> edgeViews{{
    {"下穿道 · 出口",underpass::point(6,2.6f),underpass::point(51,2.4f),underpass::height(6)+1.70f,-.36f,59},
    {"下穿道 · 桥面",underpass::point(-6.3f,1),underpass::point(56,1),1.74f,-3.4f,50},
    {"围墙外 · 林荫路",mapPoint(1280,826),mapPoint(1254,835),1.72f,6.2f,58},
    {"施工区 · 临时围挡",worksite::point(9,-41),worksite::point(2,1),1.79f,11.25f,57},
    {"运动场 · 林带",mapPoint(1320,784),mapPoint(1226,690),47,6,55},
    {"生活区 · 周边全景",mapPoint(1656,1287),mapPoint(1358,965),310,12,49}
}};
constexpr int edgeStart=32;
inline bool edgeView(int i){return i>=edgeStart && i<edgeStart+int(edgeViews.size());}
inline int nextEdge(int cursor){return edgeStart+(cursor+1)%int(edgeViews.size());}
} // namespace campus
