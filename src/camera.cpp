#include "camera.hpp"
#include <cmath>

void Camera::reset(const Maze& maze, std::mt19937& rng) {
    curX_ = (int)(rng() % (uint32_t)maze.w);
    curY_ = (int)(rng() % (uint32_t)maze.h);
    prevX_ = prevY_ = -1;
    const float cs = params.cellSize;
    pos_ = Vec3{(curX_ + 0.5f) * cs, params.eyeHeight, (curY_ + 0.5f) * cs};
    roll_ = rollVel_ = 0;
    bobPhase_ = 0;
    pitch_ = 0;
    chooseNext(maze, rng);
    float dx = (nextX_ + 0.5f) * cs - pos_.x;
    float dz = (nextY_ + 0.5f) * cs - pos_.z;
    yaw_ = std::atan2(-dx, -dz);
}

void Camera::chooseNext(const Maze& maze, std::mt19937& rng) {
    int opts[4], n = 0;
    for (int pass = 0; pass < 2 && n == 0; pass++) {
        for (int d = 0; d < 4; d++) {
            int nx = curX_ + Maze::DX[d], ny = curY_ + Maze::DY[d];
            if (nx < 0 || nx >= maze.w || ny < 0 || ny >= maze.h) continue;
            bool open = !maze.wall(curX_, curY_, Maze::BIT[d]);
            // chaotic mode: occasionally clip through a wall
            if (!open && params.chaotic && (int)(rng() % 100) < 20) open = true;
            if (!open) continue;
            bool isPrev = (nx == prevX_ && ny == prevY_);
            // avoid immediate backtracking unless it is the only way
            // (in chaotic mode we sometimes allow it anyway)
            if (isPrev && pass == 0 && (!params.chaotic || (int)(rng() % 100) < 70)) continue;
            opts[n++] = d;
        }
    }
    if (n == 0) { // fully boxed in (should not happen): stay put
        nextX_ = curX_;
        nextY_ = curY_;
        return;
    }
    int d = opts[rng() % (uint32_t)n];
    nextX_ = curX_ + Maze::DX[d];
    nextY_ = curY_ + Maze::DY[d];
}

void Camera::update(float dt, const Maze& maze, std::mt19937& rng) {
    const float cs = params.cellSize;
    Vec3 target{(nextX_ + 0.5f) * cs, 0, (nextY_ + 0.5f) * cs};
    float dx = target.x - pos_.x, dz = target.z - pos_.z;
    float dist = std::sqrt(dx * dx + dz * dz);

    float speed = params.speed;
    if (params.chaotic)
        speed *= 0.8f + 0.5f * (0.5f + 0.5f * std::sin(bobPhase_ * 0.53f));

    float step = speed * dt;
    if (dist <= step || dist < 1e-4f) {
        pos_.x = target.x;
        pos_.z = target.z;
        prevX_ = curX_;
        prevY_ = curY_;
        curX_ = nextX_;
        curY_ = nextY_;
        chooseNext(maze, rng);
    } else {
        float inv = 1.0f / dist;
        float dirX = dx * inv, dirZ = dz * inv;
        pos_.x += dirX * step;
        pos_.z += dirZ * step;
        float desired = std::atan2(-dirX, -dirZ);
        float t = 1.0f - std::exp(-7.0f * dt);
        yaw_ = lerpAngle(yaw_, desired, t);
    }

    bobPhase_ += dt * (params.chaotic ? 8.5f : 5.5f);
    pos_.y = params.eyeHeight + std::sin(bobPhase_) * 0.05f;

    if (params.chaotic) {
        // random barrel-roll impulses (~0.6 per second)
        if (std::generate_canonical<float, 16>(rng) < 0.6f * dt) {
            float dir = (rng() % 2) ? 1.0f : -1.0f;
            rollVel_ += dir * (1.5f + (float)(rng() % 100) / 40.0f);
        }
        // damped spring back to level flight
        rollVel_ += (-roll_ * 25.0f - rollVel_ * 3.5f) * dt;
        roll_ += rollVel_ * dt;
        if (roll_ > 1.3f) { roll_ = 1.3f; rollVel_ = 0; }
        if (roll_ < -1.3f) { roll_ = -1.3f; rollVel_ = 0; }
        pitch_ = std::sin(bobPhase_ * 0.31f) * 0.06f;
    } else {
        roll_ *= std::exp(-6.0f * dt);
        rollVel_ = 0;
        pitch_ = 0;
    }
}

Vec3 Camera::forward() const {
    float cp = std::cos(pitch_);
    return normalize(Vec3{-std::sin(yaw_) * cp, std::sin(pitch_), -std::cos(yaw_) * cp});
}

Vec3 Camera::up() const {
    Vec3 f = forward();
    Vec3 right = normalize(cross(f, Vec3{0, 1, 0}));
    Vec3 u = cross(right, f);
    return rotateAround(u, f, roll_);
}
