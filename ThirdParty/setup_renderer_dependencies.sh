#!/bin/bash
# Setup Renderer Dependencies Script for Linux/macOS
# Downloads and configures OpenGL, Vulkan, and Shaderc dependencies

set -e

echo "=== Setting up Renderer Dependencies ==="

# Detect OS
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    OS="linux"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    OS="macos"
else
    echo "ERROR: Unsupported OS: $OSTYPE"
    exit 1
fi

# ============================================================================
# Check OpenGL
# ============================================================================
echo ""
echo "=== Checking OpenGL ==="

if [[ "$OS" == "linux" ]]; then
    # Check for OpenGL libraries
    if ldconfig -p 2>/dev/null | grep -q "libGL.so"; then
        echo "✓ OpenGL library found"
        ldconfig -p | grep libGL.so | head -1
    else
        echo "✗ OpenGL library not found"
        echo "Install with: sudo apt-get install libgl1-mesa-dev libglu1-mesa-dev"
        echo "  or: sudo yum install mesa-libGL-devel mesa-libGLU-devel"
    fi
    
    # Check for GLX
    if ldconfig -p 2>/dev/null | grep -q "libGLX.so"; then
        echo "✓ GLX found"
    fi
elif [[ "$OS" == "macos" ]]; then
    # macOS has OpenGL built-in
    if [ -d "/System/Library/Frameworks/OpenGL.framework" ]; then
        echo "✓ OpenGL framework found (system default)"
    else
        echo "✗ OpenGL framework not found"
    fi
fi

# ============================================================================
# Check/Download Vulkan SDK
# ============================================================================
echo ""
echo "=== Checking Vulkan SDK ==="

if [ -n "$VULKAN_SDK" ] && [ -d "$VULKAN_SDK" ]; then
    echo "✓ Vulkan SDK found at: $VULKAN_SDK"
    
    # Check for vulkan library
    if [ -f "$VULKAN_SDK/lib/libvulkan.so" ] || [ -f "$VULKAN_SDK/lib/libvulkan.dylib" ]; then
        echo "✓ Vulkan library found"
    else
        echo "⚠ Vulkan library not found in SDK directory"
    fi
    
    # Check vulkaninfo
    if command -v vulkaninfo &> /dev/null; then
        echo "✓ vulkaninfo tool found"
    fi
else
    echo "✗ Vulkan SDK not found (VULKAN_SDK environment variable not set)"
    echo ""
    read -p "Would you like to download Vulkan SDK? (y/n) " -n 1 -r
    echo
    
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        if [[ "$OS" == "linux" ]]; then
            VULKAN_VERSION="1.3.280.0"
            VULKAN_URL="https://sdk.lunarg.com/sdk/download/$VULKAN_VERSION/linux/vulkan-sdk.tar.gz"
            
            echo "Downloading Vulkan SDK..."
            cd /tmp
            curl -L -o vulkan-sdk.tar.gz "$VULKAN_URL"
            
            echo "Extracting Vulkan SDK..."
            tar -xzf vulkan-sdk.tar.gz
            VULKAN_DIR="vulkan-sdk-$VULKAN_VERSION"
            
            if [ -d "$VULKAN_DIR" ]; then
                echo "Vulkan SDK extracted to: /tmp/$VULKAN_DIR"
                echo ""
                echo "To complete setup:"
                echo "  1. Move SDK to desired location:"
                echo "     sudo mv /tmp/$VULKAN_DIR /opt/vulkan-sdk"
                echo "  2. Set environment variable:"
                echo "     export VULKAN_SDK=/opt/vulkan-sdk"
                echo "  3. Add to PATH:"
                echo "     export PATH=\$VULKAN_SDK/bin:\$PATH"
                echo "  4. Add to ~/.bashrc or ~/.zshrc for persistence"
            fi
            
            rm -f vulkan-sdk.tar.gz
        elif [[ "$OS" == "macos" ]]; then
            VULKAN_VERSION="1.3.280.0"
            VULKAN_URL="https://sdk.lunarg.com/sdk/download/$VULKAN_VERSION/mac/vulkansdk-macos-$VULKAN_VERSION.dmg"
            
            echo "Downloading Vulkan SDK for macOS..."
            cd ~/Downloads
            curl -L -o vulkansdk.dmg "$VULKAN_URL"
            
            echo "Vulkan SDK installer downloaded to: ~/Downloads/vulkansdk.dmg"
            echo "Please:"
            echo "  1. Open the DMG file"
            echo "  2. Run the installer"
            echo "  3. Set VULKAN_SDK environment variable"
        fi
    else
        echo "Skipping Vulkan SDK download"
        echo "Download manually from: https://vulkan.lunarg.com/sdk/home"
    fi
