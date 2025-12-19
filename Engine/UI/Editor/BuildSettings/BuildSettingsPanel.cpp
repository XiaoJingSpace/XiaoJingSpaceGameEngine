#include "BuildSettingsPanel.h"
#include "../../../Build/BuildPipeline.h"
#include "../../../Core/Log.h"
#include "../../../Core/Project/ProjectSettings.h"
#include "../../../Core/Serialization/JSONSerializer.h"
#include "../../../Application/Application.h"
#include "../../../Core/Scene/Scene.h"
#include <imgui.h>
#include <cstring>
#include <filesystem>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

BuildSettingsPanel::BuildSettingsPanel() {
    SetTitle("Build Settings");
    SetSize(600, 700);
    memset(outputPathBuffer_, 0, sizeof(outputPathBuffer_));
}

void BuildSettingsPanel::OnEnable() {
    LoadBuildSettings();
}

void BuildSettingsPanel::OnDisable() {
    SaveBuildSettings();
}

void BuildSettingsPanel::OnGUI() {
    ImGui::Text("Build Settings");
    ImGui::Separator();
    
    // Scenes In Build
    ImGui::Text("Scenes In Build:");
    RenderSceneList();
    
    ImGui::Separator();
    
    // Platform selector
    ImGui::Text("Platform:");
    RenderPlatformSelector();
    
    ImGui::Separator();
    
    // Build Options
    ImGui::Text("Build Options:");
    RenderBuildOptions();
    
    ImGui::Separator();
    
    // Output path
    ImGui::Text("Output Path:");
    ImGui::InputText("##OutputPath", outputPathBuffer_, sizeof(outputPathBuffer_));
    
    ImGui::Separator();
    
    // Build buttons
    RenderBuildButtons();
}

