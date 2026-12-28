#!/bin/sh
# Installs maze-xscreensaver as a per-user XScreenSaver hack (no root needed).
# The binary goes to ~/.local/bin (xscreensaver finds hack programs via PATH,
# per xscreensaver(1)). Registration in ~/.xscreensaver is printed as manual
# steps because the X resource file format is fragile to edit blindly.
set -e
cd "$(dirname "$0")/.."

if [ ! -x ./maze-xscreensaver ]; then
    echo "error: build first with 'make'" >&2
    exit 1
fi

mkdir -p "$HOME/.local/bin"
install -m 755 ./maze-xscreensaver "$HOME/.local/bin/maze-xscreensaver"
echo "installed: $HOME/.local/bin/maze-xscreensaver"

cat <<'EOF'

To activate the hack, add one line to the programs: list in ~/.xscreensaver
(run xscreensaver-settings once to create that file if it does not exist yet).
Insert it among the other entries, keeping the same \n\ line-ending style:

    "3D Maze"					maze-xscreensaver -root \n\

Then select "3D Maze" in xscreensaver-settings, or activate it immediately:

    xscreensaver-command -activate

System-wide alternative (needs root, also gives the settings GUI a proper
label via the XML metadata):

    sudo install -m755 maze-xscreensaver /usr/lib/xscreensaver/
    sudo install -m644 tools/maze-xscreensaver.xml /usr/share/xscreensaver/config/

Note: on Wayland sessions XScreenSaver runs via XWayland and CANNOT lock the
screen (see xscreensaver(1)); the hack itself works fine. Full idle
activation + locking requires an X11 session.
EOF
