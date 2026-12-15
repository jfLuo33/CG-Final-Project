#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "campus.hpp"
#include "viewpoints.hpp"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/gtc/matrix_transform.hpp>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <set>
#include <chrono>

namespace campus {
mat4 Camera::viewProjection(float aspect) const {
    mat4 view=glm::lookAt(eye,target,plan?vec3(0,0,-1):vec3(0,1,0));
    if (plan) {
        float y=std::max(465.f,415.f/aspect);
        return glm::ortho(-y*aspect,y*aspect,-y,y,.5f,2200.f)*view;
    }
    // At aerial distance a ground-level near plane wastes depth precision on empty air.
    float nearPlane=glm::clamp(eye.y-40.f,.32f,170.f);
    return glm::perspective(glm::radians(verticalFov),aspect,nearPlane,3500.f)*view;
}
void App::jump(int index) {
    preset=index;
    station=-1; reverse=false; mouseLook=false;
    touring=false;
    selected=0;
    auto streetView=[&](vec2 position,vec2 look) {
        camera={xyz(position,2.25f),xyz(look,6.7f)};
    };
    // Street-level reference views. P cycles across them without touching the photo files.
    if (index>=7 && index<=16) {
        struct View {vec2 eye,aim; float height,focus,fov;};
        static const View locations[]={
            {{1479.35f,988.5f},{1488,987.9f},1.74f,8.2f,78.f},
            {{1414,1084},{1414,1064},1.65f,8.9f,46.f},
            {{1322,983},{1335.5f,976.5f},1.65f,8.9f,55.f},
            {{1484.2f,988.9f},{1474,990},1.7f,8.7f,79.f},
            {{1492,986},{1513,987},11.4f,9.15f,68.f},
            {{1422.4f,1030.1f},{1431,1034},1.62f,2.44f,69.f},
            {{1427.4f,1046},{1418,1038},1.67f,6.45f,57.f},
            {{1381,990},{1391,1005},1.8f,6.75f,51.f},
            {{1390,982},{1398,960},1.65f,5.1f,50.f},
            {{1451.8f,1100},{1429,1094},1.7f,3.7f,56.f}
        };
        auto v=locations[index-7];
        camera={xyz(mapPoint(v.eye.x,v.eye.y),v.height),xyz(mapPoint(v.aim.x,v.aim.y),v.focus),false,v.fov};
        return;
    }
    if (index==17) {
        camera={xyz(mapPoint(1495,1089),12.f),xyz(mapPoint(1428,1086),14.f),false,48.f};
        return;
    }
    switch (index) {
        case 1: streetView(mapPoint(1376,853),mapPoint(1383,914)); break;
        case 2: streetView(mapPoint(1252,911),mapPoint(1201,960)); break;
        case 3: streetView(mapPoint(1360,1123),mapPoint(1395,1155)); break;
        case 4: streetView(mapPoint(1495,1089),mapPoint(1428,1075)); break;
        case 6: showHud=true; [[fallthrough]];
        case 5: camera={{-21,860,11},{-21,0,11},true}; break;
        default: camera={{-432,494,366},{22,0,34}}; break;
    }
}
void App::focus(const Building& b) {
    touring=false;
    preset=-1;
    station=-1;
    float d=std::max(b.width,b.depth);
    camera={xyz(b.point(-.42f*d,1.08f*d),d*.5f+13),xyz(b.center,9)};
}
void App::tour(float phase) {
    struct Shot { vec2 eye,aim; float elevation,aimHeight; };
    static const Shot shots[]={
        {{1085,1207},{1379,993},486,0},{{1058,1116},{1320,956},374,0},
        {{1150,962},{1270,949},112,10},{{1249,888},{1320,893},58,9},
        {{1330,811},{1395,905},65,12},{{1376,839},{1380,960},35,10},
        {{1381,923},{1373,967},32,8},{{1429,966},{1397,1026},42,10},
        {{1492,1026},{1426,1095},52,13},{{1495,1089},{1408,1074},32,9},
        {{1447,1134},{1377,1098},48,10},{{1377,1195},{1330,1108},72,8},
        {{1263,1222},{1380,1036},159,0},{{1085,1207},{1379,993},486,0}};
    constexpr int length=int(std::size(shots))-1;
    float f=glm::clamp(phase,0.f,1.f)*length;
    int k=std::min(length-1,int(f));
    float t=f-k;
    auto blend=[&](bool eye) {
        auto get=[&](int index) {
            auto s=shots[glm::clamp(index,0,length)];
            auto p=eye?s.eye:s.aim;
            return xyz(mapPoint(p.x,p.y),eye?s.elevation:s.aimHeight);
        };
        vec3 a=get(k-1),b=get(k),c=get(k+1),d=get(k+2);
        return .5f*(2.f*b+(-a+c)*t+(2.f*a-5.f*b+4.f*c-d)*t*t+
                    (-a+3.f*b-3.f*c+d)*t*t*t);
    };
    camera={blend(true),blend(false)};
}

namespace {
float wheel=0;
void scroll(GLFWwindow*,double,double y) { wheel+=float(y); }
// Decode the same key state in live flight and in the deterministic movement tests.
template<class Held>
void fly(App& app,Held held,float dt,vec2 mouse,float scrollAmount) {
    auto axis=[&](int a,int b){return float(held(a))-float(held(b));};
    vec3 motion{
        float(held(GLFW_KEY_RIGHT)||held(GLFW_KEY_D))-float(held(GLFW_KEY_LEFT)||held(GLFW_KEY_A)),
        axis(GLFW_KEY_E,GLFW_KEY_Q),
        float(held(GLFW_KEY_UP)||held(GLFW_KEY_W))-float(held(GLFW_KEY_DOWN)||held(GLFW_KEY_S))};
    vec2 turn=mouse*.0031f+vec2(axis(GLFW_KEY_O,GLFW_KEY_U),axis(GLFW_KEY_K,GLFW_KEY_I))*dt*1.65f;
    bool moving=glm::length(motion)>0;
    if (!moving && turn==vec2(0) && !scrollAmount) return;
    auto& cam=app.camera;
    if (cam.plan) {
        if (!moving) return;
        app.jump(0);
    }
    app.touring=false;
    app.station=-1;
    app.preset=-1;
    vec3 look=glm::normalize(cam.target-cam.eye);
    float yaw=atan2f(look.z,look.x)+turn.x;
    float pitch=glm::clamp(asinf(glm::clamp(look.y,-1.f,1.f))-turn.y,-1.54f,1.54f);
    look={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)};
    vec3 up(0,1,0),right=glm::normalize(glm::cross(look,up));
    float speed=glm::clamp(cam.eye.y*.53f,app.speed,135.f);
    if (held(GLFW_KEY_LEFT_SHIFT)||held(GLFW_KEY_RIGHT_SHIFT)) speed*=4.f;
    if (held(GLFW_KEY_LEFT_CONTROL)||held(GLFW_KEY_RIGHT_CONTROL)) speed*=.22f;
    vec3 delta=right*motion.x+up*motion.y+look*motion.z;
    cam.eye+=delta/std::max(1.f,glm::length(delta))*speed*dt+look*(scrollAmount*speed*.35f);
    cam.eye.y=glm::clamp(cam.eye.y,.4f,1250.f);
    cam.target=cam.eye+look*10.f;
}
void input(GLFWwindow* window,App& app,float dt) {
    auto& io=ImGui::GetIO();
    float amount=wheel;
    wheel=0;
    if (!glfwGetWindowAttrib(window,GLFW_FOCUSED)) { app.mouseLook=false; return; }
    if (io.WantCaptureKeyboard && !app.mouseLook) return;
    auto pressed=[](ImGuiKey k){return ImGui::IsKeyPressed(k,false);};
    if (pressed(ImGuiKey_Escape)) {
        if (app.mouseLook) app.mouseLook=false;
        else if (app.selected) app.selected=0;
        else if (app.touring) app.jump(0);
        else if (app.station>=0) app.jump(6);
        else if (app.preset==6) app.jump(4);
        else glfwSetWindowShouldClose(window,1);
        return;
    }
    if (pressed(ImGuiKey_Y)) app.jump(17);
    if (pressed(ImGuiKey_T)) app.day.running=!app.day.running;
    if (pressed(ImGuiKey_LeftBracket)) app.day.seek(app.day.minutes-30.);
    if (pressed(ImGuiKey_RightBracket)) app.day.seek(app.day.minutes+30.);
    if (pressed(ImGuiKey_P)) app.jump(app.preset>=7 && app.preset<16?app.preset+1:7);
    for (int k=0;k<=9;++k)
        if (pressed(ImGuiKey(ImGuiKey_0+k))) app.jump(k);
    if (pressed(ImGuiKey_H)) app.showHud=!app.showHud;
    if (pressed(ImGuiKey_B)) app.shadows=!app.shadows;
    if (pressed(ImGuiKey_L)) app.lod=!app.lod;
    if (pressed(ImGuiKey_R) && app.station>=0 && viewpoints[app.station].reverse)
        enterViewpoint(app,app.station,!app.reverse);
    if (pressed(ImGuiKey_Space)) {
        if (app.touring) app.jump(0);
        else { app.touring=true; app.time=0; app.selected=0; app.station=-1; app.mouseLook=false; }
    }
    if (pressed(ImGuiKey_F)) {
        if (app.camera.plan) app.jump(0);
        app.mouseLook=!app.mouseLook;
        app.touring=false;
        app.preset=-1;
    }
    if (app.touring) {
        app.time=std::fmod(app.time+dt,39.f);
        app.tour(app.time/39.f);
    }
    // GLFW disables cursor coordinates in ImGui when the pointer is locked.
    static double lastX=0,lastY=0;
    double x,y;
    glfwGetCursorPos(window,&x,&y);
    vec2 movement(0);
    if (app.mouseLook && glfwGetInputMode(window,GLFW_CURSOR)==GLFW_CURSOR_DISABLED)
        movement={float(x-lastX),float(y-lastY)};
    else if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right))
        movement={io.MouseDelta.x,io.MouseDelta.y};
    lastX=x; lastY=y;
    fly(app,[&](int key){return glfwGetKey(window,key)==GLFW_PRESS;},dt,movement,
        (io.WantCaptureMouse && !app.mouseLook) ? 0.f : amount);
}