void BuildSettingsPanel::RenderSceneList() {
    ImGui::BeginChild("SceneList", ImVec2(0, 150), true);
    
    for (size_t i = 0; i < sceneList_.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        
        ImGui::Text("[%zu]", i);
        ImGui::SameLine();
        ImGui::Text("%s", sceneList_[i].c_str());
        ImGui::SameLine();
        
        if (ImGui::Button("Remove")) {
            sceneList_.erase(sceneList_.begin() + i);
            --i;
        }
        
        ImGui::PopID();
    }
    
    if (ImGui::Button("+ Add Open Scenes")) {
        // Add currently open scene
        auto* scene = Application::Get().GetScene();
        if (scene) {
            // Try to get scene path from MenuBar (if available)
            // For now, use scene name as path placeholder
            std::string sceneName = scene->GetName() + ".scene";
            std::string scenePath = "Assets/Scenes/" + sceneName;
            
            // Check if already in list
            bool alreadyExists = false;
            for (const auto& existingPath : sceneList_) {
                if (existingPath == scenePath) {
                    alreadyExists = true;
                    break;
                }
            }
            
            if (!alreadyExists) {
                sceneList_.push_back(scenePath);
                Core::Log::InfoFmt("Added scene to build: %s", scenePath.c_str());
            }
        }
    }
    
    ImGui::SameLine();
    
    if (ImGui::Button("+ Add Scene...")) {
        // Show file dialog to select scene file
        // For now, use a simple input dialog
        static char scenePathBuffer[512] = "Assets/Scenes/";
        static bool showAddSceneDialog = false;
        
        if (!showAddSceneDialog) {
            showAddSceneDialog = true;
            strncpy(scenePathBuffer, "Assets/Scenes/", sizeof(scenePathBuffer) - 1);
        }
        
        if (showAddSceneDialog) {
            ImGui::OpenPopup("Add Scene");
        }
        
        if (ImGui::BeginPopupModal("Add Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Enter scene file path:");
            ImGui::InputText("##ScenePath", scenePathBuffer, sizeof(scenePathBuffer));
            
            if (ImGui::Button("Add", ImVec2(120, 0))) {
                std::string scenePath(scenePathBuffer);
                if (!scenePath.empty()) {
                    // Check if already in list
                    bool alreadyExists = false;
                    for (const auto& existingPath : sceneList_) {
                        if (existingPath == scenePath) {
                            alreadyExists = true;
                            break;
                        }
                    }
                    
                    if (!alreadyExists) {
                        sceneList_.push_back(scenePath);
                        Core::Log::InfoFmt("Added scene to build: %s", scenePath.c_str());
                    } else {
                        Core::Log::WarningFmt("Scene already in build list: %s", scenePath.c_str());
                    }
                }
                showAddSceneDialog = false;
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                showAddSceneDialog = false;
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        }
    }
    
    ImGui::EndChild();
}

void BuildSettingsPanel::RenderPlatformSelector() {
    const char* platforms[] = {
        "PC, Mac & Linux Standalone",
        "Android",
        "iOS",
        "WebGL"
    };
    
    if (ImGui::RadioButton(platforms[0], selectedPlatform_ == 0)) {
        selectedPlatform_ = 0;
        buildOptions_.target = Build::BuildTarget::Windows;
    }
    
    if (selectedPlatform_ == 0) {
        ImGui::Indent();
        
        // Target Platform
        const char* targetPlatforms[] = { "Windows", "Linux", "macOS" };
        if (ImGui::Combo("Target Platform", &selectedPlatform_, targetPlatforms, 3)) {
            switch (selectedPlatform_) {
                case 0: buildOptions_.target = Build::BuildTarget::Windows; break;
                case 1: buildOptions_.target = Build::BuildTarget::Linux; break;
                case 2: buildOptions_.target = Build::BuildTarget::macOS; break;
            }
        }
        
        // Architecture
        const char* architectures[] = { "x86_64", "x86", "ARM64" };
        if (ImGui::Combo("Architecture", &selectedArchitecture_, architectures, 3)) {
            switch (selectedArchitecture_) {
                case 0: buildOptions_.architecture = Build::BuildArchitecture::x86_64; break;
                case 1: buildOptions_.architecture = Build::BuildArchitecture::x86; break;
                case 2: buildOptions_.architecture = Build::BuildArchitecture::ARM64; break;
            }
        }
        
        // Scripting Backend
        const char* backends[] = { "Mono", "IL2CPP" };
        if (ImGui::Combo("Scripting Backend", &selectedScriptingBackend_, backends, 2)) {
            buildOptions_.scriptingBackend = (selectedScriptingBackend_ == 0) 
                ? Build::ScriptingBackend::Mono 
                : Build::ScriptingBackend::IL2CPP;
        }
        
        ImGui::Unindent();
    }
    
    if (ImGui::RadioButton(platforms[1], selectedPlatform_ == 1)) {
        selectedPlatform_ = 1;
        buildOptions_.target = Build::BuildTarget::Android;
    }
    
    if (ImGui::RadioButton(platforms[2], selectedPlatform_ == 2)) {
        selectedPlatform_ = 2;
        buildOptions_.target = Build::BuildTarget::iOS;
    }
    
    if (ImGui::RadioButton(platforms[3], selectedPlatform_ == 3)) {
        selectedPlatform_ = 3;
        buildOptions_.target = Build::BuildTarget::WebGL;
    }
}

void BuildSettingsPanel::RenderBuildOptions() {
    if (ImGui::Checkbox("Development Build", &developmentBuild_)) {
        buildOptions_.developmentBuild = developmentBuild_;
    }
    
    if (ImGui::Checkbox("Script Debugging", &scriptDebugging_)) {
        buildOptions_.scriptDebugging = scriptDebugging_;
    }
    
    if (ImGui::Checkbox("Autoconnect Profiler", &autoconnectProfiler_)) {
        buildOptions_.autoconnectProfiler = autoconnectProfiler_;
    }
    
    if (ImGui::Checkbox("Deep Profiling Support", &deepProfilingSupport_)) {
        buildOptions_.deepProfilingSupport = deepProfilingSupport_;
    }
    
    if (ImGui::Checkbox("Scripts Only Build", &scriptsOnlyBuild_)) {
        buildOptions_.scriptsOnlyBuild = scriptsOnlyBuild_;
    }
    
    ImGui::Separator();
    
    // Compression
    const char* compressionTypes[] = { "None", "Default", "LZ4", "LZMA" };
    if (ImGui::Combo("Compression", &selectedCompression_, compressionTypes, 4)) {
        switch (selectedCompression_) {
            case 0: buildOptions_.compression = Build::CompressionType::None; break;
            case 1: buildOptions_.compression = Build::CompressionType::Default; break;
            case 2: buildOptions_.compression = Build::CompressionType::LZ4; break;
            case 3: buildOptions_.compression = Build::CompressionType::LZMA; break;
        }
    }
}

void BuildSettingsPanel::RenderBuildButtons() {
    if (ImGui::Button("Build", ImVec2(100, 30))) {
        ExecuteBuild();
    }
    
    ImGui::SameLine();
    
    if (ImGui::Button("Build And Run", ImVec2(150, 30))) {
        ExecuteBuildAndRun();
    }
    
    ImGui::SameLine();
    
    if (ImGui::Button("Cancel", ImVec2(100, 30))) {
        Close();
    }
}

void BuildSettingsPanel::LoadBuildSettings() {
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    
    buildOptions_.productName = projectSettings.projectName;
    buildOptions_.companyName = projectSettings.companyName;
    buildOptions_.version = projectSettings.projectVersion;
    
    // Set default output path
    std::string defaultPath = Build::BuildPipeline::GetDefaultOutputPath(
        buildOptions_.target, buildOptions_.productName);
    strncpy(outputPathBuffer_, defaultPath.c_str(), sizeof(outputPathBuffer_) - 1);
    outputPathBuffer_[sizeof(outputPathBuffer_) - 1] = '\0';
    buildOptions_.outputPath = defaultPath;
    
    // Load scene list from saved build settings
    sceneList_.clear();
    
    // Try to load from build config file
    std::string buildConfigPath = projectSettings.projectPath + "/Library/BuildSettings.json";
    if (fs::exists(buildConfigPath)) {
        std::ifstream file(buildConfigPath);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            file.close();
            
            Serialization::JSONDeserializer deserializer(buffer.str());
            if (deserializer.LoadFromString(buffer.str())) {
                if (deserializer.BeginObject("BuildSettings")) {
                    std::string savedOutputPath;
                    deserializer.ReadString("outputPath", savedOutputPath);
                    if (!savedOutputPath.empty()) {
                        strncpy(outputPathBuffer_, savedOutputPath.c_str(), sizeof(outputPathBuffer_) - 1);
                        outputPathBuffer_[sizeof(outputPathBuffer_) - 1] = '\0';
                        buildOptions_.outputPath = savedOutputPath;
                    }
                    
                    if (deserializer.BeginArray("scenes")) {
                        size_t sceneCount = deserializer.GetArraySize();
                        for (size_t i = 0; i < sceneCount; ++i) {
                            std::string scenePath;
                            if (deserializer.ReadString("", scenePath)) {
                                sceneList_.push_back(scenePath);
                            }
                        }
                        deserializer.EndArray();
                    }
                    
                    deserializer.ReadInt("platform", selectedPlatform_);
                    deserializer.ReadInt("architecture", selectedArchitecture_);
                    deserializer.ReadBool("developmentBuild", developmentBuild_);
                    deserializer.ReadBool("scriptDebugging", scriptDebugging_);
                    
                    deserializer.EndObject();
                }
            }
        }
    }
    
    // Fallback: Use default scene path
    if (sceneList_.empty() && !projectSettings.defaultScenePath.empty()) {
        sceneList_.push_back(projectSettings.defaultScenePath);
    }
    
    // Set UI state
    selectedPlatform_ = 0;
    selectedArchitecture_ = 0;
    selectedScriptingBackend_ = 0;
    selectedCompression_ = 1;
    
    developmentBuild_ = buildOptions_.developmentBuild;
    scriptDebugging_ = buildOptions_.scriptDebugging;
    autoconnectProfiler_ = buildOptions_.autoconnectProfiler;
    deepProfilingSupport_ = buildOptions_.deepProfilingSupport;
    scriptsOnlyBuild_ = buildOptions_.scriptsOnlyBuild;
}

