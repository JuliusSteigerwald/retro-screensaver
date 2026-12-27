#include "text.hpp"
#include "glutil.hpp"
#include "math.hpp"
#include "texture.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>

// MUST match CHARSET in tools/generate_assets.py.
static const char* kCharset = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.:/()!?";

static const char* kVertSrc = R"(#version 330 core
layout(location = 0) in vec2 aPos; // window pixels, y down
layout(location = 1) in vec2 aUV;
uniform mat4 uMVP;
out vec2 vUV;
void main() {
    vUV = aUV;
    gl_Position = uMVP * vec4(aPos, 0.0, 1.0);
})";

static const char* kFragSrc = R"(#version 330 core
in vec2 vUV;
uniform sampler2D uFont;
uniform vec4 uColor;
uniform int uUseFont;
out vec4 fragColor;
void main() {
    if (uUseFont == 1) {
        float m = texture(uFont, vUV).r; // glyph mask
        fragColor = vec4(uColor.rgb * m, uColor.a * m);
    } else {
        fragColor = uColor;
    }
})";

bool TextRenderer::init(const std::string& fontPath) {
    int w, h;
    std::vector<uint8_t> px;
    if (!readPNGFile(fontPath, w, h, px)) {
        printf("[text] font atlas %s unavailable, help overlay disabled\n", fontPath.c_str());
        return false;
    }
    // Flip rows vertically so memory row 0 is the image bottom (GL v=0).
    std::vector<uint8_t> flipped(px.size());
    for (int y = 0; y < h; y++)
        memcpy(&flipped[(size_t)y * w * 4], &px[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);

    glGenTextures(1, &fontTex_);
    glBindTexture(GL_TEXTURE_2D, fontTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    std::string err;
    prog_ = glMakeProgram(kVertSrc, kFragSrc, err);
    if (!prog_) {
        printf("[text] shader error: %s\n", err.c_str());
        return false;
    }
    uMvp_ = glGetUniformLocation(prog_, "uMVP");
    uFont_ = glGetUniformLocation(prog_, "uFont");
    uColor_ = glGetUniformLocation(prog_, "uColor");
    uUseFont_ = glGetUniformLocation(prog_, "uUseFont");

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);

    atlasCols_ = 8;
    atlasRows_ = (int)std::strlen(kCharset) / atlasCols_ + 1; // 45 chars -> 6 rows
    printf("[text] font atlas loaded (%dx%d)\n", w, h);
    return true;
}

void TextRenderer::shutdown() {
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (fontTex_) glDeleteTextures(1, &fontTex_);
    if (prog_) glDeleteProgram(prog_);
    vbo_ = vao_ = fontTex_ = prog_ = 0;
}

void TextRenderer::draw(const std::vector<std::string>& lines, float x, float y,
                        float pixelScale, int winW, int winH) {
    if (!prog_ || lines.empty() || winW <= 0 || winH <= 0) return;
    const float s = pixelScale;
    const float cellW = 8.0f * s;   // glyph cell width in px
    const float cellH = 8.0f * s;
    const float lineH = 10.0f * s;  // line advance
    const float pad = 2.0f * s;     // panel padding

    size_t maxLen = 0;
    for (const auto& l : lines) maxLen = std::max(maxLen, l.size());
    const float textW = maxLen * cellW;
    const float textH = lines.size() * lineH;

    std::vector<float> v; // pos2 + uv2 per vertex
    v.reserve(4096);
    auto vert = [&](float px, float py, float u, float vv) {
        v.push_back(px); v.push_back(py); v.push_back(u); v.push_back(vv);
    };
    auto quad = [&](float x0, float y0, float x1, float y1) {
        vert(x0, y0, 0, 0); vert(x1, y0, 0, 0); vert(x1, y1, 0, 0);
        vert(x0, y0, 0, 0); vert(x1, y1, 0, 0); vert(x0, y1, 0, 0);
    };

    // Panel + border (solid color mode).
    const float px0 = x - pad, py0 = y - pad;
    const float px1 = x + textW + pad, py1 = y + textH + pad * 0.5f;
    quad(px0, py0, px1, py1);
    const int panelVerts = 6;
    const float b = 1.5f;
    quad(px0, py0, px1, py0 + b);           // top
    quad(px0, py1 - b, px1, py1);           // bottom
    quad(px0, py0, px0 + b, py1);           // left
    quad(px1 - b, py0, px1, py1);           // right
    const int borderVerts = 24;

    // Glyphs (font mode). Grid row 0 is the image top; after the vertical
    // flip on upload it sits at high v.
    const int glyphsFirst = panelVerts + borderVerts;
    for (size_t li = 0; li < lines.size(); li++) {
        const std::string& line = lines[li];
        for (size_t ci = 0; ci < line.size(); ci++) {
            const char* hit = strchr(kCharset, line[ci]);
            if (!hit) continue; // unknown char: leave blank, keep advance
            int idx = (int)(hit - kCharset);
            int gx = idx % atlasCols_;
            int gy = idx / atlasCols_;
            float u0 = (float)gx / atlasCols_;
            float u1 = (float)(gx + 1) / atlasCols_;
            float v1 = 1.0f - (float)gy / atlasRows_;       // cell top
            float v0 = 1.0f - (float)(gy + 1) / atlasRows_; // cell bottom
            float cx = x + ci * cellW;
            float cy = y + li * lineH;
            vert(cx, cy, u0, v1);                 // top-left
            vert(cx + cellW, cy, u1, v1);         // top-right
            vert(cx + cellW, cy + cellH, u1, v0); // bottom-right
            vert(cx, cy, u0, v1);
            vert(cx + cellW, cy + cellH, u1, v0);
            vert(cx, cy + cellH, u0, v0);         // bottom-left
        }
    }
    const int glyphVerts = (int)(v.size() / 4) - glyphsFirst;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0, 0, winW, winH);
    glUseProgram(prog_);
    Mat4 ortho = mat4Ortho(0, (float)winW, (float)winH, 0, -1.0f, 1.0f); // y down
    glUniformMatrix4fv(uMvp_, 1, GL_FALSE, ortho.m);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTex_);
    glUniform1i(uFont_, 0);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * sizeof(float)), v.data(), GL_DYNAMIC_DRAW);

    glUniform1i(uUseFont_, 0);
    glUniform4f(uColor_, 0.01f, 0.03f, 0.015f, 0.78f); // dark green-black panel
    glDrawArrays(GL_TRIANGLES, 0, panelVerts);
    glUniform4f(uColor_, 0.20f, 0.80f, 0.35f, 0.60f);  // green border
    glDrawArrays(GL_TRIANGLES, panelVerts, borderVerts);

    glUniform1i(uUseFont_, 1);
    glUniform4f(uColor_, 0.35f, 1.0f, 0.50f, 1.0f);    // phosphor green text
    glDrawArrays(GL_TRIANGLES, glyphsFirst, glyphVerts);

    glDisable(GL_BLEND);
    glBindVertexArray(0);
}
