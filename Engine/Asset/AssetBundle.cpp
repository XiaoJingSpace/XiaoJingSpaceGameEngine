#include "AssetBundle.h"
#include "AssetManager.h"
#include "../Core/Log.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

// Compression implementation using zlib (available on all platforms)
// For Windows, also supports Compression API as fallback
#ifdef _WIN32
#include <windows.h>
#include <compressapi.h>
#endif
#include <zlib.h>

namespace Engine {
namespace Asset {

AssetBundle::AssetBundle(const std::string& name)
    : m_name(name)
    , m_compression(AssetBundleCompression::None)
    , m_loaded(false)
{
    m_manifest.bundleName = name;
    m_manifest.bundleVersion = "1.0";
    m_manifest.compression = AssetBundleCompression::None;
    
    // Detect platform
#ifdef _WIN32
    m_manifest.platform = "Windows";
#elif defined(__linux__)
    m_manifest.platform = "Linux";
#elif defined(__APPLE__)
    m_manifest.platform = "macOS";
#else
    m_manifest.platform = "Unknown";
#endif
}

AssetBundle::~AssetBundle() {
    Unload();
}

void AssetBundle::AddAsset(std::shared_ptr<Asset> asset) {
    if (!asset) {
        return;
    }
    
    m_assets.push_back(asset);
}

void AssetBundle::AddDependency(const std::string& bundleName) {
    if (std::find(m_dependencies.begin(), m_dependencies.end(), bundleName) == m_dependencies.end()) {
        m_dependencies.push_back(bundleName);
    }
}

bool AssetBundle::Build(const std::string& outputPath) {
    if (m_assets.empty()) {
        Core::Log::Error("AssetBundle::Build: No assets to bundle");
        return false;
    }
    
    std::ofstream file(outputPath, std::ios::binary);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("AssetBundle::Build: Failed to open output file: %s", outputPath.c_str());
        return false;
    }
    
    // Build manifest
    m_manifest.assets.clear();
    m_manifest.dependencies = m_dependencies;
    m_manifest.compression = m_compression;
    
    size_t currentOffset = 0;
    
    // Write placeholder for manifest (we'll write it at the end)
    size_t manifestOffset = 0;
    file.seekp(sizeof(size_t), std::ios::beg); // Reserve space for manifest offset
    
    // Serialize and write assets
    for (auto& asset : m_assets) {
        AssetBundleManifestEntry entry;
        entry.guid = asset->GetGUID();
        entry.path = asset->GetPath();
        entry.type = asset->GetAssetType();
        entry.offset = currentOffset;
        
        // Serialize asset
        std::vector<uint8_t> assetData = SerializeAsset(asset);
        size_t originalSize = assetData.size();
        
        // Compress if needed
        if (m_compression != AssetBundleCompression::None) {
            assetData = CompressData(assetData);
            entry.compressed = true;
            entry.originalSize = originalSize;
            entry.size = assetData.size();
        } else {
            entry.compressed = false;
            entry.originalSize = 0;
            entry.size = assetData.size();
        }
        
        // Write asset data
        file.write(reinterpret_cast<const char*>(assetData.data()), assetData.size());
        
        m_manifest.assets.push_back(entry);
        m_assetMap[entry.guid] = entry;
        
        currentOffset += assetData.size();
    }
    
    // Write manifest at the end
    manifestOffset = file.tellp();
    if (!SerializeManifest(file)) {
        Core::Log::Error("AssetBundle::Build: Failed to serialize manifest");
        return false;
    }
    
    // Write manifest offset at the beginning
    file.seekp(0, std::ios::beg);
    file.write(reinterpret_cast<const char*>(&manifestOffset), sizeof(size_t));
    
    m_manifest.totalSize = file.tellp();
    
    file.close();
    
    Core::Log::InfoFmt("AssetBundle::Build: Successfully built bundle '%s' with %zu assets", 
                       m_name.c_str(), m_assets.size());
    return true;
}

bool AssetBundle::LoadFromFile(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("AssetBundle::LoadFromFile: Failed to open file: %s", filePath.c_str());
        return false;
    }
    
