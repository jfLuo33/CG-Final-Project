#pragma once
#include "campus.hpp"

namespace campus {
// Reference times in local IMG_8637.MOV. These are approximate camera matches,
// not a GPS trace. Keep the review cursor separate from free-flight motion.
struct SurveyView {
    int second;
    const char* title;
    vec2 eye,aim;
    float targetHeight,fov;
};
inline const std::array<SurveyView,7> surveyViews{{
    {54, "三饭 · 西北转角", {1349.8f,1014.4f},{1371,1024.4f},10.3f,60.f},
    {110,"慎思园 · 楼间路", {1364.4f,1127},{1351,1111},4.4f,61.f},
    {190,"至善园 · 棕榈道", {1453,1092},{1470,1087},7.7f,62.f},
    {232,"至善园 · 底商街", {1463,1014.5f},{1448,1019.2f},4.f,56.f},
    {335,"明德园 · 店铺", {1409,929},{1404,918},3.2f,55.f},
    {360,"明德园 · 宿舍路", {1383,918},{1379,892},7.4f,59.f},
    {410,"生活服务街 · 骑楼", {1278,827.2f},{1268,843.5f},4.4f,57.f}
}};
inline constexpr int surveyStart=22;
inline bool isSurvey(int i) { return i>=surveyStart && i<surveyStart+int(surveyViews.size()); }
inline int nextSurvey(int current) {return surveyStart+(current+1)%int(surveyViews.size());}

// Shared by the printed field guide, clickable markers and perspective previews.
// Positions use the same campus plan pixels as data/buildings.csv.
struct Viewpoint {
    vec2 station, aim;
    bool reverse;
    const char* location;
    const char* task;
    vec2 position() const { return mapPoint(station.x,station.y); }
    vec2 heading() const { return glm::normalize(aim-station); }
};
inline const std::array<Viewpoint,8> viewpoints{{
    {{1454,1092},{1497,1088},true, "棕榈道  ·  原片 03:10", "沿树列拍到楼牌，转身拍通往环岛的路"},
    {{1405,928},{1404,918},true, "明德 9 号  ·  幸运咖与天福", "核对楼牌与三家店铺，转身看广场"},
    {{1270,835},{1283,849},false,"明德 6 号  ·  商铺街", "从围栏侧拍两端转角和上层全貌"},
    {{1357,1114},{1378,1097},true,"粉砖宿舍  ·  01:50", "拍一侧楼牌与外廊，转身拍对侧楼牌"},
    {{1280,969},{1248,977},false,"格致园公寓东侧", "横拍整栋，保留屋顶、转角和底层"},
    {{1326,1080},{1309,1058},false,"慎思园北侧路口", "在公共道路旁拍围挡边界和转弯处"},
    {{1332,988},{1312,968},true, "下穿道出口  ·  位置待核", "从出口旁拍坡道，转身拍路口地标"},
    {{1451,1014},{1450,1032},false,"至善园底商街  ·  03:52", "拍店铺两端和最近的门牌，留出路缘"}
}};
inline void enterViewpoint(App& app,int index,bool reverse=false) {
    const auto& v=viewpoints.at(index);
    app.jump(4);
    app.preset=-1;
    app.station=index;
    app.reverse=reverse && v.reverse;
    app.camera.eye=xyz(v.position(),1.7f);
    app.camera.verticalFov=index==1?75.f:62.f;
    app.camera.target=app.camera.eye+xyz(v.heading()*(app.reverse?-30.f:30.f),index==1?7.f:3.4f);
}
}
