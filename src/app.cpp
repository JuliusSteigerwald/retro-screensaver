#include "app.hpp"
#include <cstdio>
#include <cstring>

static const std::vector<std::string>& helpLines() {
    static const std::vector<std::string> lines = {
        "3D MAZE // HELP",
        "ESC   QUIT",
        "N     NEW MAZE",
        "A     CYCLE ALGORITHM",
        "T     CYCLE THEME",
        "V     VAPORWAVE LIGHTING",
        "C     CRT SHADER",
        "M     MINIMAP",
        "X     CHAOTIC CAMERA",
        "SPACE PAUSE / RESUME",
        "F     FULLSCREEN",
        "H     CLOSE THIS HELP",
    };
    return lines;
}

void printControls() {
    printf(
        "Controls:\n"
        "  ESC   quit\n"
        "  N     new maze (same algorithm, new seed)\n"
        "  A     cycle maze algorithm and regenerate\n"
        "  T     cycle color theme\n"
        "  V     toggle vaporwave lighting\n"
        "  C     toggle CRT shader\n"
        "  M     toggle minimap\n"
        "  X     toggle chaotic camera\n"
        "  SPACE pause/resume flight\n"
        "  F     toggle fullscreen\n"
        "  H     toggle on-screen help\n");
}

bool App::init(std::string& err) {
    std::random_device rd;
    rng_.seed(rd());
    if (!renderer_.init(err)) return false;
    if (!minimap_.init(err)) return false;
    if (!postfx_.init(err)) return false;
    textures_.load("assets"); // tolerates missing files, prints warnings
    text_.init("assets/font/terminal.png"); // tolerates missing font
    camera_.params.cellSize = cellSize_;
    camera_.params.chaotic = chaos_;
    newMaze();
    return true;
}

void App::shutdown() {
    renderer_.shutdown();
    minimap_.shutdown();
    postfx_.shutdown();
    text_.shutdown();
    textures_.shutdown();
}

bool App::resize(int w, int h, std::string& err) {
    winW_ = w;
    winH_ = h;
    return postfx_.resize(w, h, err);
}

void App::newMaze() {
    uint32_t seed = rng_();
    maze_.generate(mazeW_, mazeH_, algo_, seed);
    explored_.assign((size_t)mazeW_ * mazeH_, 0);
    renderer_.rebuild(maze_, cellSize_, wallHeight_, rng_, textures_, pictureChance_);
    camera_.reset(maze_, rng_);
    markExplored();
    printf("[maze] %dx%d, algorithm: %s, seed: %u\n", mazeW_, mazeH_,
           mazeAlgoName(algo_), (unsigned)seed);
}

void App::markExplored() {
    const float cs = cellSize_;
    Vec3 p = camera_.position();
    int cx = (int)(p.x / cs);
    int cy = (int)(p.z / cs);
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx, y = cy + dy;
            if (x >= 0 && x < maze_.w && y >= 0 && y < maze_.h)
                explored_[(size_t)y * maze_.w + x] = 1;
        }
}

void App::update(float dt) {
    time_ += dt;
    if (!paused_) {
        camera_.update(dt, maze_, rng_);
        markExplored();
    }
}

void App::render() {
    if (winW_ <= 0 || winH_ <= 0) return;
    const Theme& th = kThemes[themeIdx_];
    postfx_.begin(th.fog);
    Vec3 eye = camera_.position();
    Mat4 view = mat4LookAt(eye, eye + camera_.forward(), camera_.up());
    float aspect = (float)winW_ / (float)winH_;
    Mat4 proj = mat4Perspective(70.0f * 3.14159265f / 180.0f, aspect, 0.05f, 300.0f);
    renderer_.render(view, proj, eye, th, time_, vapor_, cellSize_ * 1.1f, cellSize_ * 5.0f, textures_);
    if (minimapOn_)
        minimap_.render(maze_, explored_, eye.x, eye.z, camera_.yaw(), cellSize_,
                        winW_, winH_, th);
    if (helpVisible_ && text_.available()) {
        float s = winH_ / 180.0f;
        if (s < 2.0f) s = 2.0f;
        text_.draw(helpLines(), 48.0f, 48.0f, s, winW_, winH_);
    }
    postfx_.end(winW_, winH_, time_, crt_);
}

