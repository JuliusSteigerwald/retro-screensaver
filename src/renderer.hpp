#pragma once
#include "gl.hpp"
#include "math.hpp"
#include "maze.hpp"
#include "texture.hpp"
#include <random>
#include <string>
#include <vector>

struct Theme {
    const char* name;
    float wall[3];
    float floor[3];
    float ceil[3];
    float fog[3];
    float vaporA[3];
    float vaporB[3];
};

extern const Theme kThemes[];
extern const int kThemeCount;

// Draws the maze world: textured wall quads, floor and ceiling, with distance
// fog, simple directional shading, an optional animated vaporwave grade, and
// occasional picture posters hung on random walls.
class Renderer {
public:
    bool init(std::string& err);
    void shutdown();
    void rebuild(const Maze& maze, float cellSize, float wallHeight,
                 std::mt19937& rng, const TextureSet& tex, float pictureChance);
    void render(const Mat4& view, const Mat4& proj, const Vec3& camPos,
                const Theme& theme, float time, bool vaporwave,
                float fogNear, float fogFar, const TextureSet& tex);

private:
    struct Mesh {
        GLuint vao = 0, vbo = 0;
        int count = 0;
    };
    Mesh uploadMesh(const std::vector<float>& verts);
    void freeMesh(Mesh& m);

    GLuint prog_ = 0;
    Mesh wallMesh_, floorMesh_, ceilMesh_;
    GLint uMvp_ = -1, uBase_ = -1, uFogColor_ = -1, uFogNear_ = -1, uFogFar_ = -1;
    GLint uCamPos_ = -1, uTime_ = -1, uVapor_ = -1, uVaporA_ = -1, uVaporB_ = -1;
    GLint uMap_ = -1, uAtlas_ = -1;
};
