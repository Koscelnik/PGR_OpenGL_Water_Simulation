#!/bin/bash
set -e

# ==============================================================================
# WaterSim Debug Script for Ubuntu / Linux
# Usage:
#   ./debug.sh          # Builds Debug and runs under GDB or prints debug hints
# ==============================================================================

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$PROJECT_DIR"

./build.sh Debug

EXE_PATH=""
if [ -f "build/WaterSim" ]; then
    EXE_PATH="build/WaterSim"
elif [ -f "build/Debug/WaterSim" ]; then
    EXE_PATH="build/Debug/WaterSim"
fi

if [ -z "$EXE_PATH" ]; then
    echo "Error: WaterSim executable not found."
    exit 1
fi

echo "========================================"
echo " Debugging WaterSim on Linux"
echo " Target: $EXE_PATH"
echo "========================================"

if command -v gdb &> /dev/null; then
    echo "Starting GDB debugger..."
    cd "$(dirname "$EXE_PATH")"
    gdb ./"$(basename "$EXE_PATH")"
else
    echo "GDB not found. Launching binary directly:"
    echo "(Install gdb via: sudo apt install gdb)"
    cd "$(dirname "$EXE_PATH")"
    ./"$(basename "$EXE_PATH")"
fi
