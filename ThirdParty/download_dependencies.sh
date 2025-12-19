#!/bin/bash
# Download Dependencies Script for Linux/macOS
# This script downloads Bullet Physics and ImGui dependencies

set -e

echo "=== Downloading Engine Dependencies ==="

THIRD_PARTY_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BULLET_DIR="$THIRD_PARTY_DIR/bullet3"
IMGUI_DIR="$THIRD_PARTY_DIR/imgui"

# Function to download and extract
download_and_extract() {
    local url=$1
    local extract_to=$2
    local temp_zip=$(mktemp)
    
    echo "Downloading from $url..."
    curl -L -o "$temp_zip" "$url"
    
    echo "Extracting to $extract_to..."
    if [ -d "$extract_to" ]; then
        rm -rf "$extract_to"
    fi
    mkdir -p "$extract_to"
    
    unzip -q "$temp_zip" -d "$extract_to"
    rm "$temp_zip"
    
    # If zip contains a single folder, move contents up one level
    subdirs=$(find "$extract_to" -mindepth 1 -maxdepth 1 -type d)
    if [ $(echo "$subdirs" | wc -l) -eq 1 ]; then
        subdir=$(echo "$subdirs" | head -n1)
        mv "$subdir"/* "$extract_to"/
        rmdir "$subdir"
    fi
}

# Download Bullet Physics 3
if [ ! -d "$BULLET_DIR" ]; then
    echo ""
    echo "=== Downloading Bullet Physics 3 ==="
    download_and_extract "https://github.com/bulletphysics/bullet3/archive/refs/heads/master.zip" "$BULLET_DIR"
    
    # Verify download
    if [ -f "$BULLET_DIR/CMakeLists.txt" ]; then
        echo "Bullet Physics downloaded successfully!"
    else
        echo "ERROR: Bullet Physics download verification failed!"
        exit 1
    fi
else
    echo "Bullet Physics already exists at $BULLET_DIR"
fi

# Download ImGui
if [ ! -d "$IMGUI_DIR" ]; then
    echo ""
    echo "=== Downloading ImGui ==="
    download_and_extract "https://github.com/ocornut/imgui/archive/refs/heads/master.zip" "$IMGUI_DIR"
    
    # Verify download
    if [ -f "$IMGUI_DIR/imgui.h" ]; then
        echo "ImGui downloaded successfully!"
    else
        echo "ERROR: ImGui download verification failed!"
        exit 1
    fi
else
    echo "ImGui already exists at $IMGUI_DIR"
fi

echo ""
echo "=== All dependencies downloaded successfully! ==="

# ============================================================================
# Setup Renderer Dependencies
# ============================================================================
echo ""
echo "=== Setting up Renderer Dependencies ==="
echo "Running renderer dependencies setup script..."

RENDERER_SETUP_SCRIPT="$THIRD_PARTY_DIR/setup_renderer_dependencies.sh"
if [ -f "$RENDERER_SETUP_SCRIPT" ]; then
    chmod +x "$RENDERER_SETUP_SCRIPT"
    bash "$RENDERER_SETUP_SCRIPT"
else
    echo "Renderer setup script not found, skipping..."
    echo "Run setup_renderer_dependencies.sh manually to configure renderer dependencies"
fi
