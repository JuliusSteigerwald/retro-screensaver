#include "renderer.hpp"
#include "glutil.hpp"

const Theme kThemes[] = {
    // name          wall                 floor                ceil                 fog                  vaporA               vaporB
    {"Classic 95", {0.78f, 0.78f, 0.80f}, {0.20f, 0.22f, 0.28f}, {0.17f, 0.19f, 0.25f}, {0.015f, 0.015f, 0.030f}, {1.00f, 0.30f, 0.60f}, {0.20f, 0.90f, 1.00f}},
    {"Vaporwave",  {0.85f, 0.45f, 0.65f}, {0.10f, 0.04f, 0.18f}, {0.09f, 0.04f, 0.16f}, {0.030f, 0.000f, 0.060f}, {1.00f, 0.25f, 0.55f}, {0.25f, 0.95f, 1.00f}},
    {"Matrix",     {0.25f, 0.75f, 0.35f}, {0.02f, 0.08f, 0.03f}, {0.02f, 0.06f, 0.03f}, {0.000f, 0.015f, 0.000f}, {0.30f, 1.00f, 0.40f}, {0.10f, 0.50f, 0.20f}},
    {"Sunset",     {0.95f, 0.62f, 0.32f}, {0.28f, 0.14f, 0.10f}, {0.20f, 0.09f, 0.10f}, {0.060f, 0.020f, 0.030f}, {1.00f, 0.50f, 0.20f}, {0.60f, 0.20f, 0.80f}},
    {"Mono",       {0.80f, 0.80f, 0.82f}, {0.18f, 0.18f, 0.20f}, {0.14f, 0.14f, 0.16f}, {0.030f, 0.030f, 0.035f}, {0.90f, 0.90f, 0.90f}, {0.40f, 0.40f, 0.45f}},
};
const int kThemeCount = (int)(sizeof(kThemes) / sizeof(kThemes[0]));

static const char* kVertSrc = R"(#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in float aTint;
layout(location = 3) in vec2 aUV;
layout(location = 4) in float aMat;
uniform mat4 uMVP;
out vec3 vNormal;
out vec3 vWorld;
out float vTint;
out vec2 vUV;
out float vMat;
void main() {
    vNormal = aNormal;
    vWorld = aPos;
    vTint = aTint;
    vUV = aUV;
    vMat = aMat;
    gl_Position = uMVP * vec4(aPos, 1.0);
})";

static const char* kFragSrc = R"(#version 330 core
in vec3 vNormal;
in vec3 vWorld;
in float vTint;
in vec2 vUV;
in float vMat;
uniform vec3 uBase;
uniform vec3 uFogColor;
uniform float uFogNear;
uniform float uFogFar;
uniform vec3 uCamPos;
uniform float uTime;
uniform int uVapor;
uniform vec3 uVaporA;
uniform vec3 uVaporB;
uniform sampler2D uMap;   // unit 0: tiling modulation texture (bound per draw)
uniform sampler2D uAtlas; // unit 1: picture poster atlas
out vec4 fragColor;
void main() {
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n; // two-sided lighting; culling stays off so wall clips read well
    vec3 lightDir = normalize(vec3(0.35, 0.9, 0.25));
    vec3 fillDir = normalize(vec3(-0.3, -0.8, -0.2));
    float diff = max(dot(n, lightDir), 0.0);
    float fill = max(dot(n, fillDir), 0.0) * 0.30;
    vec3 col;
    if (vMat > 0.5) {
        // poster: keep it bright and recognizable, slight shading + glow
        vec3 pic = texture(uAtlas, vUV).rgb;
        col = pic * (0.80 + 0.20 * diff) + pic * 0.10;
    } else {
        vec3 tex = texture(uMap, vUV).rgb;
        col = uBase * vTint * tex * (0.50 + 0.45 * diff + fill);
        if (uVapor == 1) {
            float g = clamp(vWorld.y * 0.28 + 0.18 * sin(uTime * 0.8 + vWorld.x * 0.35 + vWorld.z * 0.27), 0.0, 1.0);
            vec3 vc = mix(uVaporA, uVaporB, g);
            col = mix(col, vc * vTint * (0.5 + 0.5 * diff), 0.8);
        }
    }
    float d = length(vWorld - uCamPos);
    float f = clamp((d - uFogNear) / (uFogFar - uFogNear), 0.0, 1.0);
    col = mix(col, uFogColor, f);
    fragColor = vec4(col, 1.0);
})";

bool Renderer::init(std::string& err) {
    prog_ = glMakeProgram(kVertSrc, kFragSrc, err);
    if (!prog_) return false;
    uMvp_ = glGetUniformLocation(prog_, "uMVP");
    uBase_ = glGetUniformLocation(prog_, "uBase");
    uFogColor_ = glGetUniformLocation(prog_, "uFogColor");
    uFogNear_ = glGetUniformLocation(prog_, "uFogNear");
    uFogFar_ = glGetUniformLocation(prog_, "uFogFar");
    uCamPos_ = glGetUniformLocation(prog_, "uCamPos");
    uTime_ = glGetUniformLocation(prog_, "uTime");
    uVapor_ = glGetUniformLocation(prog_, "uVapor");
    uVaporA_ = glGetUniformLocation(prog_, "uVaporA");
    uVaporB_ = glGetUniformLocation(prog_, "uVaporB");
    uMap_ = glGetUniformLocation(prog_, "uMap");
    uAtlas_ = glGetUniformLocation(prog_, "uAtlas");
    return true;
}

