#include "texture.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>
#include <png.h>

bool readPNGFile(const std::string& path, int& w, int& h, std::vector<uint8_t>& out) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&image, path.c_str())) {
        printf("[textures] cannot read %s\n", path.c_str());
        return false;
    }
    image.format = PNG_FORMAT_RGBA;
    w = (int)image.width;
    h = (int)image.height;
    out.resize((size_t)w * h * 4);
    if (!png_image_finish_read(&image, nullptr, out.data(), 0, nullptr)) {
        printf("[textures] cannot decode %s\n", path.c_str());
        png_image_free(&image);
        return false;
    }
    png_image_free(&image);
    return true;
}

static GLuint makeTexture(int w, int h, const uint8_t* data, bool repeat, bool mips) {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    if (mips) glGenerateMipmap(GL_TEXTURE_2D);
    return t;
}

static GLuint whiteTexture() {
    const uint8_t white[4] = {255, 255, 255, 255};
    return makeTexture(1, 1, white, true, false);
}

static GLuint loadTiling(const std::string& path) {
    namespace fs = std::filesystem;
    if (!fs::exists(path)) {
        printf("[textures] %s not found, using plain white\n", path.c_str());
        return whiteTexture();
    }
    int w, h;
    std::vector<uint8_t> px;
    if (!readPNGFile(path, w, h, px)) return whiteTexture();
    return makeTexture(w, h, px.data(), true, true);
}

// Aspect-fit src into a tileSize x tileSize tile (bilinear), letterboxed with
// dark slate. Output rows are flipped vertically so that memory row 0 is the
// image bottom (GL texture v=0), i.e. the tile is in GL orientation.
static void scaleIntoTile(const std::vector<uint8_t>& src, int sw, int sh,
                          std::vector<uint8_t>& tile, int tileSize) {
    const uint8_t bg[4] = {24, 24, 32, 255};
    for (int i = 0; i < tileSize * tileSize; i++) memcpy(&tile[(size_t)i * 4], bg, 4);
    float scale = std::min((float)tileSize / sw, (float)tileSize / sh);
    int dw = std::max(1, (int)(sw * scale));
    int dh = std::max(1, (int)(sh * scale));
    int ox = (tileSize - dw) / 2;
    int oy = (tileSize - dh) / 2;
    for (int y = 0; y < dh; y++) {
        for (int x = 0; x < dw; x++) {
            float sx = (x + 0.5f) / scale - 0.5f;
            float sy = (y + 0.5f) / scale - 0.5f;
            int x0 = (int)std::floor(sx), y0 = (int)std::floor(sy);
            float fx = sx - x0, fy = sy - y0;
            int x1 = std::min(x0 + 1, sw - 1), y1 = std::min(y0 + 1, sh - 1);
            x0 = std::max(0, std::min(x0, sw - 1));
            y0 = std::max(0, std::min(y0, sh - 1));
            uint8_t out[4];
            for (int ch = 0; ch < 4; ch++) {
                float top = src[((size_t)y0 * sw + x0) * 4 + ch] * (1 - fx) +
                            src[((size_t)y0 * sw + x1) * 4 + ch] * fx;
                float bot = src[((size_t)y1 * sw + x0) * 4 + ch] * (1 - fx) +
                            src[((size_t)y1 * sw + x1) * 4 + ch] * fx;
                out[ch] = (uint8_t)(top * (1 - fy) + bot * fy);
            }
            // flip: image row y goes to tile row (tileSize-1 - (oy+y))
            int ty = tileSize - 1 - (oy + y);
            memcpy(&tile[((size_t)ty * tileSize + ox + x) * 4], out, 4);
        }
    }
}

bool TextureSet::load(const std::string& dir) {
    wallTex = loadTiling(dir + "/textures/wall.png");
    floorTex = loadTiling(dir + "/textures/floor.png");
    ceilTex = loadTiling(dir + "/textures/ceiling.png");

    namespace fs = std::filesystem;
    std::vector<fs::path> files;
    std::string picDir = dir + "/pictures";
    if (fs::exists(picDir)) {
        for (const auto& e : fs::directory_iterator(picDir))
            if (e.path().extension() == ".png") files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    if (files.empty()) {
        printf("[textures] no pictures in %s (posters disabled)\n", picDir.c_str());
        return true;
    }

    const int TILE = tileSize;
    atlasCols = (int)std::ceil(std::sqrt((double)files.size()));
    atlasRows = ((int)files.size() + atlasCols - 1) / atlasCols;
    const int AW = atlasCols * TILE, AH = atlasRows * TILE;
    std::vector<uint8_t> atlasData((size_t)AW * AH * 4, 0);

    for (size_t i = 0; i < files.size(); i++) {
        int w, h;
        std::vector<uint8_t> px;
        if (!readPNGFile(files[i].string(), w, h, px)) continue; // leaves a blank tile
        std::vector<uint8_t> tile((size_t)TILE * TILE * 4);
        scaleIntoTile(px, w, h, tile, TILE);
        int gx = (int)(i % atlasCols), gy = (int)(i / atlasCols);
        // grid row 0 sits at memory bottom (v low); tile rows already GL-flipped
        int cx = gx * TILE, cy = gy * TILE;
        for (int y = 0; y < TILE; y++)
            memcpy(&atlasData[((size_t)(cy + y) * AW + cx) * 4],
                   &tile[(size_t)y * TILE * 4], (size_t)TILE * 4);
    }
    pictureCount = (int)files.size();
    atlas = makeTexture(AW, AH, atlasData.data(), false, false);
    printf("[textures] picture atlas: %d x %d tiles, %d pictures\n",
           atlasCols, atlasRows, pictureCount);
    return true;
}

void TextureSet::shutdown() {
    if (wallTex) glDeleteTextures(1, &wallTex);
    if (floorTex) glDeleteTextures(1, &floorTex);
    if (ceilTex) glDeleteTextures(1, &ceilTex);
    if (atlas) glDeleteTextures(1, &atlas);
    wallTex = floorTex = ceilTex = atlas = 0;
    pictureCount = 0;
}
