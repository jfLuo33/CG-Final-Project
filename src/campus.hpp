#pragma once

#include <glm/glm.hpp>
#include <array>
#include <string>
#include <vector>
#include <filesystem>

namespace campus {
inline std::filesystem::path assetRoot;
using glm::vec2;
using glm::vec3;
using glm::mat4;
using Path = std::vector<vec2>;
constexpr float scale = 1.55f;
inline vec2 mapPoint(float x, float y) { return (vec2(x,y) - vec2(1360,979)) * scale; }
inline vec3 xyz(vec2 p, float y) { return {p.x, y, p.y}; }
inline vec2 xz(vec3 p) { return {p.x,p.z}; }
inline vec2 side(vec2 v) { return {-v.y,v.x}; }
inline vec2 direction(float angle) { return {cosf(angle), sinf(angle)}; }

struct Building {
    std::string id, name, use, kind;
    vec2 center, axis;
    float width, depth;
    int floors;
    vec2 point(float u, float v) const { return center + axis*u + side(axis)*v; }
    bool contains(vec2 position, float margin) const;
};

enum Material { Plain, Grass, Asphalt, Paving, Windows, Brick, Roof, Glass, Foliage, Bark, Dorm, Plaster, Letter, Mosaic, StripTile, GreenPane, Steel, WalkBrick };
struct Vertex {
    vec3 pos, normal, color;
    vec2 uv;
    float material;
};
struct Range {
    int start = 0, count = 0;
};
struct Object {
    Range high, low;
    vec3 center;
    float radius = 0;
    int id = 0;
    bool detailed = false;
    void choose(float distance, bool lod);
};
struct Scene {
    std::vector<Vertex> vertices;
    std::vector<Building> buildings;
    std::vector<Object> objects;
    Path boundary;
    std::vector<Path> roads;
    int trees = 0;
    Scene();
    bool clear(vec2 p, float margin) const;
};

struct Camera {
    vec3 eye, target;
    bool plan = false;
    float verticalFov = 49.f;
    mat4 viewProjection(float aspect) const;
};
struct App {
    int preset = 0, selected = 0;
    bool lod = true, shadows = true, labels = true, white = false;
    bool touring = false, showHud = true, live = true;
    float time = 0, sun = 0.30f;
    Camera camera;
    float speed = 8.f;
    int station = -1;
    bool reverse = false, mouseLook = false, exporting = false;
    int triangles = 0, draws = 0, detailed = 0;
    void jump(int index);
    void tour(float phase);
    void focus(const Building& b);
};
struct Renderer {
    unsigned outputFbo{};
    unsigned vao{}, vbo{}, terrain{}, shadowProgram{}, picking{}, noise{};
    unsigned depthFbo{}, depthTexture{}, idFbo{}, idTexture{}, idDepth{};
    unsigned albedos{}, normals{}, sky{}, leaves{}, facade{}, finish{}, letters{};
    unsigned msFbo{}, msColor{}, msDepth{}, finalFbo{}, finalColor{}, finalDepth{};
    int frameW=0, frameH=0;
    void resize(int w,int h);
    int idWidth = 0, idHeight = 0;
    explicit Renderer(Scene& scene);
    ~Renderer();
    void render(Scene& scene, App& app, int w, int h, bool ids = false);
    int pick(Scene& scene, App& app, int w, int h, int x, int y);
};
void initHud(bool exporting=false);
void drawHud(const Scene& scene, App& app);
}
