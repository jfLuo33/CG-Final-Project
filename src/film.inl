// Deterministic OpenGL capture. All dolly moves are in world space. The film
// and five-frame storyboards use the same timeline and the same projection.
namespace film {
enum class Action { Track, Plan, Orbit, Pick, Shadow, LOD, Sunset, Walk };
struct Clip {
    const char* name;
    int view, frames;
    const char* zone;
    const char* title;
    const char* detail;
    float travel=0, advance=0, rise=0, time=0;
    Action action=Action::Track;
};
constexpr int rate=30;
constexpr Clip clips[]={
    {"open",0,144,"SYSU   /   EAST CAMPUS","中山大学东校园","四园生活区  ·  三维建模与交互漫游",0,0,0,539,Action::Orbit},
    {"plan",5,120,"SITE PLAN","生活区总平面","四园共 32 个楼号   /   17 条道路与通道",0,0,0,0,Action::Plan},
    {"bridge",32,96,"01   /   生活区入口","下穿通道","沿坡道进入生活区",0,14.1f,0,544,Action::Walk},
    {"gezhi",74,111,"02   /   格致园","格致园外廊","按文字说明复用至善园外廊原型",0,2.4f},
    {"clinic",43,90,"03   /   明德园   M04","校医院","西侧入口与门廊",-2.75f,1.93f,.54f,588},
    {"service",75,87,"03   /   明德园   M06","六号楼骑楼","白砖柱与连续店面",0,1.64f},
    {"coffee",41,84,"03   /   明德园   M06","沿街橱窗","便利店与咖啡店",2.1f,.11f,.12f,614},
    {"twin",77,108,"04   /   两座食堂","三饭与五饭","按底图轮廓在 Blender 分件建模",0,11.7f},
    {"plaza",62,90,"04   /   明德园   M11","第五食堂","东北广场与分段室外楼梯",0,1.9f},
    {"portico",61,105,"04   /   明德园   M11","西南入口","双跑楼梯与挑檐",0,2.08f},
    {"terrace",60,114,"04   /   明德园   M11","南露台","二层连廊、采光棚与店面",0,2.31f},
    {"bow",63,90,"04   /   明德园   M11","玻璃转角","弧形幕墙与金属窗框",0,2.11f},
    {"north",67,99,"05   /   至善园   Z11","第三食堂","北侧双层外廊与入口广场",0,1.56f},
    {"canopy",68,90,"05   /   至善园   Z11","西侧长廊","钢构雨棚与室外楼梯",0,1.95f},
    {"drum",64,111,"05   /   至善园   Z11","南侧圆塔","三圈带形窗与屋面栏杆",0,1.51f},
    {"fins",66,87,"05   /   至善园   Z11","东侧格栅","白色竖向遮阳构件",0,1.05f},
    {"east",65,105,"05   /   至善园   Z11","东入口","玻璃幕墙、白砖圆柱与无障碍坡道",0,1.75f},
    {"avenue",71,108,"06   /   至善园","棕榈道","沿树列望向中心花坛",0,13.87f},
    {"tower",69,99,"06   /   至善园   Z01","一号楼入口","弧形外廊与楼梯平台",0,1.26f},
    {"court",70,96,"06   /   至善园   Z01","内院天井","回廊、桥廊与庭院棕榈",0,.86f},
    {"store",72,90,"06   /   至善园   Z04","四号楼底商","底层店铺、架空通道与停车带",0,.88f},
    {"shensi",23,99,"07   /   慎思园","宿舍楼间路","沿实拍视频中的林荫路前进",.12f,5.6f,.19f,860},
    {"peach",73,90,"07   /   慎思园","粉砖转角","按补拍照片复原立面，楼号待核",0,1.54f},
    {"garden",50,93,"08   /   中心花坛","林下步道","砖铺小径、榕树与休息长椅",-2.1f,3.43f,.23f,940},
    {"bikes",21,84,"08   /   中心花坛","单车停放带","弧形花池与共享单车",1.27f,.74f,.32f,943},
    {"pick",60,126,"09   /   交互","建筑拾取","读取画面中心的楼栋编号",0,0,0,0,Action::Pick},
    {"shadow",65,114,"09   /   光照","阴影映射","相同相机和时间下切换实时阴影",0,0,0,0,Action::Shadow},
    {"lod",77,132,"09   /   性能","两级 LOD","固定视角切换远近模型",0,0,0,0,Action::LOD},
    {"roof",76,117,"10   /   黄昏","四园鸟瞰","从至善园回望明德园",0,-21.7f},
    {"island",78,96,"10   /   黄昏","树下灯光","环岛与步道",0,1.51f},
    {"night",79,171,"10   /   入夜","第三食堂","日落至亮灯",0,1.45f,0,0,Action::Sunset}
};

void setup(const Clip& clip,float phase,App& app) {
    float x=glm::mix(phase,phase*phase*(3.f-2.f*phase),.41f);
    float s=x-.5f;
    app.jump(clip.view);
    app.showHud=clip.action==Action::Pick || clip.action==Action::Plan;
    app.labels=app.showHud;
    app.white=clip.action==Action::Plan && phase<.375f;
    app.shadows=clip.action!=Action::Shadow || phase>=.5f;
    app.lod=clip.action!=Action::LOD || phase>=.5f;
    app.day.running=false;
    if(clip.time>0) {
        app.day.seek(clip.time);
        app.day.cover=.415f;
    }
    app.day.drift=x*.137;
    if(clip.action==Action::Shadow || clip.action==Action::LOD ||
       clip.action==Action::Plan || clip.action==Action::Pick) {
        app.day.drift=0;
        return;
    }
    if(clip.action==Action::Orbit) {
        vec2 aim=mapPoint(1367,978);
        vec2 arm=direction(2.58f+s*.256f)*(607.f-x*71.f);
        app.camera={xyz(aim+arm,541.f-x*77.f),xyz(aim,1.5f),false,49.f};
        return;
    }
    if(clip.action==Action::Walk) {
        float a=8.f+clip.advance*x;
        app.camera={xyz(underpass::point(a,1.87f),underpass::height(a)+1.69f),
                    xyz(underpass::point(a+38.f,1.27f),underpass::height(a+38.f)+3.27f),false,60.f};
        return;
    }
    if(clip.action==Action::Sunset) app.day.seek(981.+165.*x);
    if(study::active(clip.view)) app.camera=study::views[clip.view-study::first].camera(s);
    if(clip.view==70) app.camera=study::views[10].camera(.75f*s-.156f);
    auto& cam=app.camera;
    vec2 dir=glm::normalize(xz(cam.target-cam.eye));
    auto delta=xyz((dir*clip.advance+side(dir)*clip.travel)*s,clip.rise*s);
    cam.eye+=delta;
    cam.target+=delta*.31f;
}

void run(GLFWwindow* window,Renderer& renderer,Scene& scene,bool draft) {
    int w=draft?1024:2560,h=draft?576:1440;
    PrintTarget output(renderer,w,h);
    const std::string dir=draft?"board":"film";
    std::filesystem::create_directories(dir);
    std::ofstream table(dir+"/shots.csv");
    std::ofstream metrics(dir+"/metrics.csv");
    table<<"index,clip,start,frames,place,title,detail\n";
    metrics<<"index,clip,frame,triangles,draws,detailed,selected,shadows,lod,white,minutes\n";
    int start=0,index=0;
    for(const auto& clip:clips) {
        ++index;
        table<<index<<','<<clip.name<<','<<start<<','<<clip.frames<<','<<clip.zone<<','<<clip.title
             <<','<<clip.detail<<std::endl;
        const int count=draft?5:clip.frames;
        int selected=0;
        for(int t=0;t<count;++t) {
            glfwPollEvents();
            App app;
            app.exporting=true;
            app.live=false;
            float phase=float(t)/(count-1);
            setup(clip,phase,app);
            if(clip.action==Action::Pick && phase>=.31f) {
                if(!selected) selected=renderer.pick(scene,app,w,h,w/2,h/2);
                ensure(selected==11,"Movie pick did not hit M11");
                app.selected=selected;
            }
            // Hold the camera and lighting on the two comparison states.
            frame(window,renderer,scene,app,w,h,0,false);
            auto rgb=pixels(w,h);
            char path[96];
            if(draft) std::snprintf(path,sizeof(path),"board/%02d-%d.jpg",index,t);
            else std::snprintf(path,sizeof(path),"film/%05d.jpg",start+t);
            ensure(stbi_write_jpg(path,w,h,3,rgb.data(),draft?94:97)!=0,"Cannot write movie frame");
            ensure(glGetError()==GL_NO_ERROR,"GL error while recording "+std::string(clip.name));
            metrics<<index<<','<<clip.name<<','<<(start+t)<<','<<app.triangles<<','<<app.draws<<','
                <<app.detailed<<','<<app.selected<<','<<app.shadows<<','<<app.lod<<','<<app.white<<','
                <<app.day.minutes<<'\n';
        }
        metrics.flush();
        start+=clip.frames;
    }
    ensure(bool(table.flush()) && bool(metrics.flush()),"Movie manifest could not be written");
}
} // namespace film