void BuildSettingsPanel::SaveBuildSettings() {
    buildOptions_.outputPath = outputPathBuffer_;
    buildOptions_.scenes = sceneList_;
    
    // Save to project settings
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    
    // Save scene list to a build config file
    std::string buildConfigPath = projectSettings.projectPath + "/Library/BuildSettings.json";
    fs::path configDir = fs::path(buildConfigPath).parent_path();
    if (!fs::exists(configDir)) {
        fs::create_directories(configDir);
    }
    
    // Serialize build settings to JSON
    Serialization::JSONSerializer serializer;
    serializer.BeginObject("BuildSettings");
    serializer.WriteString("outputPath", buildOptions_.outputPath);
    serializer.BeginArray("scenes");
    for (const auto& scene : sceneList_) {
        serializer.WriteString("", scene);
    }
    serializer.EndArray();
    serializer.WriteInt("platform", selectedPlatform_);
    serializer.WriteInt("architecture", selectedArchitecture_);
    serializer.WriteBool("developmentBuild", developmentBuild_);
    serializer.WriteBool("scriptDebugging", scriptDebugging_);
    serializer.EndObject();
    
    std::ofstream file(buildConfigPath);
    if (file.is_open()) {
        file << serializer.GetJSONString();
        file.close();
        Core::Log::InfoFmt("Build settings saved to: %s", buildConfigPath.c_str());
    }
}

