#include "campus.hpp"
#include "viewpoints.hpp"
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

void photoMap(const Scene& scene,App& app,float w,float h) {
    auto* d=ImGui::GetBackgroundDrawList();
    const bool page=app.exporting;
    auto vp=app.camera.viewProjection(w/h);
    auto xy=[&](vec2 p) {
        auto v=vp*glm::vec4(xyz(p,0),1);
        return vec2(roundf((v.x+1)*w*.5f),roundf((1-v.y)*h*.5f));
    };
    auto at=[](vec2 v){return ImVec2(v.x,v.y);};
    constexpr ImU32 red=IM_COL32(198,51,22,255),dark=IM_COL32(15,53,54,255);
    constexpr ImU32 pale=IM_COL32(243,247,241,255);
    auto centered=[&](vec2 p,const char* text,float size,ImU32 color) {
        auto dim=bold->CalcTextSizeA(size,1000,0,text);
        label(d,at(p-vec2(dim.x,dim.y)*.5f),text,color,size,bold);
    };
    auto number=[&](vec2 p,int index,float radius) {
        d->AddCircleFilled(at(p),radius+2,white,36);
        d->AddCircleFilled(at(p),radius,red,36);
        char buf[12];
        std::snprintf(buf,sizeof(buf),"%02d",index+1);
        centered(p,buf,radius*1.05f,white);
    };
    if (page) {
        d->AddRectFilled({0,0},{w,194},dark);
        label(d,{65,31},"东校园生活区   /   实拍点位图",white,62,bold);
        label(d,{68,121},"中山大学广州校区东校园     ·     8 个站位     /     12 张基础照片",pale,34,bold);
        d->AddTriangleFilled({1690,31},{1663,102},{1690,88},white);
        d->AddTriangleFilled({1690,31},{1717,102},{1690,88},accent);
        centered({1690,137},"北",36,white);
        d->AddRectFilled({1200,260},{1750,644},pale,24);
        d->AddCircleFilled({1260,322},23,red,32);
        label(d,{1310,298},"站在圆点附近的人行道",ink,40,bold);
        label(d,{1238,385},"沿箭头拍，双箭头要转身再拍",dark,36,bold);
        label(d,{1238,459},"M  明德园         G  格致园",teal,34,bold);
        label(d,{1238,516},"S   慎思园         Z   至善园",teal,34,bold);
        label(d,{1238,578},"楼号以现场为准，站位可微调",muted,31,bold);
        d->AddRectFilled({0,1896},{w,h},pale);
        d->AddRectFilled({0,1896},{w,1904},teal);
        label(d,{64,1931},"现场清单",dark,48,bold);
        label(d,{362,1945},"手机 1× 横拍原图    /    可补拍楼牌、栏杆和地面细节    /    避开人脸和车牌",muted,33,bold);
        for (int i=0;i<8;++i) {
            float x=65.f+(i/4)*866,y=2023.f+(i%4)*117;
            number({x+29,y+41},i,29);
            label(d,{x+84,y-4},viewpoints[i].location,dark,38,bold);
            label(d,{x+84,y+43},viewpoints[i].task,muted,33,bold);
        }
    }
    auto last=xy(scene.boundary.back());
    for (auto a:scene.boundary) {
        auto next=xy(a);
        d->AddLine(at(last),at(next),teal,page?5.f:2.f);
        last=next;
    }
    float r=page?30.f:std::clamp(h*.015f,9.f,22.f);
    float size=page?31.f:std::clamp(h*.015f,10.f,18.f);
    for (auto& b:scene.buildings) {
        vec2 p=xy(b.center);
        if (b.id=="G1") p+=page?vec2(-34,28):vec2(-12,10);
        if (!page && h<720) continue;
        bool skip=false;
        for (auto& v:viewpoints) if (glm::length(xy(v.position())-p)<r*2.1f) skip=true;
        if (skip) continue;
        float half=bold->CalcTextSizeA(size,100,0,b.id.c_str()).x*.5f;
        vec2 pad(half+size*.18f,size*.65f);
        d->AddRectFilled(at(p-pad),at(p+pad),b.kind=="hall"?IM_COL32(123,66,17,255):dark,6);
        centered(p,b.id.c_str(),size,white);
    }
    int hover=-1;
    for (int i=0;i<8;++i) {
        auto& v=viewpoints[i];
        vec2 p=xy(v.position());
        for (int j=0;j<1+int(v.reverse);++j) {
            vec2 u=v.heading()*(j?-1.f:1.f),n=side(u);
            float len=page?91.f:r*2.65f;
            if (i==1||i==5||(i==3 && !j)) len=page?59.f:r*2.f;
            if (i==2) len=page?77.f:r*2.4f;
            if (i==0 && !j) len=page?78.f:r*2.25f;
            vec2 end=p+u*len;
            for (int k=0;k<2;++k) {
                float border=k?0.f:r*.136f;
                auto c=k?red:white;
                vec2 tip=end+u*border*2.f,base=end-u*(r*.66f+border);
                d->AddLine(at(p),at(end-u*r*.49f),c,r*.29f+2.f*border);
                d->AddTriangleFilled(at(tip),at(base+n*(r*.48f+border*1.6f)),
                    at(base-n*(r*.48f+border*1.6f)),c);
            }
        }
        auto m=ImGui::GetIO().MousePos;
        if (!page && glm::length(p-vec2(m.x,m.y))<r+4) hover=i;
    }
    for (int i=0;i<8;++i) number(xy(viewpoints[i].position()),i,r+(hover==i?3.f:0.f));
    if (page) return;
    d->AddRectFilled({18,18},{327,108},paper,12);
    label(d,{34,29},"实拍点位   /   上北",ink,22,bold);
    label(d,{34,68},"点红色编号预览    ·    6 返回点位图",muted,16);
    if (hover>=0) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("%02d   %s\n%s",hover+1,viewpoints[hover].location,viewpoints[hover].task);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) enterViewpoint(app,hover);
    }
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
void initHud(bool exporting) {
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
    for (auto& v:viewpoints) {chars.AddText(v.location); chars.AddText(v.task);}
    chars.AddText("实拍点位图站在圆点附近的人行道沿箭头拍双箭头要转身再拍楼号以现场为准站位可微调现场清单手机×横拍原图可补拍楼牌栏杆和地面细节避开人脸和车牌点红色编号预览返回自由飞行方向键转向解锁鼠标穿楼加速减速控制基础照片");
    chars.AddText("中山大学东校园第三五食堂至善学生活动中心一二三楼中大逸仙泉校园文印中心铭记优果自选水果现打果汁专业洗衣修补衣服修鞋小铺实拍对照入口内院花坛底商街南塔楼正门环岛按切换视角①②号");
    chars.AddText("沿街商铺露台天空时间钟每推进（）暂停播放清晨正午日落夜晚云量分秒观景固定光照");
    chars.BuildRanges(&ranges);
    const char* regular="C:/Windows/Fonts/msyh.ttc";
    const char* heavy="C:/Windows/Fonts/msyhbd.ttc";
    if (!std::filesystem::exists(regular)) {
        regular="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
        heavy="/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc";
    }
    if (!std::filesystem::exists(regular)) throw std::runtime_error("Install Microsoft YaHei or Noto Sans CJK");
    normal=io.Fonts->AddFontFromFileTTF(regular,19,&cfg,ranges.Data);
    bold=io.Fonts->AddFontFromFileTTF(std::filesystem::exists(heavy)?heavy:regular,exporting?54.f:25.f,&cfg,ranges.Data);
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
    bool guide=app.preset==6 && !app.touring;
    if (guide) {
        photoMap(scene,app,w,h);
        if (app.exporting) return;
    } else if (app.labels && app.camera.eye.y>136 && !app.touring) markers(scene,app,w,h);
    if (!guide) {
    panel("identity",22,22,263,84);
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({38,41},{43,84},teal,2);
    static const char* sites[]={"至善园 1 号入口","三饭 · 南塔","五饭 · 正门","至善园 2 号入口","至善园 · 内院",
        "至善园 4 号底商","三饭 · 东门","三饭 · 北门","五饭 · 露台","中心花坛"};
    bool comparing=app.preset>=7 && app.preset<=16 && !app.touring;
    label(d,{56,36},comparing?sites[app.preset-7]:"东校园生活区",ink,24,bold);
    label(d,{57,70},comparing?"实拍对照    ·    P 切换视角":app.mouseLook?"自由飞行    ·    Esc 解锁鼠标":(app.touring || app.camera.plan)?
        "中山大学   /   广州校区   ·   四园":"自由飞行    ·    F 锁定鼠标",muted,15);
    ImGui::End();
    if (app.touring) {
        panel("tour",w/2-92,h-78,184,56);
        if (button("结束巡游   Space",w/2-85,h-71,170,39,true)) app.jump(0);
        ImGui::End();
        return;
    }
    float x=w-214;
    panel("render",x,22,192,app.camera.plan?207:443);
    d=ImGui::GetWindowDrawList();
    label(d,{x+18,36},"场景显示",ink,18,bold);
    toggle("实时阴影",x+18,66,app.shadows);
    toggle("动态 LOD",x+18,96,app.lod);
    toggle("园区标注",x+18,126,app.labels);
    toggle("建筑白模",x+18,156,app.white);
    auto& day=app.day;
    if (app.camera.plan) label(d,{x+18,191},"平面图固定光照",muted,15);
    else {
        d->AddLine({x+18,193},{x+174,193},IM_COL32(207,220,215,255));
        char stamp[16];
        int m=int(day.minutes);
        std::snprintf(stamp,sizeof(stamp),"%02d:%02d",m/60,m%60);
        label(d,{x+17,204},stamp,teal,26,bold);
        if (button(day.running?"暂停 T":"播放 T",x+100,201,75,33,true)) day.running=!day.running;
        ImGui::SetCursorScreenPos({x+16,241});
        ImGui::SetNextItemWidth(160);
        if (ImGui::SliderInt("##time",&m,0,1439,"",ImGuiSliderFlags_NoInput)) {
            day.seek(m);
            day.running=false;
        }
        const char* names[]={"清晨","正午","日落","夜晚"};
        const int times[]={405,720,1053,1230};
        for (int i=0;i<4;++i)
            if (button(names[i],x+12+42*i,271,42,32,m==times[i])) {
                day.seek(times[i]);
                day.running=false;
            }
        label(d,{x+17,311},"每秒推进（分）",muted,15);
        const float rates[]={1,2,10,60};
        const char* speeds[]={"1","2","10","60"};
        for (int i=0;i<4;++i)
            if (button(speeds[i],x+12+42*i,334,42,30,day.rate==rates[i])) {
                day.rate=rates[i]; day.running=true;
            }
        label(d,{x+17,378},"云量",muted,16);
        ImGui::SetCursorScreenPos({x+60,374});
        ImGui::SetNextItemWidth(114);
        ImGui::SliderFloat("##cloud",&day.cover,0.f,1.f,"",ImGuiSliderFlags_NoInput);
        if (button("观景   Y",x+16,410,160,35,app.preset==17)) app.jump(17);
    }
    ImGui::End();
    if (app.station>=0 && !app.selected) {
        auto& v=viewpoints[app.station];
        panel("viewpoint",22,118,288,101);
        auto* note=ImGui::GetWindowDrawList();
        char title[150];
        std::snprintf(title,sizeof(title),"%02d   %s",app.station+1,v.location);
        label(note,{38,136},title,teal,16,bold);
        label(note,{38,174},v.reverse?"R 转身    /    6 返回点位图":"6 返回点位图",ink,16);
        ImGui::End();
    } else if (app.selected>0) {
        auto& b=scene.buildings.at(app.selected-1);
        panel("selection",22,118,263,135);
        d=ImGui::GetWindowDrawList();
        label(d,{39,132},b.name.c_str(),teal,21,bold);
        label(d,{39,166},b.use.c_str(),muted,16);
        if (button("近看建筑",37,199,106,35,true)) app.focus(b);
        if (button("取消选择",148,199,105,35,false)) app.selected=0;
        ImGui::End();
    }
    if (app.camera.eye.y<136 && w>980 && h>745) miniMap(scene,app,{w-184,h-269});
    }
    const float bar=724;
    float x=(w-bar)*.5f;
    auto* d=ImGui::GetBackgroundDrawList();
    panel("places",x,h-82,bar,62);
    for (int i=0;i<6;++i)
        if (button(gardens[i],x+9+88*i,h-74,86,43,i==app.preset)) app.jump(i);
    if (button("拍摄点",x+537,h-74,76,43,guide)) app.jump(6);
    if (button("自动巡游",x+615,h-74,99,43,false)) {
        app.touring=true; app.selected=0; app.time=0; app.station=-1; app.mouseLook=false;
    }
    ImGui::End();
    if (!guide && w>1240 && h>630) {
        panel("help",22,h-123,221,103);
        d=ImGui::GetWindowDrawList();
        label(d,{38,h-111},"方向键移动    右键转向",ink,15);
        label(d,{38,h-86},"Q 下降   E 上升   Shift 加速",ink,15);
        label(d,{38,h-61},"P 实拍对照     6 拍摄点",muted,15);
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