void Renderer::shutdown() {
    freeMesh(wallMesh_);
    freeMesh(floorMesh_);
    freeMesh(ceilMesh_);
    if (prog_) glDeleteProgram(prog_);
    prog_ = 0;
}

Renderer::Mesh Renderer::uploadMesh(const std::vector<float>& verts) {
    Mesh m;
    m.count = (int)(verts.size() / 10);
    if (m.count == 0) return m;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts.size() * sizeof(float)), verts.data(), GL_STATIC_DRAW);
    const GLsizei stride = 10 * (GLsizei)sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(7 * sizeof(float)));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride, (void*)(9 * sizeof(float)));
    glBindVertexArray(0);
    return m;
}

void Renderer::freeMesh(Mesh& m) {
    if (m.vbo) glDeleteBuffers(1, &m.vbo);
    if (m.vao) glDeleteVertexArrays(1, &m.vao);
    m = Mesh{};
}

void Renderer::rebuild(const Maze& maze, float cellSize, float wallHeight,
                       std::mt19937& rng, const TextureSet& tex, float pictureChance) {
    freeMesh(wallMesh_);
    freeMesh(floorMesh_);
    freeMesh(ceilMesh_);

    std::vector<float> walls, floor, ceil;
    auto tint = [&]() { return 0.88f + (float)(rng() % 100) / 100.0f * 0.24f; };
    // vertex layout: pos3 normal3 tint1 uv2 mat1
    auto quad = [](std::vector<float>& v, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, float t,
                   Vec2 ua, Vec2 ub, Vec2 uc, Vec2 ud, float mat) {
        Vec3 pts[6] = {a, b, c, a, c, d};
        Vec2 uvs[6] = {ua, ub, uc, ua, uc, ud};
        for (int i = 0; i < 6; i++) {
            v.push_back(pts[i].x); v.push_back(pts[i].y); v.push_back(pts[i].z);
            v.push_back(n.x); v.push_back(n.y); v.push_back(n.z);
            v.push_back(t);
            v.push_back(uvs[i].x); v.push_back(uvs[i].y);
            v.push_back(mat);
        }
    };

    const float cs = cellSize, wh = wallHeight;
    const float TW = 2.0f; // world units per texture tile

    // UV rect of poster tile i in the atlas (2px inset against bleeding).
    auto tileUV = [&](int i, float& u0, float& v0, float& u1, float& v1) {
        int gx = i % tex.atlasCols, gy = i / tex.atlasCols;
        float iu = 2.0f / (tex.atlasCols * tex.tileSize);
        float iv = 2.0f / (tex.atlasRows * tex.tileSize);
        u0 = (float)gx / tex.atlasCols + iu;
        u1 = (float)(gx + 1) / tex.atlasCols - iu;
        v0 = (float)gy / tex.atlasRows + iv;
        v1 = (float)(gy + 1) / tex.atlasRows - iv;
    };

    // Hang a square poster (both faces) centered on a wall segment.
    // tangent must satisfy cross(tangent, up) == normal for correct winding.
    auto emitPoster = [&](float cx, float cz, Vec3 tangent, Vec3 normal) {
        int tile = (int)(rng() % (uint32_t)tex.pictureCount);
        float u0, v0, u1, v1;
        tileUV(tile, u0, v0, u1, v1);
        const float s = 1.28f, cy = 1.7f, off = 0.03f;
        for (int side = 0; side < 2; side++) {
            Vec3 n = side == 0 ? normal : normal * -1.0f;
            float o = side == 0 ? off : -off;
            Vec3 ctr{cx + n.x * o, cy, cz + n.z * o};
            Vec3 up{0, s, 0};
            Vec3 a = ctr - tangent * s - up;
            Vec3 b = ctr + tangent * s - up;
            Vec3 c = ctr + tangent * s + up;
            Vec3 d = ctr - tangent * s + up;
            if (side == 0)
                quad(walls, a, b, c, d, n, 1.0f, {u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}, 1.0f);
            else
                quad(walls, a, d, c, b, n, 1.0f, {u0, v0}, {u0, v1}, {u1, v1}, {u1, v0}, 1.0f);
        }
    };

    auto maybePoster = [&](float cx, float cz, Vec3 tangent, Vec3 normal) {
        if (tex.pictureCount > 0 && pictureChance > 0.0f &&
            (float)(rng() % 1000) < pictureChance * 1000.0f)
            emitPoster(cx, cz, tangent, normal);
    };

    for (int y = 0; y < maze.h; y++) {
        for (int x = 0; x < maze.w; x++) {
            float x0 = x * cs, x1 = x0 + cs, z0 = y * cs, z1 = z0 + cs;
            float t = tint();
            // Each interior wall is emitted exactly once: N and W walls by the
            // cell itself, S and E walls only on the outer boundary.
            if (maze.wall(x, y, Maze::N)) {
                quad(walls, {x0, 0, z0}, {x1, 0, z0}, {x1, wh, z0}, {x0, wh, z0}, {0, 0, 1}, t,
                     {x0 / TW, 0}, {x1 / TW, 0}, {x1 / TW, wh / TW}, {x0 / TW, wh / TW}, 0.0f);
                maybePoster((x0 + x1) * 0.5f, z0, {1, 0, 0}, {0, 0, 1});
            }
            if (maze.wall(x, y, Maze::W)) {
                quad(walls, {x0, 0, z0}, {x0, wh, z0}, {x0, wh, z1}, {x0, 0, z1}, {1, 0, 0}, t,
                     {z0 / TW, 0}, {z0 / TW, wh / TW}, {z1 / TW, wh / TW}, {z1 / TW, 0}, 0.0f);
                maybePoster(x0, (z0 + z1) * 0.5f, {0, 0, -1}, {1, 0, 0});
            }
            if (y == maze.h - 1 && maze.wall(x, y, Maze::S)) {
                quad(walls, {x0, 0, z1}, {x0, wh, z1}, {x1, wh, z1}, {x1, 0, z1}, {0, 0, -1}, t,
                     {x0 / TW, 0}, {x0 / TW, wh / TW}, {x1 / TW, wh / TW}, {x1 / TW, 0}, 0.0f);
                maybePoster((x0 + x1) * 0.5f, z1, {-1, 0, 0}, {0, 0, -1});
            }
            if (x == maze.w - 1 && maze.wall(x, y, Maze::E)) {
                quad(walls, {x1, 0, z0}, {x1, 0, z1}, {x1, wh, z1}, {x1, wh, z0}, {-1, 0, 0}, t,
                     {z0 / TW, 0}, {z1 / TW, 0}, {z1 / TW, wh / TW}, {z0 / TW, wh / TW}, 0.0f);
                maybePoster(x1, (z0 + z1) * 0.5f, {0, 0, 1}, {-1, 0, 0});
            }
        }
    }
    const float mw = maze.w * cs, mh = maze.h * cs;
    quad(floor, {0, 0, 0}, {0, 0, mh}, {mw, 0, mh}, {mw, 0, 0}, {0, 1, 0}, 1.0f,
         {0, 0}, {0, mh / TW}, {mw / TW, mh / TW}, {mw / TW, 0}, 0.0f);
    quad(ceil, {0, wh, 0}, {mw, wh, 0}, {mw, wh, mh}, {0, wh, mh}, {0, -1, 0}, 1.0f,
         {0, 0}, {mw / TW, 0}, {mw / TW, mh / TW}, {0, mh / TW}, 0.0f);

    wallMesh_ = uploadMesh(walls);
    floorMesh_ = uploadMesh(floor);
    ceilMesh_ = uploadMesh(ceil);
}