fi

# ============================================================================
# Check/Install Shaderc
# ============================================================================
echo ""
echo "=== Checking Shaderc ==="

if command -v shaderc &> /dev/null; then
    echo "✓ shaderc command-line tool found"
    shaderc --version 2>/dev/null || echo "  (version check failed)"
elif pkg-config --exists shaderc 2>/dev/null; then
    echo "✓ shaderc library found via pkg-config"
    pkg-config --modversion shaderc
else
    echo "✗ Shaderc not found"
    echo ""
    
    if [[ "$OS" == "linux" ]]; then
        echo "Install options:"
        echo "  1. System package: sudo apt-get install libshaderc-dev"
        echo "  2. Build from source: https://github.com/google/shaderc"
    elif [[ "$OS" == "macos" ]]; then
        echo "Install options:"
        echo "  1. Homebrew: brew install shaderc"
        echo "  2. Build from source: https://github.com/google/shaderc"
    fi
    
    read -p "Would you like to install shaderc now? (y/n) " -n 1 -r
    echo
    
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        if [[ "$OS" == "linux" ]]; then
            if command -v apt-get &> /dev/null; then
                echo "Installing shaderc via apt-get..."
                sudo apt-get update
                sudo apt-get install -y libshaderc-dev
            elif command -v yum &> /dev/null; then
                echo "Installing shaderc via yum..."
                sudo yum install -y shaderc-devel
            else
                echo "ERROR: No package manager found (apt-get or yum)"
                echo "Please install shaderc manually"
            fi
        elif [[ "$OS" == "macos" ]]; then
            if command -v brew &> /dev/null; then
                echo "Installing shaderc via Homebrew..."
                brew install shaderc
            else
                echo "ERROR: Homebrew not found"
                echo "Please install Homebrew first: https://brew.sh"
            fi
        fi
    fi
fi

# ============================================================================
# Summary
# ============================================================================
echo ""
echo "=== Dependency Summary ==="

# OpenGL
if [[ "$OS" == "linux" ]]; then
    if ldconfig -p 2>/dev/null | grep -q "libGL.so"; then
        echo "OpenGL: ✓ Found"
    else
        echo "OpenGL: ✗ Not Found"
    fi
elif [[ "$OS" == "macos" ]]; then
    if [ -d "/System/Library/Frameworks/OpenGL.framework" ]; then
        echo "OpenGL: ✓ Found (system)"
    else
        echo "OpenGL: ✗ Not Found"
    fi
fi

# Vulkan
if [ -n "$VULKAN_SDK" ] && [ -d "$VULKAN_SDK" ]; then
    echo "Vulkan: ✓ Found at $VULKAN_SDK"
else
    echo "Vulkan: ✗ Not Found (Optional)"
fi

# Shaderc
if command -v shaderc &> /dev/null || pkg-config --exists shaderc 2>/dev/null; then
    echo "Shaderc: ✓ Found"
else
    echo "Shaderc: ✗ Not Found (Optional)"
fi

echo ""
echo "=== Setup Complete ==="
echo "Note: OpenGL is usually provided by the system"
echo "Vulkan and Shaderc are optional for Vulkan backend support"
