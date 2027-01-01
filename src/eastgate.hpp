#pragma once
#include "campus.hpp"
namespace campus {
// Rebuilt East Gate district (2027-01-01 survey, round 2).
// Local frame on the north-east boundary corner (map pixel 1436,956):
//   +x = outward (north, across Guangwai Rd. W.)
//   +z = east, toward Zhishan garden 1/2
// Round 2: the fence hugs the dorm walls, the gate sits on the Mingde fence
// line between M11 (fifth hall) and Z11 (third hall), facing +z.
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
inline float mingdeFenceZ(float x){return -.1015f*x-21.48f;} // Mingde east fence: M1..M9 wall + 1 m, gate on it
inline float oldBoundZ(float x){return -.1013f*x;}           // old diagonal boundary (outer pavement edge)
inline float eastFenceZ(float x){return 144.24f-.0898f*x;}   // Zhishan east fence: Z1/Z3/Z5/Z7/Z9 wall + 1 m
// North fence polyline C(-49.27,-16.48)->D(-38.24,62)->E(-35.55,74.08)->F(-29.18,146.85)
inline float northFenceX(float z){
    if(z<=62.f) return -49.27f+.14055f*(z+16.48f);
    if(z<=74.08f) return glm::mix(-38.24f,-35.55f,(z-62.f)/12.08f);
    return glm::mix(-35.55f,-29.18f,(z-74.08f)/72.77f);
}
// East fence is defined for x in [-331.5,-29.18]; west fence for x in [-58.5,351.85].

// --- gate bay on the Mingde fence ---------------------------------------------
// S = south pillar (-58.50,-15.54), C = north pillar (-49.27,-16.48), 9.25 m wide.
// Gate leaves face +z (outward, toward the forecourt in front of Zhishan 2).
constexpr float gateSX=-58.50f, gateSZ=-15.54f, gateCX=-49.27f, gateCZ=-16.48f;
constexpr float gateX=-53.885f, gateZ=-16.01f;
constexpr float rise=.80f;
constexpr float platIn=-22.f, platOut=-15.2f;   // platform (holds the inclined fence line)
constexpr float shortToe=-12.f;                 // 3.2 m outer pavement ramp (about 1:4) down to the road
constexpr float longToe=-44.f;                  // 22 m inner ramp down to the campus ground
constexpr float sideL=-60.3f, sideR=-47.5f, sideFade=1.0f;
inline float sideF(float x){
    return glm::clamp((x-(sideL-sideFade))/sideFade,0.f,1.f)*
           glm::clamp(((sideR+sideFade)-x)/sideFade,0.f,1.f);
}
inline float heightL(float x,float z){
    float fz=0.f;
    if(z>=platIn&&z<=platOut) fz=1.f;
    else if(z>platOut&&z<shortToe) fz=(shortToe-z)/(shortToe-platOut);
    else if(z>longToe&&z<platIn) fz=(z-longToe)/(platIn-longToe);
    return rise*sideF(x)*fz;
}
inline float height(vec2 p){
    auto q=local(p);
    if(q.x<=sideL-sideFade||q.x>=sideR+sideFade||q.y<=longToe||q.y>=shortToe) return 0.f;
    return heightL(q.x,q.y);
}
inline float gradeZ(float z){ // |dh/dz| along the gate axis
    if(z>platOut&&z<shortToe) return rise/(shortToe-platOut);
    if(z>longToe&&z<platIn) return rise/(platIn-longToe);
    return 0.f;
}
// Kept free of random trees and loose street furniture (rebuilt as hardscape/roads).
inline bool inDistrict(vec2 p,float margin=0.f){
    auto q=local(p); float x=q.x,z=q.y;
    // gate ramps, platform, forecourt and the inner connector to r6 / r1
    if(x>-62.f-margin&&x<-16.f+margin&&z>-46.f-margin&&z<-10.5f+margin) return true;
    // Mingde fence outside strip (pavement, road, far pavement up to the old boundary)
    if(x>-66.f-margin&&x<356.f+margin&&z>mingdeFenceZ(x)-1.5f-margin&&z<oldBoundZ(x)+3.f+margin) return true;
    // Zhishan north band (Z2/Z1 fence forecourt, road, GOGO block)
    if(z>-25.f-margin&&z<172.f+margin&&x>northFenceX(z)-1.5f-margin&&x<34.f+margin) return true;
    // Zhishan east band (fence, road, grass bank and woodland)
    if(x>-338.f-margin&&x<6.f+margin&&z>eastFenceZ(x)-1.5f-margin&&z<eastFenceZ(x)+58.f+margin) return true;
    return false;
}
inline bool wide(vec2 p,float margin=0.f){return inDistrict(p,margin+6.f);}
}}
