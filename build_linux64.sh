#!/bin/bash
# Build OpenSWE1R for native x86_64 Linux (desktop OpenGL, for testing).
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="build_linux64"
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR" && cd "$BUILD_DIR"

UNICORNDIR="${UNICORNDIR:-/tmp/unicorn}" cmake .. -DCMAKE_BUILD_TYPE=Release
make -j "$(nproc)" openswe1r

echo ""
echo "Built: $BUILD_DIR/openswe1r"
echo "Run:   cd /ruta/a/game/data && $BUILD_DIR/openswe1r"
echo "Set UNICORNDIR if unicorn is in a custom location."