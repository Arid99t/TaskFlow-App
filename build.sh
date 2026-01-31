#!/usr/bin/env bash
# ──────────────────────────────────────────────────────────────
#  TaskFlow – macOS / Linux build script
#  Prerequisites: CMake 3.20+, a C++17 compiler (clang / gcc)
# ──────────────────────────────────────────────────────────────
set -e

echo "============================================"
echo "  Building TaskFlow"
echo "============================================"

mkdir -p build
cd build

# Configure (downloads dependencies on first run)
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . --config Release --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

echo ""
echo "============================================"
echo "  Build successful!"

if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "  App bundle: build/TaskFlow.app"
else
    echo "  Executable: build/TaskFlow"
fi

echo "============================================"
echo ""
echo "To create an installer package, run:"
echo "  cd build && cpack"
