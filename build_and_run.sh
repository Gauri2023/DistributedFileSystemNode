#!/bin/bash
# ============================================================
# Build and run the distributed key-value loading system
# ============================================================
# Usage: ./build_and_run.sh [config_file]
# Default config: cluster.cfg
# ============================================================

set -e

CONFIG_FILE="${1:-cluster.cfg}"
BUILD_DIR="build"
EXECUTABLE="dkv_loader"

echo "=== Building ==="
mkdir -p "$BUILD_DIR"

# Compile all source files with C++14
g++ -std=c++14 -O2 -pthread \
    config.cpp \
    data_generator.cpp \
    node.cpp \
    main.cpp \
    -o "$BUILD_DIR/$EXECUTABLE"

echo "Build successful: $BUILD_DIR/$EXECUTABLE"

echo ""
echo "=== Running with config: $CONFIG_FILE ==="
./"$BUILD_DIR/$EXECUTABLE" "$CONFIG_FILE"