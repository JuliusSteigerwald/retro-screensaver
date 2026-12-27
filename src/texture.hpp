#pragma once
#include "gl.hpp"
#include <string>
#include <vector>

// Decodes a PNG file to RGBA8 pixels (top row first). Returns false on error.
bool readPNGFile(const std::string& path, int& w, int& h, std::vector<uint8_t>& out);

// Loads PNG textures from the assets directory:
//   assets/textures/{wall,floor,ceiling}.png - tiling grayscale modulation
//                                               maps (multiplied with theme colors)
//   assets/pictures/*.png                    - fun wall posters, packed at runtime
//                                               into a single atlas texture
// Missing files are tolerated: tiling textures fall back to neutral white,
// a missing pictures directory simply means no posters.
struct TextureSet {
    GLuint wallTex = 0, floorTex = 0, ceilTex = 0;
    GLuint atlas = 0;
    int atlasCols = 0, atlasRows = 0;
    int tileSize = 256;
    int pictureCount = 0;

    bool load(const std::string& assetsDir);
    void shutdown();
};
