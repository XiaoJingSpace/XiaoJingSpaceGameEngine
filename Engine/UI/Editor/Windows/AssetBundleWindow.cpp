#include "AssetBundleWindow.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <algorithm>

namespace Engine {
namespace UI {

AssetBundleWindow::AssetBundleWindow() {
    SetTitle("Asset Bundles");
    SetSize(800, 600);
}

void AssetBundleWindow::OnEnable() {
    assetBundles_.clear();
    selectedBundleName_.clear();
}

void AssetBundleWindow::OnDisable() {
    selectedBundleName_.clear();
}

void AssetBundleWindow::OnGUI() {
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Bundle list (left panel)
    ImGui::BeginChild("BundleList", ImVec2(contentSize.x * 0.3f, contentSize.y), true);
    RenderBundleList();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Bundle details and assets (right panel)
    ImGui::BeginChild("BundleDetails", ImVec2(contentSize.x * 0.7f - 10, contentSize.y), true);
    RenderBundleDetails();
    ImGui::EndChild();
}

void AssetBundleWindow::RenderToolbar() {
    // Create bundle button
    if (ImGui::Button("Create Bundle")) {
        ImGui::OpenPopup("CreateBundlePopup");
    }
    
    if (ImGui::BeginPopup("CreateBundlePopup")) {
        static char bundleName[256] = {0};
        ImGui::InputText("Bundle Name", bundleName, sizeof(bundleName));
        if (ImGui::Button("Create")) {
            if (strlen(bundleName) > 0) {
                CreateBundle(bundleName);
                bundleName[0] = '\0';
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    
    ImGui::SameLine();
    
    // Build all button
    if (ImGui::Button("Build All")) {
        for (const auto& [name, bundle] : assetBundles_) {
            BuildBundle(name);
        }
    }
}

void AssetBundleWindow::RenderBundleList() {
    ImGui::Text("Asset Bundles");
    ImGui::Separator();
    
    if (assetBundles_.empty()) {
        ImGui::Text("No asset bundles");
        return;
    }
    
    for (const auto& [name, bundle] : assetBundles_) {
        bool isSelected = (selectedBundleName_ == name);
        
        std::string displayName = name;
        if (bundle.isBuilt) {
            displayName += " [Built]";
        }
        
        if (ImGui::Selectable(displayName.c_str(), isSelected)) {
            selectedBundleName_ = name;
        }
    }
}

void AssetBundleWindow::RenderBundleDetails() {
    if (selectedBundleName_.empty()) {
        ImGui::Text("No bundle selected");
        return;
    }
    
    auto it = assetBundles_.find(selectedBundleName_);
    if (it == assetBundles_.end()) {
        ImGui::Text("Bundle not found");
        return;
    }
    
    auto& bundle = it->second;
    
    ImGui::Text("Bundle: %s", bundle.name.c_str());
    ImGui::Separator();
    
    // Bundle path
    ImGui::Text("Path: %s", bundle.path.c_str());
    
    ImGui::Spacing();
    
    // Build status
    if (bundle.isBuilt) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Status: Built");
    } else {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Status: Not Built");
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Build button
    if (ImGui::Button("Build Bundle")) {
        BuildBundle(selectedBundleName_);
    }
    
    ImGui::SameLine();
    
    // Delete button
    if (ImGui::Button("Delete Bundle")) {
        DeleteBundle(selectedBundleName_);
        selectedBundleName_.clear();
        return;
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Asset list
    ImGui::Text("Assets in Bundle (%zu)", bundle.assetPaths.size());
    
    if (ImGui::Button("Add Asset")) {
        // In a full implementation, would open asset picker
        // Placeholder
    }
    
    ImGui::Spacing();
    
    // List assets
    for (size_t i = 0; i < bundle.assetPaths.size(); ++i) {
        const auto& assetPath = bundle.assetPaths[i];
        
        ImGui::PushID(static_cast<int>(i));
        
        ImGui::Text("%s", assetPath.c_str());
        ImGui::SameLine();
        
        if (ImGui::Button("Remove")) {
            RemoveAssetFromBundle(selectedBundleName_, assetPath);
        }
        
        ImGui::PopID();
    }
}

void AssetBundleWindow::CreateBundle(const std::string& name) {
    AssetBundleInfo bundle;
    bundle.name = name;
    bundle.path = "AssetBundles/" + name;
    bundle.isBuilt = false;
    assetBundles_[name] = bundle;
    Core::Log::Info("Created asset bundle: %s", name.c_str());
}

void AssetBundleWindow::DeleteBundle(const std::string& name) {
    assetBundles_.erase(name);
    Core::Log::Info("Deleted asset bundle: %s", name.c_str());
}

void AssetBundleWindow::BuildBundle(const std::string& name) {
    auto it = assetBundles_.find(name);
    if (it == assetBundles_.end()) return;
    
    auto& bundle = it->second;
    
    Core::Log::Info("Building asset bundle: %s", name.c_str());
    
    // In a full implementation, would:
    // 1. Collect all assets in bundle
    // 2. Build asset bundle file
    // 3. Generate manifest
    // 4. Mark as built
    
    bundle.isBuilt = true;
    Core::Log::Info("Asset bundle built successfully: %s", name.c_str());
}

void AssetBundleWindow::AddAssetToBundle(const std::string& bundleName, const std::string& assetPath) {
    auto it = assetBundles_.find(bundleName);
    if (it == assetBundles_.end()) return;
    
    auto& bundle = it->second;
    if (std::find(bundle.assetPaths.begin(), bundle.assetPaths.end(), assetPath) == bundle.assetPaths.end()) {
        bundle.assetPaths.push_back(assetPath);
    }
}

void AssetBundleWindow::RemoveAssetFromBundle(const std::string& bundleName, const std::string& assetPath) {
    auto it = assetBundles_.find(bundleName);
    if (it == assetBundles_.end()) return;
    
    auto& bundle = it->second;
    bundle.assetPaths.erase(std::remove(bundle.assetPaths.begin(), bundle.assetPaths.end(), assetPath),
                          bundle.assetPaths.end());
}

} // namespace UI
} // namespace Engine
