#pragma once

#include "../EditorWindow.h"
#include "../../../Core/Package/PackageManager.h"
#include <memory>
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Package Manager Window
 * 
 * Unity-style package manager window for managing packages
 * Supports package installation, uninstallation, updates, and search
 */
class PackageManagerWindow : public EditorWindow {
public:
    PackageManagerWindow();
    ~PackageManagerWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Package list state
    enum class PackageFilter {
        All,
        Installed,
        Available,
        Updates
    };
    PackageFilter currentFilter_ = PackageFilter::All;
    std::string searchQuery_;
    
    // Selected package
    std::string selectedPackageName_;
    
    // UI rendering
    void RenderToolbar();
    void RenderPackageList();
    void RenderPackageDetails();
    
    // Package operations
    void InstallPackage(const std::string& packageName);
    void UninstallPackage(const std::string& packageName);
    void UpdatePackage(const std::string& packageName);
    void RefreshPackageList();
    
    // Helper methods
    std::vector<std::shared_ptr<Core::Package::Package>> GetFilteredPackages();
    bool MatchesSearch(const std::shared_ptr<Core::Package::Package>& package, const std::string& query);
};

} // namespace UI
} // namespace Engine
