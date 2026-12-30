#include "campus.hpp"
#include "edges.hpp"
#include "materials.hpp"
#include "shaders.hpp"
#include <imgui.h>
#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <cmath>
#include <random>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace campus {
RenderQuality quality;
namespace {
// Compact in place after all CPU audits and exports. A collision only misses a
// reuse, never a seam. Range::start and count still refer to triangle corners.
std::vector<GLuint> makeIndex(std::vector<Vertex>& v) {
    if (v.size()>=std::numeric_limits<GLuint>::max()) throw std::runtime_error("Index overflow");
    static_assert(sizeof(Vertex)==12*sizeof(float));
    std::vector<GLuint> indices;
    indices.reserve(v.size());
    constexpr unsigned entries=16384;
    std::vector<GLuint> recent(entries,0);
    GLuint next=0;
    for (const Vertex& vertex:v) {
        std::uint32_t p[6];
        std::memcpy(p,&vertex,sizeof p);
        const auto h=(p[0]*0x9e3779b1u ^ p[1]*0x85ebca6bu ^ p[2]*0xc2b2ae35u ^
                      p[3]*0x27d4eb2du ^ p[4]*0x165667b1u ^ p[5]*0xd3a2646du);
        GLuint& slot=recent[(h^(h>>16))&(entries-1)];
        if (!slot || std::memcmp(&v[slot-1],&vertex,sizeof vertex)!=0) {
            v[next]=vertex;
            slot=++next;
        }
        indices.push_back(slot-1);
    }
    v.resize(next);
    return indices;
}
void drawRange(Range r) {
    if (r.count>0)
        glDrawElements(GL_TRIANGLES,r.count,GL_UNSIGNED_INT,
                       reinterpret_cast<const void*>(std::uintptr_t(r.start)*sizeof(GLuint)));
}
// Precompute only the streetlights' diffuse footprint. Each lamp uses its mesh position.
unsigned makePools(const Path& lamps,const std::vector<vec3>& canopies) {
    constexpr int side=2048;
    std::vector<vec2> field(side*side,vec2(0));
    for (vec2 lamp:lamps) {
        vec2 center=lamp*2.f+vec2(side*.5f);
        for (int y=int(center.y)-30;y<=int(center.y)+30;++y)
            for (int x=int(center.x)-30;x<=int(center.x)+30;++x) {
                if (x<0 || x>=side || y<0 || y>=side) continue;
                vec2 d=(vec2(x+.5f,y+.5f)-center)*.5f;
                float falloff=1.f/(1.f+.044f*glm::dot(d,d));
                field[y*side+x].x+=falloff*falloff;
            }
    }
    // Approximate diffuse sky occlusion under the existing tree crowns.
    for (auto tree:canopies) {
        vec2 center=vec2(tree)*2.f+vec2(side*.5f);
        int radius=int(tree.z*1.6f);
        for (int y=int(center.y)-radius;y<=int(center.y)+radius;++y)
            for (int x=int(center.x)-radius;x<=int(center.x)+radius;++x) {
                if (x<0 || x>=side || y<0 || y>=side) continue;
                vec2 d=(vec2(x+.5f,y+.5f)-center)/float(radius);
                float s=glm::max(0.f,1.f-glm::dot(d,d));
                field[y*side+x].y+=s*s*s;
            }
    }
    auto handle=makeSampler(GL_TEXTURE_2D);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RG16F,side,side,0,GL_RG,GL_FLOAT,field.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    return handle;
}
const char* vertexShader=R"GLSL(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 albedo;
layout(location=3) in vec2 uv;
layout(location=4) in float material;
uniform mat4 vp;
uniform float windPhase;
out vec3 world, n, base;
out vec2 tex;
flat out int kind;
void main() {
    world=position;
    n=normal;
    base=albedo;
    tex=uv;
    kind=int(material);
    if (kind==8 || kind==19) {
        // The same displacement goes into the colour, shadow and picking buffers.
        float wave=sin(dot(position.xz,vec2(.57,.39))+windPhase)
            +.37*sin(dot(position.xz,vec2(1.79,-1.05))+windPhase*1.64);
        float amp=kind==19?.041:clamp(position.y*.009,.008,.105);
        world.xz+=vec2(1.,.49)*uv.y*amp*wave;
    }
    gl_Position=vp*vec4(world,1);
}
)GLSL";
const char* idShader=R"GLSL(#version 330 core
uniform uint objectId;
uniform vec3 eye;
in vec3 world,n;
layout(location=0) out uint id;
in vec2 tex;
flat in int kind;
uniform sampler2D foliage;
void main(){
    if (kind==8) {
        float facing=abs(dot(normalize(n),normalize(eye-world)));
        if(texture(foliage,vec2(tex.x,1.-tex.y)).a*smoothstep(.025,.246,facing)<.41) discard;
    }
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
    const int shadowSide=quality.shadowSide, probeSide=quality.probeSide;
    terrain=program(mainShader.c_str());
    finish=program(postShader.c_str(),fullscreenVertex);
    occlusionProgram=program(occlusionShader,fullscreenVertex);
    glGenFramebuffers(1,&occlusionFbo);
    glGenTextures(1,&occlusionMap);
    poolMap=makePools(scene.lamps,scene.canopies);
    glGenFramebuffers(1,&probeFbo);
    glGenRenderbuffers(1,&probeDepth);
    glBindRenderbuffer(GL_RENDERBUFFER,probeDepth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,probeSide,probeSide);
    glBindFramebuffer(GL_FRAMEBUFFER,probeFbo);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,probeDepth);
    glGenTextures(1,&probe);
    glBindTexture(GL_TEXTURE_CUBE_MAP,probe);
    for (int i=0;i<6;++i)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA16F,probeSide,probeSide,0,GL_RGBA,GL_FLOAT,nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    for (auto wrap:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})
        glTexParameteri(GL_TEXTURE_CUBE_MAP,wrap,GL_CLAMP_TO_EDGE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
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
    {
        auto indices=makeIndex(scene.vertices);
        uploadedVertices=scene.vertices.size();
        geometryBytes=uploadedVertices*sizeof(Vertex)+indices.size()*sizeof(GLuint);
        glGenBuffers(1,&ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(GLuint),indices.data(),GL_STATIC_DRAW);
    }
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
    // Scene passes can run below window resolution; the post pass upscales.
    int rw=std::max(1,int(std::lround(w*quality.scale)));
    int rh=std::max(1,int(std::lround(h*quality.scale)));
    if (w==frameW && h==frameH && rw==renderW && rh==renderH) return;
    glBindFramebuffer(GL_FRAMEBUFFER,msFbo);
    glBindRenderbuffer(GL_RENDERBUFFER,msColor);
    if (quality.msaa>1) glRenderbufferStorageMultisample(GL_RENDERBUFFER,quality.msaa,GL_RGBA16F,rw,rh);
    else glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA16F,rw,rh);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,msColor);
    glBindRenderbuffer(GL_RENDERBUFFER,msDepth);
    if (quality.msaa>1) glRenderbufferStorageMultisample(GL_RENDERBUFFER,quality.msaa,GL_DEPTH_COMPONENT24,rw,rh);
    else glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,rw,rh);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,msDepth);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER,finalFbo);
    for (auto tex:{finalColor,finalDepth}) {
        bool depth=tex==finalDepth;
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,depth?GL_DEPTH_COMPONENT24:GL_RGBA16F,rw,rh,0,
                     depth?GL_DEPTH_COMPONENT:GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,depth?GL_NEAREST:GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,depth?GL_NEAREST:GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,depth?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    }
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER,occlusionFbo);
    glBindTexture(GL_TEXTURE_2D,occlusionMap);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RG16F,rw,rh,0,GL_RG,GL_FLOAT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,occlusionMap,0);
    checkFramebuffer();
    frameW=w; frameH=h; renderW=rw; renderH=rh;
}
Renderer::~Renderer() {
    glDeleteTextures(1,&poolMap);
    glDeleteTextures(1,&probe);
    glDeleteRenderbuffers(1,&probeDepth);
    glDeleteFramebuffers(1,&probeFbo);
    for (auto t:{albedos,normals,sky,leaves,facade,finalColor,finalDepth,letters}) glDeleteTextures(1,&t);
    glDeleteFramebuffers(1,&msFbo);
    glDeleteFramebuffers(1,&finalFbo);
    glDeleteRenderbuffers(1,&msDepth);
    glDeleteRenderbuffers(1,&msColor);
    glDeleteProgram(finish);
    glDeleteProgram(occlusionProgram);
    glDeleteTextures(1,&occlusionMap);
    glDeleteFramebuffers(1,&occlusionFbo);
    for (auto p:{terrain,shadowProgram,picking}) glDeleteProgram(p);
    glDeleteVertexArrays(1,&vao);
    glDeleteBuffers(1,&vbo);
    glDeleteBuffers(1,&ibo);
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
    const int rw=renderW, rh=renderH;
    const int shadowSide=quality.shadowSide, probeSide=quality.probeSide;
    auto bind=[](unsigned p,const char* name,int unit,GLuint texture,GLenum target=GL_TEXTURE_2D) {
        glActiveTexture(GL_TEXTURE0+unit);
        glBindTexture(target,texture);
        glUniform1i(glGetUniformLocation(p,name),unit);
    };
    mat4 vp=camera.viewProjection(float(w)/h);
    DayCycle day=app.day;
    if (camera.plan) { day.seek(820); day.cover=0; day.drift=0; }
    vec3 sun=day.solar();
    auto wind=[&](GLuint shader) {
        glUniform1f(glGetUniformLocation(shader,"windPhase"),float(day.drift*37.));
    };
    vec3 keyDir=sun.y<0?-sun:sun;
    keyDir.y=glm::max(.055f,keyDir.y);
    keyDir=glm::normalize(keyDir);
    auto weather=[&](GLuint shader) {
        glUniform3fv(glGetUniformLocation(shader,"sun"),1,glm::value_ptr(sun));
        glUniform3fv(glGetUniformLocation(shader,"keyDir"),1,glm::value_ptr(keyDir));
        glUniform1f(glGetUniformLocation(shader,"cover"),day.cover);
        glUniform1f(glGetUniformLocation(shader,"drift"),float(day.drift));
    };
    bool wide=camera.eye.y>135.f;
    vec3 center=wide?vec3(0):xyz(xz(camera.eye),0);
    float extent=wide?550.f:glm::clamp(90.f+camera.eye.y*1.55f,94.f,310.f);
    mat4 light=glm::ortho(-extent,extent,-extent,extent,1.f,1900.f)
        *glm::lookAt(center+keyDir*900.f,center,vec3(0,1,0));
    // Anchor the light grid to a fixed world point during dolly shots.
    for(int i:{0,1}) light[3][i]=std::round(light[3][i]*shadowSide*.5f)*(2.f/shadowSide);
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
        wind(shadowProgram);
        bind(shadowProgram,"foliage",5,leaves);
        matrix(shadowProgram,"vp",light);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(.59f,1.75f);
        Frustum visible(light);
        for (auto& o:scene.objects) {
            if ((camera.plan && o.outside) || !visible.visible(o)) continue;
            auto r=o.detailed?o.high:o.low;
            drawRange(r);
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
    if (ids) glViewport(0,0,w,h); else glViewport(0,0,rw,rh);
    glBindFramebuffer(GL_FRAMEBUFFER,ids?idFbo:msFbo);
    auto prog=ids?picking:terrain;
    glUseProgram(prog);
    wind(prog);
    matrix(prog,"vp",vp);
    bind(prog,"foliage",5,leaves);
    if (ids) {
        glUniform3fv(glGetUniformLocation(prog,"eye"),1,glm::value_ptr(camera.eye));
        GLuint zero[4]{};
        glClearBufferuiv(GL_COLOR,0,zero);
        glClear(GL_DEPTH_BUFFER_BIT);
    } else {
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        matrix(prog,"light",light);
        glUniform1f(glGetUniformLocation(prog,"texelSize"),extent*2.f/shadowSide);
        weather(prog);
        glUniform3fv(glGetUniformLocation(prog,"eye"),1,glm::value_ptr(camera.eye));
        glUniform1f(glGetUniformLocation(prog,"fogStart"),wide?1800.f:95.f);
        glUniform4f(glGetUniformLocation(prog,"portal"),underpass::origin.x,underpass::origin.y,
                    underpass::axis.x,underpass::axis.y);
        glUniform4f(glGetUniformLocation(prog,"passage"),underpass::bridge,underpass::half,
                    underpass::firstLight,underpass::lightSpacing);
        glUniform1i(glGetUniformLocation(prog,"shadowEnabled"),app.shadows);
        glUniform1i(glGetUniformLocation(prog,"whiteModel"),app.white);
        bind(prog,"shadowMap",0,depthTexture);
        bind(prog,"grain",1,noise);
        bind(prog,"albedoMaps",2,albedos,GL_TEXTURE_2D_ARRAY);
        bind(prog,"normalMaps",3,normals,GL_TEXTURE_2D_ARRAY);
        bind(prog,"panorama",4,sky);
        bind(prog,"dorm",6,facade);
        bind(prog,"letters",7,letters);
        bind(prog,"pools",8,poolMap);
        bind(prog,"environment",9,0,GL_TEXTURE_CUBE_MAP);
        // A local HDR probe captures buildings and trees. Clear alpha stands for sky.
        // One face per live frame, all six on a cut or a sudden change of lighting.
        bool refresh=probeFace<0 || glm::distance(camera.eye,probePos)>8.f ||
            std::abs(day.minutes-probeTime)>4. || std::abs(day.cover-probeCover)>.06f;
        bool useProbe=!wide && !app.white;
        if (useProbe) {
            const vec3 axes[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
            const vec3 ups[]={{0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0}};
            glBindFramebuffer(GL_FRAMEBUFFER,probeFbo);
            glViewport(0,0,probeSide,probeSide);
            glUniform1i(glGetUniformLocation(prog,"capture"),true);
            glUniform1i(glGetUniformLocation(prog,"highlighted"),false);
            glClearColor(0,0,0,0);
            if (refresh || !app.live) probeFace=0;
            int faces=refresh || !app.live?6:1;
            for (int f=0;f<faces;++f) {
                int face=probeFace;
                probeFace=(face+1)%6;
                if (face==0) {
                    probePos=camera.eye;
                    probeTime=day.minutes;
                    probeCover=day.cover;
                }
                glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,probe,0);
                if (face==0) checkFramebuffer();
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                mat4 cube=glm::perspective(glm::radians(90.f),1.f,.35f,165.f)
                    *glm::lookAt(probePos,probePos+axes[face],ups[face]);
                matrix(prog,"vp",cube);
                Frustum visibleFace(cube);
                for (const auto& o:scene.objects) {
                    if (!visibleFace.visible(o)) continue;
                    auto r=o.detailed && o.id?o.high:o.low;
                    drawRange(r);
                }
            }
            glBindFramebuffer(GL_FRAMEBUFFER,msFbo);
            glViewport(0,0,rw,rh);
            matrix(prog,"vp",vp);
            glActiveTexture(GL_TEXTURE9);
            glBindTexture(GL_TEXTURE_CUBE_MAP,probe);
            glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
        } else probeFace=-1;
        glUniform1i(glGetUniformLocation(prog,"useProbe"),useProbe);
        glUniform1i(glGetUniformLocation(prog,"capture"),false);
        glActiveTexture(GL_TEXTURE0);
        app.triangles=app.draws=app.detailed=0;
    }
    GLint idLocation=glGetUniformLocation(prog,ids?"objectId":"highlighted");
    Frustum visible(vp);
    for (const auto& o:scene.objects) {
        if ((camera.plan && o.outside) || !visible.visible(o)) continue;
        if (ids) glUniform1ui(idLocation,o.id);
        else glUniform1i(idLocation,o.id && o.id==app.selected);
        auto r=o.detailed?o.high:o.low;
        drawRange(r);
        if (!ids) {
            app.triangles+=r.count/3;
            ++app.draws;
            if (o.detailed && o.radius>0) ++app.detailed;
        }
    }
    if (ids) { glActiveTexture(GL_TEXTURE0); return; }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,msFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,finalFbo);
    glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);
    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER,occlusionFbo);
    glUseProgram(occlusionProgram);
    const mat4 inverse=glm::inverse(vp);
    matrix(occlusionProgram,"inverseVP",inverse);
    bind(occlusionProgram,"depths",1,finalDepth);
    glUniform3fv(glGetUniformLocation(occlusionProgram,"eye"),1,glm::value_ptr(camera.eye));
    float projY=glm::length(vec3(vp[0][1],vp[1][1],vp[2][1]));
    glUniform1f(glGetUniformLocation(occlusionProgram,"focal"),(camera.plan?-1.f:1.f)*rh*.5f*projY);
    glDrawArrays(GL_TRIANGLES,0,3);
    glBindFramebuffer(GL_FRAMEBUFFER,outputFbo);
    glViewport(0,0,w,h);
    glUseProgram(finish);
    bind(finish,"sceneColor",0,finalColor);
    bind(finish,"depths",1,finalDepth);
    bind(finish,"contact",2,occlusionMap);
    bind(finish,"panorama",4,sky);
    matrix(finish,"inverseVP",inverse);
    glm::vec4 disk=vp*glm::vec4(camera.eye+sun*1000.f,1);
    glUniform3f(glGetUniformLocation(finish,"disk"),.5f+.5f*disk.x/glm::max(.01f,disk.w),
        .5f+.5f*disk.y/glm::max(.01f,disk.w),disk.w);
    bind(finish,"grain",3,noise);
    weather(finish);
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
