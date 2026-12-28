// SDL2 entry point: window, GL context, event pump.
// All application logic lives in App (src/app.hpp), which is toolkit-agnostic
// so a future XScreenSaver hack can drive it the same way.
// SDL_MAIN_HANDLED keeps our plain main() on Windows too: without it SDL.h
// #defines main -> SDL_main there (not on Linux), and the MSVC console-
// subsystem link then fails with "unresolved external symbol main".
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include "app.hpp"

int main(int argc, char** argv) {
    SDL_SetMainReady(); // required when SDL_MAIN_HANDLED is defined
    const char* shotPath = nullptr;
    int shotFrames = 150;
    int seqEvery = 0;
    int offAtFrame = -1; // debug: trigger power-off at this frame in shot mode
    int themeCycles = 0, algoCycles = 0;
    int sizeArg = -1;
    bool toggleVapor = false, toggleCrt = false, toggleMinimap = false, toggleChaos = false;
    bool showHelp = false, startPaused = false, startFullscreen = false;
    float picsChance = -1.0f;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shotPath = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) shotFrames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--seq") == 0 && i + 1 < argc) seqEvery = atoi(argv[++i]);
        else if (strcmp(argv[i], "--off-at") == 0 && i + 1 < argc) offAtFrame = atoi(argv[++i]);
        else if (strcmp(argv[i], "--pics") == 0 && i + 1 < argc) picsChance = (float)atof(argv[++i]);
        else if (strcmp(argv[i], "--theme") == 0 && i + 1 < argc) themeCycles = atoi(argv[++i]);
        else if (strcmp(argv[i], "--algo") == 0 && i + 1 < argc) algoCycles = atoi(argv[++i]);
        else if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) sizeArg = atoi(argv[++i]);
        else if (strcmp(argv[i], "--vapor") == 0) toggleVapor = true;
        else if (strcmp(argv[i], "--no-crt") == 0) toggleCrt = true;
        else if (strcmp(argv[i], "--no-minimap") == 0) toggleMinimap = true;
        else if (strcmp(argv[i], "--no-chaos") == 0) toggleChaos = true;
        else if (strcmp(argv[i], "--show-help") == 0) showHelp = true;
        else if (strcmp(argv[i], "--paused") == 0) startPaused = true;
        else if (strcmp(argv[i], "--fullscreen") == 0) startFullscreen = true;
        else if (strcmp(argv[i], "--help") == 0) {
            printControls();
            printf("Options: --shot <file.bmp> --frames N --seq N --off-at N --theme N --algo N "
                   "--size N --pics 0..1 --vapor --no-crt --no-minimap --no-chaos --show-help --paused --fullscreen\n");
            return 0;
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    int winW = 1280, winH = 720;
    SDL_Window* win = SDL_CreateWindow("3D Maze", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       winW, winH, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(1);
    if (startFullscreen) SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP);

#if defined(_WIN32)
    // opengl32.dll only exports GL 1.1; load core entry points at runtime.
    if (!glLoadFunctions((void* (*)(const char*))SDL_GL_GetProcAddress)) {
        fprintf(stderr, "GL core function loading failed\n");
        return 1;
    }
#endif

    printf("OpenGL: %s | GLSL: %s\n", glGetString(GL_VERSION),
           glGetString(GL_SHADING_LANGUAGE_VERSION));

    App app;
    std::string err;
    if (!app.init(err)) {
        fprintf(stderr, "app init failed: %s\n", err.c_str());
        return 1;
    }
    if (!app.resize(winW, winH, err)) {
        fprintf(stderr, "resize failed: %s\n", err.c_str());
        return 1;
    }

    // Optional overrides (also handy for scripted screenshots).
    for (int i = 0; i < themeCycles; i++) app.onKey(App::Key::CycleTheme);
    for (int i = 0; i < algoCycles; i++) app.onKey(App::Key::CycleAlgo);
    if (toggleVapor) app.onKey(App::Key::ToggleVapor);
    if (toggleCrt) app.onKey(App::Key::ToggleCRT);
    if (toggleMinimap) app.onKey(App::Key::ToggleMinimap);
    if (toggleChaos) app.onKey(App::Key::ToggleChaos);
    if (picsChance >= 0.0f) app.setPictureChance(picsChance);
    if (sizeArg > 0) app.setMazeSize(sizeArg);
    if (showHelp) app.onKey(App::Key::Help);
    if (startPaused) app.onKey(App::Key::TogglePause);

    printControls();

    if (shotPath) {
        for (int i = 0; i < shotFrames; i++) {
            if (offAtFrame >= 0 && i == offAtFrame) app.beginPowerOff();
            app.update(1.0f / 60.0f);
            app.render();
            bool saveThis = seqEvery > 0 ? (i % seqEvery == 0) : (i == shotFrames - 1);
            if (saveThis) {
                char path[512];
                if (seqEvery > 0) {
                    const char* dot = strrchr(shotPath, '.');
                    if (dot)
                        snprintf(path, sizeof(path), "%.*s-%04d%s", (int)(dot - shotPath), shotPath, i, dot);
                    else
                        snprintf(path, sizeof(path), "%s-%04d", shotPath, i);
                } else {
                    snprintf(path, sizeof(path), "%s", shotPath);
                }
                if (!app.saveScreenshot(path, err)) {
                    fprintf(stderr, "screenshot failed: %s\n", err.c_str());
                    return 1;
                }
                printf("saved %s\n", path);
            }
            SDL_GL_SwapWindow(win);
        }
        app.shutdown();
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 0;
    }

    bool running = true;
    bool fullscreen = false;
    bool wantShot = false;
    Uint32 last = SDL_GetTicks();
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_QUIT:
                    app.beginPowerOff();
                    break;
                case SDL_WINDOWEVENT:
                    if (e.window.event == SDL_WINDOWEVENT_RESIZED) {
                        std::string rerr;
                        if (!app.resize(e.window.data1, e.window.data2, rerr))
                            fprintf(stderr, "resize failed: %s\n", rerr.c_str());
                    }
                    break;
                case SDL_KEYDOWN: {
                    if (app.powerOffActive()) break; // ignore input during collapse
                    SDL_Keycode k = e.key.keysym.sym;
                    switch (k) {
                        case SDLK_ESCAPE: app.beginPowerOff(); break;
                        case SDLK_f:
                            fullscreen = !fullscreen;
                            SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                            break;
                        case SDLK_n: app.onKey(App::Key::NewMaze); break;
                        case SDLK_a: app.onKey(App::Key::CycleAlgo); break;
                        case SDLK_g: app.onKey(App::Key::CycleSize); break;
                        case SDLK_t: app.onKey(App::Key::CycleTheme); break;
                        case SDLK_v: app.onKey(App::Key::ToggleVapor); break;
                        case SDLK_c: app.onKey(App::Key::ToggleCRT); break;
                        case SDLK_m: app.onKey(App::Key::ToggleMinimap); break;
                        case SDLK_x: app.onKey(App::Key::ToggleChaos); break;
                        case SDLK_SPACE: app.onKey(App::Key::TogglePause); break;
                        case SDLK_h: app.onKey(App::Key::Help); break;
                        case SDLK_F12: wantShot = true; break;
                        default: break;
                    }
                    break;
                }
                default:
                    break;
            }
        }
        Uint32 now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        last = now;
        if (dt > 0.1f) dt = 0.1f;
        app.update(dt);
        app.render();
        if (wantShot) {
            wantShot = false;
            char name[64];
            snprintf(name, sizeof(name), "screenshot_%ld.bmp", (long)time(nullptr));
            std::string serr;
            if (app.saveScreenshot(name, serr)) printf("[shot] saved %s\n", name);
            else fprintf(stderr, "[shot] failed: %s\n", serr.c_str());
        }
        SDL_GL_SwapWindow(win);
        if (app.powerOffDone()) running = false;
    }

    app.shutdown();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
