#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_NUM_FILE="$ROOT/build_number.txt"
LINUX_BUILD_DIR="$ROOT/build/linux"
WIN_BUILD_DIR="$ROOT/build/windows"

mkdir -p "$LINUX_BUILD_DIR" "$WIN_BUILD_DIR"

if [[ ! -f "$BUILD_NUM_FILE" ]]; then
  echo "0" > "$BUILD_NUM_FILE"
fi

echo "== SynthTube unified build =="
echo "Working dir: $ROOT"

build_linux() {
  echo "-- Building Linux target"
  cmake -S "$ROOT" -B "$LINUX_BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$LINUX_BUILD_DIR" --config Release -- -j
}

build_windows() {
  if [[ -z "${WIN_TOOLCHAIN:-}" ]]; then
    echo "WIN_TOOLCHAIN not set; skipping Windows build. Set WIN_TOOLCHAIN to your vcpkg toolchain file to enable." >&2
    return 1
  fi
  echo "-- Building Windows target with toolchain: $WIN_TOOLCHAIN"
  cmake -S "$ROOT" -B "$WIN_BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$WIN_TOOLCHAIN" -A x64
  cmake --build "$WIN_BUILD_DIR" --config Release -- -j
}

build_linux
build_windows

old_num=$(cat "$BUILD_NUM_FILE")
new_num=$((old_num + 1))
echo "$new_num" > "$BUILD_NUM_FILE"
echo "Build number incremented: $old_num -> $new_num"
echo "Artifacts:"
echo " - Linux:   $LINUX_BUILD_DIR"
echo " - Windows: $WIN_BUILD_DIR"
