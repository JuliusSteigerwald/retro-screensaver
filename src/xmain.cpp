// X11/GLX entry point: runs as an XScreenSaver hack, standalone, or as a
// multi-monitor fullscreen saver (--all-monitors).
//
// Modes:
//   (no args)           own window, interactive (same keys as the SDL app)
//   -window-id <xid>    embedded in a provided window (XScreenSaver hack)
//   -root               draw on the root window
//   --all-monitors      one borderless override-redirect window per RandR
//                       monitor, each running its own App instance; used by
//                       tools/gnome-idle-screensaver.py on Wayland, where
//                       clients cannot choose their output otherwise.
//   --shot <file>       render N frames, save BMP(s), exit (testing)
//
// The hack is a plain X11 program: no xscreensaver libraries are linked, and
// assets/screensaver.cfg are resolved relative to the executable so the
// working directory does not matter. SIGTERM/SIGINT trigger a graceful CRT
// power-off on every window before exiting.
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/Xrandr.h>
#include <GL/glx.h>
#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unistd.h>
#include <vector>
#include "app.hpp"

static volatile sig_atomic_t g_terminate = 0;
static void onTerminate(int) { g_terminate = 1; }

static std::string exeDir() {
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return ".";
    buf[n] = '\0';
    std::string p(buf);
    size_t slash = p.find_last_of('/');
    return slash == std::string::npos ? "." : p.substr(0, slash);
}

// Monitor rectangles in X root coordinates. Prefers RandR 1.5 monitors,
// falls back to RandR 1.2 CRTCs, then to the whole root window (which still
// covers every screen, as one panoramic view).
static std::vector<XRectangle> enumMonitors(Display* dpy, int scr) {
    std::vector<XRectangle> out;
    int major = 0, minor = 0;
    if (XRRQueryVersion(dpy, &major, &minor)) {
        if (major > 1 || (major == 1 && minor >= 5)) {
            int n = 0;
            XRRMonitorInfo* ms = XRRGetMonitors(dpy, RootWindow(dpy, scr), True, &n);
            if (ms && n > 0) {
                for (int i = 0; i < n; i++)
                    out.push_back(XRectangle{(short)ms[i].x, (short)ms[i].y,
                                             (unsigned short)ms[i].width,
                                             (unsigned short)ms[i].height});
                XRRFreeMonitors(ms);
            }
        }
        if (out.empty()) {
            XRRScreenResources* res = XRRGetScreenResources(dpy, RootWindow(dpy, scr));
            if (res) {
                for (int i = 0; i < res->ncrtc; i++) {
                    XRRCrtcInfo* ci = XRRGetCrtcInfo(dpy, res, res->crtcs[i]);
                    if (ci && ci->mode != None && ci->width > 0 && ci->height > 0)
                        out.push_back(XRectangle{(short)ci->x, (short)ci->y,
                                                 (unsigned short)ci->width,
                                                 (unsigned short)ci->height});
                    if (ci) XRRFreeCrtcInfo(ci);
                }
                XRRFreeScreenResources(res);
            }
        }
    }
    if (out.empty())
        out.push_back(XRectangle{0, 0, (unsigned short)DisplayWidth(dpy, scr),
                                 (unsigned short)DisplayHeight(dpy, scr)});
    std::sort(out.begin(), out.end(), [](const XRectangle& a, const XRectangle& b) {
        if (a.y != b.y) return a.y < b.y;
        return a.x < b.x;
    });
    return out;
}

static void hideCursor(Display* dpy, Window win) {
    Pixmap p = XCreatePixmap(dpy, win, 1, 1, 1);
    XColor c{};
    Cursor cur = XCreatePixmapCursor(dpy, p, p, &c, &c, 0, 0);
    XDefineCursor(dpy, win, cur);
    XFreePixmap(dpy, p);
}

struct MonitorView {
    Window win = 0;
    GLXContext ctx = nullptr;
    App* app = nullptr;
    int x = 0, y = 0, w = 0, h = 0;
};

