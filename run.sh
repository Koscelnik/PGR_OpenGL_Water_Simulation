#!/bin/bash
set -e

# ==============================================================================
# WaterSim Run Script for Ubuntu / Linux
# Usage:
#   ./run.sh            # Builds (if needed) and runs Debug target
#   ./run.sh Release    # Builds (if needed) and runs Release target
#   ./run.sh --no-build # Runs without building
# ==============================================================================

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$PROJECT_DIR"

CONFIG="Debug"
DO_BUILD=true

for arg in "$@"; do
    if [ "$arg" == "Release" ] || [ "$arg" == "release" ]; then
        CONFIG="Release"
    elif [ "$arg" == "--no-build" ]; then
        DO_BUILD=false
    fi
done

if [ "$DO_BUILD" = true ]; then
    ./build.sh "$CONFIG"
fi

EXE_PATH=""
if [ -f "build/WaterSim" ]; then
    EXE_PATH="build/WaterSim"
elif [ -f "build/$CONFIG/WaterSim" ]; then
    EXE_PATH="build/$CONFIG/WaterSim"
elif [ -f "build/Debug/WaterSim" ]; then
    EXE_PATH="build/Debug/WaterSim"
fi

if [ -z "$EXE_PATH" ]; then
    echo "Error: WaterSim executable not found in build directory. Please run ./build.sh first."
    exit 1
fi

echo "Launching $EXE_PATH..."
cd "$(dirname "$EXE_PATH")"
./"$(basename "$EXE_PATH")"
