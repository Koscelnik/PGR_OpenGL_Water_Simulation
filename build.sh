#!/bin/bash
set -e

# ==============================================================================
# WaterSim Build Script for Ubuntu / Linux
# Usage:
#   ./build.sh          # Builds Debug (default)
#   ./build.sh Release  # Builds Release
#   ./build.sh clean    # Cleans and rebuilds Debug
# ==============================================================================

CONFIG="Debug"
if [ "$1" == "Release" ] || [ "$1" == "release" ]; then
    CONFIG="Release"
elif [ "$1" == "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf build
fi

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$PROJECT_DIR"

echo "========================================"
echo " WaterSim Linux Build Script"
echo " Build Type: $CONFIG"
echo "========================================"

# Check for essential build tools
MISSING_PKGS=""
for cmd in cmake gcc g++ git python3; do
    if ! command -v $cmd &> /dev/null; then
        MISSING_PKGS="$MISSING_PKGS $cmd"
    fi
done

if [ -n "$MISSING_PKGS" ]; then
    echo "Warning: Missing tool(s):$MISSING_PKGS"
    echo "You may need to install them via:"
    echo "  sudo apt update && sudo apt install -y build-essential cmake git python3 libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev"
fi

# Configure with CMake if needed
if [ ! -f "build/CMakeCache.txt" ]; then
    echo "[1/2] Configuring CMake ($CONFIG)..."
    cmake -S . -B build -DCMAKE_BUILD_TYPE=$CONFIG
fi

# Build
NUM_CORES=$(nproc 2>/dev/null || echo 4)
echo "[2/2] Compiling with $NUM_CORES threads..."
cmake --build build --config $CONFIG -j$NUM_CORES

echo ""
echo "Build succeeded!"
if [ -f "build/WaterSim" ]; then
    echo "Binary: ./build/WaterSim"
elif [ -f "build/$CONFIG/WaterSim" ]; then
    echo "Binary: ./build/$CONFIG/WaterSim"
fi
