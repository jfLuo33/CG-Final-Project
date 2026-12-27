#pragma once
#include "campus.hpp"
namespace campus::study {
// Curated stills use surveyed map pixels. Heights and dolly offsets are metres.
struct View {
    const char* file;
    const char* title;
    vec2 from, to;
    float height, aim, fov, minutes, cloud;
    float travel, lift;
    Camera camera(float phase=0) const {
        vec2 f=mapPoint(from.x,from.y),t=mapPoint(to.x,to.y);
        vec2 across=side(glm::normalize(t-f));
        vec3 shift=xyz(across*travel,lift)*phase;
        return {xyz(f,height)+shift,xyz(t,aim)+shift*.21f,false,fov};
    }
};
inline const std::array<View,20> views{{
    {"terrace","五饭 · 南露台",{1394.34f,980.35f},{1403.92f,963.6f},2.14f,6.41f,42,935,.36f,5.1f,.51f},
    {"portico","五饭 · 西南门",{1320.12f,983.32f},{1332.31f,976.02f},1.72f,7.85f,55,947,.39f,2.83f,.43f},
    {"plaza","五饭 · 东北广场",{1407.55f,924.65f},{1409.01f,940.08f},2.11f,6.25f,46,589,.42f,4.27f,.56f},
    {"bow","五饭 · 弧形幕墙",{1418.23f,976.07f},{1407.92f,962.22f},2.05f,6.38f,46,524,.41f,3.1f,.35f},
    {"drum","三饭 · 南塔",{1412.7f,1082.7f},{1413.8f,1065.2f},2.09f,7.35f,48,889,.39f,5.2f,.64f},
    {"east","三饭 · 东门",{1429.22f,1045.66f},{1416.52f,1038.71f},1.77f,6.13f,52,573,.35f,5.18f,.34f},
    {"fins","三饭 · 白砖格栅",{1428.83f,1035.26f},{1417.95f,1023.6f},1.73f,5.89f,49,591,.51f,3.17f,.43f},
    {"north","三饭 · 北门",{1396.61f,992.18f},{1390.56f,1004.1f},1.71f,6.34f,52,849,.59f,4.7f,.64f},
    {"canopy","三饭 · 西雨棚",{1389.22f,1062.12f},{1389.3f,1046.72f},1.7f,6.09f,43,931,.39f,4.2f,.47f},
    {"gallery","至善园 · 弧形外廊",{1478.52f,987.36f},{1488.08f,987.66f},1.79f,7.8f,68,906,.52f,2.14f,.74f},
    {"court","至善园 · 天井",{1496.83f,989.92f},{1505.92f,983.37f},11.56f,9.46f,63,694,.32f,2.35f,-1.32f},
    {"avenue","至善园 · 棕榈道",{1495.29f,1089.84f},{1431.51f,1087.74f},7.9f,10.55f,46,458,.37f,4.72f,3.29f},
    {"shopfront","至善园 · 四号楼底商",{1442.21f,1013.96f},{1449.91f,1023.46f},1.74f,3.41f,42,628,.56f,4.55f,.17f},
    {"peach","慎思园 · 粉砖转角",{1397.71f,1077.01f},{1393.73f,1083.4f},1.62f,4.45f,58,579,.42f,-.85f,.15f},
    {"gezhi","格致园 · 示意外廊",{1223.74f,886.29f},{1219.21f,911.68f},2.67f,9.48f,47,589,.43f,-5.74f,.32f},
    {"service","明德园 · 六号楼柱廊",{1244.99f,857.25f},{1254.17f,857.16f},1.74f,3.73f,52,601,.51f,3.45f,.1f},
    {"rooftops","四园 · 黄昏鸟瞰",{1407.41f,1178.9f},{1372.81f,998.66f},183.4f,7.43f,55,982,.41f,-42.f,-21.65f},
    {"twin","两座食堂 · 鸟瞰",{1514.18f,1016.32f},{1387.24f,998.32f},118.4f,5.18f,45,533,.32f,20.43f,17.22f},
    {"island","中心花坛 · 薄暮",{1449.84f,1101.21f},{1422.89f,1090.31f},1.93f,4.21f,45,1009,.43f,4.52f,.37f},
    {"lantern","三饭 · 入夜",{1430.09f,1034.21f},{1416.08f,1038.67f},2.21f,5.51f,46,1100,.31f,3.47f,.79f}
}};
constexpr int first=60;
constexpr bool active(int i) { return i>=first && i<first+int(views.size()); }
constexpr int cycle(int index,int delta=1) {
    const int count=int(views.size());
    if(index<0) return delta>0?first:first+count-1;
    return first+(index+delta+count)%count;
}
}
