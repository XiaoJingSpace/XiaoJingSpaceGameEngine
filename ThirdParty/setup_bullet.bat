@echo off
REM Setup script for Bullet Physics (Windows)
REM Usage: setup_bullet.bat [method]
REM Methods: submodule (default) or download

setlocal enabledelayedexpansion

set SCRIPT_DIR=%~dp0
set PROJECT_ROOT=%SCRIPT_DIR%..
set BULLET_DIR=%SCRIPT_DIR%bullet3

set METHOD=%1
if "%METHOD%"=="" set METHOD=submodule

echo ==========================================
echo Bullet Physics Setup
echo ==========================================
echo Method: %METHOD%
echo Target: %BULLET_DIR%
echo.

if "%METHOD%"=="submodule" (
    echo Setting up Bullet Physics as git submodule...
    
    if exist "%BULLET_DIR%" (
        echo Warning: %BULLET_DIR% already exists
        set /p REMOVE="Remove and reinstall? (y/N): "
        if /i "!REMOVE!"=="y" (
            rmdir /s /q "%BULLET_DIR%"
            cd "%PROJECT_ROOT%"
            git submodule deinit -f ThirdParty/bullet3 2>nul
            git rm -f ThirdParty/bullet3 2>nul
        ) else (
            echo Aborted.
            exit /b 1
        )
    )
    
    cd "%PROJECT_ROOT%"
    git submodule add https://github.com/bulletphysics/bullet3.git ThirdParty/bullet3
    git submodule update --init --recursive ThirdParty/bullet3
    
    echo.
    echo [OK] Bullet Physics submodule added successfully
    echo.
    echo Next steps:
    echo   1. Build the engine: cmake -B build -S . ^&^& cmake --build build
    echo   2. Verify: Check CMake output for 'Bullet Physics configured'
    
) else if "%METHOD%"=="download" (
    echo Setting up Bullet Physics via manual download...
    
    if exist "%BULLET_DIR%" (
        echo Warning: %BULLET_DIR% already exists
        set /p REMOVE="Remove and reinstall? (y/N): "
        if /i "!REMOVE!"=="y" (
            rmdir /s /q "%BULLET_DIR%"
        ) else (
            echo Aborted.
            exit /b 1
        )
    )
    
    echo Cloning Bullet Physics repository...
    cd "%SCRIPT_DIR%"
    git clone https://github.com/bulletphysics/bullet3.git bullet3
    
    echo.
    echo [OK] Bullet Physics downloaded successfully
    echo.
    echo Next steps:
    echo   1. Build the engine: cmake -B build -S . ^&^& cmake --build build
    echo   2. Verify: Check CMake output for 'Bullet Physics configured'
    
) else (
    echo Error: Unknown method '%METHOD%'
    echo Usage: %0 [submodule^|download]
    exit /b 1
)

echo.
echo Setup complete!
pause
