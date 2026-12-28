#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
xcrun --find clang++ >/dev/null || { echo "Install Apple Command Line Tools with xcode-select --install"; exit 1; }
python3 -c 'import sys; assert sys.version_info >= (3, 8)' || { echo "Python 3.8+ is needed for build-time registry generation."; exit 1; }
mkdir -p .deps
cd .deps
fetch_archive() {
    local dir="$1" url="$2" sha="$3" file="$1.tar.gz"
    if [[ "$1" == cmake-* ]]; then dir=cmake-cli-3.31.8; fi
    # Synced Documents folders can contain numbered copies of JUCE modules.
    # JUCE compiles every matching module, so preserve the old cache and unpack afresh.
    if [[ "$dir" == JUCE-* && -e "$dir/.summit-$sha" ]] &&
        find "$dir/modules" "$dir/extras/Build" -type f -name 'juce_* [0-9]*.*' -print -quit | grep -q .; then
        mv "$dir" "$(mktemp -d ./previous-juce.XXXXXX)/$dir"
    fi
    if [[ -e "$dir/.summit-$sha" ]]; then return; fi
    if [[ ! -e "$file" ]]; then
        curl --fail --location --show-error --retry 3 --output "$file.part" "$url"
        mv "$file.part" "$file"
    fi
    printf '%s  %s\n' "$sha" "$file" | shasum -a 256 --check -
    if [[ "$1" == cmake-* ]]; then
        mkdir -p "$dir"
        tar -xzf "$file" --strip-components 3 -C "$dir" "$1/CMake.app/Contents/bin" "$1/CMake.app/Contents/share"
    else
        tar -xzf "$file"
    fi
    touch "$dir/.summit-$sha"
}
fetch_archive cmake-3.31.8-macos-universal \
    https://github.com/Kitware/CMake/releases/download/v3.31.8/cmake-3.31.8-macos-universal.tar.gz \
    d1449f969c54d5c00886d5b643340d493dfb3c81cb39ee29b35453395c11ebf7
fetch_archive JUCE-8.0.12 https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12 \
    dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
echo "Summit Studio dependencies are ready."
