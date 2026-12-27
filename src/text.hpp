#pragma once
#include "gl.hpp"
#include <string>
#include <vector>

// Renders monospace text as textured quads sampling a font atlas
// (assets/font/terminal.png: white 5x7 glyphs on black, 8x6 grid of 32px
// cells). The red channel is used as a mask and tinted phosphor green, so
// the result looks like an old green terminal. Drawn with an ortho
// projection in window-pixel coordinates; call it while the scene FBO is
// bound so the CRT post-process affects the text too.
class TextRenderer {
public:
    // Returns false if the font atlas could not be loaded (overlay disabled).
    bool init(const std::string& fontPath);
    void shutdown();
    bool available() const { return prog_ != 0; }

    // Draws lines top-left anchored at (x, y) in window pixels, with a dark
    // translucent panel and green border behind the text.
    // pixelScale = screen pixels per font pixel (glyph cell is 8x8 font px,
    // line advance is 10 font px).
    void draw(const std::vector<std::string>& lines, float x, float y,
              float pixelScale, int winW, int winH);

private:
    GLuint prog_ = 0, vao_ = 0, vbo_ = 0, fontTex_ = 0;
    GLint uMvp_ = -1, uFont_ = -1, uColor_ = -1, uUseFont_ = -1;
    int atlasCols_ = 8, atlasRows_ = 6;
};
