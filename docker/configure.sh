#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 ]]; then
    echo "Usage: $0 <build_folder> <cmake arguments...>"
    exit 1
fi

BUILD_DIR=$1
shift
set -- -DRAINFALL_SHADERCROSS_FROM_SOURCE=ON "$@"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KEY="$(printf '%s\n' "$@" && { env | grep -E '^(CMAKE|VCPKG)_' | sort || true; } && cat "$SCRIPT_DIR"/Dockerfile* | sha256sum)"
STAMP="$BUILD_DIR/.configure-key"

if [[ -f "$BUILD_DIR/build.ninja" && "$(cat "$STAMP" 2>/dev/null)" == "$KEY" ]]; then
    echo "configure: $BUILD_DIR is configured with the same arguments and image, leaving regeneration to ninja"
    exit 0
fi

mkdir -p "$BUILD_DIR"
: >"$STAMP"
cmake --fresh -B "$BUILD_DIR" "$@"
printf '%s\n' "$KEY" >"$STAMP"
