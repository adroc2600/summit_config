#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./Setup.command
export PATH="$PWD/.deps/cmake-cli-3.31.8/bin:$PATH"
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="${SUMMIT_ARCHS:-arm64;x86_64}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel "${SUMMIT_JOBS:-4}"
mkdir -p dist
# Sign outside synced Documents so Finder metadata cannot race strict verification.
stage=$(mktemp -d "${TMPDIR:-/tmp}/summit-sign.XXXXXX")
trap 'rm -rf "$stage"' EXIT
app="$stage/Summit Studio.app"
ditto --norsrc --noextattr "build/SummitStudio_artefacts/Release/Summit Studio.app" "$app"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --strict "$app"
ditto -c -k --keepParent --norsrc --noextattr "$app" "dist/Summit Studio.zip"
ditto --norsrc --noextattr "$app" "dist/Summit Studio.app"
codesign --verify "dist/Summit Studio.app"
echo "$PWD/dist/Summit Studio.app"