void BuildSettingsPanel::ExecuteBuild() {
    buildOptions_.outputPath = outputPathBuffer_;
    buildOptions_.scenes = sceneList_;
    
    // Validate scene list
    if (sceneList_.empty()) {
        Core::Log::Error("No scenes in build list. Add at least one scene.");
        return;
    }
    
    Build::BuildPipeline pipeline;
    
    pipeline.SetProgressCallback([](const std::string& step, float progress) {
        Core::Log::InfoFmt("Build: %s (%.1f%%)", step.c_str(), progress * 100.0f);
    });
    
    Build::BuildResult result = pipeline.Build(buildOptions_);
    
    if (result.success) {
        Core::Log::InfoFmt("Build succeeded! Output: %s", result.outputPath.c_str());
        SaveBuildSettings(); // Save settings after successful build
    } else {
        Core::Log::ErrorFmt("Build failed: %s", result.errorMessage.c_str());
    }
}

void BuildSettingsPanel::ExecuteBuildAndRun() {
    ExecuteBuild();
    
    // Run executable after build
    if (buildOptions_.scenes.empty()) {
        return;
    }
    
    // Determine executable path based on platform
    std::string exePath = buildOptions_.outputPath;
    
    // Add executable name and extension
    std::string exeName = buildOptions_.productName;
    
#ifdef _WIN32
    exeName += ".exe";
#elif defined(__APPLE__)
    exeName += ".app/Contents/MacOS/" + buildOptions_.productName;
#else
    // Linux - no extension
#endif
    
    exePath = (fs::path(exePath) / exeName).string();
    
    RunExecutable(exePath);
}

void BuildSettingsPanel::RunExecutable(const std::string& exePath) {
    if (!fs::exists(exePath)) {
        Core::Log::ErrorFmt("Executable not found: %s", exePath.c_str());
        return;
    }
    
#ifdef _WIN32
    // Windows: Use ShellExecute
    ShellExecuteA(nullptr, "open", exePath.c_str(), nullptr, nullptr, SW_SHOW);
    Core::Log::InfoFmt("Launched: %s", exePath.c_str());
#elif defined(__linux__)
    // Linux: Use system() or fork/exec
    std::string command = exePath + " &";
    system(command.c_str());
    Core::Log::InfoFmt("Launched: %s", exePath.c_str());
#elif defined(__APPLE__)
    // macOS: Use open command
    std::string command = "open \"" + exePath + "\"";
    system(command.c_str());
    Core::Log::InfoFmt("Launched: %s", exePath.c_str());
#else
    Core::Log::Warning("Platform not supported for running executables");
#endif
}

} // namespace UI
} // namespace Engine
