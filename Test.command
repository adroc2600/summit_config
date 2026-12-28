#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./Build.command
.deps/cmake-cli-3.31.8/bin/ctest --test-dir build --output-on-failure
