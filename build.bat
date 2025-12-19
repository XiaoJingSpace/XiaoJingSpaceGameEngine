@echo off
REM Build script for Windows
REM Checks dependencies, builds C# project, and builds C++ engine

setlocal enabledelayedexpansion

echo ========================================
echo XiaoJing Space Game Engine Build Script
echo ========================================
echo.

set SCRIPT_DIR=%~dp0
cd /d "%SCRIPT_DIR%"

REM Check dependencies
echo [1/5] Checking dependencies...
if not exist "ThirdParty\bullet3\CMakeLists.txt" (
    echo ERROR: Bullet Physics not found!
    echo Please run: ThirdParty\download_dependencies.ps1
    exit /b 1
)

if not exist "ThirdParty\imgui\imgui.h" (
    echo ERROR: ImGui not found!
    echo Please run: ThirdParty\download_dependencies.ps1
    exit /b 1
)

echo Dependencies OK
echo.

REM Check .NET SDK
echo [2/5] Checking .NET SDK...
where dotnet >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo WARNING: .NET SDK not found in PATH
    echo C# scripts will not be built
    echo Please install .NET SDK from https://dotnet.microsoft.com/download
    set BUILD_CS=0
) else (
    echo .NET SDK found
    set BUILD_CS=1
)
echo.

REM Build C# project
if %BUILD_CS%==1 (
    echo [3/5] Building C# project...
    cd Scripts\Engine
    dotnet build Engine.csproj --configuration Release --verbosity minimal
    if %ERRORLEVEL% NEQ 0 (
        echo ERROR: C# build failed!
        exit /b 1
    )
    cd ..\..
    echo C# build completed
    echo.
) else (
    echo [3/5] Skipping C# build (no .NET SDK)
    echo.
)

REM Configure CMake
echo [4/5] Configuring CMake...
if not exist build mkdir build
cd build

cmake .. -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake configuration failed!
    exit /b 1
)
echo CMake configuration completed
echo.

REM Build C++ engine
echo [5/5] Building C++ engine...
cmake --build . --config Release
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: C++ build failed!
    exit /b 1
)
echo.

echo ========================================
echo Build completed successfully!
echo ========================================
echo Executable: build\bin\XiaoJingSpaceGameEngine.exe
echo C# Assembly: build\bin\Engine.dll
echo.

cd ..
