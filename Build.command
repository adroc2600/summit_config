#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./Setup.command
export PATH="$PWD/.deps/cmake-cli-3.31.8/bin:$PATH"
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="${SUMMIT_ARCHS:-arm64;x86_64}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel "${SUMMIT_JOBS:-4}"
mkdir -p dist
ditto --norsrc --noextattr "build/SummitStudio_artefacts/Release/Summit Studio.app" "dist/Summit Studio.app"
# Finder can attach display metadata to app folders in synced Documents.
if xattr -p com.apple.FinderInfo "dist/Summit Studio.app" >/dev/null 2>&1; then
    xattr -d com.apple.FinderInfo "dist/Summit Studio.app"
fi
codesign --force --sign - --timestamp=none "dist/Summit Studio.app"
codesign --verify --strict "dist/Summit Studio.app"
ditto -c -k --keepParent --norsrc --noextattr "dist/Summit Studio.app" "dist/Summit Studio.zip"
echo "$PWD/dist/Summit Studio.app"
