#!/usr/bin/env bash
# Installs what is missing (Ubuntu/Debian), builds the app when needed, and starts it.
#   ./run.sh                   open the game
#   ./run.sh FILE.txt          open it with this question file
#   ./run.sh check FILE.txt    look for mistakes in a question file
set -euo pipefail

project="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
build="$project/build"

# The gstreamer plugins are not optional: without them Qt crashes when it opens the sound output.
packages=(
    g++ cmake ninja-build libgl-dev
    qt6-base-dev qt6-declarative-dev qt6-multimedia-dev
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-layouts
    qml6-module-qtquick-controls qml6-module-qtquick-templates qml6-module-qtquick-dialogs
    qml6-module-qtquick-shapes qml6-module-qtqml-workerscript qml6-module-qt-labs-folderlistmodel
    gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-pulseaudio
)

if command -v dpkg-query >/dev/null; then
    missing=()
    for package in "${packages[@]}"; do
        dpkg-query -W -f='${Status}' "$package" 2>/dev/null | grep -q "ok installed" ||
            missing+=("$package")
    done
    if ((${#missing[@]})); then
        echo "Installing: ${missing[*]}"
        sudo apt-get update
        sudo apt-get install -y "${missing[@]}"
    fi
fi

log="$(mktemp)"
trap 'rm -f "$log"' EXIT
if ! { cmake -S "$project" -B "$build" -G Ninja && cmake --build "$build"; } >"$log" 2>&1; then
    cat "$log"
    echo "The build failed, see the messages above." >&2
    exit 1
fi
"$build/CashBattle" "$@"