    // Read manifest offset
    size_t manifestOffset = 0;
    file.read(reinterpret_cast<char*>(&manifestOffset), sizeof(size_t));
    
    // Read manifest
    file.seekg(manifestOffset, std::ios::beg);
    if (!DeserializeManifest(file)) {
        Core::Log::Error("AssetBundle::LoadFromFile: Failed to deserialize manifest");
        return false;
    }
    
    // Read entire bundle data into memory
    file.seekg(0, std::ios::beg);
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    m_bundleData.resize(fileSize);
    
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(m_bundleData.data()), fileSize);
    
    file.close();
    
    // Build asset map
    m_assetMap.clear();
    for (const auto& entry : m_manifest.assets) {
        m_assetMap[entry.guid] = entry;
    }
    
    m_loaded = true;
    Core::Log::InfoFmt("AssetBundle::LoadFromFile: Successfully loaded bundle '%s'", m_name.c_str());
    return true;
}

std::shared_ptr<Asset> AssetBundle::LoadAsset(const Utils::GUID& guid) {
    if (!m_loaded) {
        Core::Log::Warning("AssetBundle::LoadAsset: Bundle not loaded");
        return nullptr;
    }
    
    auto it = m_assetMap.find(guid);
    if (it == m_assetMap.end()) {
        return nullptr;
    }
    
    const auto& entry = it->second;
    
    // Extract asset data
    std::vector<uint8_t> assetData(m_bundleData.begin() + entry.offset,
                                   m_bundleData.begin() + entry.offset + entry.size);
    
    // Decompress if needed
    if (entry.compressed && entry.originalSize > 0) {
        assetData = DecompressData(assetData, entry.originalSize);
    }
    
    // Deserialize asset
    return DeserializeAsset(assetData, entry.type);
}

