#!/bin/bash
# Setup script for Bullet Physics
# Usage: ./setup_bullet.sh [method]
# Methods: submodule (default) or download

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BULLET_DIR="$SCRIPT_DIR/bullet3"

METHOD="${1:-submodule}"

echo "=========================================="
echo "Bullet Physics Setup"
echo "=========================================="
echo "Method: $METHOD"
echo "Target: $BULLET_DIR"
echo ""

if [ "$METHOD" = "submodule" ]; then
    echo "Setting up Bullet Physics as git submodule..."
    
    if [ -d "$BULLET_DIR" ]; then
        echo "Warning: $BULLET_DIR already exists"
        read -p "Remove and reinstall? (y/N): " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            rm -rf "$BULLET_DIR"
            git submodule deinit -f "$BULLET_DIR" 2>/dev/null || true
            git rm -f "$BULLET_DIR" 2>/dev/null || true
        else
            echo "Aborted."
            exit 1
        fi
    fi
    
    cd "$PROJECT_ROOT"
    git submodule add https://github.com/bulletphysics/bullet3.git ThirdParty/bullet3
    git submodule update --init --recursive ThirdParty/bullet3
    
    echo ""
    echo "✓ Bullet Physics submodule added successfully"
    echo ""
    echo "Next steps:"
    echo "  1. Build the engine: cmake -B build -S . && cmake --build build"
    echo "  2. Verify: Check CMake output for 'Bullet Physics configured'"
    
elif [ "$METHOD" = "download" ]; then
    echo "Setting up Bullet Physics via manual download..."
    
    if [ -d "$BULLET_DIR" ]; then
        echo "Warning: $BULLET_DIR already exists"
        read -p "Remove and reinstall? (y/N): " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            rm -rf "$BULLET_DIR"
        else
            echo "Aborted."
            exit 1
        fi
    fi
    
    echo "Cloning Bullet Physics repository..."
    cd "$SCRIPT_DIR"
    git clone https://github.com/bulletphysics/bullet3.git bullet3
    
    echo ""
    echo "✓ Bullet Physics downloaded successfully"
    echo ""
    echo "Next steps:"
    echo "  1. Build the engine: cmake -B build -S . && cmake --build build"
    echo "  2. Verify: Check CMake output for 'Bullet Physics configured'"
    
else
    echo "Error: Unknown method '$METHOD'"
    echo "Usage: $0 [submodule|download]"
    exit 1
fi

echo ""
echo "Setup complete!"
