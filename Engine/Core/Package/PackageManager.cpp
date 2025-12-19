// CRITICAL: Include standard library headers BEFORE Engine namespace
#include <filesystem>
#include <fstream>
#include <algorithm>

// Include Engine headers AFTER standard library
#include "PackageManager.h"
#include "../Serialization/JSONDeserializer.h"
#include "../Log.h"

namespace Engine::Core::Package {

PackageManager& PackageManager::GetInstance() {
    static PackageManager instance;
    return instance;
}

PackageManager::~PackageManager() {
    UnloadAll();
}

::std::shared_ptr<Package> PackageManager::LoadPackage(const ::std::string& manifestPath) {
    namespace fs = ::std::filesystem;
    
    if (!fs::exists(manifestPath)) {
        Core::Log::ErrorFmt("Package manifest not found: %s", manifestPath.c_str());
        return nullptr;
    }
    
    // Parse manifest
    PackageManifest manifest;
    if (!ParseManifest(manifestPath, manifest)) {
        Core::Log::ErrorFmt("Failed to parse package manifest: %s", manifestPath.c_str());
        return nullptr;
    }
    
    // Set package path
    manifest.path = fs::path(manifestPath).parent_path().string();
    
    // Check if already loaded
    auto it = m_packages.find(manifest.name);
    if (it != m_packages.end()) {
        Core::Log::WarningFmt("Package %s is already loaded", manifest.name.c_str());
        return it->second;
    }
    
    // Create package
    auto package = ::std::make_shared<Package>(manifest);
    
    // Resolve dependencies
    if (!ResolveDependencies(package)) {
        Core::Log::ErrorFmt("Failed to resolve dependencies for package: %s", manifest.name.c_str());
        return nullptr;
    }
    
    // Load package
    if (!package->Load()) {
        Core::Log::ErrorFmt("Failed to load package: %s", manifest.name.c_str());
        return nullptr;
    }
    
    // Register package
    m_packages[manifest.name] = package;
    m_packagesByGUID[manifest.guid] = package;
    
    return package;
}

::std::shared_ptr<Package> PackageManager::LoadPackageFromDirectory(const ::std::string& packagePath) {
    namespace fs = ::std::filesystem;
    
    fs::path manifestPath = fs::path(packagePath) / "package.json";
    if (!fs::exists(manifestPath)) {
        Core::Log::ErrorFmt("package.json not found in directory: %s", packagePath.c_str());
        return nullptr;
    }
    
    return LoadPackage(manifestPath.string());
}

void PackageManager::UnloadPackage(const ::std::string& packageName) {
    auto it = m_packages.find(packageName);
    if (it != m_packages.end()) {
        auto package = it->second;
        package->Unload();
        m_packagesByGUID.erase(package->GetGUID());
        m_packages.erase(it);
    }
}

::std::shared_ptr<Package> PackageManager::GetPackage(const ::std::string& name) {
    auto it = m_packages.find(name);
    if (it != m_packages.end()) {
        return it->second;
    }
    return nullptr;
}

::std::shared_ptr<Package> PackageManager::GetPackageByGUID(const Utils::GUID& guid) {
    auto it = m_packagesByGUID.find(guid);
    if (it != m_packagesByGUID.end()) {
        return it->second;
    }
    return nullptr;
}

::std::vector<::std::shared_ptr<Package>> PackageManager::GetAllPackages() const {
    ::std::vector<::std::shared_ptr<Package>> packages;
    packages.reserve(m_packages.size());
    for (const auto& pair : m_packages) {
        packages.push_back(pair.second);
    }
    return packages;
}

bool PackageManager::IsPackageLoaded(const ::std::string& name) const {
    return m_packages.find(name) != m_packages.end();
}

bool PackageManager::ResolveDependencies(::std::shared_ptr<Package> package) {
    const PackageManifest& manifest = package->GetManifest();
    
    for (const auto& dep : manifest.dependencies) {
        // Check if dependency is already loaded
        auto depPackage = GetPackage(dep.name);
        if (depPackage) {
            // Check version compatibility
            const PackageVersion& loadedVersion = depPackage->GetVersion();
            if (loadedVersion < dep.minVersion) {
                if (!dep.isOptional) {
                    Core::Log::ErrorFmt("Package %s requires %s >= %s, but loaded version is %s",
                        manifest.name.c_str(), dep.name.c_str(),
                        dep.minVersion.ToString().c_str(), loadedVersion.ToString().c_str());
                    return false;
                }
            }
            continue;
        }
        
        // Try to find and load dependency
        ::std::string depPath = FindPackage(dep.name, dep.minVersion);
        if (depPath.empty()) {
            if (!dep.isOptional) {
                Core::Log::ErrorFmt("Required dependency not found: %s (>= %s)",
                    dep.name.c_str(), dep.minVersion.ToString().c_str());
                return false;
            } else {
                Core::Log::WarningFmt("Optional dependency not found: %s", dep.name.c_str());
                continue;
            }
        }
        
        // Load dependency
        auto loadedDep = LoadPackageFromDirectory(depPath);
        if (!loadedDep) {
            if (!dep.isOptional) {
                Core::Log::ErrorFmt("Failed to load required dependency: %s", dep.name.c_str());
                return false;
            }
        }
    }
    
    return true;
}

void PackageManager::AddSearchPath(const ::std::string& path) {
    namespace fs = ::std::filesystem;
    
    if (fs::exists(path) && fs::is_directory(path)) {
        auto it = ::std::find(m_searchPaths.begin(), m_searchPaths.end(), path);
        if (it == m_searchPaths.end()) {
            m_searchPaths.push_back(path);
        }
    }
}

void PackageManager::RemoveSearchPath(const ::std::string& path) {
    auto it = ::std::find(m_searchPaths.begin(), m_searchPaths.end(), path);
    if (it != m_searchPaths.end()) {
        m_searchPaths.erase(it);
    }
}

size_t PackageManager::LoadAllPackages() {
    namespace fs = ::std::filesystem;
    
    size_t loadedCount = 0;
    
    for (const auto& searchPath : m_searchPaths) {
        if (!fs::exists(searchPath) || !fs::is_directory(searchPath)) {
            continue;
        }
        
        try {
            for (const auto& entry : fs::directory_iterator(searchPath)) {
                if (entry.is_directory()) {
                    fs::path manifestPath = entry.path() / "package.json";
                    if (fs::exists(manifestPath)) {
                        auto package = LoadPackage(manifestPath.string());
                        if (package) {
                            loadedCount++;
                        }
                    }
                }
            }
        } catch (const ::std::exception& e) {
            Core::Log::ErrorFmt("Error loading packages from %s: %s", searchPath.c_str(), e.what());
        }
    }
    
    return loadedCount;
}

void PackageManager::UnloadAll() {
    // Create a copy to avoid iterator invalidation
    ::std::vector<::std::string> packageNames;
    packageNames.reserve(m_packages.size());
    for (const auto& pair : m_packages) {
        packageNames.push_back(pair.first);
    }
    
    for (const auto& name : packageNames) {
        UnloadPackage(name);
    }
}

bool PackageManager::ParseManifest(const ::std::string& manifestPath, PackageManifest& manifest) {
    namespace fs = ::std::filesystem;
    
    ::std::ifstream file(manifestPath);
    if (!file.is_open()) {
        return false;
    }
    
    ::std::string jsonContent((::std::istreambuf_iterator<char>(file)), ::std::istreambuf_iterator<char>());
    file.close();
    
    // Simple JSON parsing (full implementation would use a proper JSON library)
    // For now, we'll use a simplified parser
    Serialization::JSONDeserializer deserializer(jsonContent);
    if (!deserializer.LoadFromString(jsonContent)) {
        return false;
    }
    
    // Parse basic fields
    manifest.name = deserializer.ReadString("name", "");
    manifest.displayName = deserializer.ReadString("displayName", manifest.name);
    manifest.description = deserializer.ReadString("description", "");
    manifest.author = deserializer.ReadString("author", "");
    manifest.license = deserializer.ReadString("license", "");
    manifest.repository = deserializer.ReadString("repository", "");
    manifest.unityVersion = deserializer.ReadString("unityVersion", "");
    
    // Parse version
    ::std::string versionStr = deserializer.ReadString("version", "1.0.0");
    // Simple version parsing (format: "major.minor.patch[-suffix]")
    size_t dot1 = versionStr.find('.');
    size_t dot2 = versionStr.find('.', dot1 + 1);
    size_t dash = versionStr.find('-');
    
    if (dot1 != ::std::string::npos && dot2 != ::std::string::npos) {
        manifest.version.major = static_cast<uint32_t>(::std::stoul(versionStr.substr(0, dot1)));
        manifest.version.minor = static_cast<uint32_t>(::std::stoul(versionStr.substr(dot1 + 1, dot2 - dot1 - 1)));
        ::std::string patchStr = (dash != ::std::string::npos) ? versionStr.substr(dot2 + 1, dash - dot2 - 1) : versionStr.substr(dot2 + 1);
        manifest.version.patch = static_cast<uint32_t>(::std::stoul(patchStr));
        if (dash != ::std::string::npos) {
            manifest.version.suffix = versionStr.substr(dash + 1);
        }
    }
    
    // Parse GUID
    ::std::string guidStr = deserializer.ReadString("guid", "");
    if (!guidStr.empty()) {
        manifest.guid = Utils::GUID::FromString(guidStr);
    }
    
    // Parse dependencies array
    if (deserializer.BeginArray("dependencies")) {
        size_t depCount = deserializer.GetArraySize();
        for (size_t i = 0; i < depCount; ++i) {
            if (deserializer.BeginObject("")) {
                PackageDependency dep;
                
                // Read dependency name
                dep.name = deserializer.ReadString("name", "");
                
                // Read version information
                // Support both "version" (single version) and "minVersion"/"maxVersion" (version range)
                ::std::string versionStr = deserializer.ReadString("version", "");
                if (!versionStr.empty()) {
                    // Parse single version as minVersion
                    size_t dot1 = versionStr.find('.');
                    size_t dot2 = versionStr.find('.', dot1 + 1);
                    size_t dash = versionStr.find('-');
                    
                    if (dot1 != ::std::string::npos && dot2 != ::std::string::npos) {
                        dep.minVersion.major = static_cast<uint32_t>(::std::stoul(versionStr.substr(0, dot1)));
                        dep.minVersion.minor = static_cast<uint32_t>(::std::stoul(versionStr.substr(dot1 + 1, dot2 - dot1 - 1)));
                        ::std::string patchStr = (dash != ::std::string::npos) ? versionStr.substr(dot2 + 1, dash - dot2 - 1) : versionStr.substr(dot2 + 1);
                        dep.minVersion.patch = static_cast<uint32_t>(::std::stoul(patchStr));
                        if (dash != ::std::string::npos) {
                            dep.minVersion.suffix = versionStr.substr(dash + 1);
                        }
                    }
                } else {
                    // Try minVersion and maxVersion
                    ::std::string minVersionStr = deserializer.ReadString("minVersion", "");
                    if (!minVersionStr.empty()) {
                        size_t dot1 = minVersionStr.find('.');
                        size_t dot2 = minVersionStr.find('.', dot1 + 1);
                        size_t dash = minVersionStr.find('-');
                        
                        if (dot1 != ::std::string::npos && dot2 != ::std::string::npos) {
                            dep.minVersion.major = static_cast<uint32_t>(::std::stoul(minVersionStr.substr(0, dot1)));
                            dep.minVersion.minor = static_cast<uint32_t>(::std::stoul(minVersionStr.substr(dot1 + 1, dot2 - dot1 - 1)));
                            ::std::string patchStr = (dash != ::std::string::npos) ? minVersionStr.substr(dot2 + 1, dash - dot2 - 1) : minVersionStr.substr(dot2 + 1);
                            dep.minVersion.patch = static_cast<uint32_t>(::std::stoul(patchStr));
                            if (dash != ::std::string::npos) {
                                dep.minVersion.suffix = minVersionStr.substr(dash + 1);
                            }
                        }
                    }
                    
                    ::std::string maxVersionStr = deserializer.ReadString("maxVersion", "");
                    if (!maxVersionStr.empty()) {
                        size_t dot1 = maxVersionStr.find('.');
                        size_t dot2 = maxVersionStr.find('.', dot1 + 1);
                        size_t dash = maxVersionStr.find('-');
                        
                        if (dot1 != ::std::string::npos && dot2 != ::std::string::npos) {
                            dep.maxVersion.major = static_cast<uint32_t>(::std::stoul(maxVersionStr.substr(0, dot1)));
                            dep.maxVersion.minor = static_cast<uint32_t>(::std::stoul(maxVersionStr.substr(dot1 + 1, dot2 - dot1 - 1)));
                            ::std::string patchStr = (dash != ::std::string::npos) ? maxVersionStr.substr(dot2 + 1, dash - dot2 - 1) : maxVersionStr.substr(dot2 + 1);
                            dep.maxVersion.patch = static_cast<uint32_t>(::std::stoul(patchStr));
                            if (dash != ::std::string::npos) {
                                dep.maxVersion.suffix = maxVersionStr.substr(dash + 1);
                            }
                        }
                    }
                }
                
                // Read optional flag
                dep.isOptional = deserializer.ReadBool("optional", false);
                
                if (!dep.name.empty()) {
                    manifest.dependencies.push_back(dep);
                }
                
                deserializer.EndObject();
            }
        }
        deserializer.EndArray();
    }
    
    return true;
}

::std::string PackageManager::FindPackage(const ::std::string& name, const PackageVersion& version) {
    namespace fs = ::std::filesystem;
    
    for (const auto& searchPath : m_searchPaths) {
        if (!fs::exists(searchPath) || !fs::is_directory(searchPath)) {
            continue;
        }
        
        try {
            for (const auto& entry : fs::directory_iterator(searchPath)) {
                if (entry.is_directory()) {
                    fs::path manifestPath = entry.path() / "package.json";
                    if (fs::exists(manifestPath)) {
                        PackageManifest manifest;
                        if (ParseManifest(manifestPath.string(), manifest)) {
                            if (manifest.name == name && manifest.version >= version) {
                                return entry.path().string();
                            }
                        }
                    }
                }
            }
        } catch (const ::std::exception&) {
            // Continue searching
        }
    }
    
    return "";
}

} // namespace Engine::Core::Package
