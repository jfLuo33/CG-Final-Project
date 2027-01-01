#pragma once
#include "campus.hpp"
namespace campus {
// Rebuilt East Gate district (2027-01-01 survey).
// Local frame on the north-east boundary corner (map pixel 1436,956):
//   +x = outward (north, across Guangwai Rd. W.)
//   +z = into the campus plaza (east, in front of Zhishan 1)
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
constexpr float rise=.80f, plateauZ=6.f, northToe=18.f, southCrest=-12.f, southToe=-34.f;
constexpr float westFade=-12.f, eastFade=163.5f, eastFadeLen=12.f;
inline float heightL(float x,float z){
    float gN=glm::clamp((northToe-x)/(northToe-plateauZ),0.f,1.f);
    float gS=glm::clamp((x-southToe)/(southCrest-southToe),0.f,1.f);
    float fz=z>=0.f?1.f:glm::clamp((z-westFade)/(0.f-westFade),0.f,1.f);
    float fe=glm::clamp((eastFade-z)/eastFadeLen,0.f,1.f);
    return rise*gN*gS*fz*fe;
}
inline float height(vec2 p){
    auto q=local(p);
    if(q.x<=southToe||q.x>=northToe||q.y<=westFade||q.y>=eastFade) return 0.f;
    return heightL(q.x,q.y);
}
// Boundary lines in local coordinates (from scene boundary polygon).
inline float topEdgeX(float z){return .0381f*z;}            // north edge of the east wing, z in [0,162.8]
inline float diagEdgeZ(float x){return -.1013f*x;}          // north-east edge above the corner, x in [0,352]
inline float eastEdgeZ(float x){return 162.8f-.0917f*(x-6.2f);} // east edge, x in [-331.7,6.2]
// Kept free of random trees and loose street furniture (rebuilt as hardscape).
inline bool inDistrict(vec2 p,float margin=0.f){
    auto q=local(p);
    return q.x>southToe-margin && q.x<=20.f+margin && q.y>=westFade-margin && q.y<=eastFade+margin;
}
// Wider rebuilt strip (plaza, outside roads, east road, grass bank, GOGO) kept clear
// of generic perimeter trees and blocks.
inline bool wide(vec2 p,float margin=0.f){
    auto q=local(p);
    return q.x>-344.f-margin && q.x<104.f+margin && q.y>-46.f-margin && q.y<268.f+margin;
}
inline float gradeX(float x){ // |dh/dx| along the gate axis, leaving z dependence aside
    float gN=glm::clamp((northToe-x)/(northToe-plateauZ),0.f,1.f);
    float gS=glm::clamp((x-southToe)/(southCrest-southToe),0.f,1.f);
    float dN=x>=plateauZ&&x<northToe?rise/(northToe-plateauZ):0.f;
    float dS=x>southToe&&x<southCrest?rise/(southCrest-southToe):0.f;
    return dN*gS+dS*gN;
}
}}
