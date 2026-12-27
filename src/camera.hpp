#pragma once
#include "math.hpp"
#include "maze.hpp"
#include <random>

// First-person camera that flies through the maze corridors, waypoint by
// waypoint (cell center to cell center), like the original screensaver.
// Chaotic mode adds wall clipping, barrel rolls and speed wobble.
class Camera {
public:
    struct Params {
        float cellSize = 4.0f;
        float eyeHeight = 1.6f;
        float speed = 3.4f;
        bool chaotic = false;
    };
    Params params;

    void reset(const Maze& maze, std::mt19937& rng);
    void update(float dt, const Maze& maze, std::mt19937& rng);

    Vec3 position() const { return pos_; }
    Vec3 forward() const;
    Vec3 up() const;
    float yaw() const { return yaw_; }
    int cellX() const { return curX_; }
    int cellY() const { return curY_; }

private:
    void chooseNext(const Maze& maze, std::mt19937& rng);

    Vec3 pos_{0, 0, 0};
    float yaw_ = 0, pitch_ = 0, roll_ = 0, rollVel_ = 0;
    float bobPhase_ = 0;
    int curX_ = 0, curY_ = 0, prevX_ = -1, prevY_ = -1;
    int nextX_ = 0, nextY_ = 0;
};
