#include "campus.hpp"
#include <imgui.h>
#include <filesystem>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace campus {
namespace {
constexpr ImU32 ink=IM_COL32(26,53,53,255), muted=IM_COL32(75,103,100,255);
constexpr ImU32 paper=IM_COL32(252,253,248,248), teal=IM_COL32(10,100,84,255);
constexpr ImU32 white=IM_COL32(255,255,250,255), soft=IM_COL32(230,237,231,255);
constexpr ImU32 accent=IM_COL32(233,164,73,255);
ImFont* normal;
ImFont* bold;
const char* gardens[]={"全景","明德园","格致园","慎思园","至善园","平面图"};

void label(ImDrawList* d,ImVec2 p,const char* text,ImU32 color,float size=17,ImFont* f=nullptr) {
    d->AddText(f?f:normal,size,p,color,text);
}
void panel(const char* name,float x,float y,float w,float h) {
    ImGui::SetNextWindowPos({x,y});
    ImGui::SetNextWindowSize({w,h});
    ImGui::Begin(name,nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoNav);
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({x,y+3},{x+w,y+h},IM_COL32(30,60,50,28),16);
    d->AddRectFilled({x,y},{x+w,y+h-3},paper,16);
}
bool button(const char* title,float x,float y,float w,float h,bool active) {
    ImGui::SetCursorScreenPos({x,y});
    bool hit=ImGui::InvisibleButton(title,{w,h});
    bool hover=ImGui::IsItemHovered();
    if (hover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    auto* d=ImGui::GetWindowDrawList();
    if (active || hover) d->AddRectFilled({x,y},{x+w,y+h},active?teal:soft,10);
    ImVec2 sz=normal->CalcTextSizeA(17,1000,0,title);
    label(d,{x+(w-sz.x)/2,y+(h-sz.y)/2-1},title,active?white:ink);
    return hit;
}
void toggle(const char* name,float x,float y,bool& value) {
    ImGui::SetCursorScreenPos({x,y});
    if (ImGui::InvisibleButton(name,{155,29})) value=!value;
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    auto* d=ImGui::GetWindowDrawList();
    label(d,{x,y+5},name,ink,16);
    d->AddRectFilled({x+120,y+5},{x+154,y+24},value?teal:IM_COL32(184,198,194,255),10);
    d->AddCircleFilled({x+(value?144.5f:129.5f),y+14.5f},7,white);
}

void miniMap(const Scene& scene,const App& app,ImVec2 corner) {
    auto* d=ImGui::GetBackgroundDrawList();
    d->AddRectFilled(corner,{corner.x+160,corner.y+173},paper,15);
    auto toScreen=[&](vec2 p){return ImVec2(corner.x+82+p.x*.193f,corner.y+87+p.y*.193f);};
    for (auto& path:scene.roads)
        for (size_t k=1;k<path.size();++k)
            d->AddLine(toScreen(path[k-1]),toScreen(path[k]),IM_COL32(179,199,190,255),2);
    for (const auto& b:scene.buildings) {
        float w=b.width*.5f,h=b.depth*.5f;
        d->AddQuadFilled(toScreen(b.point(-w,h)),toScreen(b.point(w,h)),
            toScreen(b.point(w,-h)),toScreen(b.point(-w,-h)),b.kind=="hall"?accent:teal);
    }
    vec2 pos=xz(app.camera.eye);
    vec2 dir=glm::normalize(xz(app.camera.target)-pos);
    if (glm::length(pos)<400) {
        d->AddCircleFilled(toScreen(pos),6,white);
        d->AddTriangleFilled(toScreen(pos+dir*48.f),toScreen(pos-dir*22.f+side(dir)*26.f),
                            toScreen(pos-dir*22.f-side(dir)*26.f),IM_COL32(221,88,39,255));
    }
    label(d,{corner.x+11,corner.y+9},"N",teal,14,bold);
}

void markers(const Scene& scene,const App& app,float w,float h) {
    auto* d=ImGui::GetBackgroundDrawList();
    auto vp=app.camera.viewProjection(w/h);
    if (app.camera.plan) {
        auto project=[&](vec2 p) {
            auto v=vp*glm::vec4(xyz(p,0),1);
            return ImVec2(roundf((v.x+1)*w*.5f),roundf((1-v.y)*h*.5f));
        };
        auto last=project(scene.boundary.back());
        for (auto p:scene.boundary) {
            auto next=project(p);
            d->AddLine(last,next,teal,2);
            last=next;
        }
        for (const auto& b:scene.buildings) {
            auto p=project(b.center);
            float fontSize=std::clamp(h*.016f,11.f,17.f);
            auto half=bold->CalcTextSizeA(fontSize,100,0,b.id.c_str()).x*.5f;
            auto pad=fontSize*.67f;
            d->AddRectFilled({p.x-half-4,p.y-pad},{p.x+half+4,p.y+pad},
                             b.kind=="hall"?IM_COL32(151,76,24,255):teal,5);
            label(d,{p.x-half,p.y-fontSize*.5f},b.id.c_str(),white,fontSize,bold);
        }
        if (w>1070 && h>650) {
            d->AddRectFilled({22,h*.4f},{192,h*.4f+178},paper,13);
            label(d,{40,h*.4f+14},"楼栋索引    上北",ink,17,bold);
            const char* keys[]={"M    明德园","G    格致园","S    慎思园","Z    至善园"};
            for (int i=0;i<4;++i) label(d,{40,h*.4f+47+i*29},keys[i],teal,17);
        }
        return;
    }
    const vec2 anchors[]={mapPoint(1378,847),mapPoint(1209,964),mapPoint(1364,1138),mapPoint(1495,1052)};
    for (int i=0;i<4;++i) {
        auto v=vp*glm::vec4(xyz(anchors[i],27),1);
        if (v.w<=0) continue;
        float x=roundf((v.x/v.w+1)*w*.5f),y=roundf((1-v.y/v.w)*h*.5f);
        if (x<52 || x>w-52 || y<81 || y>h-68) continue;
        d->AddLine({x,y-27},{x,y},ink,1.6f);
        d->AddCircleFilled({x,y},4,white);
        d->AddCircleFilled({x,y},2.6f,teal);
        d->AddRectFilled({x-41,y-56},{x+41,y-25},IM_COL32(18,57,53,240),8);
        label(d,{x-25,y-50},gardens[i+1],white,17,bold);
    }
}
}
void initHud() {
    ImGuiIO& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    ImFontConfig cfg;
    cfg.OversampleH=1;
    cfg.OversampleV=1;
    static ImVector<ImWchar> ranges;
    ImFontGlyphRangesBuilder chars;
    chars.AddRanges(io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    chars.AddText("格致园慎思园明德园至善园植被漫游鸟瞰俯视楼栋阴影切换轨迹预设鼠标拖动轮廓白模门诊医疗帧毫秒·联动幢渲染三角形隐藏开关巡游返回聚焦光照移速");
    chars.AddText("明德园格致园至善园慎思园学生第一二三四五食堂活动中心保健站公寓宿舍号楼");
    chars.BuildRanges(&ranges);
    const char* regular="C:/Windows/Fonts/msyh.ttc";
    const char* heavy="C:/Windows/Fonts/msyhbd.ttc";
    if (!std::filesystem::exists(regular)) {
        regular="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
        heavy="/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc";
    }
    if (!std::filesystem::exists(regular)) throw std::runtime_error("Install Microsoft YaHei or Noto Sans CJK");
    normal=io.Fonts->AddFontFromFileTTF(regular,19,&cfg,ranges.Data);
    bold=std::filesystem::exists(heavy)?io.Fonts->AddFontFromFileTTF(heavy,25,&cfg,ranges.Data):normal;
    auto& s=ImGui::GetStyle();
    s.WindowPadding={0,0};
    s.WindowBorderSize=0;
    s.WindowRounding=16;
    s.FrameRounding=6;
    s.Colors[ImGuiCol_FrameBg]=ImGui::ColorConvertU32ToFloat4(soft);
    s.Colors[ImGuiCol_SliderGrab]=ImGui::ColorConvertU32ToFloat4(teal);
    s.Colors[ImGuiCol_SliderGrabActive]=ImGui::ColorConvertU32ToFloat4(ink);
    s.Colors[ImGuiCol_Text]=ImGui::ColorConvertU32ToFloat4(ink);
}
void drawHud(const Scene& scene,App& app) {
    auto& io=ImGui::GetIO();
    float w=io.DisplaySize.x,h=io.DisplaySize.y;
    if (app.labels && app.camera.eye.y>136 && !app.touring) markers(scene,app,w,h);
    panel("identity",22,22,263,84);
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({38,41},{43,84},teal,2);
    label(d,{56,36},"东校园生活区",ink,26,bold);
    label(d,{57,70},"中山大学   /   广州校区   ·   四园",muted,15);
    ImGui::End();
    if (app.touring) {
        panel("tour",w/2-92,h-78,184,56);
        if (button("结束巡游   Space",w/2-85,h-71,170,39,true)) app.jump(0);
        ImGui::End();
        return;
    }
    float x=w-214;
    panel("render",x,22,192,225);
    d=ImGui::GetWindowDrawList();
    label(d,{x+18,36},"场景显示",ink,18,bold);
    toggle("实时阴影",x+18,66,app.shadows);
    toggle("动态 LOD",x+18,96,app.lod);
    toggle("园区标注",x+18,126,app.labels);
    toggle("建筑白模",x+18,156,app.white);
    label(d,{x+18,199},"日照",muted,15);
    ImGui::SetCursorScreenPos({x+61,194});
    ImGui::SetNextItemWidth(110);
    ImGui::SliderFloat("##sun",&app.sun,.03f,1.75f,"");
    ImGui::End();
    if (app.selected>0) {
        auto& b=scene.buildings.at(app.selected-1);
        panel("selection",22,118,263,135);
        d=ImGui::GetWindowDrawList();
        label(d,{39,132},b.name.c_str(),teal,21,bold);
        label(d,{39,166},b.use.c_str(),muted,16);
        if (button("近看建筑",37,199,106,35,true)) app.focus(b);
        if (button("取消选择",148,199,105,35,false)) app.selected=0;
        ImGui::End();
    }
    if (app.camera.eye.y<136 && w>980) miniMap(scene,app,{w-184,h-269});
    const float bar=660;
    x=(w-bar)*.5f;
    panel("places",x,h-82,bar,62);
    for (int i=0;i<6;++i)
        if (button(gardens[i],x+9+88*i,h-74,86,43,i==app.preset)) app.jump(i);
    if (button("自动巡游",x+544,h-74,105,43,false)) {
        app.touring=true; app.selected=0; app.time=0;
    }
    ImGui::End();
    if (w>1140 && h>630) {
        panel("help",22,h-123,221,103);
        d=ImGui::GetWindowDrawList();
        label(d,{38,h-111},"左键选楼   ·   右键拖动",ink,15);
        label(d,{38,h-86},"WASD 移动    Q / E 升降",ink,15);
        label(d,{38,h-61},"滚轮缩放    H 隐藏界面",muted,15);
        ImGui::End();
        char stats[100];
        if (app.live) std::snprintf(stats,sizeof(stats),"%.0f FPS   /   %.1f 万三角形",io.Framerate,app.triangles/10000.f);
        else std::snprintf(stats,sizeof(stats),"32 栋建筑   /   %.1f 万三角形",app.triangles/10000.f);
        panel("stats",w-229,h-70,207,50);
        label(ImGui::GetWindowDrawList(),{w-214,h-55},stats,ink,15);
        ImGui::End();
    }
}
} // namespace campus
