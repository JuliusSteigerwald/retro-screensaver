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
    v.reserve(4096);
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

    // Explored cells, slightly inset so the grid reads between them.
    int cellVerts = 0;
    const float in = cs * 0.10f;
    for (int y = 0; y < maze.h; y++)
        for (int x = 0; x < maze.w; x++) {
            if (!exploredAt(x, y)) continue;
            quad(x * cs + in, y * cs + in, (x + 1) * cs - in, (y + 1) * cs - in);
            cellVerts += 6;
        }
    const int wallsFirst = cellsFirst + cellVerts;

    // Walls bordering explored cells. Each wall has exactly one owner cell
    // (the southern cell owns its N wall, the western cell owns its E wall,
    // boundary S/W walls are owned by the edge cell) and is emitted when
    // either side has been explored.
    int wallVerts = 0;
    for (int y = 0; y < maze.h; y++)
        for (int x = 0; x < maze.w; x++) {
            bool self = exploredAt(x, y);
            float x0 = x * cs, x1 = x0 + cs, z0 = y * cs, z1 = z0 + cs;
            if (maze.wall(x, y, Maze::N) && (self || exploredAt(x, y - 1))) {
                vert(x0, z0); vert(x1, z0); wallVerts += 2;
            }
            if (maze.wall(x, y, Maze::E) && (self || exploredAt(x + 1, y))) {
                vert(x1, z0); vert(x1, z1); wallVerts += 2;
            }
            if (y == maze.h - 1 && maze.wall(x, y, Maze::S) && self) {
                vert(x0, z1); vert(x1, z1); wallVerts += 2;
            }
            if (x == 0 && maze.wall(x, y, Maze::W) && self) {
                vert(x0, z0); vert(x0, z1); wallVerts += 2;
            }
        }
    const int camFirst = wallsFirst + wallVerts;

    // Camera marker: triangle pointing along the flight direction.
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    float rx = -fz, rz = fx;
    vert(camX + fx * cs * 0.40f, camZ + fz * cs * 0.40f);
    vert(camX - fx * cs * 0.22f + rx * cs * 0.22f, camZ - fz * cs * 0.22f + rz * cs * 0.22f);
    vert(camX - fx * cs * 0.22f - rx * cs * 0.22f, camZ - fz * cs * 0.22f - rz * cs * 0.22f);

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

    glUniform4f(uColor_, theme.wall[0], theme.wall[1], theme.wall[2], 0.90f);
    glDrawArrays(GL_LINES, wallsFirst, wallVerts);

    glUniform4f(uColor_, theme.vaporA[0], theme.vaporA[1], theme.vaporA[2], 1.0f);
    glDrawArrays(GL_TRIANGLES, camFirst, 3);

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
}
