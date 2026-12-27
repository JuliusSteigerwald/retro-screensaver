#pragma once
#include "camera.hpp"
#include "maze.hpp"
#include "minimap.hpp"
#include "postfx.hpp"
#include "renderer.hpp"
#include "text.hpp"
#include "texture.hpp"
#include <random>
#include <string>
#include <vector>

void printControls();

// Toolkit-agnostic application: no SDL/X11 includes in here. main.cpp (or a
// future XScreenSaver hack) owns the window and event pump and drives this
// class via init/resize/update/render/onKey.
class App {
public:
    enum class Key {
        NewMaze, CycleAlgo, CycleTheme, ToggleVapor, ToggleCRT,
        ToggleMinimap, ToggleChaos, TogglePause, Help
    };

    bool init(std::string& err);
    void shutdown();
    bool resize(int w, int h, std::string& err);
    void update(float dt);
    void render();
    void onKey(Key k);
    bool saveScreenshot(const char* path, std::string& err);
    void setPictureChance(float c); // debug/testing knob, regenerates the maze

private:
    void newMaze();
    void markExplored();

    Maze maze_;
    Camera camera_;
    Renderer renderer_;
    Minimap minimap_;
    PostFX postfx_;
    TextRenderer text_;
    TextureSet textures_;
    std::mt19937 rng_;
    std::vector<uint8_t> explored_;

    MazeAlgo algo_ = MazeAlgo::RecursiveBacktracker;
    int themeIdx_ = 0;
    bool vapor_ = false;
    bool crt_ = true;
    bool minimapOn_ = true;
    bool chaos_ = false;
    bool paused_ = false;
    bool helpVisible_ = false;
    float pictureChance_ = 0.07f;

    float time_ = 0.0f;
    int winW_ = 0, winH_ = 0;
    float cellSize_ = 4.0f;
    float wallHeight_ = 3.2f;
    int mazeW_ = 12, mazeH_ = 12;
};
