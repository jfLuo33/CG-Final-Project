#pragma once
#include "campus.hpp"

namespace campus {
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
    {{1508,1086},{1429,1094},true, "至善园 5、7 号楼之间", "朝西拍环岛，转身朝东拍树荫和路面"},
    {{1467,1094},{1467,1069},false,"至善园 6 号楼对面", "朝北拍整栋，带上入口、阳台和楼顶"},
    {{1428,1051},{1401,1040},false,"至善园食堂东侧", "朝西偏北拍食堂外墙、入口和雨棚"},
    {{1334,1102},{1335,1131},true, "慎思园 6 号楼北侧", "朝南拍 6 号楼，转身向北记录地块现状"},
    {{1280,969},{1248,977},false, "格致园 3 号楼东侧", "朝西偏南拍楼体转角、底层和停车区"},
    {{1224,923},{1202,900},true, "格致园 1、3 号楼之间", "朝西北拍 1 号楼，转身朝东南拍 3 号楼"},
    {{1360,996},{1380,960},false, "明德园食堂南侧", "朝东北拍食堂入口，保留招牌和台阶"},
    {{1378,895},{1370,804},true, "明德园 10、12 号楼之间路口", "沿路朝北、朝南各拍一张，保留两侧楼面"}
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
