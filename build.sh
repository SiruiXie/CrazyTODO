#!/bin/bash
# Quick build and run script for macOS development

set -e

BUILD_DIR="build"
BUILD_TYPE="${1:-Release}"

echo "===== CrzyTODO Build Script ====="
echo "Build Type: $BUILD_TYPE"
echo ""

# Create build directory if needed
if [ ! -d "$BUILD_DIR" ]; then
    echo "Creating build directory..."
    mkdir -p "$BUILD_DIR"
fi

cd "$BUILD_DIR"

# Configure with CMake
echo "Configuring CMake..."
cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" ..

# Build
echo ""
echo "Building targets..."
cmake --build . --config "$BUILD_TYPE"

echo ""
echo "===== Build Complete ====="
echo ""
echo "Run daemon:"
echo "  ./$BUILD_DIR/todo_daemon"
echo ""
echo "Run GUI:"
echo "  ./$BUILD_DIR/todo_gui"
echo ""
echo "Or open as macOS app:"
echo "  open ./$BUILD_DIR/todo_gui.app"
echo ""
