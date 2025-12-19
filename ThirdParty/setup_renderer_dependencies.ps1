# Setup Renderer Dependencies Script for Windows
# Downloads and configures OpenGL, DirectX, Vulkan, and Shaderc dependencies

$ErrorActionPreference = "Stop"

Write-Host "=== Setting up Renderer Dependencies ===" -ForegroundColor Green

$ThirdPartyDir = $PSScriptRoot
$VulkanSDKVersion = "1.3.280.0"  # Latest stable version
$VulkanSDKUrl = "https://sdk.lunarg.com/sdk/download/$VulkanSDKVersion/windows/VulkanSDK-$VulkanSDKVersion-Installer.exe"
$VulkanSDKPath = "$env:LOCALAPPDATA\VulkanSDK\$VulkanSDKVersion"

# ============================================================================
# Check Windows SDK (for DirectX)
# ============================================================================
Write-Host "`n=== Checking Windows SDK ===" -ForegroundColor Cyan

$windowsSDKPath = "${env:ProgramFiles(x86)}\Windows Kits\10"
if (Test-Path $windowsSDKPath) {
    $sdkVersions = Get-ChildItem "$windowsSDKPath\Include" -Directory | Sort-Object Name -Descending
    if ($sdkVersions.Count -gt 0) {
        $latestSDK = $sdkVersions[0].Name
        Write-Host "Found Windows SDK: $latestSDK" -ForegroundColor Green
        
        # Check for DirectX headers
        $d3d11Header = "$windowsSDKPath\Include\$latestSDK\um\d3d11.h"
        $d3d12Header = "$windowsSDKPath\Include\$latestSDK\um\d3d12.h"
        $d3dcompilerHeader = "$windowsSDKPath\Include\$latestSDK\um\d3dcompiler.h"
        
        if ((Test-Path $d3d11Header) -and (Test-Path $d3d12Header) -and (Test-Path $d3dcompilerHeader)) {
            Write-Host "DirectX headers found: D3D11, D3D12, D3DCompiler" -ForegroundColor Green
        } else {
            Write-Host "WARNING: Some DirectX headers missing" -ForegroundColor Yellow
            Write-Host "Please install Windows SDK with DirectX support" -ForegroundColor Yellow
        }
        
        # Check for libraries
        $libPath = "$windowsSDKPath\Lib\$latestSDK\um\x64"
        if ((Test-Path "$libPath\d3d11.lib") -and (Test-Path "$libPath\d3d12.lib") -and (Test-Path "$libPath\d3dcompiler.lib")) {
            Write-Host "DirectX libraries found" -ForegroundColor Green
        } else {
            Write-Host "WARNING: DirectX libraries not found at $libPath" -ForegroundColor Yellow
        }
    } else {
        Write-Host "WARNING: No Windows SDK versions found" -ForegroundColor Yellow
        Write-Host "Please install Windows SDK from Visual Studio Installer" -ForegroundColor Yellow
    }
} else {
    Write-Host "WARNING: Windows SDK not found at $windowsSDKPath" -ForegroundColor Yellow
    Write-Host "Please install Windows SDK:" -ForegroundColor Yellow
    Write-Host "  1. Open Visual Studio Installer" -ForegroundColor Yellow
    Write-Host "  2. Modify your installation" -ForegroundColor Yellow
    Write-Host "  3. Select 'Windows 10/11 SDK' component" -ForegroundColor Yellow
}

# ============================================================================
# Check OpenGL
# ============================================================================
Write-Host "`n=== Checking OpenGL ===" -ForegroundColor Cyan

$opengl32Path = "${env:ProgramFiles(x86)}\Windows Kits\10\Lib\*\um\x64\opengl32.lib"
$openglFiles = Get-ChildItem -Path $opengl32Path -ErrorAction SilentlyContinue
if ($openglFiles) {
    Write-Host "OpenGL library found: $($openglFiles[0].FullName)" -ForegroundColor Green
} else {
    Write-Host "WARNING: OpenGL library not found" -ForegroundColor Yellow
    Write-Host "OpenGL should be available via Windows SDK" -ForegroundColor Yellow
}

# ============================================================================
# Download and Setup Vulkan SDK
# ============================================================================
Write-Host "`n=== Checking Vulkan SDK ===" -ForegroundColor Cyan

