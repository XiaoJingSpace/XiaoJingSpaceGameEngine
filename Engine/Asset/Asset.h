#pragma once

#include "../Core/Utils/GUID.h"
#include "../Core/Utils/RefCounted.h"
#include <string>
#include <memory>

namespace Engine {
namespace Asset {

/**
 * @brief Base class for all assets
 * 
 * Provides:
 * - GUID-based identification
 * - Reference counting
 * - Asset path and name management
 * - Load state tracking
 */
class Asset : public Utils::RefCounted {
public:
    Asset();
    virtual ~Asset();

    // Asset identification
    Utils::GUID GetGUID() const { return m_guid; }
    void SetGUID(const Utils::GUID& guid) { m_guid = guid; }

    // Asset path
    const std::string& GetPath() const { return m_path; }
    void SetPath(const std::string& path) { m_path = path; }

    // Asset name
    const std::string& GetName() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    // Load state
    bool IsLoaded() const { return m_loaded; }
    void SetLoaded(bool loaded) { m_loaded = loaded; }

    // Asset type
    virtual std::string GetAssetType() const = 0;

protected:
    Utils::GUID m_guid;
    std::string m_path;
    std::string m_name;
    bool m_loaded = false;
};

} // namespace Asset
} // namespace Engine
