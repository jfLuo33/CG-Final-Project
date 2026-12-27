#pragma once
#include "campus.hpp"
#include <glad/gl.h>
#include <fstream>
#include <stdexcept>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_HDR
#include <stb_image.h>

namespace campus {
static std::vector<unsigned char> bytes(const std::string& name) {
    std::ifstream f(assetRoot/name,std::ios::binary);
    if (!f) throw std::runtime_error("Missing asset: "+name);
    return {std::istreambuf_iterator<char>(f),{}};
}
static unsigned makeSampler(GLenum target) {
    GLuint tex;
    glGenTextures(1,&tex);
    glBindTexture(target,tex);
    glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_REPEAT);
    return tex;
}
static void anisotropy(GLenum target,float maximum) {
    GLint extensions=0;
    glGetIntegerv(GL_NUM_EXTENSIONS,&extensions);
    for (int k=0;k<extensions;++k) {
        std::string ext(reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,k)));
        if (ext!="GL_EXT_texture_filter_anisotropic" && ext!="GL_ARB_texture_filter_anisotropic") continue;
        GLfloat limit=1;
        glGetFloatv(0x84FF,&limit); // GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
        glTexParameterf(target,0x84FE,glm::min(limit,maximum));
        break;
    }
}
static unsigned materialArray(bool normal) {
    auto handle=makeSampler(GL_TEXTURE_2D_ARRAY);
    anisotropy(GL_TEXTURE_2D_ARRAY,8.f);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,normal?GL_RGB8:GL_SRGB8,1024,1024,6,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
    int i=0;
    for (std::string key:{"grass","asphalt","pavers","brick","stone","bark"}) {
        auto data=bytes(key+(normal?"_nor_gl.jpg":"_diff.jpg"));
        int w=0,h=0,c=0;
        auto* image=stbi_load_from_memory(data.data(),int(data.size()),&w,&h,&c,3);
        if (!image || w!=1024 || h!=1024) throw std::runtime_error("Bad texture layer: "+key);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i++,w,h,1,GL_RGB,GL_UNSIGNED_BYTE,image);
        stbi_image_free(image);
    }
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    return handle;
}
static unsigned loadMap(const std::string& name,bool hdr=false) {
    auto handle=makeSampler(GL_TEXTURE_2D);
    if(name=="leaves.png") anisotropy(GL_TEXTURE_2D,4.f);
    auto data=bytes(name);
    int w=0,h=0,c=0;
    if (hdr) {
        float* p=stbi_loadf_from_memory(data.data(),int(data.size()),&w,&h,&c,3);
        if (!p) throw std::runtime_error("Bad panorama");
        // Limit the recorded sun disk so rough glass mips do not bloom across the sky.
        for (size_t i=0;i<size_t(w)*h*3;++i) p[i]=std::min(p[i],40.f);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,p);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        stbi_image_free(p);
    } else {
        auto* p=stbi_load_from_memory(data.data(),int(data.size()),&w,&h,&c,4);
        if (!p) throw std::runtime_error("Bad image: "+name);
        glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);
        stbi_image_free(p);
    }
    glGenerateMipmap(GL_TEXTURE_2D);
    return handle;
}
}
