#include "postfx.hpp"
#include "glutil.hpp"

static const char* kVertSrc = R"(#version 330 core
out vec2 vUV;
void main() {
    // Fullscreen triangle generated from the vertex ID; no VBO needed.
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
})";

static const char* kFragSrc = R"(#version 330 core
in vec2 vUV;
uniform sampler2D uScene;
uniform vec2 uRes;
uniform float uTime;
uniform int uEnabled;
out vec4 fragColor;
void main() {
    vec2 uv = vUV;
    vec3 col;
    if (uEnabled == 1) {
        // subtle CRT curvature
        vec2 cc = uv * 2.0 - 1.0;
        float d = dot(cc, cc);
        uv += cc * d * 0.035;
        if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
            fragColor = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
        // chromatic aberration, stronger toward the edges
        float ab = 0.0008 + 0.0015 * d;
        col.r = texture(uScene, uv + vec2(ab, 0.0)).r;
        col.g = texture(uScene, uv).g;
        col.b = texture(uScene, uv - vec2(ab, 0.0)).b;
        // scanlines
        col *= 0.90 + 0.10 * sin(uv.y * uRes.y * 3.14159265);
        // vignette
        col *= 1.0 - 0.15 * d;
        // gentle flicker and a warm tube tint
        col *= 0.985 + 0.015 * sin(uTime * 47.0);
        col *= vec3(1.02, 1.0, 0.98);
    } else {
        col = texture(uScene, uv).rgb;
    }
    fragColor = vec4(col, 1.0);
})";

bool PostFX::init(std::string& err) {
    prog_ = glMakeProgram(kVertSrc, kFragSrc, err);
    if (!prog_) return false;
    uScene_ = glGetUniformLocation(prog_, "uScene");
    uRes_ = glGetUniformLocation(prog_, "uRes");
    uTime_ = glGetUniformLocation(prog_, "uTime");
    uEnabled_ = glGetUniformLocation(prog_, "uEnabled");
    glGenVertexArrays(1, &vao_); // empty VAO; core profile requires one to be bound
    return true;
}

void PostFX::shutdown() {
    if (fbo_) glDeleteFramebuffers(1, &fbo_);
    if (colorTex_) glDeleteTextures(1, &colorTex_);
    if (depthRb_) glDeleteRenderbuffers(1, &depthRb_);
    if (prog_) glDeleteProgram(prog_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    fbo_ = colorTex_ = depthRb_ = prog_ = vao_ = 0;
}

bool PostFX::resize(int w, int h, std::string& err) {
    if (w <= 0 || h <= 0) return true;
    w_ = w;
    h_ = h;
    if (fbo_) glDeleteFramebuffers(1, &fbo_);
    if (colorTex_) glDeleteTextures(1, &colorTex_);
    if (depthRb_) glDeleteRenderbuffers(1, &depthRb_);
    fbo_ = colorTex_ = depthRb_ = 0;

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);

    glGenTextures(1, &colorTex_);
    glBindTexture(GL_TEXTURE_2D, colorTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex_, 0);

    glGenRenderbuffers(1, &depthRb_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRb_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRb_);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        err = "postfx framebuffer incomplete (status 0x" + std::to_string(status) + ")";
        return false;
    }
    return true;
}

void PostFX::begin(const float fogColor[3]) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, w_, h_);
    glClearColor(fogColor[0], fogColor[1], fogColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void PostFX::end(int winW, int winH, float time, bool crtEnabled) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, winW, winH);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(prog_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex_);
    glUniform1i(uScene_, 0);
    glUniform2f(uRes_, (float)w_, (float)h_);
    glUniform1f(uTime_, time);
    glUniform1i(uEnabled_, crtEnabled ? 1 : 0);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}
