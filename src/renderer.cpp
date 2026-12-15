#include "campus.hpp"
#include "materials.hpp"
#include "shaders.hpp"
#include <imgui.h>
#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <random>
#include <cstddef>

namespace campus {
namespace {
constexpr int shadowSide=4096;
const char* vertexShader=R"GLSL(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in float material;
uniform mat4 vp;
out vec3 world, n, base;
out vec2 tex;
flat out int kind;
void main() {
    world=position;
    n=normal;
    base=albedo;
    tex=uv;
    kind=int(material);
    gl_Position=vp*vec4(position,1);
}
)GLSL";
const char* idShader=R"GLSL(#version 330 core
uniform uint objectId;
layout(location=0) out uint id;
in vec2 tex;
flat in int kind;
uniform sampler2D foliage;
void main(){
    if (kind==8 && texture(foliage,vec2(tex.x,1.-tex.y)).a<.41) discard;
    id=objectId;
}
)GLSL";
const char* depthShader=R"GLSL(#version 330 core
in vec2 tex;
flat in int kind;
uniform sampler2D foliage;
void main(){
    if (kind==8 && texture(foliage,vec2(tex.x,1.-tex.y)).a<.41) discard;
}
)GLSL";

unsigned compile(GLenum type,const char* source) {
    GLuint shader=glCreateShader(type);
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048]{};
        glGetShaderInfoLog(shader,sizeof(log),nullptr,log);
        throw std::runtime_error(log);
    }
    return shader;
}
unsigned program(const char* fragment,const char* vs=vertexShader) {
    GLuint p=glCreateProgram();
    for (auto shader:{compile(GL_VERTEX_SHADER,vs),compile(GL_FRAGMENT_SHADER,fragment)}) {
        glAttachShader(p,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if (!ok) throw std::runtime_error("GLSL link error");
    return p;
}
void matrix(unsigned p,const char* name,const mat4& value) {
    glUniformMatrix4fv(glGetUniformLocation(p,name),1,GL_FALSE,glm::value_ptr(value));
}
void checkFramebuffer() {
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Framebuffer incomplete");
}
struct Frustum {
    glm::vec4 planes[6];
    explicit Frustum(const mat4& vp) {
        mat4 t=glm::transpose(vp);
        for (int i=0;i<6;++i) {
            auto eq=t[3]+t[i/2]*(i%2?1.f:-1.f);
            planes[i]=eq/glm::length(vec3(eq));
        }
    }
    bool visible(const Object& o) const {
        if (!o.radius) return true;
        for (auto p:planes)
            if (glm::dot(p,glm::vec4(o.center,1)) < -o.radius) return false;
        return true;
    }
};
}

Renderer::Renderer(Scene& scene) {
    terrain=program(mainShader);
    finish=program(postShader,fullscreenVertex);
    albedos=materialArray(false);
    normals=materialArray(true);
    sky=loadMap("sky.hdr",true);
    facade=loadMap("dorm.png");
    leaves=loadMap("leaves.png");
    int atlasW,atlasH;
    unsigned char* pixels;
    ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&pixels,&atlasW,&atlasH);
    letters=makeSampler(GL_TEXTURE_2D);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,atlasW,atlasH,0,GL_RED,GL_UNSIGNED_BYTE,pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glGenFramebuffers(1,&msFbo);
    glGenFramebuffers(1,&finalFbo);
    glGenRenderbuffers(1,&msColor);
    glGenRenderbuffers(1,&msDepth);
    glGenTextures(1,&finalColor);
    glGenTextures(1,&finalDepth);
    shadowProgram=program(depthShader);
    picking=program(idShader);
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenBuffers(1,&vbo);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,scene.vertices.size()*sizeof(Vertex),scene.vertices.data(),GL_STATIC_DRAW);
    std::vector<Vertex>().swap(scene.vertices);
    auto attrib=[](int i,int n,size_t offset) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offset));
    };
    attrib(0,3,offsetof(Vertex,pos));
    attrib(1,3,offsetof(Vertex,normal));
    attrib(2,3,offsetof(Vertex,color));
    attrib(3,2,offsetof(Vertex,uv));
    attrib(4,1,offsetof(Vertex,material));
    glGenTextures(1,&noise);
    glBindTexture(GL_TEXTURE_2D,noise);
    std::vector<unsigned char> samples(256*256);
    std::mt19937 random(613);
    for (auto& v:samples) v=static_cast<unsigned char>(random()%256);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,256,256,0,GL_RED,GL_UNSIGNED_BYTE,samples.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenFramebuffers(1,&depthFbo);
    glGenTextures(1,&depthTexture);
    glBindTexture(GL_TEXTURE_2D,depthTexture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,shadowSide,shadowSide,0,
                 GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER,depthFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depthTexture,0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glGenFramebuffers(1,&idFbo);
    glGenTextures(1,&idTexture);
    glGenRenderbuffers(1,&idDepth);
}
void Renderer::resize(int w,int h) {
    if (w==frameW && h==frameH) return;
    glBindFramebuffer(GL_FRAMEBUFFER,msFbo);
    glBindRenderbuffer(GL_RENDERBUFFER,msColor);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,GL_RGBA16F,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,msColor);
    glBindRenderbuffer(GL_RENDERBUFFER,msDepth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,GL_DEPTH_COMPONENT24,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,msDepth);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER,finalFbo);
    for (auto tex:{finalColor,finalDepth}) {
        bool depth=tex==finalDepth;
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,depth?GL_DEPTH_COMPONENT24:GL_RGBA16F,w,h,0,
                     depth?GL_DEPTH_COMPONENT:GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,depth?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    }
    checkFramebuffer();
    frameW=w; frameH=h;
}
Renderer::~Renderer() {
    for (auto t:{albedos,normals,sky,leaves,facade,finalColor,finalDepth,letters}) glDeleteTextures(1,&t);
    glDeleteFramebuffers(1,&msFbo);
    glDeleteFramebuffers(1,&finalFbo);
    glDeleteRenderbuffers(1,&msDepth);
    glDeleteRenderbuffers(1,&msColor);
    glDeleteProgram(finish);
    for (auto p:{terrain,shadowProgram,picking}) glDeleteProgram(p);
    glDeleteVertexArrays(1,&vao);
    glDeleteBuffers(1,&vbo);
    glDeleteTextures(1,&noise);
    glDeleteTextures(1,&depthTexture);
    glDeleteTextures(1,&idTexture);
    glDeleteRenderbuffers(1,&idDepth);
    glDeleteFramebuffers(1,&depthFbo);
    glDeleteFramebuffers(1,&idFbo);
}
void Renderer::render(Scene& scene,App& app,int w,int h,bool ids) {
    auto& camera=app.camera;
    resize(w,h);
    auto bind=[](unsigned p,const char* name,int unit,GLuint texture,GLenum target=GL_TEXTURE_2D) {
        glActiveTexture(GL_TEXTURE0+unit);
        glBindTexture(target,texture);
        glUniform1i(glGetUniformLocation(p,name),unit);
    };
    mat4 vp=camera.viewProjection(float(w)/h);
    vec3 sun=glm::normalize(vec3(-.88f,app.sun+.42f,.54f));
    bool wide=camera.eye.y>135.f;
    vec3 center=wide?vec3(0):xyz(xz(camera.eye),0);
    float extent=wide?550.f:200.f;
    mat4 light=glm::ortho(-extent,extent,-extent,extent,1.f,1900.f)
        *glm::lookAt(center+sun*900.f,center,vec3(0,1,0));
    glBindVertexArray(vao);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDepthFunc(GL_LESS);
    for (auto& o:scene.objects) o.choose(glm::distance(camera.eye,o.center),app.lod);
    if (app.shadows && !ids) {
        glBindFramebuffer(GL_FRAMEBUFFER,depthFbo);
        glViewport(0,0,shadowSide,shadowSide);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(shadowProgram);
        bind(shadowProgram,"foliage",5,leaves);
        matrix(shadowProgram,"vp",light);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.3f,2.5f);
        Frustum visible(light);
        for (auto& o:scene.objects) {
            if (!visible.visible(o)) continue;
            auto r=o.detailed?o.high:o.low;
            glDrawArrays(GL_TRIANGLES,r.start,r.count);
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
    glViewport(0,0,w,h);
    glBindFramebuffer(GL_FRAMEBUFFER,ids?idFbo:msFbo);
    auto prog=ids?picking:terrain;
    glUseProgram(prog);
    matrix(prog,"vp",vp);
    bind(prog,"foliage",5,leaves);
    if (ids) {
        GLuint zero[4]{};
        glClearBufferuiv(GL_COLOR,0,zero);
        glClear(GL_DEPTH_BUFFER_BIT);
    } else {
        glClearColor(.83f,.90f,.91f,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        matrix(prog,"light",light);
        glUniform3fv(glGetUniformLocation(prog,"sun"),1,glm::value_ptr(sun));
        glUniform3fv(glGetUniformLocation(prog,"eye"),1,glm::value_ptr(camera.eye));
        glUniform1f(glGetUniformLocation(prog,"fogStart"),wide?1800.f:95.f);
        glUniform1i(glGetUniformLocation(prog,"shadowEnabled"),app.shadows);
        glUniform1i(glGetUniformLocation(prog,"whiteModel"),app.white);
        bind(prog,"shadowMap",0,depthTexture);
        bind(prog,"grain",1,noise);
        bind(prog,"albedoMaps",2,albedos,GL_TEXTURE_2D_ARRAY);
        bind(prog,"normalMaps",3,normals,GL_TEXTURE_2D_ARRAY);
        bind(prog,"panorama",4,sky);
        bind(prog,"dorm",6,facade);
        bind(prog,"letters",7,letters);
        glActiveTexture(GL_TEXTURE0);
        app.triangles=app.draws=app.detailed=0;
    }
    GLint idLocation=glGetUniformLocation(prog,ids?"objectId":"highlighted");
    Frustum visible(vp);
    for (const auto& o:scene.objects) {
        if (!visible.visible(o)) continue;
        if (ids) glUniform1ui(idLocation,o.id);
        else glUniform1i(idLocation,o.id && o.id==app.selected);
        auto r=o.detailed?o.high:o.low;
        glDrawArrays(GL_TRIANGLES,r.start,r.count);
        if (!ids) {
            app.triangles+=r.count/3;
            ++app.draws;
            if (o.detailed && o.radius>0) ++app.detailed;
        }
    }
    if (ids) { glActiveTexture(GL_TEXTURE0); return; }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,msFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,finalFbo);
    glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER,outputFbo);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(finish);
    bind(finish,"sceneColor",0,finalColor);
    bind(finish,"depths",1,finalDepth);
    bind(finish,"panorama",4,sky);
    matrix(finish,"inverseVP",glm::inverse(vp));
    glUniform3fv(glGetUniformLocation(finish,"sun"),1,glm::value_ptr(sun));
    glUniform3fv(glGetUniformLocation(finish,"eye"),1,glm::value_ptr(camera.eye));
    glUniform1i(glGetUniformLocation(finish,"plan"),camera.plan);
    glDrawArrays(GL_TRIANGLES,0,3);
    glActiveTexture(GL_TEXTURE0);
}
int Renderer::pick(Scene& scene,App& app,int w,int h,int x,int y) {
    if (x<0 || x>=w || y<0 || y>=h) return 0;
    if (w!=idWidth || h!=idHeight) {
        glBindFramebuffer(GL_FRAMEBUFFER,idFbo);
        glBindTexture(GL_TEXTURE_2D,idTexture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R32UI,w,h,0,GL_RED_INTEGER,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,idTexture,0);
        glBindRenderbuffer(GL_RENDERBUFFER,idDepth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,idDepth);
        checkFramebuffer();
        idWidth=w; idHeight=h;
    }
    render(scene,app,w,h,true);
    GLuint id=0;
    glReadPixels(x,h-1-y,1,1,GL_RED_INTEGER,GL_UNSIGNED_INT,&id);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    return int(id);
}
} // namespace campus
