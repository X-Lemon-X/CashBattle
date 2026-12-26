#!/usr/bin/env bash
# Builds, tests and packs the game as one file: dist/CashBattle-x86_64.AppImage
# Needs a clean Ubuntu 22.04 with root rights, because an AppImage only runs on systems that are
# as new as the one it was built on. In Docker, from the project folder:
#   docker run --rm -v "$PWD:/w" -w /w ubuntu:22.04 packaging/build-appimage.sh
set -euo pipefail

qt_version=6.8.3
qt_folder="${QT_FOLDER:-/opt/Qt}"
project="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mktemp -d)"
output="$project/dist/CashBattle-x86_64.AppImage"

install_packages() {
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    # The libxcb and libxkbcommon packages are what the Qt window plugin needs.
    apt-get install -y -qq --no-install-recommends \
        g++ cmake ninja-build python3-pip curl ca-certificates file patchelf \
        libgl-dev libegl-dev libopengl0 libglib2.0-0 libfontconfig1 libdbus-1-3 libpulse0 \
        libpulse-mainloop-glib0 libva2 libva-drm2 libva-x11-2 libvdpau1 libxrandr2 libxv1 \
        libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
        libxcb-randr0 libxcb-render-util0 libxcb-shape0 libxcb-xinerama0 libxcb-xkb1 >/dev/null
}

install_qt() {
    if [[ ! -d "$qt_folder/$qt_version/gcc_64" ]]; then
        pip3 install --quiet aqtinstall==3.3.0
        aqt install-qt linux desktop "$qt_version" linux_gcc_64 -O "$qt_folder" \
            -m qtmultimedia qtshadertools
    fi
}

# download URL SHA256 FILE
download() {
    curl -fsSL --retry 3 -o "$3" "$1"
    echo "$2  $3" | sha256sum --check --quiet
    chmod +x "$3"
}

download_tools() {
    local github=https://github.com
    download "$github/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage" \
        c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d \
        "$work/linuxdeploy-x86_64.AppImage"
    download "$github/linuxdeploy/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/linuxdeploy-plugin-qt-x86_64.AppImage" \
        15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724 \
        "$work/linuxdeploy-plugin-qt-x86_64.AppImage"
    download "$github/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64" \
        2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d "$work/runtime"
}

build_and_test() {
    cmake -S "$project" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_PREFIX_PATH="$qt_folder/$qt_version/gcc_64"
    cmake --build "$work/build"
    ctest --test-dir "$work/build" --output-on-failure
    cmake --install "$work/build" --prefix "$work/AppDir/usr/bin"
}

pack() {
    # Qt plays sound through its own FFmpeg. The GStreamer plugin would pull in system libraries.
    rm -f "$qt_folder/$qt_version/gcc_64/plugins/multimedia/libgstreamermediaplugin.so"
    mkdir -p "$(dirname "$output")"
    cd "$work"
    # There is no FUSE in a container, so the tools have to unpack themselves.
    APPIMAGE_EXTRACT_AND_RUN=1 \
        LD_LIBRARY_PATH="$qt_folder/$qt_version/gcc_64/lib" \
        QMAKE="$qt_folder/$qt_version/gcc_64/bin/qmake" \
        QML_SOURCES_PATHS="$project/qml" \
        LDAI_RUNTIME_FILE="$work/runtime" \
        LDAI_OUTPUT="$output" \
        ./linuxdeploy-x86_64.AppImage --appdir AppDir \
        --executable AppDir/usr/bin/CashBattle \
        --desktop-file "$project/packaging/cashbattle.desktop" \
        --icon-file "$project/assets/icon/cashbattle.png" \
        --plugin qt --output appimage
}

install_packages
install_qt
download_tools
build_and_test
pack
echo "Ready: $output"
