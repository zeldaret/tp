#!/usr/bin/env bash
set -euo pipefail

echo "==> Ensuring dependencies..."
for cmd in wget ldd awk file objcopy; do
    command -v "$cmd" &>/dev/null || { echo "Error: '$cmd' is required but not found."; exit 1; }
done

EXECUTABLE_NAME="CourageReborn"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <build_folder>"
    echo "  <build_folder>  Relative or absolute path to your CMake build directory"
    exit 1
fi

BUILD_DIR="$(cd "$1" && pwd)" || { echo "Error: build folder '$1' does not exist."; exit 1; }
EXECUTABLE="$BUILD_DIR/$EXECUTABLE_NAME"

if [[ ! -f "$EXECUTABLE" ]]; then
    echo "Error: executable '$EXECUTABLE_NAME' not found in '$BUILD_DIR'."
    exit 1
fi

ICON_PATH=""
for candidate in \
    "$PROJECT_ROOT/assets/WolfSymbol.png" \
    "$BUILD_DIR/ui/wolf.png" \
    "$PROJECT_ROOT/ui/dist/wolf.png"; do
    if [[ -f "$candidate" ]]; then
        ICON_PATH="$candidate"
        break
    fi
done

WORK_DIR="$BUILD_DIR/appimage-workspace"
APPDIR="$WORK_DIR/AppDir"

echo "==> Cleaning workspace..."
rm -rf "$WORK_DIR"
mkdir -p "$APPDIR/usr/bin" "$WORK_DIR/out"

echo "==> Splitting debug info..."
objcopy --only-keep-debug --compress-debug-sections=zstd \
    "$EXECUTABLE" "$WORK_DIR/out/$EXECUTABLE_NAME.debug"

echo "==> Copying executable..."
objcopy --strip-debug --add-gnu-debuglink="$WORK_DIR/out/$EXECUTABLE_NAME.debug" \
    "$EXECUTABLE" "$APPDIR/usr/bin/$EXECUTABLE_NAME"
chmod +x "$APPDIR/usr/bin/$EXECUTABLE_NAME"

AUGMENT_BIN="$BUILD_DIR/augment.bin"
if [[ -f "$AUGMENT_BIN" ]]; then
    echo "==> Copying augment.bin..."
    cp "$AUGMENT_BIN" "$APPDIR/usr/bin/augment.bin"
else
    echo "Warning: no augment.bin in '$BUILD_DIR', mod hooks will be unavailable (configure with -DCR_AUGMENT_MANIFEST=ON)"
fi

DEPS_DIR="$BUILD_DIR/_deps"
if [[ -d "$DEPS_DIR" ]]; then
    echo "==> Copying shared libraries from _deps..."
    mkdir -p "$APPDIR/usr/lib"
    find "$DEPS_DIR" -name "*.so" -o -name "*.so.*" | while read -r lib; do
        cp -n "$lib" "$APPDIR/usr/lib/" 2>/dev/null || true
    done
fi

echo "==> Creating .desktop file..."
cat > "$APPDIR/courage-reborn.desktop" <<EOF
[Desktop Entry]
Name=Courage Reborn
Exec=$EXECUTABLE_NAME
Icon=courage-reborn
Type=Application
Categories=Game;
EOF

if [[ -n "$ICON_PATH" ]]; then
    echo "==> Copying icon from $ICON_PATH..."
    cp "$ICON_PATH" "$APPDIR/courage-reborn.png"
else
    echo "Error: no application icon found" >&2
    exit 1
fi

echo "==> Downloading appimagetool..."
APPIMAGETOOL="$WORK_DIR/appimagetool-x86_64.AppImage"
wget -q --show-progress \
    "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage" \
    -O "$APPIMAGETOOL"
chmod +x "$APPIMAGETOOL"

echo "==> Copying all required libs manually..."
mkdir -p "$APPDIR/usr/lib"

if [[ -d "$DEPS_DIR" ]]; then
    find "$DEPS_DIR" -name "*.so" -o -name "*.so.*" | while read -r lib; do
        cp -Ln "$lib" "$APPDIR/usr/lib/" 2>/dev/null || true
    done
fi

ldd "$APPDIR/usr/bin/$EXECUTABLE_NAME" | awk '/=>/ && !/libm\.so|libc\.so|libpthread|libdl\.so|librt\.so|libstdc|libgcc|ld-linux/ {print $3}' | while read -r lib; do
    [[ -f "$lib" ]] && cp -n "$lib" "$APPDIR/usr/lib/" || true
done

mkdir -p "$APPDIR/usr/lib/fallback"
mv "$APPDIR"/usr/lib/libpipewire*.so* "$APPDIR/usr/lib/fallback/" 2>/dev/null || true

echo "==> Writing AppRun..."
cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/bash
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$HERE/usr/lib:${LD_LIBRARY_PATH:-}"
if ! { ldconfig -p 2>/dev/null || /sbin/ldconfig -p 2>/dev/null; } | grep -q libpipewire-0.3.so.0; then
    export LD_LIBRARY_PATH="$LD_LIBRARY_PATH:$HERE/usr/lib/fallback"
fi
exec "$HERE/usr/bin/CourageReborn" "$@"
EOF
chmod +x "$APPDIR/AppRun"

echo "==> Copying UI..."
UI_DIR="$BUILD_DIR/ui"
if [[ -d "$UI_DIR" ]]; then
    cp -r "$UI_DIR" "$APPDIR/usr/bin/ui"
else
    echo "Warning: no ui/ directory found at $UI_DIR"
fi

echo "==> Packing AppImage..."
cd "$WORK_DIR"
APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGETOOL" "$APPDIR" "out/Courage-Reborn-x86_64.AppImage"

echo ""
echo "Done! AppImage created at: $BUILD_DIR/appimage-workspace/out/Courage-Reborn-x86_64.AppImage"
