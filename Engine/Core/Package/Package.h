#pragma once

#include "../Utils/GUID.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

namespace Engine::Core::Package {

/**
 * @brief Package version
 */
struct PackageVersion {
    uint32_t major = 1;
    uint32_t minor = 0;
    uint32_t patch = 0;
    ::std::string suffix;  // e.g., "alpha", "beta", "preview"
    
    PackageVersion() = default;
    PackageVersion(uint32_t mj, uint32_t mn, uint32_t pt, const ::std::string& sf = "")
        : major(mj), minor(mn), patch(pt), suffix(sf) {}
    
    bool operator==(const PackageVersion& other) const {
        return major == other.major && minor == other.minor && patch == other.patch && suffix == other.suffix;
    }
    
    bool operator<(const PackageVersion& other) const {
        if (major != other.major) return major < other.major;
        if (minor != other.minor) return minor < other.minor;
        if (patch != other.patch) return patch < other.patch;
        return suffix < other.suffix;
    }
    
    ::std::string ToString() const {
        ::std::string result = ::std::to_string(major) + "." + ::std::to_string(minor) + "." + ::std::to_string(patch);
        if (!suffix.empty()) {
            result += "-" + suffix;
        }
        return result;
    }
};

/**
 * @brief Package dependency
 */
struct PackageDependency {
    ::std::string name;           // Package name
    PackageVersion minVersion;  // Minimum required version
    PackageVersion maxVersion;  // Maximum allowed version (optional)
    bool isOptional = false;     // Optional dependency
};

/**
 * @brief Package manifest
 */
struct PackageManifest {
    ::std::string name;                    // Package name
    ::std::string displayName;             // Display name
    ::std::string description;             // Package description
    ::std::string author;                  // Package author
    PackageVersion version;              // Package version
    ::std::string unityVersion;            // Required Unity version (for compatibility)
    ::std::string license;                 // License type
    ::std::string repository;              // Repository URL
    ::std::vector<PackageDependency> dependencies;  // Package dependencies
    ::std::vector<::std::string> keywords;   // Keywords for search
    ::std::string path;                    // Package path
    Utils::GUID guid;                    // Package GUID
    
    PackageManifest() : guid(Utils::GUID::Generate()) {}
};

/**
 * @brief Package
 * 
 * Represents a loaded package
 */
class Package {
public:
    Package(const PackageManifest& manifest);
    ~Package();
    
    // Non-copyable, movable
    Package(const Package&) = delete;
    Package& operator=(const Package&) = delete;
    Package(Package&&) = default;
    Package& operator=(Package&&) = default;
    
    /**
     * @brief Get package manifest
     */
    const PackageManifest& GetManifest() const { return m_manifest; }
    
    /**
     * @brief Get package name
     */
    const ::std::string& GetName() const { return m_manifest.name; }
    
    /**
     * @brief Get package version
     */
    const PackageVersion& GetVersion() const { return m_manifest.version; }
    
    /**
     * @brief Get package path
     */
    const ::std::string& GetPath() const { return m_manifest.path; }
    
    /**
     * @brief Get package GUID
     */
    const Utils::GUID& GetGUID() const { return m_manifest.guid; }
    
    /**
     * @brief Check if package is loaded
     */
    bool IsLoaded() const { return m_loaded; }
    
    /**
     * @brief Load package
     */
    bool Load();
    
    /**
     * @brief Unload package
     */
    void Unload();
    
    /**
     * @brief Get package asset paths
     */
    const ::std::vector<::std::string>& GetAssetPaths() const { return m_assetPaths; }
    
    /**
     * @brief Add asset path
     */
    void AddAssetPath(const ::std::string& path);
    
    /**
     * @brief Remove asset path
     */
    void RemoveAssetPath(const ::std::string& path);

private:
    PackageManifest m_manifest;
    bool m_loaded = false;
    ::std::vector<::std::string> m_assetPaths;
};

} // namespace Engine::Core::Package
