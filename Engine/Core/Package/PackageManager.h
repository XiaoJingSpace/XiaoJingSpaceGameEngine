#pragma once

#include "Package.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Engine::Core::Package {

/**
 * @brief Package Manager
 * 
 * Manages package loading, dependencies, and resolution
 */
class PackageManager {
public:
    static PackageManager& GetInstance();
    
    /**
     * @brief Load package from manifest file
     * @param manifestPath Path to package.json manifest file
     * @return Package pointer (nullptr if failed)
     */
    ::std::shared_ptr<Package> LoadPackage(const ::std::string& manifestPath);
    
    /**
     * @brief Load package from directory (looks for package.json)
     * @param packagePath Package directory path
     * @return Package pointer (nullptr if failed)
     */
    ::std::shared_ptr<Package> LoadPackageFromDirectory(const ::std::string& packagePath);
    
    /**
     * @brief Unload package
     * @param packageName Package name
     */
    void UnloadPackage(const ::std::string& packageName);
    
    /**
     * @brief Get package by name
     * @param name Package name
     * @return Package pointer (nullptr if not found)
     */
    ::std::shared_ptr<Package> GetPackage(const ::std::string& name);
    
    /**
     * @brief Get package by GUID
     * @param guid Package GUID
     * @return Package pointer (nullptr if not found)
     */
    ::std::shared_ptr<Package> GetPackageByGUID(const Utils::GUID& guid);
    
    /**
     * @brief Get all loaded packages
     */
    ::std::vector<::std::shared_ptr<Package>> GetAllPackages() const;
    
    /**
     * @brief Check if package is loaded
     * @param name Package name
     * @return true if loaded
     */
    bool IsPackageLoaded(const ::std::string& name) const;
    
    /**
     * @brief Resolve package dependencies
     * @param package Package to resolve dependencies for
     * @return true if all dependencies resolved
     */
    bool ResolveDependencies(::std::shared_ptr<Package> package);
    
    /**
     * @brief Add package search path
     * @param path Search path
     */
    void AddSearchPath(const ::std::string& path);
    
    /**
     * @brief Remove package search path
     * @param path Search path
     */
    void RemoveSearchPath(const ::std::string& path);
    
    /**
     * @brief Get package search paths
     */
    ::std::vector<::std::string> GetSearchPaths() const { return m_searchPaths; }
    
    /**
     * @brief Load all packages from search paths
     * @return Number of packages loaded
     */
    size_t LoadAllPackages();
    
    /**
     * @brief Unload all packages
     */
    void UnloadAll();

private:
    PackageManager() = default;
    ~PackageManager();
    PackageManager(const PackageManager&) = delete;
    PackageManager& operator=(const PackageManager&) = delete;
    
    /**
     * @brief Parse package manifest from JSON file
     */
    bool ParseManifest(const ::std::string& manifestPath, PackageManifest& manifest);
    
    /**
     * @brief Find package in search paths
     */
    ::std::string FindPackage(const ::std::string& name, const PackageVersion& version);
    
    ::std::unordered_map<::std::string, ::std::shared_ptr<Package>> m_packages;
    ::std::unordered_map<Utils::GUID, ::std::shared_ptr<Package>> m_packagesByGUID;
    ::std::vector<::std::string> m_searchPaths;
};

} // namespace Engine::Core::Package
