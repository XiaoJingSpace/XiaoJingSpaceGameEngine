#pragma once

#include "PrefabAsset.h"
#include "../Core/Prefab/PrefabOverride.h"
#include <memory>

namespace Engine {
namespace Asset {

/**
 * @brief Prefab Variant
 * 
 * A variant of a base prefab with modifications
 */
class PrefabVariant : public PrefabAsset {
public:
    PrefabVariant();
    ~PrefabVariant() override;
    
    /**
     * @brief Create variant from base prefab
     */
    static std::shared_ptr<PrefabVariant> CreateFromPrefab(std::shared_ptr<PrefabAsset> basePrefab);
    
    /**
     * @brief Get base prefab
     */
    std::shared_ptr<PrefabAsset> GetBasePrefab() const { return m_basePrefab; }
    
    /**
     * @brief Set base prefab
     */
    void SetBasePrefab(std::shared_ptr<PrefabAsset> basePrefab);
    
    /**
     * @brief Get overrides
     */
    const Core::PrefabOverrideManager& GetOverrides() const { return m_overrides; }
    Core::PrefabOverrideManager& GetOverrides() { return m_overrides; }
    
    /**
     * @brief Apply overrides to create final prefab data
     */
    void ApplyOverrides();
    
    /**
     * @brief Asset type
     */
    std::string GetAssetType() const override { return "PrefabVariant"; }

private:
    std::shared_ptr<PrefabAsset> m_basePrefab;
    Core::PrefabOverrideManager m_overrides;
    
    void UpdateFromBase();
};

} // namespace Asset
} // namespace Engine
