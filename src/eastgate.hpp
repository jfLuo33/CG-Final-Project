#pragma once
#include "campus.hpp"
namespace campus {
// Rebuilt East Gate district (2027-01-01 survey; round 5, 2027-01-02).
// Local frame on the north-east boundary corner (map pixel 1436,956):
//   +x = north (across Guangwai Rd. W.), +z = east (toward Zhishan garden 1/2).
// Round 5: the gate moves from the fence elbow C onto the Mingde east fence
// about 17 m north of C and faces +z (east), straight across Mingde Road to
// the west end of the GOGO block. The doorway runs north-south, the inner
// ramp climbs eastward from the campus plaza, and a 3.2 m apron drops onto
// the eastern pavement of Mingde Road. The height field is shared by the
// rendered ground patches, the walking surface, the ground-level camera rigs
// and the --check slope assertions.
namespace eastgate {
inline const vec2 origin=mapPoint(1436,956);
inline const vec2 u{0.f,-1.f};
inline const vec2 n{1.f,0.f};
inline vec2 local(vec2 p){vec2 d=p-origin;return {glm::dot(d,u),glm::dot(d,n)};}
inline vec2 world(float x,float z){return origin+u*x+n*z;}
inline vec2 world(vec2 q){return origin+u*q.x+n*q.y;}
inline vec2 mapXY(float x,float z){vec2 w=world(x,z);return {(w.x/scale)+1360.f,(w.y/scale)+979.f};}

// --- fence / boundary lines in local coordinates -------------------------------
inline float mingdeFenceZ(float x){return -.1015f*x-21.48f;} // Mingde east fence: M1..M9 wall + 1 m
inline float northRefX(float z){return -49.27f+.14055f*(z+16.48f);} // straight frontage reference for the north strip and GOGO
inline float eastFenceZ(float x){return 144.24f-.0898f*x;}   // Zhishan east fence: Z1/Z3/Z5/Z7/Z9 wall + 1 m
// North fence polyline C(-49.27,-16.48)->D(-38.24,62)->E(-35.55,74.08)->F(-29.18,146.85)
inline float northFenceX(float z){
    if(z<=62.f) return northRefX(z);
    if(z<=74.08f) return glm::mix(-38.24f,-35.55f,(z-62.f)/12.08f);
    return glm::mix(-35.55f,-29.18f,(z-74.08f)/72.77f);
}
// East fence is defined for x in [-331.5,-29.18]; Mingde fence for x in [-49.27,351.85].

// East gate bay on the Mingde east fence, 17.3 m north of the elbow C.
// The two pillars sit on the fence line at x = gateWX (south) and gateEX (north),
// so the doorway runs north-south and opens east (+z). Profile coordinate
// s = z - mingdeFenceZ(x): s < 0 is the campus side, s > 0 the road side.
constexpr float gateX=-32.f;
constexpr float gateWX=-35.04f, gateEX=-28.96f;   // south / north pillar centres
inline float gateZ(float x){return mingdeFenceZ(x);}
inline float gateMidZ(){return mingdeFenceZ(gateX);}
constexpr float rise=.80f;
constexpr float toeS=-32.f;          // inner ramp toe, 22 m deep into the campus
constexpr float platIn=-10.f;        // top of the inner ramp: 10 m terrace west of the fence
constexpr float rampOut=3.2f;        // outer apron (1:4) down to the road pavement
constexpr float sideL=-40.5f, sideR=-23.5f, sideFade=1.4f; // terrace edges along x, 17 m wide
inline float sideF(float x){
    return glm::clamp((x-(sideL-sideFade))/sideFade,0.f,1.f)*
           glm::clamp(((sideR+sideFade)-x)/sideFade,0.f,1.f);
}
inline float profS(float s){
    if(s<=toeS) return 0.f;
    if(s<platIn) return (s-toeS)/(platIn-toeS);
    if(s<=0.f) return 1.f;
    if(s<rampOut) return 1.f-s/rampOut;
    return 0.f;
}
inline float heightL(float x,float z){return rise*sideF(x)*profS(z-mingdeFenceZ(x));}
inline float height(vec2 p){
    auto q=local(p);
    if(q.x<=sideL-sideFade||q.x>=sideR+sideFade) return 0.f;
    float s=q.y-mingdeFenceZ(q.x);
    if(s<=toeS||s>=rampOut) return 0.f;
    return heightL(q.x,q.y);
}
inline float gradeZ(float x,float z){ // |dh/ds| along the inner ramp
    float s=z-mingdeFenceZ(x);
    if(s>toeS&&s<platIn) return rise/(platIn-toeS);
    return 0.f;
}
inline float gradeX(float x,float z){ // |dh/ds| across the outer apron
    float s=z-mingdeFenceZ(x);
    if(s>0.f&&s<rampOut) return rise/rampOut;
    return 0.f;
}
// Kept free of random trees and loose street furniture (rebuilt as hardscape/roads).
inline bool inDistrict(vec2 p,float margin=0.f){
    auto q=local(p); float x=q.x,z=q.y;
    // gate plaza, ramps and the inner connector to r6 / r1
    if(x>-62.f-margin&&x<-16.f+margin&&z>-56.f-margin&&z<-8.f+margin) return true;
    // Mingde fence outside strip (pavement, carriageway, far pavement and grass verge)
    if(x>-66.f-margin&&x<356.f+margin&&z>mingdeFenceZ(x)-1.5f-margin&&z<mingdeFenceZ(x)+21.6f+margin) return true;
    // Zhishan north strip: fence, pavement, carriageway, far pavement, the GOGO
    // surface car park and the full-depth GOGO block (round 5: 73 m deep phase 1,
    // 59 m deep phase 2, west street corridor in between).
    if(z>-24.f-margin&&z<172.f+margin&&x>northFenceX(z)-1.5f-margin&&x<northRefX(z)+108.f+margin) return true;
    // Zhishan east band (fence, road, grass bank and woodland)
    if(x>-338.f-margin&&x<6.f+margin&&z>eastFenceZ(x)-1.5f-margin&&z<eastFenceZ(x)+58.f+margin) return true;
    return false;
}
inline bool wide(vec2 p,float margin=0.f){return inDistrict(p,margin+6.f);}
}}
