#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "campus.hpp"
#include "eastgate.hpp"
#include "export.hpp"
#include "viewpoints.hpp"
#include "fieldviews.hpp"
#include "atelier_views.hpp"
#include "geometry_audit.hpp"
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/gtc/matrix_transform.hpp>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#include "dcc.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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
    float nearPlane=glm::clamp(eye.y-40.f,.095f,170.f);
    return glm::perspective(glm::radians(verticalFov),aspect,nearPlane,3500.f)*view;
}
void App::jump(int index) {
    preset=index;
    station=-1; reverse=false;
    if(index==5 || index==6) mouseLook=false;
    if(index==0 || index==5 || index==6 || index==11 || index==17 || index==19) walking=false;
    if(index>=7 && index<=16) photoCursor=index;
    if(index>=18 && index<=21) detailCursor=index;
    touring=false;
    selected=0;
    if (study::active(index)) {
        walking=false;
        studyCursor=index-study::first;
        const auto& view=study::views[studyCursor];
        camera=view.camera();
        day.seek(view.minutes);
        day.drift=0;
        day.cover=view.cloud;
        day.running=false;
        return;
    }
    auto streetView=[&](vec2 position,vec2 look) {
        camera={xyz(position,walking?1.7f:2.25f),xyz(look,6.7f)};
    };
    auto height=[&](float y) {return walking?1.7f:y;};
    if (field::active(index)) {
        fieldCursor=index-field::first;
        const auto& v=field::views[fieldCursor];
        camera={xyz(v.position,height(v.eye)),xyz(v.aim,v.focus),false,v.fov};
        return;
    }
    if (edgeView(index)) {
        edgeCursor=index-edgeStart;
        const auto& v=edgeViews[edgeCursor];
        if(v.eye>3) walking=false;
        float y=walking?underpass::surface(v.position,v.eye)+1.70f:v.eye;
        camera={xyz(v.position,y),xyz(v.aim,v.focus),false,v.fov};
        return;
    }
    if (isSurvey(index)) {
        surveyCursor=index-surveyStart;
        const auto& v=surveyViews[surveyCursor];
        camera={xyz(mapPoint(v.eye.x,v.eye.y),height(1.66f)),xyz(mapPoint(v.aim.x,v.aim.y),v.targetHeight),false,v.fov};
        return;
    }
    // Street-level reference views. P cycles across them without touching the photo files.
    if (index>=7 && index<=16) {
        struct View {vec2 eye,aim; float height,focus,fov;};
        static const View locations[]={
            {{1479.35f,988.5f},{1488,987.9f},1.74f,8.2f,78.f},
            {{1414,1083},{1414,1064},1.65f,7.67f,48.f},
            {{1319.46f,981.75f},{1332.44f,976.9f},1.72f,7.84f,54.f},
            {{1484.2f,988.9f},{1474,990},1.7f,8.7f,79.f},
            {{1492,986},{1513,987},11.4f,9.15f,68.f},
            {{1452,1013.6f},{1450,1023},1.62f,2.42f,53.f},
            {{1427.4f,1046},{1418,1038},1.67f,6.45f,57.f},
            {{1381,990},{1391,1005},1.8f,6.75f,51.f},
            {{1390,982},{1398,960},1.65f,5.1f,50.f},
            {{1451.8f,1100},{1429,1094},1.7f,3.7f,56.f}
        };
        auto v=locations[index-7];
        camera={xyz(mapPoint(v.eye.x,v.eye.y),height(v.height)),xyz(mapPoint(v.aim.x,v.aim.y),v.focus),false,v.fov};
        return;
    }
    if (index==21) {
        camera={xyz(mapPoint(1452.9f,1100.6f),height(1.69f)),xyz(mapPoint(1443.3f,1107),2.64f),false,51.f};
        return;
    }
    if (index==18) {
        camera={xyz(mapPoint(1428.8f,1036.1f),height(1.68f)),xyz(mapPoint(1418,1038),6.91f),false,58.f};
        return;
    }
    if (index==19) {
        vec2 u=direction(glm::radians(-5.f)),v=side(u),c=mapPoint(1508,986);
        camera={xyz(c-u*18.f+v*4.3f,11.25f),xyz(c-u*9.f-v*5.4f,9.2f),false,64.f};
        return;
    }
    if (index==20) {
        camera={xyz(mapPoint(1440.6f,1094),height(1.39f)),xyz(mapPoint(1433,1095.8f),2.14f),false,62.f};
        return;
    }
    if (index==17) {
        camera={xyz(mapPoint(1495,1089),12.f),xyz(mapPoint(1428,1086),14.f),false,48.f};
        return;
    }
    switch (index) {
        case 1: streetView(mapPoint(1376,853),mapPoint(1383,914)); break;
        case 2: streetView(mapPoint(1252,911),mapPoint(1201,960)); break;
        case 3: streetView(mapPoint(1366,1130),mapPoint(1388,1162)); break;
        case 4: streetView(mapPoint(1495,1089),mapPoint(1428,1075)); break;
        case 6: showHud=true; [[fallthrough]];
        case 5: camera={{-21,860,11},{-21,0,11},true}; break;
        default: camera={{-432,494,366},{22,0,34}}; break;
    }
}
void App::toggleWalk() {
    if(walking) { walking=false; return; }
    // Starting on the plan or outside the campus should not drop the user into empty space.
    if(camera.plan || camera.eye.y>45.f) jump(4);
    touring=false;
    vec3 look=glm::normalize(camera.target-camera.eye);
    camera.eye.y=walkingSurface(xz(camera.eye),camera.eye.y)+1.70f;
    camera.target=camera.eye+look*10.f;
    walking=true;
}
void App::toggleLook() {
    if(camera.plan) jump(4);
    mouseLook=!mouseLook;
    touring=false;
}
void App::focus(const Building& b) {
    walking=false;
    touring=false;
    preset=-1;
    station=-1;
    if(b.kind=="hall") {
        camera=study::views[b.id=="M11"?0:5].camera();
        return;
    }
    float d=std::max(b.width,b.depth);
    camera={xyz(b.point(-.42f*d,1.08f*d),d*.5f+13),xyz(b.center,9)};
}
#include "dining_paths.inl"
static vec3 walkNode(vec3 v) { return xyz(mapPoint(v.x,v.y),v.z+1.7f); }
// Keep the camera on the checked centreline. Smooth the gaze, never cut a corner.
static void passageCamera(App& app,float dt) {
    const auto& path=walks.at(app.passage-1);
    auto sample=[&](float distance) {
        vec3 p=walkNode(path.front());
        for(size_t i=1;i<path.size();++i) {
            vec3 q=walkNode(path[i]);
            float len=glm::length(q-p);
            if(distance<=len)return glm::mix(p,q,distance/len);
            distance-=len; p=q;
        }
        return p;
    };
    app.time+=dt*2.58f;
    vec3 eye=sample(app.time),ahead=sample(app.time+1.74f),prev=sample(app.time-.99f);
    vec3 look=ahead-prev;
    if(glm::length(look)>.001f) {
        look.y=look.y*.70f-.062f*glm::length(look);
        app.camera={eye,eye+glm::normalize(look),false,70};
    }
    if(glm::distance(eye,walkNode(path.back()))<.005f) {app.touring=false;app.walking=true;}
}
void App::tour(float phase) {
    walking=false;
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
// Use GLFW's virtual pointer while captured, independent of ImGui's hover state.
// A click is committed only on release. Dragging across a panel keeps the original owner.
struct Pointer {
    vec2 last{},origin{};
    bool left=false,drag=false,right=false,pick=false;
    void cancel() { left=drag=right=pick=false; }
    bool captured(bool locked) const { return locked || right || drag; }
    vec2 track(vec2 pos,bool locked,bool allow,bool plan,bool leftStart,bool leftHeld,
               bool rightStart,bool rightHeld) {
        vec2 delta=pos-last;
        last=pos;
        pick=false;
        if(locked) {cancel();return delta;}
        if(right) {
            right=rightHeld;
            return right?delta:vec2(0);
        }
        if(left) {
            vec2 total=pos-origin;
            bool wasDrag=drag;
            if(glm::dot(total,total)>=16.f) drag=true;
            vec2 move=(drag && !plan)?(wasDrag?delta:total):vec2(0);
            if(!leftHeld) {
                pick=!drag && allow;
                left=drag=false;
            }
            return move;
        }
        if(allow && rightStart && !plan) right=true;
        else if(allow && leftStart) {left=true;origin=pos;}
        return vec2(0);
    }
};
Pointer pointer;
vec2 cursorPosition(GLFWwindow* w) {
    double x,y;
    glfwGetCursorPos(w,&x,&y);
    return {float(x),float(y)};
}
void syncCapture(GLFWwindow* w,bool locked) {
    int mode=pointer.captured(locked)?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL;
    if(glfwGetInputMode(w,GLFW_CURSOR)==mode) return;
    glfwSetInputMode(w,GLFW_CURSOR,mode);
    // Switching modes on Windows restores/warps the cursor. Do not turn with this delta.
    pointer.last=cursorPosition(w);
}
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
    if(app.touring && app.passage) app.walking=true;
    app.touring=false;
    app.station=-1;
    app.preset=-1;
    vec3 look=glm::normalize(cam.target-cam.eye);
    float yaw=atan2f(look.z,look.x)+turn.x;
    float pitch=glm::clamp(asinf(glm::clamp(look.y,-1.f,1.f))-turn.y,-1.54f,1.54f);
    look={cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch)};
    vec3 up(0,1,0),right=glm::normalize(glm::cross(look,up));
    if(motion.y!=0) app.walking=false;
    vec3 forward=app.walking?vec3(cosf(yaw),0,sinf(yaw)):look;
    float speed=app.walking?2.35f:glm::clamp(cam.eye.y*.53f,app.speed,135.f);
    if (held(GLFW_KEY_LEFT_SHIFT)||held(GLFW_KEY_RIGHT_SHIFT)) speed*=4.f;
    if (held(GLFW_KEY_LEFT_CONTROL)||held(GLFW_KEY_RIGHT_CONTROL)) speed*=.22f;
    vec3 delta=right*motion.x+up*motion.y+forward*motion.z;
    cam.eye+=delta/std::max(1.f,glm::length(delta))*speed*dt+forward*(scrollAmount*speed*.35f);
    float ground=app.walking?walkingSurface(xz(cam.eye),cam.eye.y):underpass::surface(xz(cam.eye),cam.eye.y);
    cam.eye.y=app.walking?ground+1.70f:glm::clamp(cam.eye.y,ground+.4f,1250.f);
    cam.target=cam.eye+look*10.f;
}
void input(GLFWwindow* window,App& app,float dt,vec2 cursor,bool focused,bool captured) {
    auto& io=ImGui::GetIO();
    float amount=wheel;
    wheel=0;
    pointer.pick=false;
    if (!focused) { app.mouseLook=false; pointer.cancel(); return; }
    bool keys=app.mouseLook || !io.WantCaptureKeyboard;
    auto pressed=[&](ImGuiKey k){return keys && ImGui::IsKeyPressed(k,false);};
    if (pressed(ImGuiKey_Escape)) {
        if (app.mouseLook || pointer.left || pointer.right) {app.mouseLook=false; pointer.cancel();}
        else if (app.selected) app.selected=0;
        else if (app.touring) app.jump(0);
        else if (app.station>=0) app.jump(6);
        else if (app.preset==6) app.jump(4);
        else glfwSetWindowShouldClose(window,1);
        return;
    }
    if(pressed(ImGuiKey_Enter)) {
        app.passage=app.passage%int(walks.size())+1;
        app.time=0; app.touring=true; app.walking=false; app.mouseLook=false;
        app.preset=-1; app.selected=0; app.station=-1;
        app.day.seek(765);app.day.running=false;pointer.cancel();
    }
    if (pressed(ImGuiKey_N)) app.jump(field::cycle(app.fieldCursor,io.KeyShift?-1:1));
    if (pressed(ImGuiKey_Z)) app.jump(study::clubCycle(app.studyCursor,io.KeyShift?-1:1));
    if (pressed(ImGuiKey_M)) app.jump(study::fieldCycle(app.studyCursor,io.KeyShift?-1:1));
    if (pressed(ImGuiKey_J)) app.jump(study::cycle(app.studyCursor,io.KeyShift?-1:1));
    if (pressed(ImGuiKey_X)) app.jump(nextEdge(app.edgeCursor));
    if (pressed(ImGuiKey_V)) app.jump(nextSurvey(app.surveyCursor));
    if (pressed(ImGuiKey_C)) app.jump(app.detailCursor>=18 && app.detailCursor<21?app.detailCursor+1:18);
    if (pressed(ImGuiKey_Y)) app.jump(17);
    if (pressed(ImGuiKey_T)) app.day.running=!app.day.running;
    if (pressed(ImGuiKey_LeftBracket)) app.day.seek(app.day.minutes-30.);
    if (pressed(ImGuiKey_RightBracket)) app.day.seek(app.day.minutes+30.);
    if (pressed(ImGuiKey_P)) app.jump(app.photoCursor>=7 && app.photoCursor<16?app.photoCursor+1:7);
    for (int k=0;k<=9;++k)
        if (pressed(ImGuiKey(ImGuiKey_0+k))) app.jump(k);
    if (pressed(ImGuiKey_H)) app.showHud=!app.showHud;
    if (pressed(ImGuiKey_B)) app.shadows=!app.shadows;
    if (pressed(ImGuiKey_L)) app.lod=!app.lod;
    if (pressed(ImGuiKey_R) && app.station>=0 && viewpoints[app.station].reverse)
        enterViewpoint(app,app.station,!app.reverse);
    if (pressed(ImGuiKey_Space)) {
        if (app.touring) app.jump(0);
        else { app.passage=0; app.touring=true; app.time=0; app.selected=0; app.station=-1; app.mouseLook=false; }
    }
    if (pressed(ImGuiKey_F)) {pointer.cancel(); app.toggleLook();}
    if (pressed(ImGuiKey_G)) app.toggleWalk();
    if(app.touring && app.passage) passageCamera(app,dt);
    else if (app.touring) {
        app.time=std::fmod(app.time+dt,39.f);
        app.tour(app.time/39.f);
    }
    if(app.camera.plan && pointer.right) pointer.cancel();
    vec2 movement=pointer.track(cursor,app.mouseLook,!io.WantCaptureMouse && app.preset!=6,
        app.camera.plan,ImGui::IsMouseClicked(ImGuiMouseButton_Left),ImGui::IsMouseDown(ImGuiMouseButton_Left),
        ImGui::IsMouseClicked(ImGuiMouseButton_Right),ImGui::IsMouseDown(ImGuiMouseButton_Right));
    // Ignore a delta while entering persistent look with a normal desktop cursor.
    if(app.mouseLook && !captured) movement=vec2(0);
    fly(app,[&](int key){return keys && glfwGetKey(window,key)==GLFW_PRESS;},dt,movement,
        (io.WantCaptureMouse && !app.mouseLook) ? 0.f : amount);
}