void frame(GLFWwindow* window,Renderer& renderer,Scene& scene,App& app,int w,int h,float dt,bool live) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    if (app.exporting) {
        ImGui::GetIO().DisplaySize={float(w),float(h)};
        ImGui::GetIO().DisplayFramebufferScale={1,1};
    }
    ImGui::NewFrame();
    if (live) {
        input(window,app,dt);
        int cursor=app.mouseLook?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL;
        if (glfwGetInputMode(window,GLFW_CURSOR)!=cursor)
            glfwSetInputMode(window,GLFW_CURSOR,cursor);
        auto& io=ImGui::GetIO();
        if (!app.mouseLook && (app.preset!=6 || app.touring) && !io.WantCaptureMouse &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            app.selected=renderer.pick(scene,app,w,h,int(io.MousePos.x*w/io.DisplaySize.x),
                                      int(io.MousePos.y*h/io.DisplaySize.y));
    }
    renderer.render(scene,app,w,h);
    if (app.showHud) drawHud(scene,app);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
void ensure(bool ok,const std::string& error) {
    if (!ok) throw std::runtime_error(error);
}
std::vector<unsigned char> pixels(int w,int h) {
    std::vector<unsigned char> rgb(size_t(w)*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    return rgb;
}
void runChecks(GLFWwindow* window,Renderer& renderer,Scene& scene,App& app,int w,int h) {
    std::ofstream report("check.txt");
    report<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)<<"\n";
    report<<scene.buildings.size()<<" buildings, "<<scene.trees<<" trees\n";
    auto shot=[&](const char* path) {
        frame(window,renderer,scene,app,w,h,0,false);
        auto rgb=pixels(w,h);
        ensure(stbi_write_png(path,w,h,3,rgb.data(),w*3)!=0,"Cannot write PNG");
        auto jpg=std::filesystem::path(path).replace_extension(".jpg").string();
        ensure(stbi_write_jpg(jpg.c_str(),w,h,3,rgb.data(),93)!=0,"Cannot write preview");
        ensure(glGetError()==GL_NO_ERROR,"OpenGL error in "+std::string(path));
        return rgb;
    };
    ensure(scene.buildings.size()==32,"Map inventory mismatch");
    DayCycle clock;
    clock.seek(1439);
    clock.advance(1);
    ensure(clock.minutes==1 && clock.drift>0,"Day wrap failed");
    clock.running=false;
    auto drift=clock.drift;
    clock.advance(42);
    ensure(clock.minutes==1 && clock.drift==drift,"Clock pause failed");
    clock.seek(-30);
    ensure(clock.minutes==1410,"Backward wrap failed");
    clock.seek(360);
    ensure(clock.solar().x>.99f,"East failed");
    clock.seek(720);
    ensure(clock.solar().y>.9f,"Noon failed");
    clock.seek(1080);
    ensure(clock.solar().x<-.99f,"West failed");
    report<<"Clock wrap, pause, east/noon/west PASS, "<<scene.lamps.size()<<" lights\n";
    App testFlight;
    testFlight.jump(4);
    auto step=[&](int key,int extra=0) {
        vec3 from=testFlight.camera.eye;
        fly(testFlight,[=](int k){return k==key || k==extra;},.05f,vec2(0),0.f);
        return testFlight.camera.eye-from;
    };
    testFlight.camera={{0,3,10},{0,3,0}};
    ensure(step(GLFW_KEY_UP).z<-.39f && step(GLFW_KEY_DOWN).z>.39f,"Arrow forward/back failed");
    ensure(step(GLFW_KEY_RIGHT).x>.39f && step(GLFW_KEY_LEFT).x<-.39f,"Strafe failed");
    ensure(step(GLFW_KEY_E).y>.39f && step(GLFW_KEY_Q).y<-.39f,"Elevation failed");
    ensure(std::abs(glm::length(step(GLFW_KEY_UP,GLFW_KEY_LEFT))-.4f)<.002f,"Diagonal speed");
    ensure(glm::length(step(GLFW_KEY_UP,GLFW_KEY_LEFT_SHIFT))>1.59f,"Boost failed");
    fly(testFlight,[](int){return false;},.05f,vec2(507,-120),0);
    auto moved=step(GLFW_KEY_UP);
    ensure(moved.x>.3f && moved.y>.1f,"Look-relative flight");
    const auto& b=scene.buildings.front();
    testFlight.camera={xyz(b.point(0,b.depth*.5f+1),2),xyz(b.center,2)};
    bool passed=false;
    for (int i=0;i<100;++i) {
        step(GLFW_KEY_UP);
        passed|=b.contains(xz(testFlight.camera.eye),0);
    }
    ensure(passed && !b.contains(xz(testFlight.camera.eye),0),"Cannot pass through building");
    testFlight.jump(6);
    step(GLFW_KEY_RIGHT);
    ensure(!testFlight.camera.plan,"Arrow takeover from map");
    testFlight.touring=true;
    testFlight.tour(.4f);
    step(GLFW_KEY_UP);
    ensure(!testFlight.touring,"Arrow takeover from tour");
    report<<"Camera: arrows, elevation, boost, diagonal, look, wall traversal, map and tour takeover PASS\n";
    int photos=0;
    for (int i=0;i<int(viewpoints.size());++i) {
        auto& site=viewpoints[i];
        ensure(scene.clear(site.position(),.3f),"Site inside building "+std::to_string(i+1));
        for (int j=0;j<=int(site.reverse);++j) {
            enterViewpoint(testFlight,i,j!=0);
            auto cam=testFlight.camera;
            float facing=glm::dot(glm::normalize(xz(cam.target-cam.eye)),site.heading());
            ensure((j?-facing:facing)>.999f,"Wrong photo direction");
            ++photos;
        }
    }
    ensure(photos==12,"Unexpected photo count");
    report<<"8 stations / 12 headings PASS\n";
    app.jump(6);
    shot("stations.png");
    enterViewpoint(app,1);
    shot("photo02.png");
    app.jump(0);
    shot("overview.png");
    app.jump(5);
    shot("plan.png");
    renderer.pick(scene,app,w,h,0,0);
    glBindFramebuffer(GL_FRAMEBUFFER,renderer.idFbo);
    std::vector<unsigned> ids(w*h);
    glReadPixels(0,0,w,h,GL_RED_INTEGER,GL_UNSIGNED_INT,ids.data());
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    for (unsigned id=1;id<=scene.buildings.size();++id) {
        auto found=std::find(ids.begin(),ids.end(),id);
        ensure(found!=ids.end(),"Absent in ID buffer: "+scene.buildings[id-1].id);
        int i=int(found-ids.begin());
        ensure(renderer.pick(scene,app,w,h,i%w,h-1-i/w)==int(id),"Picking mismatch");
    }
    ensure(renderer.pick(scene,app,w,h,3,3)==0,"Background ID error");
    report<<"32/32 IDs picked, background cleared\n";
    for (int index=1;index<=4;++index) {
        app.jump(index);
        ensure(scene.clear(xz(app.camera.eye),.5f),"Spawn intersects building "+std::to_string(index));
        shot(("garden"+std::to_string(index)+".png").c_str());
    }
    app.jump(4);
    auto on=shot("street.png");
    app.shadows=false;
    auto off=shot("shadow-off.png");
    size_t changed=0;
    for (size_t i=0;i<on.size();i+=3)
        if (std::abs(int(on[i])-int(off[i]))>10) ++changed;
    ensure(changed>on.size()/600,"Shadow comparison failed");
    report<<changed<<" pixels differ by more than 10 red levels\n";
    app.shadows=true;
    app.showHud=false;
    shot("promenade.png");
    app.camera={xyz(mapPoint(1354,996),2.1f),xyz(mapPoint(1380,960),8.f)};
    shot("canteen.png");
    app.camera={xyz(mapPoint(1322,961),2.1f),xyz(mapPoint(1370,946),7.f)};
    shot("avenue.png");
    int index=7;
    for (auto name:{"z1.png","third-south.png","fifth-stairs.png","z2.png","courtyard.png","shops.png","third-east.png","third-north.png","fifth-terrace.png","island.png"}) {
        app.jump(index++);
        const auto rgb=shot(name);
        unsigned lo=255,hi=0;
        for (size_t i=0;i<rgb.size();i+=21) {
            lo=std::min(lo,unsigned(rgb[i]));
            hi=std::max(hi,unsigned(rgb[i]));
        }
        ensure(hi-lo>70,"Low contrast at "+std::string(name));
    }
    report<<"10 photo-reference viewpoints PASS\n";
    app.jump(17);
    auto saved=app.day;
    app.day.seek(405); shot("morning.png");
    app.day.seek(720);
    auto still=shot("noon.png");
    app.day.running=false;
    app.day.advance(30);
    frame(window,renderer,scene,app,w,h,0,false);
    ensure(still==pixels(w,h),"Paused render changed");
    report<<"Identical paused frame PASS\n";
    app.day.running=true;
    app.day.drift+=1.1;
    auto windy=shot("wind.png");
    size_t motion=0;
    for (size_t i=still.size()/2;i<still.size();i+=3)
        if (std::abs(int(still[i])-int(windy[i]))>9) ++motion;
    ensure(motion>1000,"Cloud motion failed");
    report<<motion<<" upper-frame pixels changed at fixed noon with wind only\n";
    app.day.seek(1053);
    app.day.drift=0;
    shot("sunset.png");
    app.day.seek(1230); shot("night.png");
    app.jump(4); shot("lamps.png");
    app.jump(8); shot("glass-night.png");
    app.day=saved;
    app.showHud=true;
    app.jump(17); shot("controls.png");
    app.showHud=false;
    shot("lookout.png");
    app.showHud=true;
    app.selected=11;
    app.focus(scene.buildings[10]);
    shot("selection.png");
    app.selected=0;
    app.jump(5);
    app.white=true;
    app.labels=false;
    shot("white.png");
    app.white=false;
    Object test;
    for (auto step:std::array<std::pair<float,bool>,4>{{{109.f,true},{122.f,true},{138.f,false},{119.f,false}}}) {
        test.choose(step.first,true);
        ensure(test.detailed==step.second,"LOD hysteresis failed");
    }
    // Also exercise incremental face updates in the real-time camera path.
    app.live=true;
    std::ofstream csv("benchmark.csv");
    csv<<"lod,width,height,frames,triangles,ms_per_frame\n";
    for (bool lod:{false,true}) {
        app.lod=lod;
        app.day=saved;
        for (int i=0;i<6;++i) {
            app.tour(0);
            renderer.render(scene,app,w,h);
        }
        glFinish();
        constexpr int frames=90;
        long long sum=0;
        auto start=std::chrono::steady_clock::now();
        for (int i=0;i<frames;++i) {
            app.tour(i/float(frames));
            app.day.advance(1./60.);
            renderer.render(scene,app,w,h);
            sum+=app.triangles;
            if (i%10==0) glfwPollEvents();
        }
        glFinish();
        double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        csv<<(lod?"on":"off")<<','<<w<<','<<h<<','<<frames<<','<<sum/frames<<','<<elapsed/frames<<'\n';
    }
    ensure(glGetError()==GL_NO_ERROR,"OpenGL error during benchmark");
    report<<"PASS\n";
}
void run(const std::string& mode) {
    bool live=mode.empty();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_VISIBLE,live?GLFW_TRUE:GLFW_FALSE);
    bool guide=mode=="--map";
    auto* window=glfwCreateWindow(1440,900,"East Campus | SYSU",nullptr,nullptr);
    ensure(window,"OpenGL 3.3 context unavailable");
    glfwMakeContextCurrent(window);
    glfwSwapInterval(live?1:0);
    ensure(gladLoadGL((GLADloadfunc)glfwGetProcAddress)!=0,"Failed to load GL");
    glfwSetScrollCallback(window,scroll);
    ImGui::CreateContext();
    initHud(guide);
    ImGui_ImplGlfw_InitForOpenGL(window,true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    stbi_flip_vertically_on_write(1);
    Scene scene;
    Renderer renderer(scene);
    App app;
    app.jump(live?17:4);
    app.live=live;
    int w,h;
    glfwGetFramebufferSize(window,&w,&h);
    if (guide) {
        app.jump(6);
        app.exporting=true;
        app.camera.eye.z=app.camera.target.z=93.f;
        // A hidden window can still be clamped to the desktop work area.
        w=1800; h=2500;
        GLuint rgbBuffer=0;
        glGenRenderbuffers(1,&rgbBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER,rgbBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
        glGenFramebuffers(1,&renderer.outputFbo);
        glBindFramebuffer(GL_FRAMEBUFFER,renderer.outputFbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rgbBuffer);
        ensure(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"Field guide target");
        frame(window,renderer,scene,app,w,h,0,false);
        auto rgb=pixels(w,h);
        ensure(stbi_write_png("Photo-Map.png",w,h,3,rgb.data(),w*3)!=0,"Cannot write field guide");
        ensure(stbi_write_jpg("Photo-Map.jpg",w,h,3,rgb.data(),95)!=0,"Cannot write phone map");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glDeleteFramebuffers(1,&renderer.outputFbo);
        glDeleteRenderbuffers(1,&rgbBuffer);
        ensure(glGetError()==GL_NO_ERROR,"Map render error");
    } else if (mode=="--check") runChecks(window,renderer,scene,app,w,h);
    else if (mode=="--day") {
        std::filesystem::create_directories("dayframes");
        app.showHud=false;
        for (int i=0;i<600;++i) {
            glfwPollEvents();
            // Two fixed viewpoints, each with a continuous accelerated sky.
            app.jump(i<240?4:17);
            float t=i<240 ? i/239.f : (i-240)/359.f;
            app.day.seek(i<240 ? 345.+840.*t : 915.+240.*t);
            app.day.drift=(app.day.minutes-1053.)*.016;
            frame(window,renderer,scene,app,w,h,0,false);
            auto rgb=pixels(w,h);
            char path[64];
            std::snprintf(path,sizeof(path),"dayframes/frame-%04d.jpg",i);
            ensure(stbi_write_jpg(path,w,h,3,rgb.data(),96)!=0,"Cannot export daylight");
        }
    }
    else if (mode=="--frames") {
        std::filesystem::create_directories("frames");
        app.showHud=false;
        for (int i=0;i<1350;++i) {
            glfwPollEvents();
            app.day.advance(1./30.);
            if (i<450) {
                float t=float(i%150)/149.f;
                if (i<150) {
                    app.jump(4);
                    app.camera.eye+=xyz(mapPoint(1487,1089.8f)-mapPoint(1495,1089),.5f)*t;
                    app.camera.target+=vec3(0,8.f,-16.f)*t;
                } else if (i<300) {
                    app.jump(1);
                    app.camera.eye+=xyz(mapPoint(1376.8f,860)-mapPoint(1376,853),.22f)*t;
                    app.camera.target+=vec3(-15.f,8.f,0)*t;
                } else {
                    app.camera={xyz(mapPoint(1354+t*9,996-t*3.3f),2.1f+t),
                                xyz(mapPoint(1380-4*t,960),8.f)};
                }
            } else app.tour((i-450)/900.f);
            frame(window,renderer,scene,app,w,h,0,false);
            auto rgb=pixels(w,h);
            char path[64];
            std::snprintf(path,sizeof(path),"frames/campus-%04d.jpg",i);
            ensure(stbi_write_jpg(path,w,h,3,rgb.data(),94)!=0,"Cannot export frames");
        }
    } else if (live) {
        glfwSetWindowSizeLimits(window,850,560,GLFW_DONT_CARE,GLFW_DONT_CARE);
        double last=glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            glfwGetFramebufferSize(window,&w,&h);
            if (w==0 || h==0) { glfwWaitEvents(); continue; }
            double now=glfwGetTime();
            app.day.advance(std::min(.25,now-last));
            frame(window,renderer,scene,app,w,h,std::min(.06f,float(now-last)),true);
            last=now;
            glfwSwapBuffers(window);
        }
    } else throw std::runtime_error("Expected --check, --map, --day or --frames");
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
}

int start(const std::string& mode) {
    try {
        ensure(glfwInit(),"GLFW initialization failed");
        run(mode);
        glfwTerminate();
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        std::ofstream("campus-error.log")<<e.what()<<'\n';
        glfwTerminate();
        return 1;
    }
}
}
int main(int argc,char** argv) {
#ifdef _WIN32
    wchar_t path[32768]{};
    GetModuleFileNameW(nullptr,path,32768);
    campus::assetRoot=std::filesystem::path(path).parent_path()/"assets";
#else
    campus::assetRoot=std::filesystem::canonical("/proc/self/exe").parent_path()/"assets";
#endif
    return campus::start(argc>1?argv[1]:"");
}
