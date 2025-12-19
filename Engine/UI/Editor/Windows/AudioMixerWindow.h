#pragma once

#include "../EditorWindow.h"
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief Audio Mixer Window
 * 
 * Unity-style audio mixer window for audio mixing and effects
 * Supports audio groups, effects, sends, and snapshots
 */
class AudioMixerWindow : public EditorWindow {
public:
    AudioMixerWindow();
    ~AudioMixerWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Audio mixer structure
    struct AudioGroup {
        std::string name;
        std::string guid;
        float volume = 1.0f;
        float pitch = 1.0f;
        bool mute = false;
        bool solo = false;
        bool bypass = false;
        std::vector<std::string> effectIds;
        std::vector<std::string> sendIds;
        std::string parentGroupId; // Empty for root group
    };
    
    struct AudioEffect {
        std::string name;
        std::string guid;
        std::string type; // "EQ", "Compressor", "Reverb", etc.
        std::map<std::string, float> parameters;
        bool enabled = true;
    };
    
    struct AudioSnapshot {
        std::string name;
        std::map<std::string, float> groupVolumes;
        std::map<std::string, bool> groupMutes;
    };
    
    // Mixer data
    std::map<std::string, AudioGroup> audioGroups_;
    std::map<std::string, AudioEffect> audioEffects_;
    std::vector<AudioSnapshot> snapshots_;
    std::string rootGroupId_;
    
    // UI state
    std::string selectedGroupId_;
    std::string selectedEffectId_;
    
    // UI rendering
    void RenderToolbar();
    void RenderMixerGroups();
    void RenderGroupProperties();
    void RenderEffectProperties();
    void RenderSnapshots();
    
    // Audio mixer operations
    void CreateGroup(const std::string& name, const std::string& parentId = "");
    void DeleteGroup(const std::string& groupId);
    void AddEffect(const std::string& groupId, const std::string& effectType);
    void RemoveEffect(const std::string& groupId, const std::string& effectId);
    void CreateSnapshot(const std::string& name);
    void ApplySnapshot(const std::string& snapshotName);
};

} // namespace UI
} // namespace Engine
