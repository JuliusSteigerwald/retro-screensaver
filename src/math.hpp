#pragma once
#include <cmath>

struct Vec2 {
    float x, y;
};

struct Vec3 {
    float x, y, z;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};

inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(Vec3 v) { return std::sqrt(dot(v, v)); }
inline Vec3 normalize(Vec3 v) {
    float l = length(v);
    return l > 1e-6f ? v * (1.0f / l) : Vec3{0, 0, 0};
}

// Rodrigues rotation of v around unit axis by ang radians.
inline Vec3 rotateAround(Vec3 v, Vec3 axis, float ang) {
    float c = std::cos(ang), s = std::sin(ang);
    return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1.0f - c));
}

// Column-major 4x4 matrix. operator()(row, col).
struct Mat4 {
    float m[16];
    float& operator()(int r, int c) { return m[c * 4 + r]; }
    float operator()(int r, int c) const { return m[c * 4 + r]; }
};

inline Mat4 mat4Identity() {
    Mat4 r{};
    for (int i = 0; i < 4; i++) r(i, i) = 1.0f;
    return r;
}

inline Mat4 mat4Mul(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++) s += a(row, k) * b(k, c);
            r(row, c) = s;
        }
    return r;
}

// zNear/zFar, not near/far: those are reserved macros in Windows headers.
inline Mat4 mat4Perspective(float fovyRad, float aspect, float zNear, float zFar) {
    Mat4 r{};
    float f = 1.0f / std::tan(fovyRad * 0.5f);
    r(0, 0) = f / aspect;
    r(1, 1) = f;
    r(2, 2) = (zFar + zNear) / (zNear - zFar);
    r(2, 3) = (2.0f * zFar * zNear) / (zNear - zFar);
    r(3, 2) = -1.0f;
    return r;
}

inline Mat4 mat4Ortho(float l, float r, float b, float t, float n, float f) {
    Mat4 m{};
    m(0, 0) = 2.0f / (r - l);
    m(1, 1) = 2.0f / (t - b);
    m(2, 2) = -2.0f / (f - n);
    m(0, 3) = -(r + l) / (r - l);
    m(1, 3) = -(t + b) / (t - b);
    m(2, 3) = -(f + n) / (f - n);
    m(3, 3) = 1.0f;
    return m;
}

inline Mat4 mat4LookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    Mat4 m = mat4Identity();
    m(0, 0) = s.x;  m(0, 1) = s.y;  m(0, 2) = s.z;
    m(1, 0) = u.x;  m(1, 1) = u.y;  m(1, 2) = u.z;
    m(2, 0) = -f.x; m(2, 1) = -f.y; m(2, 2) = -f.z;
    m(0, 3) = -dot(s, eye);
    m(1, 3) = -dot(u, eye);
    m(2, 3) = dot(f, eye);
    return m;
}

// Shortest-path angular lerp from a to b by t in [0,1].
inline float lerpAngle(float a, float b, float t) {
    const float pi = 3.14159265f;
    float d = std::fmod(b - a + pi, 2.0f * pi);
    if (d < 0) d += 2.0f * pi;
    d -= pi;
    return a + d * t;
}
