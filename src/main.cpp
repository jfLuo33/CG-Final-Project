#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "campus.hpp"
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
    return glm::perspective(glm::radians(49.f),aspect,nearPlane,3500.f)*view;
}
void App::jump(int index) {
    preset=index;
    touring=false;
    selected=0;
    auto streetView=[&](vec2 position,vec2 look) {
        camera={xyz(position,2.25f),xyz(look,6.7f)};
    };
    switch (index) {
        case 1: streetView(mapPoint(1376,853),mapPoint(1383,914)); break;
        case 2: streetView(mapPoint(1252,911),mapPoint(1201,960)); break;
        case 3: streetView(mapPoint(1360,1123),mapPoint(1395,1155)); break;
        case 4: streetView(mapPoint(1495,1089),mapPoint(1428,1075)); break;
        case 5: camera={{-21,860,11},{-21,0,11},true}; break;
        default: camera={{-432,494,366},{22,0,34}}; break;
    }
}
void App::focus(const Building& b) {
    touring=false;
    preset=-1;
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
bool held(GLFWwindow* window,int key) { return glfwGetKey(window,key)==GLFW_PRESS; }
void input(GLFWwindow* window,App& app,const Scene& scene,float dt) {
    auto& io=ImGui::GetIO();
    if (io.WantCaptureKeyboard) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        if (app.selected) app.selected=0;
        else if (app.touring) app.jump(0);
        else glfwSetWindowShouldClose(window,1);
    }
    for (int k=0;k<=5;++k)
        if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_0+k))) app.jump(k);
    if (ImGui::IsKeyPressed(ImGuiKey_H)) app.showHud=!app.showHud;
    if (ImGui::IsKeyPressed(ImGuiKey_L)) app.lod=!app.lod;
    if (ImGui::IsKeyPressed(ImGuiKey_B)) app.shadows=!app.shadows;
    if (ImGui::IsKeyPressed(ImGuiKey_Space)) {
        if (app.touring) app.jump(0);
        else { app.touring=true; app.time=0; app.selected=0; }
    }
    if (app.touring) {
        app.time=std::fmod(app.time+dt,39.f);
        app.tour(app.time/39.f);
        wheel=0;
        return;
    }
    Camera& cam=app.camera;
    if (io.WantCaptureMouse) { wheel=0; return; }
    if (cam.plan) { wheel=0; return; }
    vec3 look=glm::normalize(cam.target-cam.eye);
    if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        float yaw=atan2f(look.z,look.x)+io.MouseDelta.x*.0045f;
        float pitch=glm::clamp(asinf(look.y)-io.MouseDelta.y*.0045f,-1.5f,1.5f);
        vec3 next={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)};
        if (app.preset==0) {
            pitch=glm::clamp(pitch,-1.48f,-.18f);
            vec3 orbit={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)};
            cam.eye=cam.target-orbit*glm::distance(cam.eye,cam.target);
        } else cam.target=cam.eye+next*10.f;
        look=glm::normalize(cam.target-cam.eye);
    }
    if (wheel!=0 && app.preset==0) {
        float radius=glm::clamp(glm::distance(cam.eye,cam.target)*expf(-wheel*.12f),90.f,1550.f);
        cam.eye=cam.target-look*radius;
        wheel=0;
    }
    auto motion=[&](int positive,int negative) {
        return float(held(window,positive))-float(held(window,negative));
    };
    vec3 forward=glm::normalize(vec3(look.x,0,look.z));
    vec3 up(0,1,0);
    vec3 delta=forward*motion(GLFW_KEY_W,GLFW_KEY_S)+glm::cross(forward,up)*motion(GLFW_KEY_D,GLFW_KEY_A)
              +up*motion(GLFW_KEY_E,GLFW_KEY_Q);
    float speed=(held(window,GLFW_KEY_LEFT_SHIFT)?3.f:1.f)*std::max(app.speed,cam.eye.y*.5f);
    vec3 pos=cam.eye+delta*dt*speed+forward*wheel*3.f;
    wheel=0;
    pos.y=glm::clamp(pos.y,1.8f,1250.f);
    if (pos.y<29 && !scene.clear(xz(pos),.65f)) {
        if (cam.eye.y>=29) pos.y=29;
        pos.x=cam.eye.x; pos.z=cam.eye.z;
    }
    cam.target+=pos-cam.eye;
    cam.eye=pos;
}

void frame(GLFWwindow* window,Renderer& renderer,Scene& scene,App& app,int w,int h,float dt,bool live) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    if (live) {
        input(window,app,scene,dt);
        auto& io=ImGui::GetIO();
        if (!io.WantCaptureMouse && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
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
    std::ofstream csv("benchmark.csv");
    csv<<"lod,width,height,frames,triangles,ms_per_frame\n";
    for (bool lod:{false,true}) {
        app.lod=lod;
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
    auto* window=glfwCreateWindow(1440,900,"East Campus | SYSU",nullptr,nullptr);
    ensure(window,"OpenGL 3.3 context unavailable");
    glfwMakeContextCurrent(window);
    glfwSwapInterval(live?1:0);
    ensure(gladLoadGL((GLADloadfunc)glfwGetProcAddress)!=0,"Failed to load GL");
    glfwSetScrollCallback(window,scroll);
    ImGui::CreateContext();
    initHud();
    ImGui_ImplGlfw_InitForOpenGL(window,true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    stbi_flip_vertically_on_write(1);
    Scene scene;
    Renderer renderer(scene);
    App app;
    app.jump(4);
    app.live=live;
    int w,h;
    glfwGetFramebufferSize(window,&w,&h);
    if (mode=="--check") runChecks(window,renderer,scene,app,w,h);
    else if (mode=="--frames") {
        std::filesystem::create_directories("frames");
        app.showHud=false;
        for (int i=0;i<1350;++i) {
            glfwPollEvents();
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
            frame(window,renderer,scene,app,w,h,std::min(.06f,float(now-last)),true);
            last=now;
            glfwSwapBuffers(window);
        }
    } else throw std::runtime_error("Expected --check or --frames");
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
