#pragma once
#include "campus.hpp"
namespace campus {
// Rebuilt East Gate district (2027-01-01 survey, round 3).
// Local frame on the north-east boundary corner (map pixel 1436,956):
//   +x = outward (north, across Guangwai Rd. W.)
//   +z = east, toward Zhishan garden 1/2
// Round 3: the gate sits in the Zhishan north fence right at the fence elbow C
// (the Mingde fence ends at C) and faces +x (north), straight onto the compact
// outer pavement, the north carriageway and the GOGO frontage opposite.
// Runtime height field shared by the rendered ground patches, the walking surface,
// the ground-level camera rigs and the --check slope assertions.
namespace eastgate {
inline const vec2 origin=mapPoint(1436,956);
inline const vec2 u{0.f,-1.f};
inline const vec2 n{1.f,0.f};
inline vec2 local(vec2 p){vec2 d=p-origin;return {glm::dot(d,u),glm::dot(d,n)};}
inline vec2 world(float x,float z){return origin+u*x+n*z;}
inline vec2 world(vec2 q){return origin+u*q.x+n*q.y;}
inline vec2 mapXY(float x,float z){vec2 w=world(x,z);return {(w.x/scale)+1360.f,(w.y/scale)+979.f};}

// --- fence / boundary lines in local coordinates -------------------------------
inline float mingdeFenceZ(float x){return -.1015f*x-21.48f;} // Mingde east fence: M1..M9 wall + 1 m, ends at the elbow C
inline float northRefX(float z){return -49.27f+.14055f*(z+16.48f);} // straight frontage reference for the north strip and GOGO
inline float eastFenceZ(float x){return 144.24f-.0898f*x;}   // Zhishan east fence: Z1/Z3/Z5/Z7/Z9 wall + 1 m
// North fence polyline C(-49.27,-16.48)->D(-38.24,62)->E(-35.55,74.08)->F(-29.18,146.85)
inline float northFenceX(float z){
    if(z<=62.f) return northRefX(z);
    if(z<=74.08f) return glm::mix(-38.24f,-35.55f,(z-62.f)/12.08f);
    return glm::mix(-35.55f,-29.18f,(z-74.08f)/72.77f);
}
// East fence is defined for x in [-331.5,-29.18]; Mingde fence for x in [-49.27,351.85].

// Gate bay on the Zhishan north fence, starting at the elbow C.
// W pillar = C (-49.27,-16.48), the end of the Mingde fence.
// E pillar on the north fence at z = -10.40, just west of Zhishan 2's north-west corner.
// Gate axis is +x (north): leaves swing inward (-x), the outer apron drops 0.8 m over 3.2 m.
constexpr float gateWX=-49.27f, gateWZ=-16.48f;
constexpr float gateEX=-48.415f, gateEZ=-10.40f;
constexpr float gateX=-48.8425f, gateZ=-13.44f;
constexpr float rise=.80f;
constexpr float longToe=-44.f;        // 22 m inner ramp down to the campus courtyard
constexpr float platIn=-22.f;         // top of the inner ramp
constexpr float platOut=-10.40f;      // terrace ends at the east gate pillar E
constexpr float platFadeEnd=-9.90f;   // short bevel down to the outer pavement
constexpr float rampOut=3.2f;         // outer apron (1:4) down to the pavement
constexpr float sideL=-57.6f, sideR=-45.4f, sideFade=1.4f;
inline float sideF(float x){
    return glm::clamp((x-(sideL-sideFade))/sideFade,0.f,1.f)*
           glm::clamp(((sideR+sideFade)-x)/sideFade,0.f,1.f);
}
inline float profZ(float z){
    if(z<=longToe) return 0.f;
    if(z<platIn) return (z-longToe)/(platIn-longToe);
    if(z<=platOut) return 1.f;
    if(z<platFadeEnd) return (platFadeEnd-z)/(platFadeEnd-platOut);
    return 0.f;
}
// 1 on the campus side of the L-shaped corner, then a 1:4 apron that wraps
// continuously around the corner (distance to the nearest fence line).
inline float outerF(float x,float z){
    float dM=(x>=-49.27f)?(z-mingdeFenceZ(x))*.995f:1e3f; // east of the Mingde fence
    float dN=(z>=-16.48f)?(x-northRefX(z)):1e3f;         // north of the Zhishan fence
    float d=std::min(dM,dN);
    if(d<=0.f) return 1.f;
    return glm::clamp(1.f-d/rampOut,0.f,1.f);
}
inline float heightL(float x,float z){return rise*sideF(x)*profZ(z)*outerF(x,z);}
inline float height(vec2 p){
    auto q=local(p);
    if(q.x<=sideL-sideFade||q.x>=sideR+sideFade||q.y<=longToe||q.y>=platFadeEnd) return 0.f;
    return heightL(q.x,q.y);
}
inline float gradeX(float x,float z){ // |dh/dx| across the outer ramp
    if(z>=gateWZ&&z<=platOut&&x>northRefX(z)&&x<northRefX(z)+rampOut) return rise/rampOut;
    return 0.f;
}
inline float gradeZ(float z){ // |dh/dz| along the inner ramp axis
    if(z>longToe&&z<platIn) return rise/(platIn-longToe);
    return 0.f;
}
// Kept free of random trees and loose street furniture (rebuilt as hardscape/roads).
inline bool inDistrict(vec2 p,float margin=0.f){
    auto q=local(p); float x=q.x,z=q.y;
    // gate plaza, ramps and the inner connector to r6 / r1
    if(x>-62.f-margin&&x<-16.f+margin&&z>-46.f-margin&&z<-8.f+margin) return true;
    // Mingde fence outside strip (pavement, carriageway, far pavement and grass verge)
    if(x>-66.f-margin&&x<356.f+margin&&z>mingdeFenceZ(x)-1.5f-margin&&z<mingdeFenceZ(x)+21.6f+margin) return true;
    // Zhishan north strip: fence, pavement, carriageway, far pavement, the GOGO
    // surface car park and the stepped-back GOGO block (round 4).
    if(z>-24.f-margin&&z<172.f+margin&&x>northFenceX(z)-1.5f-margin&&x<northRefX(z)+74.f+margin) return true;
    // Zhishan east band (fence, road, grass bank and woodland)
    if(x>-338.f-margin&&x<6.f+margin&&z>eastFenceZ(x)-1.5f-margin&&z<eastFenceZ(x)+58.f+margin) return true;
    return false;
}
inline bool wide(vec2 p,float margin=0.f){return inDistrict(p,margin+6.f);}
}}
