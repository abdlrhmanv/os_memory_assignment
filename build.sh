#!/usr/bin/env bash
# =============================================================================
# TEAM CONTRACT — build.sh
# -----------------------------------------------------------------------------
# OFFICIAL convenience script when teammates do not invoke cmake by hand.
#
# DEFAULT: cmake -S . -B build && cmake --build build (Release).
# FALLBACK: if cmake missing, compiles CLI only with g++ (no Qt GUI).
# PACKAGE:   ./build.sh package  →  configure, build, cpack -G ZIP in build/
#
# Run from project root (directory containing this script).
# =============================================================================

set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"
mkdir -p build

run_cpack() {
    if [[ -f "$ROOT/build/CPackConfig.cmake" ]]; then
        (cd "$ROOT/build" && cpack -G ZIP)
        echo "Package created in $ROOT/build/"
    else
        echo "cpack: no CPackConfig.cmake — run CMake configure first." >&2
        exit 1
    fi
}

if [[ "${1:-}" == "package" ]]; then
    if command -v cmake >/dev/null 2>&1 && command -v cpack >/dev/null 2>&1; then
        cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
        cmake --build build
        run_cpack
        exit 0
    fi
    echo "package requires cmake and cpack." >&2
    exit 1
fi

if command -v cmake >/dev/null 2>&1; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    echo "Built CLI: $ROOT/build/memory_sim"
    if [[ -x "$ROOT/build/memsim_gui" ]]; then
        echo "Built GUI: $ROOT/build/memsim_gui"
    else
        echo "GUI skipped (install Qt6 dev: sudo apt install qt6-base-dev)"
    fi
elif command -v cmake3 >/dev/null 2>&1; then
    cmake3 -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake3 --build build
    echo "Built CLI: $ROOT/build/memory_sim"
    if [[ -x "$ROOT/build/memsim_gui" ]]; then
        echo "Built GUI: $ROOT/build/memsim_gui"
    fi
else
    echo "Note: CMake not found; building CLI only with g++. For CMake + optional Qt GUI:" >&2
    echo "  sudo apt update && sudo apt install -y cmake build-essential qt6-base-dev" >&2
    g++ -std=c++17 -Wall -Wextra -O2 -Iinclude \
        -o build/memory_sim \
        src/main.cpp \
        src/memsim/memory_simulator.cpp \
        src/memsim/memory_reporter.cpp
    echo "Built CLI: $ROOT/build/memory_sim (CMake not found — GUI not built)"
fi
