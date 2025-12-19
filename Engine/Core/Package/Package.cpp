// CRITICAL: Include standard library headers BEFORE Engine namespace
#include <filesystem>

// Include Engine headers AFTER standard library
#include "Package.h"
#include "../Log.h"

namespace Engine::Core::Package {

Package::Package(const PackageManifest& manifest)
    : m_manifest(manifest)
{
}

Package::~Package() {
    if (m_loaded) {
        Unload();
    }
}

bool Package::Load() {
    if (m_loaded) {
        Core::Log::WarningFmt("Package %s is already loaded", m_manifest.name.c_str());
        return true;
    }
    
    namespace fs = ::std::filesystem;
    
    // Check if package path exists
    if (!fs::exists(m_manifest.path)) {
        Core::Log::ErrorFmt("Package path does not exist: %s", m_manifest.path.c_str());
        return false;
    }
    
    // Scan for assets in package directory
    fs::path packagePath(m_manifest.path);
    fs::path assetsPath = packagePath / "Assets";
    
    if (fs::exists(assetsPath) && fs::is_directory(assetsPath)) {
        try {
            for (const auto& entry : fs::recursive_directory_iterator(assetsPath)) {
                if (entry.is_regular_file()) {
                    std::string relativePath = fs::relative(entry.path(), packagePath).string();
                    m_assetPaths.push_back(relativePath);
                }
            }
        } catch (const ::std::exception& e) {
            Core::Log::ErrorFmt("Error scanning package assets: %s", e.what());
            return false;
        }
    }
    
    m_loaded = true;
    Core::Log::InfoFmt("Package loaded: %s (v%s)", m_manifest.name.c_str(), m_manifest.version.ToString().c_str());
    
    return true;
}

void Package::Unload() {
    if (!m_loaded) {
        return;
    }
    
    // Clear asset paths
    m_assetPaths.clear();
    
    m_loaded = false;
    Core::Log::InfoFmt("Package unloaded: %s", m_manifest.name.c_str());
}

void Package::AddAssetPath(const ::std::string& path) {
    auto it = std::find(m_assetPaths.begin(), m_assetPaths.end(), path);
    if (it == m_assetPaths.end()) {
        m_assetPaths.push_back(path);
    }
}

void Package::RemoveAssetPath(const ::std::string& path) {
    auto it = std::find(m_assetPaths.begin(), m_assetPaths.end(), path);
    if (it != m_assetPaths.end()) {
        m_assetPaths.erase(it);
    }
}

} // namespace Engine::Core::Package
