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
uniform float uBootT; // seconds since startup; >= BOOT_DUR means boot is done
uniform float uOffT;  // seconds into power-off; negative when inactive
uniform int uEnabled;
out vec4 fragColor;

const float BOOT_DUR = 1.35;
const float OFF_DUR = 0.60;

void main() {
    vec2 uv = vUV;
    vec3 col;
    bool booting = uBootT < BOOT_DUR;

    if (uOffT >= 0.0) {
        // --- CRT power-off: vertical collapse -> horizontal collapse ->
        // dot fade, white-hot while collapsing. Stays black once done. ---
        float t = uOffT < OFF_DUR ? uOffT : OFF_DUR;
        float sx = 1.0, sy = 1.0, bright = 1.0;
        if (t < 0.30) {
            float p = t / 0.30;
            sy = mix(1.0, 0.012, p * p); // ease-in vertical collapse
            bright = mix(1.0, 3.0, p);
        } else if (t < 0.45) {
            float p = (t - 0.30) / 0.15;
            sx = mix(1.0, 0.06, p * p);
            sy = 0.012;
            bright = 3.0;
        } else {
            float p = (t - 0.45) / (OFF_DUR - 0.45);
            sx = mix(0.06, 0.0, p);
            sy = sx;
            bright = mix(3.0, 0.0, p);
        }
        vec2 cc = uv * 2.0 - 1.0;
        if (abs(cc.x) > sx || abs(cc.y) > sy || bright <= 0.001) {
            col = vec3(0.0);
        } else {
            vec2 src = vec2(cc.x / max(sx, 1e-4), cc.y / max(sy, 1e-4)) * 0.5 + 0.5;
            col = texture(uScene, src).rgb * bright;
            col = mix(col, vec3(1.0), clamp((bright - 1.0) * 0.45, 0.0, 0.85));
        }
        if (uEnabled == 1)
            col *= 0.90 + 0.10 * sin(uv.y * uRes.y * 3.14159265);
    } else if (booting) {
        // --- CRT power-on sequence: dot -> horizontal line -> vertical
        // expansion (with overshoot) -> brightness settle, plus static. ---
        float t = uBootT;
        float sx = 1.0, sy = 1.0, bright = 1.0, noiseAmt = 0.0;
        if (t < 0.10) {
            // cathode dot warming up
            float p = t / 0.10;
            sx = mix(0.015, 0.06, p);
            sy = sx;
            bright = mix(0.3, 3.5, p);
            noiseAmt = 0.6 * (1.0 - p);
        } else if (t < 0.28) {
            // horizontal line stretch (ease-out)
            float p = (t - 0.10) / 0.18;
            float e = 1.0 - pow(1.0 - p, 3.0);
            sx = mix(0.06, 1.0, e);
            sy = 0.012;
            bright = 3.5;
            noiseAmt = 0.4 * (1.0 - p);
        } else if (t < 0.85) {
            // vertical expansion with ease-out-back overshoot
            float p = (t - 0.28) / 0.57;
            float c1 = 1.70158, c3 = c1 + 1.0;
            float e = 1.0 + c3 * pow(p - 1.0, 3.0) + c1 * pow(p - 1.0, 2.0);
            sx = 1.0;
            sy = mix(0.012, 1.0, e);
            bright = mix(3.5, 1.5, p);
            noiseAmt = 0.3 * (1.0 - p);
        } else {
            // settle: flash decays, tiny vertical jitter
            float p = (t - 0.85) / (BOOT_DUR - 0.85);
            sx = 1.0;
            sy = 1.0 + 0.008 * sin(t * 80.0) * (1.0 - p);
            bright = mix(1.5, 1.0, p);
            noiseAmt = 0.12 * (1.0 - p);
        }
        vec2 cc = uv * 2.0 - 1.0;
        if (abs(cc.x) > sx || abs(cc.y) > sy) {
            col = vec3(0.0);
        } else {
            // the raster is compressed into the band: sample the scene
            // squished into the dot/line, white-hot while bright
            vec2 src = vec2(cc.x / sx, cc.y / sy) * 0.5 + 0.5;
            col = texture(uScene, src).rgb * bright;
            col = mix(col, vec3(1.0), clamp((bright - 1.0) * 0.45, 0.0, 0.85));
        }
        // animated blocky static
        float n = fract(sin(dot(floor(uv * uRes * 0.5) + floor(uTime * 60.0),
                                vec2(12.9898, 78.233))) * 43758.5453);
        col += (n - 0.5) * noiseAmt;
        // screen-space CRT effects only while booting (curvature and
        // aberration resume once the tube has warmed up)
        if (uEnabled == 1) {
            col *= 0.90 + 0.10 * sin(uv.y * uRes.y * 3.14159265);
            col *= 1.0 - 0.15 * dot(cc, cc);
        }
    } else if (uEnabled == 1) {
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
    uBootT_ = glGetUniformLocation(prog_, "uBootT");
    uOffT_ = glGetUniformLocation(prog_, "uOffT");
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

void PostFX::end(int winW, int winH, float time, bool crtEnabled, float offT) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, winW, winH);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(prog_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex_);
    glUniform1i(uScene_, 0);
    glUniform2f(uRes_, (float)w_, (float)h_);
    glUniform1f(uTime_, time);
    glUniform1f(uBootT_, time); // time since startup drives the boot sequence
    glUniform1f(uOffT_, offT);
    glUniform1i(uEnabled_, crtEnabled ? 1 : 0);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}
