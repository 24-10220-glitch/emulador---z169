#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DIR="${BUILD_DIR:-build}"

if [[ -z "${IN_NIX_SHELL:-}" && -f "$SCRIPT_DIR/flake.nix" ]] && command -v nix >/dev/null 2>&1; then
  exec nix develop "$SCRIPT_DIR" -c bash -c "cd '$SCRIPT_DIR' && cmake -B '$BUILD_DIR' -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build '$BUILD_DIR' --target zl69 -- -j 1"
fi

cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --target zl69 -- -j 1