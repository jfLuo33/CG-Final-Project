#pragma once
#include "edges.hpp"

namespace campus {
// N follows the new material. Keep V's original movie timestamps independent.
// Local offsets in metres are measured from the same plan points as the CSV.
namespace field {
inline vec2 local(float x,float z,float angle,float u,float v) {
    auto axis=direction(glm::radians(angle));
    return mapPoint(x,z)+axis*u+side(axis)*v;
}
inline vec2 m6(float u,float v){return local(1274,851,137,u,16.275f+v);}
inline vec2 m4(float u,float v){return local(1323,825,-4,u,v);}
inline vec2 s5(float u,float v){return local(1378,1097,-34,u,v);}
inline vec2 grove(float u,float v){return mapPoint(1429,1094)+vec2(u,v);}
inline vec2 lane(float u,float v) {
    auto a=glm::normalize(vec2(72,-6));
    return grove(0,0)+a*(42.f+u)+side(a)*(v-8.77f);
}
inline const std::array<EdgeView,15> views{{
    {"明德 6 · 商铺街",m6(39.5f,7.3f),m6(29,-2.3f),1.69f,3.25f,53},
    {"明德 6 · 咖啡与便利店",m6(-7,8.5f),m6(-5.1f,-2.3f),1.68f,3,55},
    {"明德 6 · 药房与邮政",m6(-25.4f,12),m6(-24.3f,-2.4f),1.7f,2.77f,60},
    {"校医院 · 西门",m4(-39,-6),m4(-18,-.8f),1.75f,5.4f,54},
    {"校医院 · 东侧",m4(31,4),m4(14,0),1.7f,5,56},
    {"校医院 · 北侧",m4(-13,-30),m4(-7,-17),1.65f,4.f,53},
    {"明德 2 · 全家",local(1351,792,-5,-4,32),local(1351,792,-5,0,13.2f),1.66f,2.30f,46},
    {"明德 9 · 三家店铺",local(1402,910,-5,2.11f,28),local(1402,910,-5,2.11f,13.2f),1.66f,2.3f,47},
    {"明德 12 · 修车铺",local(1364,913,-5,3.8f,24.4f),local(1364,913,-5,3.7f,13.2f),1.66f,2.3f,46},
    {"慎思园 · 粉砖转角",s5(43,-8.6f),s5(32,-3.84f),1.61f,4.41f,60},
    {"中心花坛 · 林下步道",grove(10,32.3f),grove(1,6),1.74f,3.44f,48},
    {"中心花坛 · 针葵丛",grove(-15.1f,28.6f),grove(-9,11),1.68f,2.39f,57},
    {"棕榈道 · 停车区",lane(2,7.18f),lane(34,7.78f),1.64f,2.91f,57},
    {"下穿道 · 桥头护栏",underpass::point(-6.5f,1.1f),underpass::point(13,0),1.71f,-.5f,48},
    {"格致园 · 示意立面",local(1206,924,-43,59.97f,-24),local(1206,924,-43,28,0),1.7f,9.1f,52}
}};
constexpr int first=40;
inline bool active(int i){return i>=first && i<first+int(views.size());}
inline int cycle(int idx,int step=1){
    const int count=int(views.size());
    if(idx<0) return first+(step>0?0:count-1);
    return first+(idx+step+count)%count;
}
}
}
