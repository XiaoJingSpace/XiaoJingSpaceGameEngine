#include "PackageManagerWindow.h"
#include "../../../Core/Package/PackageManager.h"
#include "../../../Core/Package/Package.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <algorithm>

namespace Engine {
namespace UI {

PackageManagerWindow::PackageManagerWindow() {
    SetTitle("Package Manager");
    SetSize(800, 600);
}

void PackageManagerWindow::OnEnable() {
    currentFilter_ = PackageFilter::All;
    searchQuery_.clear();
    selectedPackageName_.clear();
    RefreshPackageList();
}

void PackageManagerWindow::OnDisable() {
    selectedPackageName_.clear();
}

void PackageManagerWindow::OnGUI() {
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Package list (left panel)
    ImGui::BeginChild("PackageList", ImVec2(contentSize.x * 0.4f, contentSize.y), true);
    RenderPackageList();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Package details (right panel)
    ImGui::BeginChild("PackageDetails", ImVec2(contentSize.x * 0.6f - 10, contentSize.y), true);
    RenderPackageDetails();
    ImGui::EndChild();
}

void PackageManagerWindow::RenderToolbar() {
    // Filter buttons
    const char* filters[] = { "All", "Installed", "Available", "Updates" };
    int currentFilter = static_cast<int>(currentFilter_);
    if (ImGui::Combo("Filter", &currentFilter, filters, IM_ARRAYSIZE(filters))) {
        currentFilter_ = static_cast<PackageFilter>(currentFilter);
    }
    
    ImGui::SameLine();
    
    // Search box
    char searchBuffer[256] = {0};
    strncpy_s(searchBuffer, sizeof(searchBuffer), searchQuery_.c_str(), _TRUNCATE);
    ImGui::SetNextItemWidth(200);
    if (ImGui::InputText("Search", searchBuffer, sizeof(searchBuffer))) {
        searchQuery_ = searchBuffer;
    }
    
    ImGui::SameLine();
    
    // Refresh button
    if (ImGui::Button("Refresh")) {
        RefreshPackageList();
    }
}

void PackageManagerWindow::RenderPackageList() {
    ImGui::Text("Packages");
    ImGui::Separator();
    
    auto packages = GetFilteredPackages();
    
    if (packages.empty()) {
        ImGui::Text("No packages found");
        return;
    }
    
    // Render package list
    for (const auto& package : packages) {
        if (!package) continue;
        
        bool isSelected = (selectedPackageName_ == package->GetName());
        
        // Package name and version
        std::string displayName = package->GetName() + " " + package->GetVersion().ToString();
        
        if (ImGui::Selectable(displayName.c_str(), isSelected)) {
            selectedPackageName_ = package->GetName();
        }
        
        // Show installed indicator
        if (Core::Package::PackageManager::GetInstance().IsPackageLoaded(package->GetName())) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "[Installed]");
        }
    }
}

void PackageManagerWindow::RenderPackageDetails() {
    if (selectedPackageName_.empty()) {
        ImGui::Text("No package selected");
        return;
    }
    
    auto package = Core::Package::PackageManager::GetInstance().GetPackage(selectedPackageName_);
    if (!package) {
        ImGui::Text("Package not found");
        return;
    }
    
    ImGui::Text("Package Details");
    ImGui::Separator();
    
    // Package name
    ImGui::Text("Name: %s", package->GetName().c_str());
    
    // Version
    ImGui::Text("Version: %s", package->GetVersion().ToString().c_str());
    
    // Description
    const auto& manifest = package->GetManifest();
    if (!manifest.description.empty()) {
        ImGui::Spacing();
        ImGui::Text("Description:");
        ImGui::TextWrapped("%s", manifest.description.c_str());
    }
    
    // Author
    if (!manifest.author.empty()) {
        ImGui::Spacing();
        ImGui::Text("Author: %s", manifest.author.c_str());
    }
    
    // Dependencies
    if (!manifest.dependencies.empty()) {
        ImGui::Spacing();
        ImGui::Text("Dependencies:");
        for (const auto& [depName, depVersion] : manifest.dependencies) {
            ImGui::BulletText("%s (%s)", depName.c_str(), depVersion.ToString().c_str());
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Action buttons
    bool isInstalled = Core::Package::PackageManager::GetInstance().IsPackageLoaded(package->GetName());
    
    if (!isInstalled) {
        if (ImGui::Button("Install")) {
            InstallPackage(selectedPackageName_);
        }
    } else {
        if (ImGui::Button("Uninstall")) {
            UninstallPackage(selectedPackageName_);
        }
        ImGui::SameLine();
        if (ImGui::Button("Update")) {
            UpdatePackage(selectedPackageName_);
        }
    }
}

void PackageManagerWindow::InstallPackage(const std::string& packageName) {
    Core::Log::Info("Installing package: %s", packageName.c_str());
    // In a full implementation, would install package from repository
    // Placeholder
}

void PackageManagerWindow::UninstallPackage(const std::string& packageName) {
    Core::Log::Info("Uninstalling package: %s", packageName.c_str());
    Core::Package::PackageManager::GetInstance().UnloadPackage(packageName);
    RefreshPackageList();
}

void PackageManagerWindow::UpdatePackage(const std::string& packageName) {
    Core::Log::Info("Updating package: %s", packageName.c_str());
    // In a full implementation, would check for updates and install
    // Placeholder
}

void PackageManagerWindow::RefreshPackageList() {
    // Reload packages from search paths
    Core::Package::PackageManager::GetInstance().LoadAllPackages();
}

std::vector<std::shared_ptr<Core::Package::Package>> PackageManagerWindow::GetFilteredPackages() {
    auto allPackages = Core::Package::PackageManager::GetInstance().GetAllPackages();
    std::vector<std::shared_ptr<Core::Package::Package>> filtered;
    
    for (const auto& package : allPackages) {
        if (!package) continue;
        
        // Apply filter
        bool isInstalled = Core::Package::PackageManager::GetInstance().IsPackageLoaded(package->GetName());
        
        bool matchesFilter = false;
        switch (currentFilter_) {
            case PackageFilter::All:
                matchesFilter = true;
                break;
            case PackageFilter::Installed:
                matchesFilter = isInstalled;
                break;
            case PackageFilter::Available:
                matchesFilter = !isInstalled;
                break;
            case PackageFilter::Updates:
                matchesFilter = false; // Would check for updates
                break;
        }
        
        if (!matchesFilter) continue;
        
        // Apply search filter
        if (!searchQuery_.empty() && !MatchesSearch(package, searchQuery_)) {
            continue;
        }
        
        filtered.push_back(package);
    }
    
    return filtered;
}

bool PackageManagerWindow::MatchesSearch(const std::shared_ptr<Core::Package::Package>& package, const std::string& query) {
    if (query.empty()) return true;
    
    std::string lowerQuery = query;
    std::transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(), ::tolower);
    
    std::string name = package->GetName();
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    if (name.find(lowerQuery) != std::string::npos) {
        return true;
    }
    
    const auto& manifest = package->GetManifest();
    std::string desc = manifest.description;
    std::transform(desc.begin(), desc.end(), desc.begin(), ::tolower);
    
    return desc.find(lowerQuery) != std::string::npos;
}

} // namespace UI
} // namespace Engine
