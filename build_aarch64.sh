#!/bin/bash
set -euo pipefail

cd "$(dirname "$0")"

export OPENSWE1R_RELEASE_COMMIT=$(git log -1 --format="%H" 2>/dev/null || echo "unknown")
export OPENSWE1R_RELEASE_COMMIT_SHORT=$(git rev-parse --short=8 HEAD 2>/dev/null || echo "unknown")

rm -rf build_aarch64
mkdir -p build_aarch64 && pushd build_aarch64

cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchain_linux_aarch64.cmake \
    -DOPENSWE1R_GLES=ON \
    -DOPENSWE1R_BUILD_UNICORN=ON \
    -DCMAKE_BUILD_TYPE=Release

make -j "$(nproc)" openswe1r

popd

echo "Built: build_aarch64/openswe1r"