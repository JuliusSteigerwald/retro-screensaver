#pragma once
#include "gl.hpp"
#include "math.hpp"
#include "maze.hpp"
#include "renderer.hpp" // Theme
#include <string>
#include <vector>

// Top-down minimap overlay in the top-right corner. Only cells the camera
// has visited (plus their neighbors) are drawn, so the map draws itself as
// the flight progresses.
class Minimap {
public:
    bool init(std::string& err);
    void shutdown();
    void render(const Maze& maze, const std::vector<uint8_t>& explored,
                float camX, float camZ, float yaw, float cellSize,
                int winW, int winH, const Theme& theme);

private:
    GLuint prog_ = 0;
    GLuint vao_ = 0, vbo_ = 0;
    GLint uMvp_ = -1, uColor_ = -1;
};
