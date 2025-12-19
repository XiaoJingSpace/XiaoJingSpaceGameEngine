# Download Dependencies Script for Windows
# This script downloads Bullet Physics and ImGui dependencies

$ErrorActionPreference = "Stop"

Write-Host "=== Downloading Engine Dependencies ===" -ForegroundColor Green

$ThirdPartyDir = $PSScriptRoot
$BulletDir = Join-Path $ThirdPartyDir "bullet3"
$ImGuiDir = Join-Path $ThirdPartyDir "imgui"

# Function to download and extract zip file
function Download-Zip {
    param(
        [string]$Url,
        [string]$OutputPath,
        [string]$ExtractTo
    )
    
    Write-Host "Downloading from $Url..." -ForegroundColor Yellow
    $zipFile = Join-Path $env:TEMP ([System.IO.Path]::GetFileName($Url))
    
    try {
        Invoke-WebRequest -Uri $Url -OutFile $zipFile -UseBasicParsing
        Write-Host "Extracting to $ExtractTo..." -ForegroundColor Yellow
        
        # Create extract directory
        if (Test-Path $ExtractTo) {
            Remove-Item $ExtractTo -Recurse -Force
        }
        New-Item -ItemType Directory -Path $ExtractTo -Force | Out-Null
        
        # Extract zip
        Expand-Archive -Path $zipFile -DestinationPath $ExtractTo -Force
        
        # If zip contains a single folder, move contents up one level
        $subDirs = Get-ChildItem $ExtractTo -Directory
        if ($subDirs.Count -eq 1) {
            $subDir = $subDirs[0]
            $tempDir = "$ExtractTo.temp"
            Move-Item $subDir.FullName $tempDir
            Remove-Item $ExtractTo -Force
            Move-Item $tempDir $ExtractTo
        }
        
        Write-Host "Successfully extracted to $ExtractTo" -ForegroundColor Green
    }
    finally {
        if (Test-Path $zipFile) {
            Remove-Item $zipFile -Force
        }
    }
}

# Download Bullet Physics 3
if (-not (Test-Path $BulletDir)) {
    Write-Host "`n=== Downloading Bullet Physics 3 ===" -ForegroundColor Cyan
    $bulletUrl = "https://github.com/bulletphysics/bullet3/archive/refs/heads/master.zip"
    Download-Zip -Url $bulletUrl -ExtractTo $BulletDir
    
    # Verify download
    if (Test-Path (Join-Path $BulletDir "CMakeLists.txt")) {
        Write-Host "Bullet Physics downloaded successfully!" -ForegroundColor Green
    } else {
        Write-Host "ERROR: Bullet Physics download verification failed!" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "Bullet Physics already exists at $BulletDir" -ForegroundColor Yellow
}

# Download ImGui
if (-not (Test-Path $ImGuiDir)) {
    Write-Host "`n=== Downloading ImGui ===" -ForegroundColor Cyan
    $imguiUrl = "https://github.com/ocornut/imgui/archive/refs/heads/master.zip"
    Download-Zip -Url $imguiUrl -ExtractTo $ImGuiDir
    
    # Verify download
    if (Test-Path (Join-Path $ImGuiDir "imgui.h")) {
        Write-Host "ImGui downloaded successfully!" -ForegroundColor Green
    } else {
        Write-Host "ERROR: ImGui download verification failed!" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "ImGui already exists at $ImGuiDir" -ForegroundColor Yellow
}

Write-Host "`n=== All dependencies downloaded successfully! ===" -ForegroundColor Green

# ============================================================================
# Setup Renderer Dependencies
# ============================================================================
Write-Host "`n=== Setting up Renderer Dependencies ===" -ForegroundColor Cyan
Write-Host "Running renderer dependencies setup script..." -ForegroundColor Yellow

$rendererSetupScript = Join-Path $ThirdPartyDir "setup_renderer_dependencies.ps1"
if (Test-Path $rendererSetupScript) {
    & $rendererSetupScript
} else {
    Write-Host "Renderer setup script not found, skipping..." -ForegroundColor Yellow
    Write-Host "Run setup_renderer_dependencies.ps1 manually to configure renderer dependencies" -ForegroundColor Yellow
}
