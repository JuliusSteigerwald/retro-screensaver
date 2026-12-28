#!/usr/bin/env python3
"""gnome-idle-screensaver.py — idle-triggered screensaver launcher for GNOME/Wayland.

XScreenSaver's daemon cannot work on GNOME/Wayland (no input grabs, no
locking), and GNOME dropped custom screensavers. This script rebuilds the
thin missing layer: it watches GNOME's idle time over D-Bus and launches the
3D Maze screensaver fullscreen when the session goes idle, killing it on the
first sign of activity.

Concept credit: the staged design — saver stage, optional lock stage via
`loginctl lock-session`, display blanking left to GNOME, and never running a
saver behind an already-locked screen — follows retrosaver by c-premus
(https://github.com/c-premus/retrosaver), which solves the same problem with
a Go daemon and an X11 module wrapper. This script is an original,
dependency-free implementation (Python stdlib + the `gdbus` CLI, polling
instead of D-Bus watches) tailored to this project; no retrosaver code is
included.

Requires: python3, gdbus (GLib, present on every GNOME system), loginctl
(optional, for the lock stage). No root, no new packages.

Usage:
    ./tools/gnome-idle-screensaver.py                     # 5 min idle -> saver
    ./tools/gnome-idle-screensaver.py --saver-delay 60 --lock-delay 900
    ./tools/gnome-idle-screensaver.py --dry-run           # log actions only
    # autostart: copy to ~/.config/autostart/ or run via systemd --user
"""

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

IDLE_MONITOR_DEST = "org.gnome.Mutter.IdleMonitor"
# Newer GNOME exposes the interface on /Core; older on the parent path.
IDLE_MONITOR_PATHS = [
    "/org/gnome/Mutter/IdleMonitor/Core",
    "/org/gnome/Mutter/IdleMonitor",
]
SCREENSAVER_DEST = "org.gnome.ScreenSaver"
SCREENSAVER_PATH = "/org/gnome/ScreenSaver"


def log(msg):
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def gdbus_call(dest, path, method):
    """Returns stdout of a gdbus call, or None on failure."""
    try:
        r = subprocess.run(
            ["gdbus", "call", "--session", "--dest", dest,
             "--object-path", path, "--method", method],
            capture_output=True, text=True, timeout=5)
        return r.stdout if r.returncode == 0 else None
    except (subprocess.SubprocessError, FileNotFoundError):
        return None


_idle_path = None


def get_idle_ms():
    """Session idle time in milliseconds, or None if unavailable."""
    global _idle_path
    paths = [_idle_path] if _idle_path else IDLE_MONITOR_PATHS
    for path in paths:
        if path is None:
            continue
        out = gdbus_call(IDLE_MONITOR_DEST, path,
                         "org.gnome.Mutter.IdleMonitor.GetIdletime")
        if out:
            m = re.search(r"uint64\s+(\d+)", out)
            if m:
                _idle_path = path
                return int(m.group(1))
    return None


_lock_check_warned = False


def screen_is_locked():
    """Best-effort lock-state check; returns None if the interface is absent."""
    global _lock_check_warned
    out = gdbus_call(SCREENSAVER_DEST, SCREENSAVER_PATH,
                     "org.gnome.ScreenSaver.GetActive")
    if out is None:
        if not _lock_check_warned:
            log("note: lock-state check unavailable, continuing without it")
            _lock_check_warned = True
        return None
    return "true" in out


def main():
    script_dir = Path(__file__).resolve().parent
    # The X11 hack binary renders one borderless window per monitor
    # (--all-monitors); the SDL app cannot choose its Wayland output.
    default_app = str(script_dir.parent / "maze-xscreensaver") + " --all-monitors"

    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--saver-delay", type=int, default=300,
                    help="idle seconds before the saver starts (default 300)")
    ap.add_argument("--lock-delay", type=int, default=0,
                    help="idle seconds before locking the session; 0 disables "
                         "(default 0). Suggested: 4x the saver delay.")
    ap.add_argument("--app", default=default_app,
                    help="command to run as the saver (default: the X11 hack "
                         "binary with --all-monitors, one window per screen; "
                         "use '--app \".../screensaver --fullscreen\" for the "
                         "native-Wayland SDL app on a single monitor)")
    ap.add_argument("--poll", type=float, default=2.0,
                    help="idle poll interval in seconds (default 2)")
    ap.add_argument("--dry-run", action="store_true",
                    help="log what would happen without launching anything")
    args = ap.parse_args()

    log(f"watching idle time (saver at {args.saver_delay}s, "
        f"lock at {args.lock_delay}s or disabled, poll {args.poll}s)")
    log(f"saver command: {args.app}")

    proc = None          # running saver process
    suppressed = False   # saver was quit manually; wait for activity to re-arm
    locked = False       # we issued the lock stage
    last_idle = 0

    def stop_saver(reason):
        nonlocal proc
        if proc is None:
            return
        log(f"stopping saver ({reason})")
        if not args.dry_run:
            proc.terminate()  # SIGTERM -> SDL quit -> CRT power-off -> clean exit
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
        proc = None

    def start_saver():
        nonlocal proc, suppressed
        if proc is not None or suppressed:
            return
        locked_state = screen_is_locked()
        if locked_state:
            log("session is locked; not starting saver behind the lock screen")
            return
        log("idle threshold reached; launching saver")
        if not args.dry_run:
            proc = subprocess.Popen(args.app, shell=True)
        suppressed = False

    while True:
        time.sleep(args.poll)
        idle_ms = get_idle_ms()
        if idle_ms is None:
            log("idle monitor unavailable; retrying")
            continue
        idle_s = idle_ms / 1000.0

        # Any decrease in idle time means real user input happened.
        active = idle_s < last_idle
        last_idle = idle_s

        if active:
            if locked:
                log("activity detected; session unlocked")
                locked = False
            if suppressed:
                log("activity detected; re-arming saver")
                suppressed = False
            stop_saver("activity")
            continue

        if proc is not None and proc.poll() is not None:
            # The saver exited on its own (e.g. ESC): don't relaunch until
            # the user shows activity, otherwise it would loop forever.
            log("saver exited on its own; waiting for activity before re-arming")
            proc = None
            suppressed = True
            continue

        if screen_is_locked():
            stop_saver("session locked")
            continue

        if locked:
            continue  # we locked the session; wait for activity

        if args.lock_delay > 0 and idle_s >= args.lock_delay:
            stop_saver("lock stage")
            log("lock delay reached; locking session")
            if not args.dry_run:
                subprocess.run(["loginctl", "lock-session"],
                               capture_output=True, timeout=5)
            locked = True
            continue

        if idle_s >= args.saver_delay:
            start_saver()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        log(" interrupted by user")
        sys.exit(0)
