#include "app.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

const int App::kSizes[3] = {12, 16, 20};

static const std::vector<std::string>& helpLines() {
    static const std::vector<std::string> lines = {
        "3D MAZE // HELP",
        "ESC   QUIT",
        "N     NEW MAZE",
        "A     CYCLE ALGORITHM",
        "G     MAZE SIZE",
        "T     CYCLE THEME",
        "V     VAPORWAVE LIGHTING",
        "C     CRT SHADER",
        "M     MINIMAP",
        "X     CHAOTIC CAMERA",
        "SPACE PAUSE / RESUME",
        "F     FULLSCREEN",
        "F12   SCREENSHOT",
        "H     CLOSE THIS HELP",
    };
    return lines;
}

void printControls() {
    printf(
        "Controls:\n"
        "  ESC   quit (CRT power-off)\n"
        "  N     new maze (same algorithm, new seed)\n"
        "  A     cycle maze algorithm and regenerate\n"
        "  G     cycle maze size (12 / 16 / 20)\n"
        "  T     cycle color theme\n"
        "  V     toggle vaporwave lighting\n"
        "  C     toggle CRT shader\n"
        "  M     toggle minimap\n"
        "  X     toggle chaotic camera\n"
        "  SPACE pause/resume flight\n"
        "  F     toggle fullscreen\n"
        "  F12   save screenshot BMP\n"
        "  H     toggle on-screen help\n"
        "Settings persist in screensaver.cfg (see README).\n");
}

static std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

void App::loadConfig() {
    FILE* f = fopen(configPath_.c_str(), "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        std::string s(line);
        size_t eq = s.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(s.substr(0, eq));
        int v = atoi(trim(s.substr(eq + 1)).c_str());
        if (key == "theme" && v >= 0 && v < kThemeCount) themeIdx_ = v;
        else if (key == "algo" && v >= 0 && v < (int)MazeAlgo::Count) algo_ = (MazeAlgo)v;
        else if (key == "crt") crt_ = v != 0;
        else if (key == "minimap") minimapOn_ = v != 0;
        else if (key == "chaos") chaos_ = v != 0;
        else if (key == "vapor") vapor_ = v != 0;
        else if (key == "random_theme") randomTheme_ = v != 0;
        else if (key == "maze_size") {
            for (int i = 0; i < 3; i++)
                if (kSizes[i] == v) sizeIdx_ = i;
        }
    }
    fclose(f);
    mazeW_ = mazeH_ = kSizes[sizeIdx_];
    printf("[config] loaded %s\n", configPath_.c_str());
}

void App::saveConfig() const {
    FILE* f = fopen(configPath_.c_str(), "w");
    if (!f) return;
    fprintf(f,
            "theme=%d\nalgo=%d\ncrt=%d\nminimap=%d\nchaos=%d\nvapor=%d\n"
            "random_theme=%d\nmaze_size=%d\n",
            themeIdx_, (int)algo_, crt_ ? 1 : 0, minimapOn_ ? 1 : 0,
            chaos_ ? 1 : 0, vapor_ ? 1 : 0, randomTheme_ ? 1 : 0, mazeW_);
    fclose(f);
    printf("[config] saved %s\n", configPath_.c_str());
}

bool App::init(std::string& err) {
    std::random_device rd;
    rng_.seed(rd());
    loadConfig();
    if (randomTheme_) {
        themeIdx_ = (int)(rng_() % (uint32_t)kThemeCount);
        algo_ = (MazeAlgo)(rng_() % (uint32_t)MazeAlgo::Count);
        printf("[config] random launch: theme=%s algo=%s\n",
               kThemes[themeIdx_].name, mazeAlgoName(algo_));
    }
    if (!renderer_.init(err)) return false;
    if (!minimap_.init(err)) return false;
    if (!postfx_.init(err)) return false;
    textures_.load(assetsDir_); // tolerates missing files, prints warnings
    text_.init(assetsDir_ + "/font/terminal.png"); // tolerates missing font
    camera_.params.cellSize = cellSize_;
    camera_.params.chaotic = chaos_;
    newMaze();
    return true;
}

void App::shutdown() {
    saveConfig();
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
    if (poweringOff_) {
        offTime_ += dt;
        return; // freeze the flight while the tube collapses
    }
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
    if (text_.available()) {
        float s = winH_ / 180.0f;
        if (s < 2.0f) s = 2.0f;
        if (helpVisible_)
            text_.draw(helpLines(), 48.0f, 48.0f, s, winW_, winH_);
        if (paused_ && !helpVisible_ && !poweringOff_) {
            static const std::vector<std::string> pauseLines = {"PAUSED", "SPACE TO RESUME"};
            float w = 15 * 8.0f * s; // width of "SPACE TO RESUME"
            text_.draw(pauseLines, (winW_ - w) * 0.5f, winH_ * 0.42f, s, winW_, winH_);
        }
    }
    postfx_.end(winW_, winH_, time_, crt_, poweringOff_ ? offTime_ : -1.0f);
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
        case Key::CycleSize:
            sizeIdx_ = (sizeIdx_ + 1) % 3;
            mazeW_ = mazeH_ = kSizes[sizeIdx_];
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

void App::beginPowerOff() {
    if (poweringOff_) return;
    poweringOff_ = true;
    offTime_ = 0.0f;
    printf("[power] off\n");
}

void App::setPictureChance(float c) {
    pictureChance_ = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
    newMaze();
}

void App::setMazeSize(int cells) {
    for (int i = 0; i < 3; i++)
        if (kSizes[i] == cells) sizeIdx_ = i;
    mazeW_ = mazeH_ = kSizes[sizeIdx_];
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