void frame(GLFWwindow* window,Renderer& renderer,Scene& scene,App& app,int w,int h,float dt,bool live) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    if (app.exporting) {
        float dpi=app.preset!=6 && app.showHud?w/1440.f:1.f;
        ImGui::GetIO().DisplaySize={w/dpi,h/dpi};
        ImGui::GetIO().DisplayFramebufferScale={dpi,dpi};
    }
    ImGui::NewFrame();
    if (live) {
        input(window,app,dt,cursorPosition(window),glfwGetWindowAttrib(window,GLFW_FOCUSED)!=0,
              glfwGetInputMode(window,GLFW_CURSOR)==GLFW_CURSOR_DISABLED);
        auto& io=ImGui::GetIO();
        if (pointer.pick && !app.mouseLook && (app.preset!=6 || app.touring))
            app.selected=renderer.pick(scene,app,w,h,int(io.MousePos.x*w/io.DisplaySize.x),
                                      int(io.MousePos.y*h/io.DisplaySize.y));
    }
    renderer.render(scene,app,w,h);
    if (app.showHud) drawHud(scene,app);
    if(live) syncCapture(window,app.mouseLook);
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
// Renderer uploads the mesh and releases the CPU copy in its constructor.
size_t checkMesh(const Scene& scene) {
    ensure(!scene.vertices.empty() && scene.vertices.size()%3==0,"Incomplete triangle");
    audit::hallMesh(scene);
    audit::writePlan(scene);
    for(const auto& v:scene.vertices) {
        if(!std::isfinite(glm::dot(v.pos,v.pos)) || !std::isfinite(glm::dot(v.normal,v.normal)) ||
           !std::isfinite(glm::dot(v.color,v.color)) || !std::isfinite(glm::dot(v.uv,v.uv)) ||
           !(v.material>=Plain && v.material<MaterialCount && std::floor(v.material)==v.material)) {
            char detail[256];
            std::snprintf(detail,sizeof(detail)," pos=(%g,%g,%g) n=(%g,%g,%g) col=(%g,%g,%g) mat=%g",
                v.pos.x,v.pos.y,v.pos.z,v.normal.x,v.normal.y,v.normal.z,v.color.x,v.color.y,v.color.z,v.material);
            throw std::runtime_error("Invalid vertex or material at "+std::to_string(&v-scene.vertices.data())+detail);
        }
    }
    return scene.vertices.size()/3;
}
void runChecks(GLFWwindow* window,Renderer& renderer,Scene& scene,App& app,int w,int h,size_t checkedTriangles) {
    std::ofstream report("check.txt");
    report<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)<<"\n";
    report<<scene.buildings.size()<<" numbered buildings, "<<scene.trees<<" trees in residential area\n";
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
    report<<audit::footprintGaps(scene)<<" pairwise plan footprint clearances PASS\n";
    report<<checkedTriangles<<" stored triangles, finite vertex attributes and material IDs PASS\n";
    report<<renderer.uploadedVertices<<" indexed vertices, "<<renderer.geometryBytes
          <<" bytes (VBO + EBO), original vertex stream "<<checkedTriangles*3*sizeof(Vertex)<<" bytes\n";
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
    Pointer gesture;
    auto drag=[&](float x,float y,bool lc,bool lh,bool rc=false,bool rh=false,bool allow=true) {
        return gesture.track({x,y},false,allow,false,lc,lh,rc,rh);
    };
    drag(100,130,true,true);
    drag(101,131,false,false);
    ensure(gesture.pick,"Short click did not pick");
    drag(100,100,true,true);
    auto delta=drag(165,75,false,true);
    ensure(gesture.captured(false) && delta==vec2(65,-25),"Left drag did not turn");
    drag(165,75,false,false);
    ensure(!gesture.pick && !gesture.captured(false),"Drag picked a building");
    drag(40,25,false,false,true,true);
    ensure(gesture.captured(false) && drag(9,13,false,false,false,true,false)==vec2(-31,-12),"Right drag lost");
    drag(9,13,false,false);
    ensure(!gesture.captured(false),"Drag did not release");
    drag(42,31,true,true,false,false,false);
    ensure(!gesture.left && !gesture.pick,"HUD click stolen");
    testFlight.jump(4);
    testFlight.toggleLook();
    for(int v:{surveyStart,18,7,17,1,4,surveyStart+2}) {
        testFlight.jump(v);
        ensure(testFlight.mouseLook,"3D preset dropped lock");
    }
    testFlight.toggleWalk();
    vec3 from=testFlight.camera.eye;
    fly(testFlight,[](int k){return k==GLFW_KEY_UP;},.05f,vec2(91,-396),1.f);
    ensure(testFlight.walking && testFlight.camera.eye.y==from.y &&
        glm::distance(testFlight.camera.eye,from)>.8f,"Walk height/pitch failed");
    ensure(step(GLFW_KEY_E).y>.39f && !testFlight.walking,"Walk to flight failed");
    testFlight.jump(5);
    ensure(!testFlight.mouseLook,"Map must release cursor");
    report<<"Click vs drag, left/right tracking, UI exclusion, persistent look, map release, level walk PASS\n";
    // Feed ImGui button and key events through the real input dispatcher.
    // The hidden test window never captures the OS cursor or takes focus.
    {
        auto& io=ImGui::GetIO();
        auto oldTrickle=io.ConfigInputTrickleEventQueue;
        io.ConfigInputTrickleEventQueue=false;
        App simulation;
        simulation.jump(4);
        auto sample=[&](float x,float y,bool focused=true) {
            bool captured=pointer.captured(simulation.mouseLook);
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            io.AddMousePosEvent(x,y);
            ImGui::NewFrame();
            input(window,simulation,.016f,{x,y},focused,captured);
            ImGui::EndFrame();
        };
        auto heading=[&](){return glm::normalize(simulation.camera.target-simulation.camera.eye);};
        for(int button:{0,1}) {
            auto old=heading();
            io.AddMouseButtonEvent(button,true);
            sample(420,240);
            sample(558,181);
            io.AddMouseButtonEvent(button,false);
            sample(558,181);
            ensure(glm::distance(heading(),old)>.35f && !pointer.pick && !pointer.captured(false),
                   "Mouse event did not rotate camera");
        }
        auto tap=[&](ImGuiKey key) {
            io.AddKeyEvent(key,true);
            sample(400,260);
            io.AddKeyEvent(key,false);
            sample(400,260);
        };
        tap(ImGuiKey_F);
        tap(ImGuiKey_V);
        ensure(simulation.mouseLook && simulation.preset==surveyStart,"F/V binding");
        auto old=heading();
        sample(540,210);
        ensure(glm::distance(heading(),old)>.37f,"Locked pointer did not turn");
        tap(ImGuiKey_G);
        ensure(simulation.walking,"G binding");
        tap(ImGuiKey_V);
        ensure(simulation.mouseLook && simulation.walking && simulation.preset==surveyStart+1 &&
               simulation.camera.eye.y==1.70f,"Locked walk across V");
        tap(ImGuiKey_X);
        ensure(simulation.mouseLook && simulation.walking && simulation.preset==edgeStart &&
               simulation.camera.eye.y<-2.9f,"Locked walk across X");
        tap(ImGuiKey_X);
        ensure(simulation.walking && simulation.preset==edgeStart+1 && simulation.camera.eye.y==1.70f,
               "Walk on bridge after X");
        tap(ImGuiKey_N);
        ensure(simulation.mouseLook && simulation.walking && simulation.preset==field::first &&
               simulation.camera.eye.y==1.70f,"Locked walk across N");
        tap(ImGuiKey_J);
        ensure(simulation.preset==study::first && !simulation.walking && !simulation.day.running,
               "Architecture shortcut did not select the first view");
        io.AddKeyEvent(ImGuiMod_Shift,true);
        tap(ImGuiKey_J);
        ensure(simulation.studyCursor==int(study::views.size())-1,"Shift+J reverse wrap");
        io.AddKeyEvent(ImGuiMod_Shift,false);
        sample(400,260);
        tap(ImGuiKey_J);
        ensure(simulation.preset==study::first,"J forward wrap");
        tap(ImGuiKey_M);
        ensure(simulation.studyCursor==study::fieldStart,"M start");
        io.AddKeyEvent(ImGuiMod_Shift,true);
        tap(ImGuiKey_M);
        ensure(simulation.studyCursor==study::clubStart-1,"Shift+M wrap");
        io.AddKeyEvent(ImGuiMod_Shift,false);
        sample(400,260);
        tap(ImGuiKey_M);
        ensure(simulation.studyCursor==study::fieldStart,"M forward wrap");
        tap(ImGuiKey_Z);
        ensure(simulation.studyCursor==study::clubStart,"Z entry");
        io.AddKeyEvent(ImGuiMod_Shift,true);
        tap(ImGuiKey_Z);
        ensure(simulation.studyCursor==study::aisleStart-1,"Shift+Z wrap");
        io.AddKeyEvent(ImGuiMod_Shift,false);
        sample(400,260);
        tap(ImGuiKey_Z);
        ensure(simulation.studyCursor==study::clubStart,"Z wrap");
        tap(ImGuiKey_H);
        ensure(!simulation.showHud,"Clean view shortcut");
        tap(ImGuiKey_T);
        ensure(simulation.day.running,"Clock resume shortcut");
        tap(ImGuiKey_Escape);
        ensure(!simulation.mouseLook,"ESC binding");
        tap(ImGuiKey_F);
        sample(400,260,false);
        ensure(!simulation.mouseLook && !pointer.captured(false),"Focus-loss release failed");
        for(int i=1;i<=int(walks.size());i++) {
            tap(ImGuiKey_Enter);
            ensure(simulation.touring && simulation.passage==i,"Dining walk hotkey");
            for(int tick=0;tick<9000 && simulation.touring;tick++){
                const auto prev=simulation.camera.eye;
                passageCamera(simulation,1.f/60);
                ensure(glm::distance(prev,simulation.camera.eye)<.046f &&
                       glm::distance(simulation.camera.eye,simulation.camera.target)>.97f,
                       "Dining walk camera jump or invalid view");
            }
            ensure(simulation.walking && !simulation.touring &&
                   glm::distance(simulation.camera.eye,walkNode(walks[i-1].back()))<.01f,
                   "Dining walk arrival");
        }
        tap(ImGuiKey_Enter);
        ensure(simulation.passage==1 && simulation.touring,"Dining walk wrap");
        tap(ImGuiKey_G);
        ensure(simulation.walking && !simulation.touring,"Dining walk takeover");
        report<<"Enter tours, uninterrupted camera movement, arrival, wrap and walking takeover PASS\n";
        io.ConfigInputTrickleEventQueue=oldTrickle;
        pointer=Pointer{};
        report<<"ImGui input: both drag buttons, F/V, locked rotation, G/V/X/N, J, Shift+J, M, Shift+M, Z, Shift+Z, H, T, Esc and focus loss PASS\n";
    }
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
    {
        App visit;
        visit.live=false;
        std::ofstream table("architecture.csv");
        table<<"shot,view,hall,hall_pixels,all_pixels,centre_id\n";
        for(size_t i=0;i<study::views.size();++i) {
            visit.jump(study::cycle(visit.studyCursor));
            const auto& view=study::views[i];
            ensure(visit.studyCursor==int(i) && visit.day.minutes==view.minutes &&
                   !visit.day.running && glm::length(visit.camera.eye-view.camera().eye)<.001f &&
                   glm::distance(visit.camera.eye,visit.camera.target)>1.f,"Architecture camera setup");
            const unsigned hall=(i<4 || (i>=26 && i<=30) || (i>=47 && i<53))?11:(i<=8 || i==19 || i==24 || i==25 || (i>=study::clubStart && i<58))?32:0;
            int centre=renderer.pick(scene,visit,w,h,w/2,h/2);
            int count=0;
            if(hall) {
                glBindFramebuffer(GL_FRAMEBUFFER,renderer.idFbo);
                glReadPixels(0,0,w,h,GL_RED_INTEGER,GL_UNSIGNED_INT,ids.data());
                glBindFramebuffer(GL_FRAMEBUFFER,0);
                count=int(std::count(ids.begin(),ids.end(),hall));
                ensure(count>w*h/5 && centre==int(hall),"Hall visibility at "+std::string(view.file));
            }
            table<<i+1<<','<<view.file<<','<<(hall?scene.buildings.at(hall-1).id:"")<<','
                 <<count<<','<<w*h<<','<<centre<<'\n';
        }
        for(int i=20;i<int(study::views.size());++i) {
            if(i==31 || i==32 || study::views[i].height>45.f)continue;
            visit.jump(study::first+i);
            float before=visit.camera.eye.y;
            visit.toggleWalk();
            ensure(fabsf(before-visit.camera.eye.y)<.04f,"Indoor walk: "+std::string(study::views[i].file));
        }
        const auto mBase=mapPoint(1335.5f,976.5f);
        const auto right=glm::normalize(vec2(7,13));
        float y=1.7f;
        auto walk=[&](float x,float depth) {
            float next=walkingSurface(mBase+x*right-depth*side(right),y)+1.7f;
            ensure(fabsf(next-y)<.19f,"Abrupt dining stair");
            y=next;
        };
        for(int i=-120;i<=20;++i) walk(-3.32f,i*.1f);
        ensure(fabsf(y-6.25f)<.01f,"SW stair arrival");
        for(int i=20;i<=240;++i) walk(7,i*.1f);
        for(int i=240;i>=174;--i) walk(9,i*.1f);
        ensure(fabsf(y-10.78f)<.01f,"Dining stair arrival");
        for(int i=174;i<=240;++i) walk(9,i*.1f);
        for(int i=240;i>=20;--i) walk(7,i*.1f);
        ensure(fabsf(y-6.25f)<.01f,"Dining stair descent");
        report<<"M11 approach, upper stair ascent and descent PASS\n";
        auto traceZ=[&](vec2 origin,vec2 u,std::initializer_list<vec3> path) {
            auto previous=*path.begin();
            float h=previous.z;
            for(auto dest:path) {
                int steps=1+int(glm::length(vec2(dest-previous))*10);
                for(int k=1;k<=steps;k++) {
                    vec3 q=glm::mix(previous,dest,float(k)/steps);
                    float next=walkingSurface(origin+u*q.x-side(u)*q.y,h+1.7f);
                    ensure(fabsf(h-next)<.18f,"Z11 stair discontinuity "+std::to_string(q.x)+","+std::to_string(q.y)+" from "+std::to_string(h)+" to "+std::to_string(next));
                    h=next;
                }
                ensure(fabsf(h-dest.z)<.03f,"Z11 landing elevation "+std::to_string(dest.x)+","+std::to_string(dest.y)+" expected "+std::to_string(dest.z)+" got "+std::to_string(h));
                previous=dest;
            }
        };
        traceZ(mapPoint(1418,1031.5f),glm::normalize(vec2(-4,-63)),
               {{-2,-.55f,.098f},{-2,2.63f,.944f},{13.87f,2.63f,5.12f},{13.87f,8,5.12f},
                {13.87f,2.63f,5.12f},{26,2.63f,9.52f},{26,6,9.52f},{0,6,9.52f},{0,31,9.52f},
                {0,6,9.52f},{26,6,9.52f},{26,2.63f,9.52f},{-2,2.63f,.944f}});
        traceZ(mapPoint(1391,1005),glm::normalize(vec2(-3,1)),
               {{-12,0,.55f},{-12,4.3f,2.835f},{-10,4.3f,2.835f},{-10,0,5.12f},
                {-12,0,5.12f},{-12,4.3f,7.32f},{-10,4.3f,7.32f},{-10,0,9.52f},
                {1.67f,0,9.52f},{1.67f,15,9.52f},{1.67f,0,9.52f},{-10,0,9.52f},
                {-10,4.3f,7.32f},{-12,4.3f,7.32f},{-12,0,5.12f},{-10,0,5.12f},
                {-10,4.3f,2.835f},{-12,4.3f,2.835f},{-12,0,.55f},{1.67f,0,.55f},{1.67f,15,.944f}});
        report<<"Z11 east stair, north return stair, 2F and 3F arrivals, hall and descent PASS\n";
        report<<"31 courtyard, gallery and dining floor heights PASS\n";
        for(const auto& path:walks) for(bool reverse:{false,true}) {
            auto at=[&](size_t i){return walkNode(path[reverse?path.size()-1-i:i]);};
            float eye=at(0).y;
            for(size_t j=1;j<path.size();++j) {
                vec3 a=at(j-1),b=at(j);
                int steps=1+int(glm::distance(a,b)*16);
                for(int k=0;k<=steps;k++) {
                    vec3 p=glm::mix(a,b,float(k)/steps);
                    float y=walkingSurface(xz(p),eye)+1.7f;
                    ensure(fabsf(p.y-y)<.086f && fabsf(y-eye)<.13f,"Passage step at "+std::to_string(p.x)+","+std::to_string(p.z)+" expected "+std::to_string(p.y)+" got "+std::to_string(y));
                    eye=y;
                }
            }
        }
        report<<"Five through routes in both directions, floor height every 6.25 cm PASS\n";
        ensure(bool(table.flush()),"Cannot save architecture.csv");
        report<<study::views.size()<<" architecture cameras and 42 dining hall centre picks PASS\n";
    }
    {
        // East Gate unified height field (round 5): the gate sits on the Mingde
        // east fence, 17.3 m north of the elbow C, and faces east (+z); a 22 m
        // inner ramp climbs from the campus to the 10 m terrace, and a 3.2 m
        // outer apron (1:4) drops onto the Mingde Road pavement.
        using namespace eastgate;
        const float gx=gateX;
        const float gz=gateZ(gx); // fence line at the gate axis
        ensure(std::abs(heightL(gx,gz+platIn)-rise)<1e-4f,"East Gate platform height");
        ensure(std::abs(heightL(gx,gz+platIn)-heightL(gx,gz+toeS)-rise)<1e-3f,
               "East Gate inner ramp drop");
        ensure(std::abs(gradeZ(gx,gz+(toeS+platIn)*.5f)-rise/(platIn-toeS))<.002f,
               "East Gate inner ramp gradient");
        // Outer apron: 1:4 drop over 3.2 m straight east of the gate.
        ensure(std::abs(heightL(gx,gz)-heightL(gx,gz+rampOut)-rise)<1e-3f,
               "East Gate outer apron drop");
        ensure(std::abs(gradeX(gx,gz+rampOut*.5f)-rise/rampOut)<.002f,
               "East Gate outer apron 1:4");
        // Walking line from the campus toe through the gate out to the road.
        float maxSlope=0.f, prev=height(world(gx,gz+toeS-2.f));
        for(float s=toeS-2.f;s<=rampOut+.01f;s+=.05f) {
            float h=height(world(gx,gz+s));
            ensure(std::abs(h-prev)<.02f,"East Gate walking line discontinuity at s="+std::to_string(s));
            prev=h;
            maxSlope=std::max(maxSlope,gradeZ(gx,gz+s));
        }
        ensure(maxSlope<=.2501f,"East Gate slope exceeds 25 percent: "+std::to_string(maxSlope));
        ensure(std::abs(heightL(gx,gz+platIn)-rise)<1e-4f &&
               std::abs(heightL(gx,gz-.2f)-rise)<1e-4f,
               "East Gate terrace plateau ends at the fence line");
        // Outer apron walking line from the gateway east onto the pavement.
        prev=height(world(gx,gz));
        for(float s=0.f;s<=rampOut+.01f;s+=.05f) {
            float h=height(world(gx,gz+s));
            ensure(std::abs(h-prev)<.06f,"East Gate apron discontinuity at s="+std::to_string(s));
            prev=h;
        }
        // The fence elbow C is back on level ground; the terrace fades at both
        // x ends and at the inner toe / outer apron ends.
        ensure(std::abs(height(world(-49.27f,-16.48f)))<1e-4f,"East Gate elbow C cleared");
        ensure(std::abs(heightL(sideL-sideFade-1.f,gz))<1e-4f &&
               std::abs(heightL(sideR+sideFade+1.f,gz))<1e-4f,
               "East Gate height field should fade out at the sides");
        ensure(std::abs(height(world(gx,gz+toeS-1.f)))<1e-4f &&
               std::abs(height(world(gx,gz+rampOut+1.f)))<1e-4f,
               "East Gate height field should fade out at both platform ends");
        for(const auto& tree:scene.canopies) {
            vec2 p(tree); // canopy stores (world x, world z, height)
            if(!inDistrict(p)) continue;
            // The east grass bank outside the far pavement keeps its surveyed trees;
            // every paved or carriageway strip must stay clear.
            vec2 q=local(p);
            bool eastBank=q.x>-338.f && q.x<6.f && q.y>eastFenceZ(q.x)+17.4f;
            ensure(eastBank,"Tree on rebuilt East Gate hardscape at "+std::to_string(q.x)+","+std::to_string(q.y));
        }
        ensure(inDistrict(world(-10.f,60.f)) && inDistrict(world(-42.f,-15.f)) &&
               inDistrict(world(30.f,60.f)) &&
               !inDistrict(world(-54.f,90.f)) && !inDistrict(world(120.f,60.f)),
               "East Gate district bounds");
        report<<"East Gate 0.80 m east-facing terrace, 22 m inner ramp, 3.2 m outer apron (1:4), full-depth GOGO massing and tree clearance PASS\n";
        report<<study::views.size()<<" architecture cameras including East Gate front, inner ramp, north fence, east road, Mingde fence, GOGO car park and full GOGO aerial PASS\n";
    }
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
    for(int i=18;i<=20;++i) {
        app.jump(i);
        shot(i==18?"porch.png":i==19?"gallery.png":"garden-path.png");
    }
    app.jump(21);
    shot("bike-path.png");
    {
        scene.checkStreets();
        report<<scene.roads.size()<<" roads, 30 rectangular footprints, both hall outlines and exit tree clearance PASS\n";
        auto prev=app;
        app.day.seek(967);
        app.day.cover=.88f;
        for(const auto& v:surveyViews) {
            app.jump(nextSurvey(app.surveyCursor));
            auto from=xz(app.camera.eye);
            ensure(scene.clear(from,.32f),"Survey camera clips a building at "+std::to_string(v.second));
            ensure(glm::length(from-mapPoint(v.eye.x,v.eye.y))<.001f,"Survey ordering");
            auto rgb=shot(("survey-"+std::to_string(v.second)+".png").c_str());
            auto range=std::minmax_element(rgb.begin(),rgb.end());
            ensure(*range.second-*range.first>80,"Survey view has low contrast");
            if(v.second==232) {
                app.showHud=true;
                shot("survey-hud.png");
                app.showHud=false;
            }
            fly(app,[](int k){return k==GLFW_KEY_UP;},.05f,vec2(0),0);
            ensure(glm::distance(from,xz(app.camera.eye))>.2f,"Survey flight takeover");
        }
        ensure(nextSurvey(app.surveyCursor)==surveyStart,"Survey wrap");
        report<<surveyViews.size()<<" video views, free flight and wrap PASS\n";
        app=prev;
    }
    {
        auto prev=app;
        app.day.seek(635);
        app.day.cover=.77f;
        for(int i=0;i<int(field::views.size());++i) {
            app.jump(field::cycle(app.fieldCursor));
            auto pos=xz(app.camera.eye);
            ensure(scene.clear(pos,.25f),"Blocked field view "+std::to_string(i+1));
            ensure(glm::distance(pos,field::views[i].position)<.001f,"Field order");
            auto rgb=shot(("field-"+std::to_string(i+1)+".png").c_str());
            auto range=std::minmax_element(rgb.begin(),rgb.end());
            ensure(*range.second-*range.first>80,"Field view has low contrast");
            fly(app,[](int k){return k==GLFW_KEY_UP;},.05f,vec2(0),0);
            ensure(glm::distance(pos,xz(app.camera.eye))>.2f,"Field takeover");
        }
        ensure(field::cycle(app.fieldCursor)==field::first &&
               field::cycle(0,-1)==field::first+app.fieldCursor &&
               field::cycle(-1,-1)==field::first+app.fieldCursor,"Field wrap");
        app.jump(field::first+1);
        app.showHud=true;
        shot("field-hud.png");
        app.showHud=false;
        app.day.seek(1150);
        shot("field-night.png");
        report<<field::views.size()<<" field views, clearance, contrast, flight and both wraps PASS\n";
        app=prev;
    }
    app.jump(18);
    app.day.seek(565);
    shot("east-morning.png");
    app.jump(19);
    app.day.seek(695);
    shot("court-day.png");
    app.jump(20);
    app.day.seek(940);
    app.day.cover=0;
    auto calm=shot("lawn.png");
    app.day.drift=.09;
    frame(window,renderer,scene,app,w,h,0,false);
    auto gust=pixels(w,h);
    int movedLeaves=0;
    for(size_t i=0;i<gust.size()/2;i+=3)
        if(std::abs(int(gust[i])-int(calm[i]))>6) ++movedLeaves;
    ensure(movedLeaves>500,"No foreground motion on a clear day");
    report<<"4 detail viewpoints, clear-sky wind PASS, "<<movedLeaves<<" foreground pixels changed\n";
    app.day=DayCycle{};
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
    {
        auto before=app;
        app.showHud=false;
        app.day.seek(920); app.day.cover=.56f;
        for (int i=0;i<int(edgeViews.size());++i) {
            app.jump(nextEdge(app.edgeCursor));
            ensure(app.preset==edgeStart+i,"Perimeter preset order");
            shot(("edge-"+std::to_string(i+1)+".png").c_str());
        }
        ensure(nextEdge(app.edgeCursor)==edgeStart,"Perimeter wrap");
        app.jump(0); shot("district.png");
        app.day.seek(1080); app.jump(edgeStart+5); shot("edge-evening.png");
        app.day.seek(920); app.jump(edgeStart); app.showHud=true; shot("edge-hud.png");
        app.toggleWalk();
        ensure(app.walking && app.camera.eye.y < -2.9f,"Underpass entry level");
        for (int i=0;i<300;++i) {
            float old=app.camera.eye.y;
            fly(app,[](int k){return k==GLFW_KEY_UP || k==GLFW_KEY_LEFT_SHIFT;},.05f,vec2(0),0.f);
            ensure(std::abs(app.camera.eye.y-old)<.04f,"Discontinuous underpass slope");
        }
        app.jump(edgeStart);
        app.camera={xyz(underpass::point(-49.f,2),1.7f-underpass::depth),
                    xyz(underpass::point(17.f,2),-2.44f),false,68};
        app.showHud=false; shot("edge-tunnel.png");
        app.day.seek(1240); shot("edge-night.png"); app.day.seek(920);
        app.camera={xyz(underpass::point(underpass::north,2),1.51f),
                    xyz(underpass::point(-85,2),-3.45f),false,61};
        shot("edge-north.png");
        // Walk from the open northern portal through the covered segment and up the other slope.
        app.walking=true;
        bool below=false;
        for (int i=0;i<640;++i) {
            float old=app.camera.eye.y;
            fly(app,[](int k){return k==GLFW_KEY_UP || k==GLFW_KEY_LEFT_SHIFT;},.05f,vec2(0),0.f);
            below|=app.camera.eye.y<-3.4f;
            ensure(std::abs(app.camera.eye.y-old)<.05f,"Discontinuous underpass slope");
        }
        ensure(below && app.camera.eye.y==1.70f,"Incomplete north to south walk");
        vec2 mid=underpass::point(-25,1);
        ensure(app.camera.eye.y==1.70f && underpass::surface(mid,1.70f)==0 &&
               underpass::surface(mid,-3.f)==-underpass::depth,"Bridge levels");
        app.walking=false;
        app.camera={xyz(underpass::point(104,2.5f),underpass::height(104)+1.7f),
                    xyz(underpass::point(147,2.5f),3.2f),false,62};
        shot("edge-junction.png");
        app.camera={xyz(mapPoint(997,650),174),xyz(mapPoint(1276,889),17),false,52};
        shot("edge-river.png");
        report<<"6 perimeter views, full north-south walk and bridge levels PASS\n";
        app=before;
    }
    app.jump(17); shot("controls.png");
    {
        auto before=app;
        app.toggleLook();
        app.jump(surveyStart+2);
        app.toggleWalk();
        shot("walking.png");
        app=before;
    }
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
// Bind a dedicated output so large prints are independent of the display size.
struct PrintTarget {
    Renderer& renderer;
    GLuint rgbBuffer=0;
    PrintTarget(Renderer& r,int w,int h):renderer(r) {
        glGenRenderbuffers(1,&rgbBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER,rgbBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
        glGenFramebuffers(1,&r.outputFbo);
        glBindFramebuffer(GL_FRAMEBUFFER,r.outputFbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rgbBuffer);
        ensure(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"Print target incomplete");
    }
    ~PrintTarget() {
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glDeleteFramebuffers(1,&renderer.outputFbo);
        glDeleteRenderbuffers(1,&rgbBuffer);
        renderer.outputFbo=0;
    }
};
#include "film.inl"
void renderPlates(GLFWwindow* window, Renderer& renderer,Scene& scene,App app,bool proof) {
    int w=proof?1440:3840,h=proof?900:2160;
    PrintTarget output(renderer,w,h);
    std::filesystem::create_directories("plates");
    app.exporting=true;
    app.showHud=false;
    auto capture=[&](std::string file){
        frame(window,renderer,scene,app,w,h,0,false);
        auto rgb=pixels(w,h);
        auto path="plates/"+file+".jpg";
        ensure(stbi_write_jpg(path.c_str(),w,h,3,rgb.data(),proof?94:97)!=0,"Cannot write plate "+path);
        ensure(glGetError()==GL_NO_ERROR,"OpenGL error at "+path);
        glfwPollEvents();
    };
    for(int i=0;i<int(study::views.size());++i) {
        app.jump(study::first+i);
        capture(study::views[i].file);
    }
    app.jump(study::first);
    app.day.running=true;
    app.showHud=true;
    capture("controls");
    app.showHud=false;
    app.day=DayCycle{};
    for(auto pair: {std::pair{40,"arcade"},{41,"coffee"},{43,"clinic"},{47,"shop"},{49,"pink"},{51,"park"},
                    {12,"shops"},{50,"walk"},{54,"residence"},{53,"bridge"},{5,"map"},{19,"walkway"},
                    {18,"porch"},{20,"garden"},{21,"bicycles"},{4,"street"},{17,"skyline"},{0,"district"}}) {
        app.jump(pair.first);
        capture(pair.second);
    }
}
void applyQuality(const char* name) {
    std::string q=name?name:"";
    for (auto& c:q) c=char(std::tolower(static_cast<unsigned char>(c)));
    if (q=="low") quality={2048,128,0,.7f};
    else if (q=="medium") quality={2048,128,2,.85f};
    else quality={4096,256,4,1.f};
}
void run(const std::string& mode) {
    bool live=mode.empty();
    const char* envQuality=std::getenv("CAMPUS_QUALITY");
    applyQuality(envQuality);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,0);
    glfwWindowHint(GLFW_VISIBLE,live?GLFW_TRUE:GLFW_FALSE);
    bool guide=mode=="--map";
    auto* window=glfwCreateWindow(1440,900,"East Campus | SYSU",nullptr,nullptr);
    ensure(window,"OpenGL 3.3 context unavailable");
    glfwMakeContextCurrent(window);
    glfwSwapInterval(live?1:0);
    ensure(gladLoadGL((GLADloadfunc)glfwGetProcAddress)!=0,"Failed to load GL");
    if((live || guide) && !envQuality) {
        // Integrated graphics cannot hold 60 fps at the full desktop preset.
        std::string gpu=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        if(gpu.find("Intel")!=std::string::npos || gpu.find("llvmpipe")!=std::string::npos) applyQuality("low");
    }
    if(std::getenv("CAMPUS_FPSLOG"))
        std::fprintf(stderr,"renderer=%s quality: shadow=%d probe=%d msaa=%d scale=%.2f\n",
            reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
            quality.shadowSide,quality.probeSide,quality.msaa,quality.scale);
    glfwSetScrollCallback(window,scroll);
    ImGui::CreateContext();
    initHud(guide || mode=="--film" || mode=="--plates");
    ImGui_ImplGlfw_InitForOpenGL(window,true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    stbi_flip_vertically_on_write(1);
    Scene scene;
    if(mode=="--study" || mode=="--model") {
        if(mode=="--study") exportStudy(scene);
        else exportDcc(scene);
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        return;
    }
    const auto checkedTriangles=mode=="--check"?checkMesh(scene):0;
    Renderer renderer(scene);
    App app;
    app.jump(live?study::first+study::westStart:4);
    if(live) app.day.running=true;
    app.live=live;
    int w,h;
    glfwGetFramebufferSize(window,&w,&h);
    if (guide) {
        app.jump(6);
        app.exporting=true;
        app.camera.eye.z=app.camera.target.z=93.f;
        // A hidden window can still be clamped to the desktop work area.
        w=1800; h=2500;
        PrintTarget output(renderer,w,h);
        frame(window,renderer,scene,app,w,h,0,false);
        auto rgb=pixels(w,h);
        ensure(stbi_write_png("Photo-Map.png",w,h,3,rgb.data(),w*3)!=0,"Cannot write field guide");
        ensure(stbi_write_jpg("Photo-Map.jpg",w,h,3,rgb.data(),95)!=0,"Cannot write phone map");
        ensure(glGetError()==GL_NO_ERROR,"Map render error");
    } else if (mode=="--check") runChecks(window,renderer,scene,app,w,h,checkedTriangles);
    else if (mode=="--storyboard" || mode=="--film")
        film::run(window,renderer,scene,mode=="--storyboard");
    else if (mode=="--plates" || mode=="--proof")
        renderPlates(window,renderer,scene,app,mode=="--proof");
    else if (mode=="--field") {
        // A short reel of the new survey. Interpolate the camera in world space,
        // keeping the same field of view and real lighting as the N presets.
        std::filesystem::create_directories("fieldframes");
        struct Take {int view; float track,forward,rise,minutes;};
        const Take takes[]={
            {1,-3.25f,2.2f,.20f,616}, {2,2.9f,.9f,-.06f,625}, {4,3.5f,2.5f,.73f,647},
            {5,-3.5f,1.f,.28f,671}, {8,2.85f,1.84f,-.16f,710}, {9,-1.4f,1.85f,.13f,727},
            {10,1.42f,1.16f,.41f,858}, {13,.32f,9.3f,.12f,892}, {11,-4.28f,1.1f,.44f,965},
            {14,.85f,2.91f,.29f,1020}, {2,-3.f,.26f,.32f,1154}
        };
        app.showHud=false;
        app.day.cover=.62f;
        for(int i=0;i<int(std::size(takes))*90;++i) {
            glfwPollEvents();
            const auto& take=takes[i/90];
            app.jump(field::first+take.view-1);
            auto& cam=app.camera;
            float t=(i%90)/89.f, s=t*t*(3.f-2.f*t)-.5f;
            vec2 dir=glm::normalize(xz(cam.target-cam.eye));
            auto delta=xyz((dir*take.forward+side(dir)*take.track)*s,take.rise*s);
            cam.eye+=delta;
            cam.target+=delta*(take.view==13?1.f:.34f);
            app.day.seek(take.minutes+1.3*t);
            app.day.drift=.0017*i;
            frame(window,renderer,scene,app,w,h,0,false);
            auto rgb=pixels(w,h);
            char path[64];
            std::snprintf(path,sizeof(path),"fieldframes/shot-%04d.jpg",i);
            ensure(stbi_write_jpg(path,w,h,3,rgb.data(),96)!=0,"Field reel write failed");
        }
    }
    else if (mode=="--detail") {
        std::filesystem::create_directories("detailframes");
        app.showHud=false;
        int shots[]={18,19,20,21,8};
        float times[]={565,695,945,540,1096};
        for(int i=0;i<600;++i) {
            glfwPollEvents();
            int index=i/120;
            float t=(i%120)/119.f;
            app.jump(shots[index]);
            auto& camera=app.camera;
            vec3 shift[]={vec3(-.8f,.38f,4.8f),vec3(5.4f,.5f,-.61f),vec3(-5.2f,.08f,0),
                          vec3(-1.87f,.38f,3.2f),vec3(5.4f,1.1f,0)};
            camera.eye+=shift[index]*(t-.5f);
            camera.target+=shift[index]*((t-.5f)*.52f);
            app.day.seek(times[index]+t*(index==4?47.:6.));
            app.day.drift=.12*t;
            frame(window,renderer,scene,app,w,h,0,false);
            auto rgb=pixels(w,h);
            char path[64];
            std::snprintf(path,sizeof(path),"detailframes/shot-%04d.jpg",i);
            ensure(stbi_write_jpg(path,w,h,3,rgb.data(),95)!=0,"Cannot export detail reel");
        }
    }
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
        const bool fpsLog=std::getenv("CAMPUS_FPSLOG")!=nullptr;
        int fpsFrames=0;
        double fpsStart=last;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            glfwGetFramebufferSize(window,&w,&h);
            if (w==0 || h==0) { glfwWaitEvents(); continue; }
            double now=glfwGetTime();
            app.day.advance(std::min(.25,now-last));
            frame(window,renderer,scene,app,w,h,std::min(.06f,float(now-last)),true);
            last=now;
            glfwSwapBuffers(window);
            if (fpsLog && ++fpsFrames && now-fpsStart>=3.) {
                std::fprintf(stderr,"%.1f fps\n",fpsFrames/(now-fpsStart));
                fpsFrames=0; fpsStart=now;
            }
        }
    } else throw std::runtime_error("Expected --check, --map, --day, --study, --model, --plates, --proof, --storyboard, --film, --field, --detail or --frames");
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
