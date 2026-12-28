#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
[[ -x "dist/Summit Studio.app/Contents/MacOS/Summit Studio" ]] || ./Build.command
open "dist/Summit Studio.app"
