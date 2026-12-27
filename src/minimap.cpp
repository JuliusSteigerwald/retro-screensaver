#include "minimap.hpp"
#include "glutil.hpp"
#include <algorithm>
#include <cmath>

static const char* kVertSrc = R"(#version 330 core
layout(location = 0) in vec2 aPos; // world XZ
uniform mat4 uMVP;
void main() {
    gl_Position = uMVP * vec4(aPos, 0.0, 1.0);
})";

static const char* kFragSrc = R"(#version 330 core
uniform vec4 uColor;
out vec4 fragColor;
void main() {
    fragColor = uColor;
})";

bool Minimap::init(std::string& err) {
    prog_ = glMakeProgram(kVertSrc, kFragSrc, err);
    if (!prog_) return false;
    uMvp_ = glGetUniformLocation(prog_, "uMVP");
    uColor_ = glGetUniformLocation(prog_, "uColor");
    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * (GLsizei)sizeof(float), (void*)0);
    glBindVertexArray(0);
    return true;
}

void Minimap::shutdown() {
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (prog_) glDeleteProgram(prog_);
    vbo_ = vao_ = prog_ = 0;
}

void Minimap::render(const Maze& maze, const std::vector<uint8_t>& explored,
                     float camX, float camZ, float yaw, float cellSize,
                     int winW, int winH, const Theme& theme) {
    if (winW <= 0 || winH <= 0 || maze.w <= 0 || maze.h <= 0) return;
    const float cs = cellSize;
    const float mapW = maze.w * cs;
    const float mapH = maze.h * cs;
    const float maxDim = mapW > mapH ? mapW : mapH;
    const float size = (float)std::min(winW, winH) * 0.26f;
    const int vpW = (int)(size * mapW / maxDim);
    const int vpH = (int)(size * mapH / maxDim);
    const int margin = 18;
    const int vpX = winW - vpW - margin;
    const int vpY = winH - vpH - margin;
    const float pad = maxDim * 0.04f;

    auto exploredAt = [&](int x, int y) -> bool {
        if (x < 0 || x >= maze.w || y < 0 || y >= maze.h) return false;
        return explored[(size_t)y * maze.w + x] != 0;
    };

    std::vector<float> v;
    v.reserve(8192);
    auto vert = [&](float x, float z) {
        v.push_back(x);
        v.push_back(z);
    };
    auto quad = [&](float x0, float z0, float x1, float z1) {
        vert(x0, z0); vert(x1, z0); vert(x1, z1);
        vert(x0, z0); vert(x1, z1); vert(x0, z1);
    };

    // Dark backing plate.
    quad(-pad, -pad, mapW + pad, mapH + pad);
    const int cellsFirst = 6;

    // Explored cells as FULL quads (no inset): adjacent explored cells merge
    // into continuous floor, so openings read as openings.
    int cellVerts = 0;
    for (int y = 0; y < maze.h; y++)
        for (int x = 0; x < maze.w; x++) {
            if (!exploredAt(x, y)) continue;
            quad(x * cs, y * cs, (x + 1) * cs, (y + 1) * cs);
            cellVerts += 6;
        }
    const int passFirst = cellsFirst + cellVerts;

    // Passages: green connectors across open edges. Bright green where both
    // sides are explored, dim green where the edge leads into unexplored
    // territory (the frontier). Every open edge is visited exactly once via
    // the E/S checks.
    int passVerts = 0, frontierVerts = 0;
    const float pt = cs * 0.14f; // bar thickness
    const float pm = cs * 0.25f; // margin from cell corners
    for (int y = 0; y < maze.h; y++)
        for (int x = 0; x < maze.w; x++) {
            float x0 = x * cs, x1 = x0 + cs, z0 = y * cs, z1 = z0 + cs;
            if (x + 1 < maze.w && !maze.wall(x, y, Maze::E)) {
                bool a = exploredAt(x, y), b = exploredAt(x + 1, y);
                if (!a && !b) continue;
                if (a && b) {
                    quad(x1 - pt * 0.5f, z0 + pm, x1 + pt * 0.5f, z1 - pm);
                    passVerts += 6;
                } else {
                    quad(x1 - pt * 0.5f, z0 + pm, x1 + pt * 0.5f, z1 - pm);
                    frontierVerts += 6;
                }
            }
            if (y + 1 < maze.h && !maze.wall(x, y, Maze::S)) {
                bool a = exploredAt(x, y), b = exploredAt(x, y + 1);
                if (!a && !b) continue;
                if (a && b) {
                    quad(x0 + pm, z1 - pt * 0.5f, x1 - pm, z1 + pt * 0.5f);
                    passVerts += 6;
                } else {
                    quad(x0 + pm, z1 - pt * 0.5f, x1 - pm, z1 + pt * 0.5f);
                    frontierVerts += 6;
                }
            }
        }
    const int frontierFirst = passFirst + passVerts;
    const int wallsFirst = frontierFirst + frontierVerts;

    // Walls as thick solid bars (GL line width is unreliable in core profile).
    // Each wall has exactly one owner cell and is emitted when either side has
    // been explored.
    int wallVerts = 0;
    const float wt = cs * 0.10f;
    for (int y = 0; y < maze.h; y++)
        for (int x = 0; x < maze.w; x++) {
            bool self = exploredAt(x, y);
            float x0 = x * cs, x1 = x0 + cs, z0 = y * cs, z1 = z0 + cs;
            if (maze.wall(x, y, Maze::N) && (self || exploredAt(x, y - 1))) {
                quad(x0, z0 - wt * 0.5f, x1, z0 + wt * 0.5f);
                wallVerts += 6;
            }
            if (maze.wall(x, y, Maze::E) && (self || exploredAt(x + 1, y))) {
                quad(x1 - wt * 0.5f, z0, x1 + wt * 0.5f, z1);
                wallVerts += 6;
            }
            if (y == maze.h - 1 && maze.wall(x, y, Maze::S) && self) {
                quad(x0, z1 - wt * 0.5f, x1, z1 + wt * 0.5f);
                wallVerts += 6;
            }
            if (x == 0 && maze.wall(x, y, Maze::W) && self) {
                quad(x0 - wt * 0.5f, z0, x0 + wt * 0.5f, z1);
                wallVerts += 6;
            }
        }
    const int coneFirst = wallsFirst + wallVerts;

    // Camera view cone (where you are looking).
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    const float coneLen = cs * 1.3f, coneAng = 0.55f;
    float ca = std::cos(coneAng), sa = std::sin(coneAng);
    float lx = fx * ca - fz * sa, lz = fx * sa + fz * ca;
    float rx = fx * ca + fz * sa, rz = -fx * sa + fz * ca;
    vert(camX, camZ);
    vert(camX + lx * coneLen, camZ + lz * coneLen);
    vert(camX + rx * coneLen, camZ + rz * coneLen);
    const int camFirst = coneFirst + 3;

    // Camera marker: triangle pointing along the flight direction.
    float mx = -fz, mz = fx; // right vector
    vert(camX + fx * cs * 0.50f, camZ + fz * cs * 0.50f);
    vert(camX - fx * cs * 0.28f + mx * cs * 0.26f, camZ - fz * cs * 0.28f + mz * cs * 0.26f);
    vert(camX - fx * cs * 0.28f - mx * cs * 0.26f, camZ - fz * cs * 0.28f - mz * cs * 0.26f);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * sizeof(float)), v.data(), GL_DYNAMIC_DRAW);

    // Ortho over world XZ, north (-Z) up. Flipped b/t puts +Z at the bottom.
    Mat4 ortho = mat4Ortho(-pad, mapW + pad, mapH + pad, -pad, -1.0f, 1.0f);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_SCISSOR_TEST);
    glScissor(vpX, vpY, vpW, vpH);
    glViewport(vpX, vpY, vpW, vpH);
    glUseProgram(prog_);
    glUniformMatrix4fv(uMvp_, 1, GL_FALSE, ortho.m);

    glUniform4f(uColor_, 0.02f, 0.02f, 0.06f, 0.55f);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glUniform4f(uColor_, theme.wall[0] * 0.9f + 0.1f, theme.wall[1] * 0.9f + 0.1f,
                theme.wall[2] * 0.9f + 0.1f, 0.30f);
    glDrawArrays(GL_TRIANGLES, cellsFirst, cellVerts);

    glUniform4f(uColor_, 0.35f, 1.0f, 0.55f, 0.85f);
    glDrawArrays(GL_TRIANGLES, passFirst, passVerts);

    glUniform4f(uColor_, 0.35f, 1.0f, 0.55f, 0.40f);
    glDrawArrays(GL_TRIANGLES, frontierFirst, frontierVerts);

    glUniform4f(uColor_, theme.wall[0] * 0.5f + 0.5f, theme.wall[1] * 0.5f + 0.5f,
                theme.wall[2] * 0.5f + 0.5f, 0.95f);
    glDrawArrays(GL_TRIANGLES, wallsFirst, wallVerts);

    glUniform4f(uColor_, theme.vaporA[0], theme.vaporA[1], theme.vaporA[2], 0.16f);
    glDrawArrays(GL_TRIANGLES, coneFirst, 3);

    glUniform4f(uColor_, theme.vaporA[0], theme.vaporA[1], theme.vaporA[2], 1.0f);
    glDrawArrays(GL_TRIANGLES, camFirst, 3);

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
}
