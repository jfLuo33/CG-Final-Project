#include "campus.hpp"
#include "viewpoints.hpp"
#include "fieldviews.hpp"
#include "atelier_views.hpp"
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
        d->AddCircleFilled(at(p),radius,index<3?red:teal,36);
        char buf[12];
        std::snprintf(buf,sizeof(buf),"%02d",index+1);
        centered(p,buf,radius*1.05f,white);
    };
    if (page) {
        d->AddRectFilled({0,0},{w,194},dark);
        label(d,{65,31},"东校园生活区   /   补拍地图",white,62,bold);
        label(d,{68,121},"先拍 01–03，每处一段短视频即可。04–08 可选",pale,34,bold);
        d->AddTriangleFilled({1690,31},{1663,102},{1690,88},white);
        d->AddTriangleFilled({1690,31},{1717,102},{1690,88},accent);
        centered({1690,137},"北",36,white);
        d->AddRectFilled({1200,260},{1750,644},pale,24);
        d->AddCircleFilled({1260,322},23,red,32);
        label(d,{1310,298},"站位和楼号仅供参考",ink,40,bold);
        label(d,{1238,385},"沿箭头拍，双箭头请缓慢转身",dark,36,bold);
        label(d,{1238,459},"M  明德园         G  格致园",teal,34,bold);
        label(d,{1238,516},"S   慎思园         Z   至善园",teal,34,bold);
        label(d,{1238,578},"以现场店招和楼号为准",muted,31,bold);
        d->AddRectFilled({0,1896},{w,h},pale);
        d->AddRectFilled({0,1896},{w,1904},teal);
        label(d,{64,1931},"现场清单",dark,48,bold);
        label(d,{362,1945},"手机 1× 横拍    /    每段 15–25 秒    /    站在人行道上，避开人脸、车牌和室内",muted,33,bold);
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
        // Leave the building numbers visible beside the new street markers.
        float offset=page?1.f:h/2300.f;
        if (b.id=="M6") p+=vec2(-93,87)*offset;
        if (b.id=="M9") p+=vec2(-63,1)*offset;
        if (b.id=="Z4") p+=vec2(80,-4)*offset;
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
            if (i==1||i==3||i==7) len=page?54.f:r*1.9f;
            if (i==2) len=page?60.f:r*2.f;
            if (i==0 && !j) len=page?78.f:r*2.25f;
            vec2 end=p+u*len;
            for (int k=0;k<2;++k) {
                float border=k?0.f:r*.136f;
                auto c=k?(i<3?red:teal):white;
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
    label(d,{34,29},"补拍地图    ·    上北",ink,22,bold);
    label(d,{34,68},"红点优先    ·    点编号预览，6 返回",muted,16);
    if (hover>=0) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("%02d   %s\n%s",hover+1,viewpoints[hover].location,viewpoints[hover].task);
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::GetIO().WantCaptureMouse &&
            ImGui::GetIO().MouseDragMaxDistanceSqr[ImGuiMouseButton_Left]<16.f) enterViewpoint(app,hover);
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
    for(const auto& v:surveyViews) chars.AddText(v.title);
    chars.AddText("步行飞行转头释放拖动选楼单击鼠标固定高度控制切换");
    chars.AddText("精修机位近景内院步道单车幸运咖天福视频下一处参考路线");
    chars.AddText("沿街商铺露台天空时间钟每推进（）暂停播放清晨正午日落夜晚云量分秒观景固定光照");
    chars.AddText("补拍优先可选短视频沿箭头缓慢转身无需重拍整条路线位置待核左右锁定步行自由飞行");
    chars.AddText("仅供参考实景标号双箭头先拍每处一段短视频即可");
    chars.AddText("周边参考下一处");
    for (auto& v:edgeViews) chars.AddText(v.name);
    for (const auto& v:field::views) chars.AddText(v.name);
    for (const auto& v:study::views) chars.AddText(v.title);
    chars.AddText("建筑特写上一处选景");
    chars.AddText("甜小铺自选水果现打果汁修鞋修补衣服专业洗衣快印复印资料栏饮用水站");
    chars.AddText("补拍对照上一处示意门户楼梯校医院诊部明德园号停车充电区禁止吸烟按文字推测");
    chars.AddText("六悦摄影中大店照相冲印明镜广州大学城分店验光配镜巴黎欧莱雅专业美发满忆糖水发屋烫染造型瑞幸咖啡鸿星健身上药控股广东大药房替中国邮政温馨提示折");
    chars.AddText("全家FamilyMart幸运咖现磨咖啡天福Tianfu南航空厨台铃6元修车铺");
    chars.AddText("蕉FUN酒店新天地本栋4楼红花猫KTV广东新晋人气品牌美团抖音热门自助餐江南小炒一期三楼量贩商务欢迎光临咩都星园第十三届星座系邻里哈尔斯金逸影城满纷面包蛋糕");
    chars.BuildRanges(&ranges);
    const char* regular="C:/Windows/Fonts/msyh.ttc";
    const char* heavy="C:/Windows/Fonts/msyhbd.ttc";
    if (!std::filesystem::exists(regular)) {
        regular="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
        heavy="/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc";
    }
    if (!std::filesystem::exists(regular)) throw std::runtime_error("Install Microsoft YaHei or Noto Sans CJK");
    normal=io.Fonts->AddFontFromFileTTF(regular,exporting?34.f:19.f,&cfg,ranges.Data);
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
    if (app.mouseLook) {
        auto* overlay=ImGui::GetForegroundDrawList();
        char clock[32];
        int now=int(app.day.minutes);
        std::snprintf(clock,sizeof(clock),"%02d:%02d",now/60,now%60);
        overlay->AddRectFilled({20,20},{295,65},IM_COL32(12,30,32,196),14);
        overlay->AddCircleFilled({39,42},4,IM_COL32(135,233,194,255));
        label(overlay,{50,32},app.walking?"步行":"飞行",white,17);
        label(overlay,{102,32},clock,white,17);
        overlay->AddLine({163,33},{163,52},IM_COL32(215,237,228,110));
        label(overlay,{175,32},"Esc  释放鼠标",white,16);
        if(isSurvey(app.preset)) {
            auto& v=surveyViews[app.preset-surveyStart];
            char text[120];
            std::snprintf(text,sizeof(text),"%02d:%02d    %s",v.second/60,v.second%60,v.title);
            overlay->AddRectFilled({20,72},{295,109},IM_COL32(12,30,32,174),12);
            label(overlay,{36,81},text,white,16);
        }
        if(field::active(app.preset)) {
            overlay->AddRectFilled({20,72},{295,109},IM_COL32(12,30,32,174),12);
            label(overlay,{36,81},field::views[app.fieldCursor].name,white,16);
        }
        if(study::active(app.preset)) {
            overlay->AddRectFilled({20,72},{295,109},IM_COL32(12,30,32,174),12);
            label(overlay,{36,81},study::views[app.studyCursor].title,white,16);
        }
        ImVec2 mid(w*.5f,h*.5f);
        overlay->AddCircleFilled(mid,3,IM_COL32(14,30,32,124));
        overlay->AddCircleFilled(mid,1.65f,IM_COL32(255,255,255,210));
        return;
    }
    bool guide=app.preset==6 && !app.touring;
    if (guide) {
        photoMap(scene,app,w,h);
        if (app.exporting) return;
    } else if (app.labels && app.camera.eye.y>136 && !app.touring) markers(scene,app,w,h);
    if (!guide) {
    bool plate=study::active(app.preset) && !app.touring;
    panel("identity",22,22,(field::active(app.preset)||plate)?302.f:263.f,84);
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({38,41},{43,84},teal,2);
    static const char* sites[]={"至善园 1 号入口","三饭 · 南塔","五饭 · 正门","至善园 2 号入口","至善园 · 内院",
        "至善园 4 号底商","三饭 · 东门","三饭 · 北门","五饭 · 露台","中心花坛"};
    bool comparing=app.preset>=7 && app.preset<=16 && !app.touring;
    const char* closeups[]={"三饭 · 东门","至善园 · 内院","中心花坛 · 步道","中心花坛 · 单车"};
    bool closeup=app.preset>=18 && app.preset<=21 && !app.touring;
    bool survey=isSurvey(app.preset) && !app.touring;
    char stamp[96]{};
    if(survey) {
        auto& v=surveyViews[app.preset-surveyStart];
        std::snprintf(stamp,sizeof(stamp),"视频 %02d:%02d    ·    V 下一处",v.second/60,v.second%60);
    }
    bool fieldView=field::active(app.preset) && !app.touring;
    if(fieldView) std::snprintf(stamp,sizeof(stamp),"%02d / %02d    N 下一处    Shift+N 上一处",app.fieldCursor+1,int(field::views.size()));
    if(fieldView && (app.fieldCursor==9 || app.fieldCursor==12 || app.fieldCursor==14)) {
        const char* qualifier=app.fieldCursor==9?"楼号待核":app.fieldCursor==12?"位置待核":"按文字推测";
        std::snprintf(stamp,sizeof(stamp),"%02d / %02d    %s    ·    N 下一处",app.fieldCursor+1,int(field::views.size()),qualifier);
    }
    bool peripheral=edgeView(app.preset) && !app.touring;
    if(plate) std::snprintf(stamp,sizeof(stamp),"%02d / %02d    J 下一处    Shift+J 上一处",app.studyCursor+1,int(study::views.size()));
    if(plate && app.studyCursor>=study::aisleStart)
        std::snprintf(stamp,sizeof(stamp),"饭堂连通    J 下一处    Enter 穿行");
    else if(plate && app.studyCursor>=study::clubStart)
        std::snprintf(stamp,sizeof(stamp),"%02d / %02d    Z 下一处    Shift+Z 上一处",app.studyCursor-study::clubStart+1,study::aisleStart-study::clubStart);
    else if(plate && app.studyCursor>=study::fieldStart)
        std::snprintf(stamp,sizeof(stamp),"%02d / %02d    M 下一处    Shift+M 上一处",app.studyCursor-study::fieldStart+1,study::clubStart-study::fieldStart);
    if(plate && app.studyCursor==24) std::snprintf(stamp,sizeof(stamp),"Enter 饭堂穿行     M 实拍机位");
    if(plate && (app.studyCursor==13 || app.studyCursor==14))
        std::snprintf(stamp,sizeof(stamp),"%02d / %02d    %s    ·    J 下一处",app.studyCursor+1,
                      int(study::views.size()),app.studyCursor==13?"楼号待核":"按文字推测");
    label(d,{56,36},app.touring && app.passage?(app.passage==1?"三饭 · 西门至东门":app.passage==2?"三饭 · 西外梯到二楼":app.passage==3?"三饭 · 东门至北门":app.passage==4?"二饭 · 两端贯通":"二饭 · 上楼与下楼"):plate?study::views[app.studyCursor].title:fieldView?field::views[app.fieldCursor].name:peripheral?edgeViews[app.preset-edgeStart].name:survey?surveyViews[app.preset-surveyStart].title:closeup?closeups[app.preset-18]:comparing?sites[app.preset-7]:"东校园生活区",ink,24,bold);
    label(d,{57,70},app.touring && app.passage?"Enter 下一条    方向键接管":plate||fieldView?stamp:peripheral?"周边参考    ·    X 下一处":survey?stamp:closeup?"精修近景    ·    C 切换机位":comparing?"实拍对照    ·    P 切换视角":app.mouseLook?"自由飞行    ·    Esc 解锁鼠标":(app.touring || app.camera.plan)?
        "中山大学   /   广州校区   ·   四园":app.walking?"步行    ·    Q / E 恢复飞行":"按住鼠标拖动转头    ·    F 锁定",muted,15);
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
        if (button("周边 X",x+8,409,57,35,peripheral)) app.jump(nextEdge(app.edgeCursor));
        if (button("路线 V",x+67,409,57,35,survey)) app.jump(nextSurvey(app.surveyCursor));
        if (button("特写 J",x+126,409,57,35,plate)) app.jump(study::cycle(app.studyCursor));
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
    const float bar=818;
    float x=(w-bar)*.5f;
    auto* d=ImGui::GetBackgroundDrawList();
    panel("places",x,h-82,bar,62);
    for (int i=0;i<6;++i)
        if (button(gardens[i],x+9+88*i,h-74,86,43,i==app.preset)) app.jump(i);
    if (button("拍摄点",x+537,h-74,76,43,guide)) app.jump(6);
    if (button("补拍 N",x+615,h-74,92,43,field::active(app.preset))) app.jump(field::cycle(app.fieldCursor));
    if (button("自动巡游",x+709,h-74,99,43,false)) {
        app.passage=0; app.touring=true; app.selected=0; app.time=0; app.station=-1; app.mouseLook=false;
    }
    ImGui::End();
    if (!guide && !app.camera.plan && w>1320 && h>630) {
        panel("help",22,h-132,228,112);
        d=ImGui::GetWindowDrawList();
        label(d,{38,h-120},"方向键移动    拖动转头",ink,16);
        label(d,{38,h-94},"Enter 饭堂穿行    H 隐藏",muted,15);
        if (button("锁定鼠标 F",36,h-68,111,34,false)) app.toggleLook();
        if (button(app.walking?"飞行 G":"步行 G",152,h-68,84,34,app.walking)) app.toggleWalk();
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
