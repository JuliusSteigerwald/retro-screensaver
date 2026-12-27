#pragma once
#include "gl.hpp"
#include <string>

// Renders the whole scene into an offscreen framebuffer, then draws it back
// through a fullscreen pass that can apply a CRT effect (curvature, scanlines,
// chromatic aberration, vignette, flicker).
class PostFX {
public:
    bool init(std::string& err);
    void shutdown();
    bool resize(int w, int h, std::string& err);
    void begin(const float fogColor[3]);
    void end(int winW, int winH, float time, bool crtEnabled, float offT);
    // offT: seconds into the power-off sequence, or negative when inactive.

private:
    GLuint fbo_ = 0, colorTex_ = 0, depthRb_ = 0;
    GLuint prog_ = 0, vao_ = 0;
    GLint uScene_ = -1, uRes_ = -1, uTime_ = -1, uEnabled_ = -1, uBootT_ = -1, uOffT_ = -1;
    int w_ = 0, h_ = 0;
};