void Renderer::render(const Mat4& view, const Mat4& proj, const Vec3& camPos,
                      const Theme& theme, float time, bool vaporwave,
                      float fogNear, float fogFar, const TextureSet& tex) {
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(prog_);
    Mat4 mvp = mat4Mul(proj, view);
    glUniformMatrix4fv(uMvp_, 1, GL_FALSE, mvp.m);
    glUniform3f(uCamPos_, camPos.x, camPos.y, camPos.z);
    glUniform3fv(uFogColor_, 1, theme.fog);
    glUniform1f(uFogNear_, fogNear);
    glUniform1f(uFogFar_, fogFar);
    glUniform1f(uTime_, time);
    glUniform1i(uVapor_, vaporwave ? 1 : 0);
    glUniform3fv(uVaporA_, 1, theme.vaporA);
    glUniform3fv(uVaporB_, 1, theme.vaporB);
    glUniform1i(uMap_, 0);
    glUniform1i(uAtlas_, 1);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, tex.atlas);
    glActiveTexture(GL_TEXTURE0);

    glBindTexture(GL_TEXTURE_2D, tex.wallTex);
    glUniform3fv(uBase_, 1, theme.wall);
    glBindVertexArray(wallMesh_.vao);
    glDrawArrays(GL_TRIANGLES, 0, wallMesh_.count);

    glBindTexture(GL_TEXTURE_2D, tex.floorTex);
    glUniform3fv(uBase_, 1, theme.floor);
    glBindVertexArray(floorMesh_.vao);
    glDrawArrays(GL_TRIANGLES, 0, floorMesh_.count);

    glBindTexture(GL_TEXTURE_2D, tex.ceilTex);
    glUniform3fv(uBase_, 1, theme.ceil);
    glBindVertexArray(ceilMesh_.vao);
    glDrawArrays(GL_TRIANGLES, 0, ceilMesh_.count);

    glBindVertexArray(0);
}
