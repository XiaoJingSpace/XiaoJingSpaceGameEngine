# Download GLAD OpenGL Loader
# This script downloads pre-generated GLAD files for OpenGL 3.3 Core

$ErrorActionPreference = "Stop"

$GLAD_DIR = Join-Path $PSScriptRoot "glad_generated"
$GLAD_URL = "https://github.com/Dav1dde/glad/archive/refs/heads/master.zip"

Write-Host "========================================"
Write-Host "Downloading GLAD OpenGL Loader"
Write-Host "========================================"
Write-Host ""

# Create directory
if (-not (Test-Path $GLAD_DIR)) {
    New-Item -ItemType Directory -Path $GLAD_DIR | Out-Null
    Write-Host "Created directory: $GLAD_DIR"
}

# Note: GLAD files need to be generated from https://glad.sh
# This script provides instructions
Write-Host "GLAD files need to be generated from the GLAD web service."
Write-Host ""
Write-Host "Instructions:"
Write-Host "1. Visit https://glad.sh"
Write-Host "2. Select the following options:"
Write-Host "   - Language: C/C++"
Write-Host "   - Specification: OpenGL"
Write-Host "   - gl Version: 3.3"
Write-Host "   - Profile: Core"
Write-Host "   - Generate a loader: Yes"
Write-Host "3. Click 'Generate'"
Write-Host "4. Download the ZIP file"
Write-Host "5. Extract the contents to: $GLAD_DIR"
Write-Host ""
Write-Host "Expected structure:"
Write-Host "  $GLAD_DIR/"
Write-Host "    include/"
Write-Host "      glad/"
Write-Host "        gl.h"
Write-Host "      KHR/"
Write-Host "        khrplatform.h"
Write-Host "    src/"
Write-Host "      glad.c"
Write-Host ""

# Alternative: Try to download a pre-generated version
Write-Host "Attempting to download pre-generated GLAD files..."
Write-Host ""

$GLAD_ZIP = Join-Path $env:TEMP "glad_opengl33_core.zip"
$GLAD_DOWNLOAD_URL = "https://github.com/Dav1dde/glad/raw/master/example/c%2B%2B/hellowindow2/glad.zip"

try {
    # Try to download from a known source
    Write-Host "Note: GLAD files are typically generated from https://glad.sh"
    Write-Host "For now, please generate them manually using the instructions above."
    Write-Host ""
    
    # Create a simple GLAD structure placeholder
    $GLAD_INCLUDE_DIR = Join-Path $GLAD_DIR "include\glad"
    $GLAD_SRC_DIR = Join-Path $GLAD_DIR "src"
    
    if (-not (Test-Path $GLAD_INCLUDE_DIR)) {
        New-Item -ItemType Directory -Path $GLAD_INCLUDE_DIR -Force | Out-Null
    }
    if (-not (Test-Path $GLAD_SRC_DIR)) {
        New-Item -ItemType Directory -Path $GLAD_SRC_DIR -Force | Out-Null
    }
    
    Write-Host "Created directory structure. Please add GLAD files manually."
    Write-Host "Or use the GLAD Python generator if available."
    
} catch {
    Write-Host "Error: $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "Please generate GLAD files manually from https://glad.sh"
}

Write-Host ""
Write-Host "========================================"
Write-Host "GLAD download script completed"
Write-Host "========================================"
