#pragma once

#include "Asset.h"
#include "../Core/Utils/GUID.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <fstream>

namespace Engine {
namespace Asset {

/**
 * @brief AssetBundle compression type
 */
enum class AssetBundleCompression {
    None,      // No compression
    LZ4,       // LZ4 compression (fast)
    LZMA       // LZMA compression (high compression ratio)
};

/**
 * @brief AssetBundle manifest entry
 */
struct AssetBundleManifestEntry {
    Utils::GUID guid;
    std::string path;
    std::string type;
    size_t offset;
    size_t size;          // Compressed size (if compressed) or original size
    size_t originalSize;  // Original size before compression (0 if not compressed)
    bool compressed;
};

/**
 * @brief AssetBundle manifest
 */
struct AssetBundleManifest {
    std::string bundleName;
    std::string bundleVersion;
    std::vector<AssetBundleManifestEntry> assets;
    std::vector<std::string> dependencies; // Other bundle names this bundle depends on
    AssetBundleCompression compression;
    size_t totalSize;
    std::string platform; // e.g., "Windows", "Linux", "macOS"
};

/**
 * @brief AssetBundle
 * 
 * Unity-style asset bundle system for packaging and loading assets.
 * Supports:
 * - Asset packaging
 * - Dependency tracking
 * - Compression (LZ4/LZMA)
 * - Platform-specific variants
 * - Runtime loading
 */
class AssetBundle {
public:
    /**
     * @brief Constructor
     * @param name Bundle name
     */
    explicit AssetBundle(const std::string& name);
    
    /**
     * @brief Destructor
     */
    ~AssetBundle();
    
    // Non-copyable
    AssetBundle(const AssetBundle&) = delete;
    AssetBundle& operator=(const AssetBundle&) = delete;
    
    /**
     * @brief Get bundle name
     */
    const std::string& GetName() const { return m_name; }
    
    /**
     * @brief Add asset to bundle
     * @param asset Asset to add
     */
    void AddAsset(std::shared_ptr<Asset> asset);
    
    /**
     * @brief Add dependency
     * @param bundleName Name of dependent bundle
     */
    void AddDependency(const std::string& bundleName);
    
    /**
     * @brief Get dependencies
     */
    const std::vector<std::string>& GetDependencies() const { return m_dependencies; }
    
    /**
     * @brief Set compression type
     */
    void SetCompression(AssetBundleCompression compression) { m_compression = compression; }
    
    /**
     * @brief Get compression type
     */
    AssetBundleCompression GetCompression() const { return m_compression; }
    
    /**
     * @brief Build bundle to file
     * @param outputPath Output file path
     * @return true if successful
     */
    bool Build(const std::string& outputPath);
    
    /**
     * @brief Load bundle from file
     * @param filePath Bundle file path
     * @return true if successful
     */
    bool LoadFromFile(const std::string& filePath);
    
    /**
     * @brief Load asset from bundle
     * @param guid Asset GUID
     * @return Loaded asset, or nullptr if not found
     */
    std::shared_ptr<Asset> LoadAsset(const Utils::GUID& guid);
    
    /**
     * @brief Load asset from bundle by path
     * @param path Asset path
     * @return Loaded asset, or nullptr if not found
     */
    std::shared_ptr<Asset> LoadAsset(const std::string& path);
    
    /**
     * @brief Load all assets from bundle
     * @return Vector of loaded assets
     */
    std::vector<std::shared_ptr<Asset>> LoadAllAssets();
    
    /**
     * @brief Check if bundle is loaded
     */
    bool IsLoaded() const { return m_loaded; }
    
    /**
     * @brief Unload bundle
     */
    void Unload();
    
    /**
     * @brief Get manifest
     */
    const AssetBundleManifest& GetManifest() const { return m_manifest; }

private:
    std::string m_name;
    std::vector<std::shared_ptr<Asset>> m_assets;
    std::vector<std::string> m_dependencies;
    AssetBundleCompression m_compression = AssetBundleCompression::None;
    AssetBundleManifest m_manifest;
    bool m_loaded = false;
    
    // Bundle file data (loaded from disk)
    std::vector<uint8_t> m_bundleData;
    std::unordered_map<Utils::GUID, AssetBundleManifestEntry> m_assetMap;
    
    // Compression/decompression helpers
    std::vector<uint8_t> CompressData(const std::vector<uint8_t>& data);
    std::vector<uint8_t> DecompressData(const std::vector<uint8_t>& data, size_t originalSize);
    
    // Serialization helpers
    bool SerializeManifest(std::ofstream& stream);
    bool DeserializeManifest(std::ifstream& stream);
    
    // Asset serialization
    std::vector<uint8_t> SerializeAsset(std::shared_ptr<Asset> asset);
    std::shared_ptr<Asset> DeserializeAsset(const std::vector<uint8_t>& data, const std::string& type);
};

} // namespace Asset
} // namespace Engine