int main(int argc, char** argv) {
    const char* displayName = nullptr;
    unsigned long windowId = 0;
    bool rootMode = false;
    bool allMonitors = false;
    const char* shotPath = nullptr;
    int shotFrames = 150;
    int offAtFrame = -1; // test hook: request power-off at this frame
    bool showFps = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-display") == 0 && i + 1 < argc) displayName = argv[++i];
        else if (strcmp(argv[i], "-window-id") == 0 && i + 1 < argc)
            windowId = strtoul(argv[++i], nullptr, 0);
        else if (strcmp(argv[i], "-root") == 0) rootMode = true;
        else if (strcmp(argv[i], "--all-monitors") == 0) allMonitors = true;
        else if (strcmp(argv[i], "-fps") == 0 || strcmp(argv[i], "--fps") == 0) showFps = true;
        else if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shotPath = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) shotFrames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--off-at") == 0 && i + 1 < argc) offAtFrame = atoi(argv[++i]);
        // all other xscreensaver arguments (-nice, -np, -duration, ...) are ignored
    }

    signal(SIGTERM, onTerminate);
    signal(SIGINT, onTerminate);

    Display* dpy = XOpenDisplay(displayName);
    if (!dpy) {
        fprintf(stderr, "xmain: cannot open display\n");
        return 1;
    }
    int scr = DefaultScreen(dpy);
    bool standalone = (windowId == 0 && !rootMode && !allMonitors);

    std::vector<MonitorView> views;

    if (allMonitors) {
        std::vector<XRectangle> rects = enumMonitors(dpy, scr);
        printf("xmain: %zu monitor(s) detected\n", rects.size());
        int attr[] = { GLX_RGBA, True, GLX_DOUBLEBUFFER, True, GLX_DEPTH_SIZE, 24, None };
        XVisualInfo* vi = glXChooseVisual(dpy, scr, attr);
        if (!vi) {
            fprintf(stderr, "xmain: no suitable GLX visual\n");
            return 1;
        }
        Colormap cmap = XCreateColormap(dpy, RootWindow(dpy, scr), vi->visual, AllocNone);
        for (const XRectangle& r : rects) {
            MonitorView v;
            v.x = r.x; v.y = r.y; v.w = r.width; v.h = r.height;
            XSetWindowAttributes swa{};
            swa.colormap = cmap;
            swa.override_redirect = True;
            swa.event_mask = StructureNotifyMask | KeyPressMask;
            v.win = XCreateWindow(dpy, RootWindow(dpy, scr), r.x, r.y, r.width, r.height, 0,
                                  vi->depth, InputOutput, vi->visual,
                                  CWColormap | CWOverrideRedirect | CWEventMask, &swa);
            hideCursor(dpy, v.win);
            XMapRaised(dpy, v.win);
            // No shared display lists: each App uploads its own GL objects,
            // so contexts must stay fully independent.
            v.ctx = glXCreateContext(dpy, vi, nullptr, True);
            if (!v.ctx) {
                fprintf(stderr, "xmain: GLX context creation failed\n");
                return 1;
            }
            views.push_back(v);
        }
        XFree(vi);

        // Override-redirect windows get no automatic focus; grab it so ESC
        // can quit the saver without a window manager.
        if (!views.empty())
            XSetInputFocus(dpy, views[0].win, RevertToParent, CurrentTime);

        std::string dir = exeDir();
        for (MonitorView& v : views) {
            glXMakeCurrent(dpy, v.win, v.ctx);
            v.app = new App();
            v.app->setAssetsDir(dir + "/assets");
            v.app->setConfigPath(dir + "/screensaver.cfg");
            std::string err;
            if (!v.app->init(err)) {
                fprintf(stderr, "xmain: app init failed: %s\n", err.c_str());
                return 1;
            }
            if (!v.app->resize(v.w, v.h, err)) {
                fprintf(stderr, "xmain: resize failed: %s\n", err.c_str());
                return 1;
            }
        }
    } else {
        Window win = 0;
        GLXContext ctx = nullptr;

        if (standalone) {
            int attr[] = { GLX_RGBA, True, GLX_DOUBLEBUFFER, True, GLX_DEPTH_SIZE, 24, None };
            XVisualInfo* vi = glXChooseVisual(dpy, scr, attr);
            if (!vi) {
                fprintf(stderr, "xmain: no suitable GLX visual\n");
                return 1;
            }
            XSetWindowAttributes swa{};
            swa.colormap = XCreateColormap(dpy, RootWindow(dpy, scr), vi->visual, AllocNone);
            swa.event_mask = StructureNotifyMask | KeyPressMask;
            win = XCreateWindow(dpy, RootWindow(dpy, scr), 100, 100, 1280, 720, 0,
                                vi->depth, InputOutput, vi->visual,
                                CWColormap | CWEventMask, &swa);
            XStoreName(dpy, win, "3D Maze (X11)");
            Atom wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
            XSetWMProtocols(dpy, win, &wmDelete, 1);
            XMapWindow(dpy, win);
            ctx = glXCreateContext(dpy, vi, nullptr, True);
            XFree(vi);
        } else {
            win = rootMode ? RootWindow(dpy, scr) : (Window)windowId;
            // Match the window's existing visual: glXMakeCurrent fails with
            // BadMatch if the context visual differs from the window's.
            XWindowAttributes gwa;
            XGetWindowAttributes(dpy, win, &gwa);
            int n = 0;
            GLXFBConfig* fbs = glXGetFBConfigs(dpy, scr, &n);
            int best = -1;
            for (int i = 0; i < n; i++) {
                int vid = 0, db = 0, depth = 0, rgba = 0;
                glXGetFBConfigAttrib(dpy, fbs[i], GLX_VISUAL_ID, &vid);
                glXGetFBConfigAttrib(dpy, fbs[i], GLX_DOUBLEBUFFER, &db);
                glXGetFBConfigAttrib(dpy, fbs[i], GLX_DEPTH_SIZE, &depth);
                glXGetFBConfigAttrib(dpy, fbs[i], GLX_RGBA, &rgba);
                if ((unsigned long)vid == (unsigned long)gwa.visual->visualid && db && depth >= 24 && rgba) {
                    best = i;
                    break;
                }
            }
            if (best < 0) {
                fprintf(stderr, "xmain: no GLX fbconfig matches the window's visual\n");
                return 1;
            }
            ctx = glXCreateNewContext(dpy, fbs[best], GLX_RGBA_TYPE, nullptr, True);
            XFree(fbs);
            XSelectInput(dpy, win, StructureNotifyMask);
        }
        if (!ctx) {
            fprintf(stderr, "xmain: GLX context creation failed\n");
            return 1;
        }
        if (!glXMakeCurrent(dpy, win, ctx)) {
            fprintf(stderr, "xmain: glXMakeCurrent failed\n");
            return 1;
        }

        MonitorView v;
        v.win = win;
        v.ctx = ctx;
        XWindowAttributes gwa;
        XGetWindowAttributes(dpy, win, &gwa);
        v.w = gwa.width > 0 ? gwa.width : 1280;
        v.h = gwa.height > 0 ? gwa.height : 720;
        views.push_back(v);

        views[0].app = new App();
        std::string dir = exeDir();
        views[0].app->setAssetsDir(dir + "/assets");
        views[0].app->setConfigPath(dir + "/screensaver.cfg");
        std::string err;
        if (!views[0].app->init(err)) {
            fprintf(stderr, "xmain: app init failed: %s\n", err.c_str());
            return 1;
        }
        if (!views[0].app->resize(v.w, v.h, err)) {
            fprintf(stderr, "xmain: resize failed: %s\n", err.c_str());
            return 1;
        }
        if (standalone) printControls();
    }

    MonitorView& first = views[0];
    glXMakeCurrent(dpy, first.win, first.ctx);
    printf("OpenGL: %s | GLSL: %s\n", glGetString(GL_VERSION),
           glGetString(GL_SHADING_LANGUAGE_VERSION));

    // Scripted screenshot mode (testing). With multiple monitors, saves one
    // BMP per monitor: <path>-0.bmp, <path>-1.bmp, ...
    if (shotPath) {
        for (int i = 0; i < shotFrames; i++) {
            for (MonitorView& v : views) {
                glXMakeCurrent(dpy, v.win, v.ctx);
                v.app->update(1.0f / 60.0f);
                v.app->render();
            }
            if (i == shotFrames - 1) {
                int idx = 0;
                for (MonitorView& v : views) {
                    glXMakeCurrent(dpy, v.win, v.ctx);
                    char path[512];
                    if (views.size() > 1) {
                        const char* dot = strrchr(shotPath, '.');
                        if (dot)
                            snprintf(path, sizeof(path), "%.*s-%d%s",
                                     (int)(dot - shotPath), shotPath, idx, dot);
                        else
                            snprintf(path, sizeof(path), "%s-%d", shotPath, idx);
                    } else {
                        snprintf(path, sizeof(path), "%s", shotPath);
                    }
                    std::string err;
                    if (!v.app->saveScreenshot(path, err)) {
                        fprintf(stderr, "xmain: screenshot failed: %s\n", err.c_str());
                        return 1;
                    }
                    printf("saved %s\n", path);
                    idx++;
                }
            }
            for (MonitorView& v : views) glXSwapBuffers(dpy, v.win);
        }
        for (MonitorView& v : views) {
            v.app->shutdown();
            delete v.app;
            glXMakeCurrent(dpy, None, nullptr);
            glXDestroyContext(dpy, v.ctx);
            if (standalone || allMonitors) XDestroyWindow(dpy, v.win);
        }
        XCloseDisplay(dpy);
        return 0;
    }

    bool running = true;
    bool wantShot = false;
    int frameCount = 0;
    int fpsFrames = 0;
    timespec fpsLast{};
    clock_gettime(CLOCK_MONOTONIC, &fpsLast);
    timespec last{};
    clock_gettime(CLOCK_MONOTONIC, &last);

    while (running) {
        while (XPending(dpy)) {
            XEvent e;
            XNextEvent(dpy, &e);
            switch (e.type) {
                case ConfigureNotify:
                    for (MonitorView& v : views) {
                        if (v.win == e.xconfigure.window &&
                            e.xconfigure.width > 0 && e.xconfigure.height > 0) {
                            v.w = e.xconfigure.width;
                            v.h = e.xconfigure.height;
                            glXMakeCurrent(dpy, v.win, v.ctx);
                            std::string rerr;
                            if (!v.app->resize(v.w, v.h, rerr))
                                fprintf(stderr, "xmain: resize failed: %s\n", rerr.c_str());
                        }
                    }
                    break;
                case ClientMessage:
                    if (standalone) views[0].app->beginPowerOff();
                    break;
                case DestroyNotify:
                    running = false; // embedded window was destroyed
                    break;
                case KeyPress: {
                    if (!standalone && !allMonitors) break;
                    KeySym ks = XLookupKeysym(&e.xkey, 0);
                    if (ks == XK_Escape) {
                        for (MonitorView& v : views) v.app->beginPowerOff();
                        break;
                    }
                    if (!standalone || views[0].app->powerOffActive()) break;
                    App* app = views[0].app;
                    switch (ks) {
                        case XK_n: app->onKey(App::Key::NewMaze); break;
                        case XK_a: app->onKey(App::Key::CycleAlgo); break;
                        case XK_g: app->onKey(App::Key::CycleSize); break;
                        case XK_t: app->onKey(App::Key::CycleTheme); break;
                        case XK_v: app->onKey(App::Key::ToggleVapor); break;
                        case XK_c: app->onKey(App::Key::ToggleCRT); break;
                        case XK_m: app->onKey(App::Key::ToggleMinimap); break;
                        case XK_x: app->onKey(App::Key::ToggleChaos); break;
                        case XK_space: app->onKey(App::Key::TogglePause); break;
                        case XK_h: app->onKey(App::Key::Help); break;
                        case XK_F12: wantShot = true; break;
                        default: break;
                    }
                    break;
                }
                default:
                    break;
            }
        }
        if (!running) break;

        if (g_terminate) {
            for (MonitorView& v : views) v.app->beginPowerOff();
        }
        if (offAtFrame >= 0 && frameCount == offAtFrame) {
            for (MonitorView& v : views) v.app->beginPowerOff();
        }
        frameCount++;
        // Exit once a power-off has been requested (ESC, window close, or
        // signal) and every view has finished collapsing. Previously this
        // check was gated on g_terminate only, so ESC / window close left a
        // black window running forever.
        bool anyPoweringOff = false;
        bool allDone = true;
        for (MonitorView& v : views) {
            if (v.app->powerOffActive()) anyPoweringOff = true;
            if (!v.app->powerOffDone()) allDone = false;
        }
        if (anyPoweringOff && allDone) break;

        timespec now{};
        clock_gettime(CLOCK_MONOTONIC, &now);
        float dt = (float)(now.tv_sec - last.tv_sec) +
                   (float)(now.tv_nsec - last.tv_nsec) / 1e9f;
        last = now;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 1.0f / 120.0f) dt = 1.0f / 120.0f;

        for (MonitorView& v : views) {
            glXMakeCurrent(dpy, v.win, v.ctx);
            v.app->update(dt);
            v.app->render();
            if (wantShot && &v == &views[0]) {
                char name[64];
                snprintf(name, sizeof(name), "screenshot_%ld.bmp", (long)time(nullptr));
                std::string serr;
                if (v.app->saveScreenshot(name, serr)) printf("[shot] saved %s\n", name);
                else fprintf(stderr, "[shot] failed: %s\n", serr.c_str());
            }
            glXSwapBuffers(dpy, v.win);
        }
        wantShot = false;

        if (showFps) {
            fpsFrames++;
            timespec t3{};
            clock_gettime(CLOCK_MONOTONIC, &t3);
            float span = (float)(t3.tv_sec - fpsLast.tv_sec) +
                         (float)(t3.tv_nsec - fpsLast.tv_nsec) / 1e9f;
            if (span >= 2.0f) {
                fprintf(stderr, "FPS: %.1f\n", fpsFrames / span);
                fpsFrames = 0;
                fpsLast = t3;
            }
        }

        // pace to ~60 fps
        timespec t2{};
        clock_gettime(CLOCK_MONOTONIC, &t2);
        float elapsed = (float)(t2.tv_sec - now.tv_sec) +
                        (float)(t2.tv_nsec - now.tv_nsec) / 1e9f;
        float frame = 1.0f / 60.0f;
        if (elapsed < frame) usleep((useconds_t)((frame - elapsed) * 1e6f));
    }

    for (MonitorView& v : views) {
        glXMakeCurrent(dpy, v.win, v.ctx);
        v.app->shutdown();
        delete v.app;
        glXMakeCurrent(dpy, None, nullptr);
        glXDestroyContext(dpy, v.ctx);
        if (standalone || allMonitors) XDestroyWindow(dpy, v.win);
    }
    XCloseDisplay(dpy);
    return 0;
}
