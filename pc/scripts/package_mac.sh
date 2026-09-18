#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <build_folder>"
    echo "  <build_folder>  Relative or absolute path to your CMake build directory"
    exit 1
fi

BUILD_DIR="$(cd "$1" && pwd)" || { echo "Error: build folder '$1' does not exist."; exit 1; }

APP_BUNDLE="$BUILD_DIR/CourageReborn.app"
MACOS_DIR="$APP_BUNDLE/Contents/MacOS"
RESOURCES_DIR="$APP_BUNDLE/Contents/Resources"
DEPS_DIR="$BUILD_DIR/_deps"
DXC_LIB_DIR="/opt/mac/dxc-macos/lib"
SYMBOL_DIR="$BUILD_DIR/CourageReborn.dSYM"
SYMBOL_FILE="$BUILD_DIR/CourageReborn-macos-arm64-dSYM.zip"

command -v rcodesign &>/dev/null || { echo "Error: rcodesign is required but not found."; exit 1; }
command -v zip &>/dev/null || { echo "Error: zip is required but not found."; exit 1; }

if [[ ! -d "$APP_BUNDLE" ]]; then
    echo "Error: app bundle not found: $APP_BUNDLE"
    exit 1
fi

echo "==> Packaging macOS arm64..."

if [[ -d "$DEPS_DIR" ]]; then
    echo "==> Copying dependency dylibs..."
    find "$DEPS_DIR" -maxdepth 2 -name 'lib*.0.dylib' \
        -exec cp -Lf {} "$MACOS_DIR/" \;
fi

echo "==> Copying shader compiler..."
for library in libdxcompiler.dylib libdxil.dylib; do
    if [[ ! -f "$DXC_LIB_DIR/$library" ]]; then
        echo "Error: required file not found: $DXC_LIB_DIR/$library"
        exit 1
    fi
    cp -Lf "$DXC_LIB_DIR/$library" "$MACOS_DIR/"
done

if [[ -d "$BUILD_DIR/ui" ]]; then
    echo "==> Copying UI..."
    mkdir -p "$RESOURCES_DIR"
    rm -rf "$RESOURCES_DIR/ui"
    cp -RL "$BUILD_DIR/ui" "$RESOURCES_DIR/ui"
fi

if [[ -d "$BUILD_DIR/_creact_build/shaders" ]]; then
    echo "==> Copying shaders..."
    mkdir -p "$RESOURCES_DIR/ui/shaders"
    cp -L "$BUILD_DIR"/_creact_build/shaders/* "$RESOURCES_DIR/ui/shaders/"
fi

if [[ -d "$MACOS_DIR/CourageReborn.dSYM" ]]; then
    rm -rf "$SYMBOL_DIR"
    mv "$MACOS_DIR/CourageReborn.dSYM" "$BUILD_DIR/"
fi

if [[ -d "$SYMBOL_DIR" ]]; then
    echo "==> Packaging debug symbols..."
    rm -f "$SYMBOL_FILE"
    (
        cd "$BUILD_DIR"
        zip -qry "$SYMBOL_FILE" CourageReborn.dSYM
    )
fi

rm -f "$MACOS_DIR/augment.bin"
find "$MACOS_DIR" -name '._*' -delete

echo "==> Signing bundle..."
rcodesign sign "$APP_BUNDLE"

echo "==> Packaged $APP_BUNDLE"