if ($env:VULKAN_SDK) {
    if (Test-Path $env:VULKAN_SDK) {
        Write-Host "Vulkan SDK found at: $env:VULKAN_SDK" -ForegroundColor Green
        
        # Check for vulkan library
        $vulkanLib = Join-Path $env:VULKAN_SDK "Lib\vulkan-1.lib"
        if (Test-Path $vulkanLib) {
            Write-Host "Vulkan library found" -ForegroundColor Green
        } else {
            Write-Host "WARNING: Vulkan library not found at $vulkanLib" -ForegroundColor Yellow
        }
    } else {
        Write-Host "WARNING: VULKAN_SDK environment variable points to non-existent path" -ForegroundColor Yellow
    }
} else {
    Write-Host "Vulkan SDK not found (VULKAN_SDK environment variable not set)" -ForegroundColor Yellow
    
    # Check if running in interactive mode
    $isInteractive = [Environment]::UserInteractive -and $Host.UI.RawUI.KeyAvailable
    
    if ($isInteractive) {
        Write-Host "`nWould you like to download Vulkan SDK? (Y/N)" -ForegroundColor Yellow
        $response = Read-Host
        
        if ($response -eq "Y" -or $response -eq "y") {
        Write-Host "Downloading Vulkan SDK installer..." -ForegroundColor Yellow
        $installerPath = Join-Path $env:TEMP "VulkanSDK-Installer.exe"
        
        try {
            Invoke-WebRequest -Uri $VulkanSDKUrl -OutFile $installerPath -UseBasicParsing
            Write-Host "Vulkan SDK installer downloaded to: $installerPath" -ForegroundColor Green
            Write-Host "Please run the installer and set VULKAN_SDK environment variable" -ForegroundColor Yellow
            Write-Host "After installation, set VULKAN_SDK to: C:\VulkanSDK\$VulkanSDKVersion" -ForegroundColor Yellow
            
            # Optionally launch installer
            Write-Host "`nLaunch installer now? (Y/N)" -ForegroundColor Yellow
            $launch = Read-Host
            if ($launch -eq "Y" -or $launch -eq "y") {
                Start-Process -FilePath $installerPath
            }
        } catch {
            Write-Host "ERROR: Failed to download Vulkan SDK: $_" -ForegroundColor Red
            Write-Host "Please download manually from: https://vulkan.lunarg.com/sdk/home#windows" -ForegroundColor Yellow
        }
        } else {
            Write-Host "Skipping Vulkan SDK download" -ForegroundColor Yellow
            Write-Host "You can download it later from: https://vulkan.lunarg.com/sdk/home#windows" -ForegroundColor Yellow
        }
    } else {
        Write-Host "Non-interactive mode: Skipping Vulkan SDK download" -ForegroundColor Yellow
        Write-Host "Download manually from: https://vulkan.lunarg.com/sdk/home#windows" -ForegroundColor Yellow
        Write-Host "Set VULKAN_SDK environment variable after installation" -ForegroundColor Yellow
    }
}

# ============================================================================
# Check/Download Shaderc (via vcpkg)
# ============================================================================
Write-Host "`n=== Checking Shaderc ===" -ForegroundColor Cyan

# Check if vcpkg is available
$vcpkgPath = $env:VCPKG_ROOT
if (-not $vcpkgPath) {
    # Try common vcpkg locations
    $commonVcpkgPaths = @(
        "$env:USERPROFILE\vcpkg",
        "C:\vcpkg",
        "$env:ProgramFiles\vcpkg"
    )
    
    foreach ($path in $commonVcpkgPaths) {
        if (Test-Path "$path\vcpkg.exe") {
            $vcpkgPath = $path
            break
        }
    }
}

if ($vcpkgPath -and (Test-Path "$vcpkgPath\vcpkg.exe")) {
    Write-Host "Found vcpkg at: $vcpkgPath" -ForegroundColor Green
    
    # Check if shaderc is installed
    $shadercInstalled = & "$vcpkgPath\vcpkg.exe" list | Select-String "shaderc"
    if ($shadercInstalled) {
        Write-Host "Shaderc is installed via vcpkg" -ForegroundColor Green
        Write-Host $shadercInstalled -ForegroundColor Gray
    } else {
        Write-Host "Shaderc not installed via vcpkg" -ForegroundColor Yellow
        
        # Check if running in interactive mode
        $isInteractive = [Environment]::UserInteractive -and $Host.UI.RawUI.KeyAvailable
        
        if ($isInteractive) {
            Write-Host "`nWould you like to install shaderc via vcpkg? (Y/N)" -ForegroundColor Yellow
            $response = Read-Host
            
            if ($response -eq "Y" -or $response -eq "y") {
            Write-Host "Installing shaderc:x64-windows..." -ForegroundColor Yellow
            & "$vcpkgPath\vcpkg.exe" install shaderc:x64-windows
            if ($LASTEXITCODE -eq 0) {
                Write-Host "Shaderc installed successfully!" -ForegroundColor Green
            } else {
                Write-Host "ERROR: Failed to install shaderc" -ForegroundColor Red
            }
            }
        } else {
            Write-Host "Non-interactive mode: Skipping shaderc installation" -ForegroundColor Yellow
            Write-Host "Install manually: vcpkg install shaderc:x64-windows" -ForegroundColor Yellow
        }
    }
} else {
    Write-Host "vcpkg not found" -ForegroundColor Yellow
    Write-Host "To install shaderc:" -ForegroundColor Yellow
    Write-Host "  1. Install vcpkg: https://github.com/Microsoft/vcpkg" -ForegroundColor Yellow
    Write-Host "  2. Run: vcpkg install shaderc:x64-windows" -ForegroundColor Yellow
    Write-Host "  3. Set CMAKE_TOOLCHAIN_FILE to vcpkg.cmake" -ForegroundColor Yellow
}

# ============================================================================
# Summary
# ============================================================================
Write-Host "`n=== Dependency Summary ===" -ForegroundColor Green
Write-Host "OpenGL: " -NoNewline
if ($openglFiles) { Write-Host "✓ Found" -ForegroundColor Green } else { Write-Host "✗ Not Found" -ForegroundColor Red }

Write-Host "DirectX: " -NoNewline
if (Test-Path $windowsSDKPath) { Write-Host "✓ Windows SDK Found" -ForegroundColor Green } else { Write-Host "✗ Not Found" -ForegroundColor Red }

Write-Host "Vulkan: " -NoNewline
if ($env:VULKAN_SDK -and (Test-Path $env:VULKAN_SDK)) { Write-Host "✓ Found at $env:VULKAN_SDK" -ForegroundColor Green } else { Write-Host "✗ Not Found (Optional)" -ForegroundColor Yellow }

Write-Host "Shaderc: " -NoNewline
if ($shadercInstalled) { Write-Host "✓ Installed" -ForegroundColor Green } else { Write-Host "✗ Not Found (Optional)" -ForegroundColor Yellow }

Write-Host "`n=== Setup Complete ===" -ForegroundColor Green
Write-Host "Note: DirectX and OpenGL are provided by Windows SDK" -ForegroundColor Gray
Write-Host "Vulkan and Shaderc are optional for Vulkan backend support" -ForegroundColor Gray
