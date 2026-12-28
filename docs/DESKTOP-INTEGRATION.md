# Desktop integration & portability

## XScreenSaver hack (X11)

`maze-xscreensaver` is a real xscreensaver hack: it accepts the standard
arguments (`-window-id`, `-root`, `-display`, `-fps`) and links **no**
xscreensaver libraries — the daemon just spawns it with a window ID, so there
is no xscreensaver version dependency. Assets and `screensaver.cfg` are
resolved **relative to the executable**, so the working directory does not
matter.

### Test standalone

```sh
./maze-xscreensaver                          # own X11 window, same keys as the SDL app
./maze-xscreensaver --all-monitors           # one borderless window per monitor
./maze-xscreensaver --shot /tmp/x.bmp --frames 300
./maze-xscreensaver -fps                     # FPS to stderr every 2 s
```

`--all-monitors` enumerates monitors via RandR (falls back to one window
spanning the whole root) and runs an independent `App` + GL context per
monitor with correct per-screen aspect. Windows are override-redirect (no
decorations, cursor hidden) and SIGTERM triggers a graceful CRT power-off on
all of them.

### Install as a real screensaver hack

```sh
./tools/install-xscreensaver.sh   # no root: installs to ~/.local/bin,
                                  # prints the registration steps
```

Then add one line to the `programs:` list in `~/.xscreensaver` (the script
prints the exact line), select "3D Maze" in `xscreensaver-settings`, and
preview it there. System-wide alternative (root, includes settings-GUI
metadata):

```sh
sudo install -m755 maze-xscreensaver /usr/lib/xscreensaver/
sudo install -m644 tools/maze-xscreensaver.xml /usr/share/xscreensaver/config/
```

## GNOME / Wayland idle watcher

On GNOME/Wayland the xscreensaver daemon cannot work (no input grabs, no
locking — see `xscreensaver(1)`), so `tools/gnome-idle-screensaver.py`
rebuilds the missing layer directly on GNOME's idle-monitor D-Bus API
(pure Python stdlib + `gdbus`, no dependencies):

```sh
./tools/gnome-idle-screensaver.py                        # saver after 5 min idle
./tools/gnome-idle-screensaver.py --saver-delay 60 --lock-delay 900
./tools/gnome-idle-screensaver.py --dry-run             # log actions only
```

It polls `org.gnome.Mutter.IdleMonitor` (verified on GNOME 51), launches
`maze-xscreensaver --all-monitors` when idle — one borderless window per
screen via XWayland, because a Wayland client cannot choose its output (the
SDL app would only cover one monitor) — and terminates it on the first
mouse/keyboard activity; SIGTERM makes every window play its CRT power-off and
exit cleanly. Use `--app "./screensaver --fullscreen"` to run the
native-Wayland SDL app instead (single monitor only). Optional
`--lock-delay N` adds a lock stage via `loginctl lock-session`. It never
launches behind an already-locked screen, and won't relaunch after a manual
ESC until you show activity.

Autostart it via `~/.config/autostart/` or a systemd user unit. Caveat: it
plays the saver on idle but does not replace GNOME's lock screen (Super+L
still locks separately).

Concept credit for the staged design: [retrosaver](https://github.com/c-premus/retrosaver)
(Debian/Ubuntu packaging only; this script is an original stdlib+gdbus
implementation).

## Portability matrix

| Platform | Status | Notes |
|----------|--------|-------|
| Linux X11 (any distro) | ✅ works | SDL app + xscreensaver hack; build deps above |
| Linux Wayland (GNOME) | ✅ via watcher script | hack runs through XWayland; daemon cannot lock — GNOME handles locking itself |
| Windows | 🟡 CI-verified build | SDL app via CMake + vcpkg; runtime test on a Windows machine still pending; native `.scr` integration (with `/s` `/c` `/p` args) is future work (~150-line Win32 entry point) |
| macOS | 🟡 CI-verified build | SDL app via CMake against the OpenGL framework; real integration would be a `.saver` bundle |

The hack itself runs fine on Wayland through XWayland — what doesn't work is
the xscreensaver *daemon* (input grabs and locking fail). Full
idle-activation + locking with the daemon needs an X11 session (GNOME on
Xorg, XFCE, MATE, Cinnamon, ...).
