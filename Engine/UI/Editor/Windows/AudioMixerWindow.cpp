#include "AudioMixerWindow.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <algorithm>

namespace Engine {
namespace UI {

AudioMixerWindow::AudioMixerWindow() {
    SetTitle("Audio Mixer");
    SetSize(1000, 600);
}

void AudioMixerWindow::OnEnable() {
    audioGroups_.clear();
    audioEffects_.clear();
    snapshots_.clear();
    selectedGroupId_.clear();
    selectedEffectId_.clear();
    
    // Create default master group
    rootGroupId_ = "master";
    AudioGroup masterGroup;
    masterGroup.name = "Master";
    masterGroup.guid = rootGroupId_;
    audioGroups_[rootGroupId_] = masterGroup;
}

void AudioMixerWindow::OnDisable() {
    // Save mixer state if needed
}

void AudioMixerWindow::OnGUI() {
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Mixer groups (left panel)
    ImGui::BeginChild("MixerGroups", ImVec2(contentSize.x * 0.3f, contentSize.y), true);
    RenderMixerGroups();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Properties (right panel)
    ImGui::BeginChild("Properties", ImVec2(contentSize.x * 0.7f - 10, contentSize.y), true);
    
    if (ImGui::BeginTabBar("MixerTabs")) {
        if (ImGui::BeginTabItem("Group Properties")) {
            RenderGroupProperties();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Effects")) {
            RenderEffectProperties();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Snapshots")) {
            RenderSnapshots();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    ImGui::EndChild();
}

void AudioMixerWindow::RenderToolbar() {
    // Create group button
    if (ImGui::Button("Create Group")) {
        CreateGroup("New Group", rootGroupId_);
    }
    ImGui::SameLine();
    
    // Delete group button
    if (ImGui::Button("Delete Group") && !selectedGroupId_.empty()) {
        DeleteGroup(selectedGroupId_);
        selectedGroupId_.clear();
    }
    ImGui::SameLine();
    
    ImGui::Separator();
    ImGui::SameLine();
    
    // Master volume
    if (audioGroups_.find(rootGroupId_) != audioGroups_.end()) {
        auto& masterGroup = audioGroups_[rootGroupId_];
        ImGui::Text("Master Volume:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(150);
        ImGui::SliderFloat("##MasterVolume", &masterGroup.volume, 0.0f, 1.0f);
    }
}

void AudioMixerWindow::RenderMixerGroups() {
    ImGui::Text("Audio Groups");
    ImGui::Separator();
    
    // Render group hierarchy
    std::function<void(const std::string&)> renderGroup = [&](const std::string& groupId) {
        auto it = audioGroups_.find(groupId);
        if (it == audioGroups_.end()) return;
        
        const auto& group = it->second;
        bool isSelected = (selectedGroupId_ == groupId);
        
        // Group button
        if (ImGui::Selectable(group.name.c_str(), isSelected)) {
            selectedGroupId_ = groupId;
        }
        
        // Group controls inline
        if (isSelected) {
            ImGui::Indent();
            
            // Volume slider
            float volume = group.volume;
            if (ImGui::SliderFloat(("Volume##" + groupId).c_str(), &volume, 0.0f, 1.0f)) {
                audioGroups_[groupId].volume = volume;
            }
            
            // Mute/Solo/Bypass
            bool mute = group.mute;
            if (ImGui::Checkbox(("Mute##" + groupId).c_str(), &mute)) {
                audioGroups_[groupId].mute = mute;
            }
            ImGui::SameLine();
            
            bool solo = group.solo;
            if (ImGui::Checkbox(("Solo##" + groupId).c_str(), &solo)) {
                audioGroups_[groupId].solo = solo;
            }
            
            ImGui::Unindent();
        }
        
        // Render child groups
        ImGui::Indent();
        for (const auto& [id, g] : audioGroups_) {
            if (g.parentGroupId == groupId) {
                renderGroup(id);
            }
        }
        ImGui::Unindent();
    };
    
    // Render root group
    renderGroup(rootGroupId_);
}

void AudioMixerWindow::RenderGroupProperties() {
    if (selectedGroupId_.empty()) {
        ImGui::Text("No group selected");
        return;
    }
    
    auto it = audioGroups_.find(selectedGroupId_);
    if (it == audioGroups_.end()) {
        ImGui::Text("Group not found");
        return;
    }
    
    auto& group = it->second;
    
    ImGui::Text("Group Properties");
    ImGui::Separator();
    
    // Group name
    char nameBuffer[256];
    strncpy_s(nameBuffer, sizeof(nameBuffer), group.name.c_str(), _TRUNCATE);
    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
        group.name = nameBuffer;
    }
    
    ImGui::Spacing();
    
    // Volume
    ImGui::Text("Volume");
    ImGui::SliderFloat("##Volume", &group.volume, 0.0f, 1.0f);
    ImGui::SameLine();
    ImGui::Text("%.1f dB", 20.0f * std::log10(std::max(0.0001f, group.volume)));
    
    ImGui::Spacing();
    
    // Pitch
    ImGui::Text("Pitch");
    ImGui::SliderFloat("##Pitch", &group.pitch, 0.5f, 2.0f);
    
    ImGui::Spacing();
    
    // Mute/Solo/Bypass
    ImGui::Checkbox("Mute", &group.mute);
    ImGui::SameLine();
    ImGui::Checkbox("Solo", &group.solo);
    ImGui::SameLine();
    ImGui::Checkbox("Bypass", &group.bypass);
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Effects list
    ImGui::Text("Effects");
    if (ImGui::Button("Add Effect")) {
        ImGui::OpenPopup("AddEffectPopup");
    }
    
    if (ImGui::BeginPopup("AddEffectPopup")) {
        if (ImGui::MenuItem("EQ")) {
            AddEffect(selectedGroupId_, "EQ");
        }
        if (ImGui::MenuItem("Compressor")) {
            AddEffect(selectedGroupId_, "Compressor");
        }
        if (ImGui::MenuItem("Reverb")) {
            AddEffect(selectedGroupId_, "Reverb");
        }
        if (ImGui::MenuItem("Distortion")) {
            AddEffect(selectedGroupId_, "Distortion");
        }
        ImGui::EndPopup();
    }
    
    // List effects
    for (const auto& effectId : group.effectIds) {
        auto effectIt = audioEffects_.find(effectId);
        if (effectIt != audioEffects_.end()) {
            const auto& effect = effectIt->second;
            if (ImGui::Selectable(effect.name.c_str(), selectedEffectId_ == effectId)) {
                selectedEffectId_ = effectId;
            }
        }
    }
}

void AudioMixerWindow::RenderEffectProperties() {
    if (selectedEffectId_.empty()) {
        ImGui::Text("No effect selected");
        return;
    }
    
    auto it = audioEffects_.find(selectedEffectId_);
    if (it == audioEffects_.end()) {
        ImGui::Text("Effect not found");
        return;
    }
    
    auto& effect = it->second;
    
    ImGui::Text("Effect Properties");
    ImGui::Separator();
    
    ImGui::Text("Type: %s", effect.type.c_str());
    
    ImGui::Spacing();
    
    // Effect enabled
    ImGui::Checkbox("Enabled", &effect.enabled);
    
    ImGui::Spacing();
    
    // Effect parameters
    ImGui::Text("Parameters");
    for (auto& [paramName, paramValue] : effect.parameters) {
        ImGui::DragFloat(paramName.c_str(), &paramValue, 0.01f, 0.0f, 1.0f);
    }
    
    ImGui::Spacing();
    
    // Remove effect button
    if (ImGui::Button("Remove Effect")) {
        // Find and remove from group
        for (auto& [groupId, group] : audioGroups_) {
            auto effectIt = std::find(group.effectIds.begin(), group.effectIds.end(), selectedEffectId_);
            if (effectIt != group.effectIds.end()) {
                group.effectIds.erase(effectIt);
                break;
            }
        }
        audioEffects_.erase(selectedEffectId_);
        selectedEffectId_.clear();
    }
}

void AudioMixerWindow::RenderSnapshots() {
    ImGui::Text("Audio Snapshots");
    ImGui::Separator();
    
    // Create snapshot button
    if (ImGui::Button("Create Snapshot")) {
        CreateSnapshot("New Snapshot");
    }
    
    ImGui::Spacing();
    
    // List snapshots
    for (size_t i = 0; i < snapshots_.size(); ++i) {
        auto& snapshot = snapshots_[i];
        
        ImGui::PushID(static_cast<int>(i));
        
        if (ImGui::Selectable(snapshot.name.c_str())) {
            ApplySnapshot(snapshot.name);
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Apply")) {
            ApplySnapshot(snapshot.name);
        }
        
        ImGui::PopID();
    }
}

void AudioMixerWindow::CreateGroup(const std::string& name, const std::string& parentId) {
    AudioGroup group;
    group.name = name;
    group.guid = "group_" + std::to_string(audioGroups_.size());
    group.parentGroupId = parentId;
    audioGroups_[group.guid] = group;
}

void AudioMixerWindow::DeleteGroup(const std::string& groupId) {
    // Don't delete root group
    if (groupId == rootGroupId_) return;
    
    // Delete child groups first
    std::vector<std::string> childrenToDelete;
    for (const auto& [id, group] : audioGroups_) {
        if (group.parentGroupId == groupId) {
            childrenToDelete.push_back(id);
        }
    }
    
    for (const auto& childId : childrenToDelete) {
        DeleteGroup(childId);
    }
    
    // Remove effects
    auto& group = audioGroups_[groupId];
    for (const auto& effectId : group.effectIds) {
        audioEffects_.erase(effectId);
    }
    
    // Delete group
    audioGroups_.erase(groupId);
}

void AudioMixerWindow::AddEffect(const std::string& groupId, const std::string& effectType) {
    auto groupIt = audioGroups_.find(groupId);
    if (groupIt == audioGroups_.end()) return;
    
    AudioEffect effect;
    effect.name = effectType + " " + std::to_string(audioEffects_.size());
    effect.type = effectType;
    effect.guid = "effect_" + std::to_string(audioEffects_.size());
    
    // Initialize default parameters based on effect type
    if (effectType == "EQ") {
        effect.parameters["LowGain"] = 0.0f;
        effect.parameters["MidGain"] = 0.0f;
        effect.parameters["HighGain"] = 0.0f;
    } else if (effectType == "Compressor") {
        effect.parameters["Threshold"] = 0.5f;
        effect.parameters["Ratio"] = 4.0f;
        effect.parameters["Attack"] = 0.01f;
        effect.parameters["Release"] = 0.1f;
    } else if (effectType == "Reverb") {
        effect.parameters["RoomSize"] = 0.5f;
        effect.parameters["Damping"] = 0.5f;
        effect.parameters["WetLevel"] = 0.3f;
    }
    
    audioEffects_[effect.guid] = effect;
    groupIt->second.effectIds.push_back(effect.guid);
}

void AudioMixerWindow::RemoveEffect(const std::string& groupId, const std::string& effectId) {
    auto groupIt = audioGroups_.find(groupId);
    if (groupIt == audioGroups_.end()) return;
    
    auto& group = groupIt->second;
    group.effectIds.erase(std::remove(group.effectIds.begin(), group.effectIds.end(), effectId),
                        group.effectIds.end());
    audioEffects_.erase(effectId);
}

void AudioMixerWindow::CreateSnapshot(const std::string& name) {
    AudioSnapshot snapshot;
    snapshot.name = name;
    
    // Capture current state
    for (const auto& [groupId, group] : audioGroups_) {
        snapshot.groupVolumes[groupId] = group.volume;
        snapshot.groupMutes[groupId] = group.mute;
    }
    
    snapshots_.push_back(snapshot);
}

void AudioMixerWindow::ApplySnapshot(const std::string& snapshotName) {
    auto it = std::find_if(snapshots_.begin(), snapshots_.end(),
                          [&snapshotName](const AudioSnapshot& s) { return s.name == snapshotName; });
    
    if (it == snapshots_.end()) return;
    
    const auto& snapshot = *it;
    
    // Apply snapshot state
    for (const auto& [groupId, volume] : snapshot.groupVolumes) {
        auto groupIt = audioGroups_.find(groupId);
        if (groupIt != audioGroups_.end()) {
            groupIt->second.volume = volume;
        }
    }
    
    for (const auto& [groupId, mute] : snapshot.groupMutes) {
        auto groupIt = audioGroups_.find(groupId);
        if (groupIt != audioGroups_.end()) {
            groupIt->second.mute = mute;
        }
    }
    
    Core::Log::Info("Applied snapshot: %s", snapshotName.c_str());
}

} // namespace UI
} // namespace Engine