std::shared_ptr<Asset> AssetBundle::LoadAsset(const std::string& path) {
    if (!m_loaded) {
        return nullptr;
    }
    
    // Find asset by path
    for (const auto& entry : m_manifest.assets) {
        if (entry.path == path) {
            return LoadAsset(entry.guid);
        }
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<Asset>> AssetBundle::LoadAllAssets() {
    std::vector<std::shared_ptr<Asset>> assets;
    
    if (!m_loaded) {
        return assets;
    }
    
    for (const auto& entry : m_manifest.assets) {
        auto asset = LoadAsset(entry.guid);
        if (asset) {
            assets.push_back(asset);
        }
    }
    
    return assets;
}

void AssetBundle::Unload() {
    m_bundleData.clear();
    m_assetMap.clear();
    m_loaded = false;
}

std::vector<uint8_t> AssetBundle::CompressData(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return data;
    }
    
    switch (m_compression) {
        case AssetBundleCompression::None:
            return data;
            
        case AssetBundleCompression::LZ4: {
            // LZ4 compression - fast compression with good ratio
            // For now, use zlib with fast compression level as LZ4 approximation
            // TODO: Integrate lz4 library for true LZ4 support
            uLongf compressedSize = compressBound(static_cast<uLong>(data.size()));
            std::vector<uint8_t> compressed(compressedSize);
            
            // Use fastest compression level (Z_BEST_SPEED) for LZ4-like behavior
            int result = compress2(compressed.data(), &compressedSize, 
                                  data.data(), static_cast<uLong>(data.size()),
                                  Z_BEST_SPEED);
            
            if (result == Z_OK) {
                compressed.resize(compressedSize);
                Core::Log::InfoFmt("AssetBundle::CompressData: LZ4 compression: %zu -> %zu bytes (%.1f%%)", 
                                  data.size(), compressedSize, (100.0 * compressedSize / data.size()));
                return compressed;
            } else {
                Core::Log::WarningFmt("AssetBundle::CompressData: LZ4 compression failed (error %d), returning uncompressed", result);
                return data;
            }
        }
        
        case AssetBundleCompression::LZMA: {
            // LZMA compression - high compression ratio
#ifdef _WIN32
            // Windows: Try Compression API with LZMS algorithm (similar to LZMA)
            COMPRESSOR_HANDLE compressor = nullptr;
            DWORD compressedSize = 0;
            
            if (CreateCompressor(COMPRESS_ALGORITHM_LZMS, nullptr, &compressor) == FALSE) {
                Core::Log::Warning("AssetBundle::CompressData: Failed to create LZMS compressor, using zlib");
                // Fall through to zlib
            } else {
                // Calculate required buffer size
                if (Compress(compressor, data.data(), static_cast<DWORD>(data.size()), nullptr, 0, &compressedSize) == FALSE) {
                    DWORD error = GetLastError();
                    if (error == ERROR_INSUFFICIENT_BUFFER) {
                        // Buffer size calculated, now compress
                        std::vector<uint8_t> compressed(compressedSize);
                        if (Compress(compressor, data.data(), static_cast<DWORD>(data.size()), 
                                    compressed.data(), compressedSize, &compressedSize) != FALSE) {
                            compressed.resize(compressedSize);
                            CloseCompressor(compressor);
                            Core::Log::InfoFmt("AssetBundle::CompressData: LZMA compression: %zu -> %zu bytes (%.1f%%)", 
                                              data.size(), compressedSize, (100.0 * compressedSize / data.size()));
                            return compressed;
                        }
                    }
                    CloseCompressor(compressor);
                } else {
                    // Should not happen, but handle it
                    CloseCompressor(compressor);
                }
            }
#endif
            
            // Fallback: Use zlib with best compression level
            uLongf compressedSize = compressBound(static_cast<uLong>(data.size()));
            std::vector<uint8_t> compressed(compressedSize);
            
            // Use best compression level (Z_BEST_COMPRESSION) for LZMA-like behavior
            int result = compress2(compressed.data(), &compressedSize, 
                                  data.data(), static_cast<uLong>(data.size()),
                                  Z_BEST_COMPRESSION);
            
            if (result == Z_OK) {
                compressed.resize(compressedSize);
                Core::Log::InfoFmt("AssetBundle::CompressData: LZMA compression: %zu -> %zu bytes (%.1f%%)", 
                                  data.size(), compressedSize, (100.0 * compressedSize / data.size()));
                return compressed;
            } else {
                Core::Log::WarningFmt("AssetBundle::CompressData: LZMA compression failed (error %d), returning uncompressed", result);
                return data;
            }
        }
    }
    
    return data;
}

std::vector<uint8_t> AssetBundle::DecompressData(const std::vector<uint8_t>& data, size_t originalSize) {
    if (data.empty() || originalSize == 0) {
        return data;
    }
    
    if (m_compression == AssetBundleCompression::None) {
        return data;
    }
    
    std::vector<uint8_t> decompressed(originalSize);
    
    switch (m_compression) {
        case AssetBundleCompression::LZ4: {
            // LZ4 decompression - use zlib as fallback
            uLongf decompressedSize = static_cast<uLongf>(originalSize);
            int result = uncompress(decompressed.data(), &decompressedSize,
                                   data.data(), static_cast<uLong>(data.size()));
            
            if (result == Z_OK && decompressedSize == originalSize) {
                Core::Log::InfoFmt("AssetBundle::DecompressData: LZ4 decompressed %zu -> %zu bytes", 
                                  data.size(), decompressedSize);
                return decompressed;
            } else {
                Core::Log::ErrorFmt("AssetBundle::DecompressData: LZ4 decompression failed (error %d, expected %zu, got %zu)", 
                                   result, originalSize, static_cast<size_t>(decompressedSize));
                return std::vector<uint8_t>();
            }
        }
        
        case AssetBundleCompression::LZMA: {
#ifdef _WIN32
            // Windows: Try Compression API with LZMS decompression
            DECOMPRESSOR_HANDLE decompressor = nullptr;
            DWORD decompressedSize = static_cast<DWORD>(originalSize);
            
            if (CreateDecompressor(COMPRESS_ALGORITHM_LZMS, nullptr, &decompressor) == FALSE) {
                Core::Log::Warning("AssetBundle::DecompressData: Failed to create LZMS decompressor, using zlib");
                // Fall through to zlib
            } else {
                if (Decompress(decompressor, data.data(), static_cast<DWORD>(data.size()),
                              decompressed.data(), decompressedSize, &decompressedSize) != FALSE) {
                    if (decompressedSize == originalSize) {
                        CloseDecompressor(decompressor);
                        Core::Log::InfoFmt("AssetBundle::DecompressData: LZMA decompressed %zu -> %zu bytes", 
                                          data.size(), decompressedSize);
                        return decompressed;
                    } else {
                        CloseDecompressor(decompressor);
                        Core::Log::ErrorFmt("AssetBundle::DecompressData: LZMA decompression size mismatch (expected %zu, got %zu)", 
                                           originalSize, static_cast<size_t>(decompressedSize));
                        return std::vector<uint8_t>();
                    }
                } else {
                    DWORD error = GetLastError();
                    CloseDecompressor(decompressor);
                    Core::Log::WarningFmt("AssetBundle::DecompressData: LZMA decompression failed (error %lu), using zlib", error);
                    // Fall through to zlib
                }
            }
#endif
            
            // Fallback: Use zlib decompression
            uLongf decompressedSize = static_cast<uLongf>(originalSize);
            int result = uncompress(decompressed.data(), &decompressedSize,
                                   data.data(), static_cast<uLong>(data.size()));
            
            if (result == Z_OK && decompressedSize == originalSize) {
                Core::Log::InfoFmt("AssetBundle::DecompressData: LZMA decompressed %zu -> %zu bytes (using zlib fallback)", 
                                  data.size(), decompressedSize);
                return decompressed;
            } else {
                Core::Log::ErrorFmt("AssetBundle::DecompressData: LZMA decompression failed (error %d, expected %zu, got %zu)", 
                                   result, originalSize, static_cast<size_t>(decompressedSize));
                return std::vector<uint8_t>();
            }
        }
        
        default:
            return data;
    }
}

bool AssetBundle::SerializeManifest(std::ofstream& stream) {
    // Simple binary serialization
    // Write bundle name
    size_t nameLen = m_manifest.bundleName.size();
    stream.write(reinterpret_cast<const char*>(&nameLen), sizeof(size_t));
    stream.write(m_manifest.bundleName.c_str(), nameLen);
    
    // Write version
    size_t versionLen = m_manifest.bundleVersion.size();
    stream.write(reinterpret_cast<const char*>(&versionLen), sizeof(size_t));
    stream.write(m_manifest.bundleVersion.c_str(), versionLen);
    
    // Write compression
    int compression = static_cast<int>(m_manifest.compression);
    stream.write(reinterpret_cast<const char*>(&compression), sizeof(int));
    
    // Write platform
    size_t platformLen = m_manifest.platform.size();
    stream.write(reinterpret_cast<const char*>(&platformLen), sizeof(size_t));
    stream.write(m_manifest.platform.c_str(), platformLen);
    
    // Write dependencies
    size_t depCount = m_manifest.dependencies.size();
    stream.write(reinterpret_cast<const char*>(&depCount), sizeof(size_t));
    for (const auto& dep : m_manifest.dependencies) {
        size_t depLen = dep.size();
        stream.write(reinterpret_cast<const char*>(&depLen), sizeof(size_t));
        stream.write(dep.c_str(), depLen);
    }
    
    // Write assets
    size_t assetCount = m_manifest.assets.size();
    stream.write(reinterpret_cast<const char*>(&assetCount), sizeof(size_t));
    for (const auto& entry : m_manifest.assets) {
        // Write GUID
        stream.write(reinterpret_cast<const char*>(&entry.guid), sizeof(Utils::GUID));
        
        // Write path
        size_t pathLen = entry.path.size();
        stream.write(reinterpret_cast<const char*>(&pathLen), sizeof(size_t));
        stream.write(entry.path.c_str(), pathLen);
        
        // Write type
        size_t typeLen = entry.type.size();
        stream.write(reinterpret_cast<const char*>(&typeLen), sizeof(size_t));
        stream.write(entry.type.c_str(), typeLen);
        
        // Write offset, size, and originalSize
        stream.write(reinterpret_cast<const char*>(&entry.offset), sizeof(size_t));
        stream.write(reinterpret_cast<const char*>(&entry.size), sizeof(size_t));
        stream.write(reinterpret_cast<const char*>(&entry.originalSize), sizeof(size_t));
        stream.write(reinterpret_cast<const char*>(&entry.compressed), sizeof(bool));
    }
    
    return true;
}

bool AssetBundle::DeserializeManifest(std::ifstream& stream) {
    // Read bundle name
    size_t nameLen = 0;
    stream.read(reinterpret_cast<char*>(&nameLen), sizeof(size_t));
    m_manifest.bundleName.resize(nameLen);
    stream.read(&m_manifest.bundleName[0], nameLen);
    
    // Read version
    size_t versionLen = 0;
    stream.read(reinterpret_cast<char*>(&versionLen), sizeof(size_t));
    m_manifest.bundleVersion.resize(versionLen);
    stream.read(&m_manifest.bundleVersion[0], versionLen);
    
    // Read compression
    int compression = 0;
    stream.read(reinterpret_cast<char*>(&compression), sizeof(int));
    m_manifest.compression = static_cast<AssetBundleCompression>(compression);
    
    // Read platform
    size_t platformLen = 0;
    stream.read(reinterpret_cast<char*>(&platformLen), sizeof(size_t));
    m_manifest.platform.resize(platformLen);
    stream.read(&m_manifest.platform[0], platformLen);
    
    // Read dependencies
    size_t depCount = 0;
    stream.read(reinterpret_cast<char*>(&depCount), sizeof(size_t));
    m_manifest.dependencies.resize(depCount);
    for (size_t i = 0; i < depCount; ++i) {
        size_t depLen = 0;
        stream.read(reinterpret_cast<char*>(&depLen), sizeof(size_t));
        m_manifest.dependencies[i].resize(depLen);
        stream.read(&m_manifest.dependencies[i][0], depLen);
    }
    
    // Read assets
    size_t assetCount = 0;
    stream.read(reinterpret_cast<char*>(&assetCount), sizeof(size_t));
    m_manifest.assets.resize(assetCount);
    for (auto& entry : m_manifest.assets) {
        // Read GUID
        stream.read(reinterpret_cast<char*>(&entry.guid), sizeof(Utils::GUID));
        
        // Read path
        size_t pathLen = 0;
        stream.read(reinterpret_cast<char*>(&pathLen), sizeof(size_t));
        entry.path.resize(pathLen);
        stream.read(&entry.path[0], pathLen);
        
        // Read type
        size_t typeLen = 0;
        stream.read(reinterpret_cast<char*>(&typeLen), sizeof(size_t));
        entry.type.resize(typeLen);
        stream.read(&entry.type[0], typeLen);
        
        // Read offset and size
        stream.read(reinterpret_cast<char*>(&entry.offset), sizeof(size_t));
        stream.read(reinterpret_cast<char*>(&entry.size), sizeof(size_t));
        stream.read(reinterpret_cast<char*>(&entry.compressed), sizeof(bool));
    }
    
    return true;
}

std::vector<uint8_t> AssetBundle::SerializeAsset(std::shared_ptr<Asset> asset) {
    // TODO: Implement proper asset serialization
    // For now, return empty vector
    // In production, use JSON or binary serialization based on asset type
    return std::vector<uint8_t>();
}

std::shared_ptr<Asset> AssetBundle::DeserializeAsset(const std::vector<uint8_t>& data, const std::string& type) {
    // TODO: Implement proper asset deserialization
    // For now, return nullptr
    // In production, deserialize based on asset type
    return nullptr;
}

} // namespace Asset
} // namespace Engine
