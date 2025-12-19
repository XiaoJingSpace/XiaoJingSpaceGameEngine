#!/bin/bash
# Build script for Linux/macOS
# Checks dependencies, builds C# project, and builds C++ engine

set -e

echo "========================================"
echo "XiaoJing Space Game Engine Build Script"
echo "========================================"
echo

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Check dependencies
echo "[1/5] Checking dependencies..."
if [ ! -f "ThirdParty/bullet3/CMakeLists.txt" ]; then
    echo "ERROR: Bullet Physics not found!"
    echo "Please run: bash ThirdParty/download_dependencies.sh"
    exit 1
fi

if [ ! -f "ThirdParty/imgui/imgui.h" ]; then
    echo "ERROR: ImGui not found!"
    echo "Please run: bash ThirdParty/download_dependencies.sh"
    exit 1
fi

echo "Dependencies OK"
echo

# Check .NET SDK
echo "[2/5] Checking .NET SDK..."
if ! command -v dotnet &> /dev/null; then
    echo "WARNING: .NET SDK not found in PATH"
    echo "C# scripts will not be built"
    echo "Please install .NET SDK from https://dotnet.microsoft.com/download"
    BUILD_CS=0
else
    echo ".NET SDK found"
    BUILD_CS=1
fi
echo

# Build C# project
if [ $BUILD_CS -eq 1 ]; then
    echo "[3/5] Building C# project..."
    cd Scripts/Engine
    dotnet build Engine.csproj --configuration Release --verbosity minimal
    if [ $? -ne 0 ]; then
        echo "ERROR: C# build failed!"
        exit 1
    fi
    cd ../..
    echo "C# build completed"
    echo
else
    echo "[3/5] Skipping C# build (no .NET SDK)"
    echo
fi

# Configure CMake
echo "[4/5] Configuring CMake..."
mkdir -p build
cd build

cmake .. -DCMAKE_BUILD_TYPE=Release
if [ $? -ne 0 ]; then
    echo "ERROR: CMake configuration failed!"
    exit 1
fi
echo "CMake configuration completed"
echo

# Build C++ engine
echo "[5/5] Building C++ engine..."
cmake --build . --config Release
if [ $? -ne 0 ]; then
    echo "ERROR: C++ build failed!"
    exit 1
fi
echo

echo "========================================"
echo "Build completed successfully!"
echo "========================================"
echo "Executable: build/bin/XiaoJingSpaceGameEngine"
echo "C# Assembly: build/bin/Engine.dll"
echo

cd ..
