#include "PrefabVariant.h"
#include "PrefabAsset.h"

namespace Engine {
namespace Asset {

PrefabVariant::PrefabVariant() {
}

PrefabVariant::~PrefabVariant() {
}

std::shared_ptr<PrefabVariant> PrefabVariant::CreateFromPrefab(std::shared_ptr<PrefabAsset> basePrefab) {
    if (!basePrefab) {
        return nullptr;
    }
    
    auto variant = std::make_shared<PrefabVariant>();
    variant->SetBasePrefab(basePrefab);
    variant->UpdateFromBase();
    
    return variant;
}

void PrefabVariant::SetBasePrefab(std::shared_ptr<PrefabAsset> basePrefab) {
    m_basePrefab = basePrefab;
    if (m_basePrefab) {
        UpdateFromBase();
    }
}

void PrefabVariant::ApplyOverrides() {
    if (!m_basePrefab) {
        return;
    }
    
    // Start with base prefab data
    GetRootData() = m_basePrefab->GetRootData();
    
    // Apply all overrides
    // TODO: Implement override application logic
    // This would modify GetRootData() based on m_overrides
}

void PrefabVariant::UpdateFromBase() {
    if (!m_basePrefab) {
        return;
    }
    
    // Copy base prefab data
    GetRootData() = m_basePrefab->GetRootData();
    
    // Clear overrides (variant starts with base state)
    m_overrides.Clear();
}

} // namespace Asset
} // namespace Engine