void App::onKey(Key k) {
    switch (k) {
        case Key::NewMaze:
            newMaze();
            break;
        case Key::CycleAlgo:
            algo_ = (MazeAlgo)(((int)algo_ + 1) % (int)MazeAlgo::Count);
            newMaze();
            break;
        case Key::CycleTheme:
            themeIdx_ = (themeIdx_ + 1) % kThemeCount;
            printf("[theme] %s\n", kThemes[themeIdx_].name);
            break;
        case Key::ToggleVapor:
            vapor_ = !vapor_;
            printf("[vaporwave] %s\n", vapor_ ? "on" : "off");
            break;
        case Key::ToggleCRT:
            crt_ = !crt_;
            printf("[crt] %s\n", crt_ ? "on" : "off");
            break;
        case Key::ToggleMinimap:
            minimapOn_ = !minimapOn_;
            printf("[minimap] %s\n", minimapOn_ ? "on" : "off");
            break;
        case Key::ToggleChaos:
            chaos_ = !chaos_;
            camera_.params.chaotic = chaos_;
            printf("[chaos] %s\n", chaos_ ? "on" : "off");
            break;
        case Key::TogglePause:
            paused_ = !paused_;
            printf("[pause] %s\n", paused_ ? "on" : "off");
            break;
        case Key::Help:
            helpVisible_ = !helpVisible_;
            printf("[help] %s\n", helpVisible_ ? "on" : "off");
            break;
    }
}

void App::setPictureChance(float c) {
    pictureChance_ = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
    newMaze();
}

bool App::saveScreenshot(const char* path, std::string& err) {
    if (winW_ <= 0 || winH_ <= 0) {
        err = "nothing to capture";
        return false;
    }
    std::vector<uint8_t> px((size_t)winW_ * winH_ * 4);
    glReadPixels(0, 0, winW_, winH_, GL_RGBA, GL_UNSIGNED_BYTE, px.data());

    FILE* f = fopen(path, "wb");
    if (!f) {
        err = "cannot open output file";
        return false;
    }
    // 24-bit BMP, bottom-up rows (matches glReadPixels order), BGR pixels.
    int rowBytes = winW_ * 3;
    int padding = (4 - (rowBytes % 4)) % 4;
    int imgSize = (rowBytes + padding) * winH_;
    int fileSize = 54 + imgSize;
    uint8_t header[54] = {};
    header[0] = 'B';
    header[1] = 'M';
    memcpy(header + 2, &fileSize, 4);
    int off = 54;
    memcpy(header + 10, &off, 4);
    int dibSize = 40;
    memcpy(header + 14, &dibSize, 4);
    memcpy(header + 18, &winW_, 4);
    memcpy(header + 22, &winH_, 4);
    short planes = 1, bpp = 24;
    memcpy(header + 26, &planes, 2);
    memcpy(header + 28, &bpp, 2);
    memcpy(header + 34, &imgSize, 4);
    fwrite(header, 1, 54, f);

    std::vector<uint8_t> row((size_t)rowBytes + padding, 0);
    for (int y = 0; y < winH_; y++) {
        const uint8_t* src = &px[(size_t)y * winW_ * 4];
        for (int x = 0; x < winW_; x++) {
            row[x * 3 + 0] = src[x * 4 + 2]; // B
            row[x * 3 + 1] = src[x * 4 + 1]; // G
            row[x * 3 + 2] = src[x * 4 + 0]; // R
        }
        fwrite(row.data(), 1, row.size(), f);
    }
    fclose(f);
    return true;
}
