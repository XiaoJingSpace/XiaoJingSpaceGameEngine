#include "BuildPipeline.h"
#include "AssetBundler.h"
#include "ScriptCompiler.h"
#include "../../Core/Project/ProjectSettings.h"
#include "../../Core/Log.h"
#include "../../Core/Scene/SceneSerializer.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/Serialization/SerializationFormat.h"
#include "../../Core/Utils/GUID.h"
#include "../../Asset/AssetDatabase.h"
#include <set>
#include <functional>
#include "PlatformBuilder.h"
#include "Windows/WindowsBuilder.h"
#include "Linux/LinuxBuilder.h"
#include "macOS/macOSBuilder.h"
#include "../Platform/PlatformManager.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace Engine::Build {

BuildPipeline::BuildPipeline() {
}

BuildPipeline::~BuildPipeline() {
    CleanupBuild();
}

std::string BuildPipeline::GetDefaultOutputPath(BuildTarget target, const std::string& productName) {
    namespace fs = std::filesystem;
    
    // 获取当前工作目录
    std::string basePath = fs::current_path().string();
    
    // 构建输出路径
    std::string platformName;
    switch (target) {
        case BuildTarget::Windows: platformName = "Windows"; break;
        case BuildTarget::Linux: platformName = "Linux"; break;
        case BuildTarget::macOS: platformName = "macOS"; break;
        default: platformName = "Unknown"; break;
    }
    
    return (fs::path(basePath) / "Builds" / platformName / productName).string();
}

BuildResult BuildPipeline::Build(const BuildOptions& options) {
    // 验证选项
    if (!options.Validate()) {
        return BuildResult(false, "Invalid build options");
    }
    
    m_currentOptions = options;
    
    // 创建平台构建器
    m_platformBuilder.reset(CreatePlatformBuilder(options.target));
    if (!m_platformBuilder) {
        return BuildResult(false, "Failed to create platform builder");
    }
    
    ReportProgress("Starting build...", 0.0f);
    
    // 准备构建
    if (!PrepareBuild(options)) {
        return BuildResult(false, "Failed to prepare build");
    }
    
    ReportProgress("Preparing build...", 0.1f);
    
    // 构建场景（如果不是仅脚本构建）
    if (!options.scriptsOnlyBuild) {
        if (!BuildScenes(options)) {
            CleanupBuild();
            return BuildResult(false, "Failed to build scenes");
        }
        ReportProgress("Building scenes...", 0.3f);
    }
    
    // 构建资源
    if (!BuildAssets(options)) {
        CleanupBuild();
        return BuildResult(false, "Failed to build assets");
    }
    ReportProgress("Building assets...", 0.5f);
    
    // 构建脚本
    if (!BuildScripts(options)) {
        CleanupBuild();
        return BuildResult(false, "Failed to build scripts");
    }
    ReportProgress("Building scripts...", 0.7f);
    
    // 打包构建
    if (!PackageBuild(options)) {
        CleanupBuild();
        return BuildResult(false, "Failed to package build");
    }
    ReportProgress("Packaging build...", 0.9f);
    
    // 清理临时文件
    CleanupBuild();
    
    ReportProgress("Build completed!", 1.0f);
    
    BuildResult result(true);
    result.outputPath = m_buildOutputPath;
    return result;
}

bool BuildPipeline::PrepareBuild(const BuildOptions& options) {
    namespace fs = std::filesystem;
    
    // 创建临时构建目录
    fs::path tempPath = fs::temp_directory_path() / "EngineBuild" / options.productName;
    m_buildTempPath = tempPath.string();
    
    // 清理旧的临时目录
    if (fs::exists(tempPath)) {
        fs::remove_all(tempPath);
    }
    
    // 创建临时目录结构
    try {
        fs::create_directories(tempPath / "Scenes");
        fs::create_directories(tempPath / "Assets");
        fs::create_directories(tempPath / "Scripts");
    } catch (const std::exception& e) {
        return false;
    }
    
    // 创建输出目录
    m_buildOutputPath = options.outputPath;
    if (fs::exists(m_buildOutputPath)) {
        // 清理旧的构建（可选：可以添加确认）
        fs::remove_all(m_buildOutputPath);
    }
    
    try {
        fs::create_directories(m_buildOutputPath);
    } catch (const std::exception& e) {
        return false;
    }
    
    // 准备平台构建器
    return m_platformBuilder->Prepare(options, m_buildTempPath);
}

bool BuildPipeline::BuildScenes(const BuildOptions& options) {
    namespace fs = std::filesystem;
    
    // 验证场景文件存在
    for (const auto& scenePath : options.scenes) {
        if (!fs::exists(scenePath)) {
            Core::Log::ErrorFmt("Scene file not found: %s", scenePath.c_str());
            return false;
        }
    }
    
    // 创建场景输出目录
    fs::path scenesDir = fs::path(m_buildTempPath) / "Scenes";
    if (!fs::exists(scenesDir)) {
        fs::create_directories(scenesDir);
    }
    
    // 序列化并打包场景
    for (size_t i = 0; i < options.scenes.size(); ++i) {
        const auto& scenePath = options.scenes[i];
        fs::path destPath = scenesDir / ("Scene" + std::to_string(i) + ".scene");
        
        try {
            // 加载场景
            Core::Scene* scene = Core::SceneSerializer::LoadScene(scenePath);
            if (!scene) {
                Core::Log::ErrorFmt("Failed to load scene: %s", scenePath.c_str());
                return false;
            }
            
            // 优化场景数据（移除编辑器专用数据）
            // 这里可以添加场景优化逻辑，例如：
            // - 移除编辑器标记
            // - 压缩Transform数据
            // - 移除未使用的组件
            
            // 选择序列化格式：开发构建使用JSON（便于调试），发布构建使用二进制（更小更快）
            Serialization::SerializationFormat format = options.developmentBuild 
                ? Serialization::SerializationFormat::JSON 
                : Serialization::SerializationFormat::Binary;
            
            // 序列化场景到构建格式
            if (!Core::SceneSerializer::SaveScene(scene, destPath.string(), format)) {
                Core::Log::ErrorFmt("Failed to serialize scene: %s", scenePath.c_str());
                delete scene;
                return false;
            }
            
            delete scene;
        } catch (const std::exception& e) {
            Core::Log::ErrorFmt("Exception building scene %s: %s", scenePath.c_str(), e.what());
            return false;
        }
    }
    
    // Create scene index file
    fs::path indexPath = scenesDir / "index.json";
    Serialization::JSONSerializer indexSerializer;
    indexSerializer.BeginObject("SceneIndex");
    indexSerializer.BeginArray("scenes");
    for (size_t i = 0; i < options.scenes.size(); ++i) {
        indexSerializer.BeginObject("");
        indexSerializer.WriteInt("index", static_cast<int>(i));
        indexSerializer.WriteString("path", "Scene" + std::to_string(i) + ".scene");
        indexSerializer.WriteString("name", fs::path(options.scenes[i]).stem().string());
        indexSerializer.EndObject();
    }
    indexSerializer.EndArray();
    indexSerializer.EndObject();
    
    std::ofstream indexFile(indexPath);
    if (indexFile.is_open()) {
        indexFile << indexSerializer.GetJSONString();
        indexFile.close();
    }
    
    return true;
}

bool BuildPipeline::BuildAssets(const BuildOptions& options) {
    namespace fs = std::filesystem;
    
    // 创建资源输出目录
    fs::path assetsDir = fs::path(m_buildTempPath) / "Assets";
    if (!fs::exists(assetsDir)) {
        fs::create_directories(assetsDir);
    }
    
    // Get project path from ProjectSettings
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    std::string projectPath = projectSettings.projectPath;
    if (projectPath.empty()) {
        // Fallback: use current directory
        projectPath = fs::current_path().string();
    }
    
    fs::path projectAssetsDir = fs::path(projectPath) / "Assets";
    
    // Initialize AssetDatabase if not already initialized
    auto& assetDatabase = Asset::AssetDatabase::GetInstance();
    if (fs::exists(projectAssetsDir)) {
        assetDatabase.Initialize(projectAssetsDir.string());
        assetDatabase.Refresh();
    }
    
    // 收集场景中引用的所有资源（包括依赖）
    std::set<std::string> referencedAssets;
    std::set<Utils::GUID> processedGUIDs; // 避免重复处理
    
    // 从场景文件中提取资源引用
    for (const auto& scenePath : options.scenes) {
        if (fs::exists(scenePath)) {
            // Try to parse scene file properly using SceneSerializer
            try {
                Core::Scene::Scene scene;
                if (Core::Scene::SceneSerializer::Load(scenePath, scene)) {
                    // Extract asset references from scene
                    // This would require Scene to expose asset references
                    // For now, use simplified parsing
                }
            } catch (...) {
                // Fallback to simple text parsing
            }
            
            // Simple text-based asset reference extraction (fallback)
            std::ifstream sceneFile(scenePath);
            if (sceneFile.is_open()) {
                std::string line;
                while (std::getline(sceneFile, line)) {
                    // Look for asset references (GUID or path)
                    size_t pos = line.find("Assets/");
                    if (pos != std::string::npos) {
                        size_t end = line.find_first_of("\"}\n", pos);
                        if (end != std::string::npos) {
                            std::string assetPath = line.substr(pos, end - pos);
                            referencedAssets.insert(assetPath);
                            
                            // Get GUID and analyze dependencies
                            auto guid = assetDatabase.GetGUIDFromPath(assetPath);
                            if (!guid.IsNull() && processedGUIDs.find(guid) == processedGUIDs.end()) {
                                processedGUIDs.insert(guid);
                                
                                // Get all dependencies recursively
                                std::function<void(const Utils::GUID&)> collectDeps = [&](const Utils::GUID& assetGUID) {
                                    auto deps = assetDatabase.GetDependencies(assetGUID);
                                    for (const auto& depGUID : deps) {
                                        if (processedGUIDs.find(depGUID) == processedGUIDs.end()) {
                                            processedGUIDs.insert(depGUID);
                                            std::string depPath = assetDatabase.GetPathFromGUID(depGUID);
                                            if (!depPath.empty()) {
                                                referencedAssets.insert(depPath);
                                                collectDeps(depGUID); // Recursive
                                            }
                                        }
                                    }
                                };
                                
                                collectDeps(guid);
                            }
                        }
                    }
                }
                sceneFile.close();
            }
        }
    }
    
    // 复制引用的资源到构建目录
    for (const auto& assetPath : referencedAssets) {
        fs::path sourcePath = projectAssetsDir / assetPath;
        if (fs::exists(sourcePath)) {
            fs::path destPath = assetsDir / assetPath;
            fs::path destDir = destPath.parent_path();
            
            if (!fs::exists(destDir)) {
                fs::create_directories(destDir);
            }
            
            try {
                if (fs::is_directory(sourcePath)) {
                    // Copy directory recursively
                    fs::copy(sourcePath, destPath, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
                } else {
                    // Copy file
                    fs::copy_file(sourcePath, destPath, fs::copy_options::overwrite_existing);
                }
            } catch (const std::exception& e) {
                Core::Log::WarningFmt("Failed to copy asset %s: %s", assetPath.c_str(), e.what());
            }
        }
    }
    
    // 创建资源清单文件
    fs::path manifestPath = assetsDir / "manifest.json";
    Serialization::JSONSerializer manifestSerializer;
    manifestSerializer.BeginObject("AssetManifest");
    manifestSerializer.WriteString("version", options.version);
    manifestSerializer.WriteString("platform", options.GetTargetName());
    manifestSerializer.WriteInt("compression", static_cast<int>(options.compression));
    manifestSerializer.WriteInt("assetCount", static_cast<int>(referencedAssets.size()));
    manifestSerializer.BeginArray("assets");
    for (const auto& assetPath : referencedAssets) {
        manifestSerializer.BeginObject("");
        manifestSerializer.WriteString("path", assetPath);
        auto guid = assetDatabase.GetGUIDFromPath(assetPath);
        if (!guid.IsNull()) {
            manifestSerializer.WriteString("guid", guid.ToString());
        }
        manifestSerializer.EndObject();
    }
    manifestSerializer.EndArray();
    manifestSerializer.EndObject();
    
    std::ofstream manifestFile(manifestPath);
    if (manifestFile.is_open()) {
        manifestFile << manifestSerializer.GetJSONString();
        manifestFile.close();
        Core::Log::InfoFmt("Created asset manifest with %zu assets", referencedAssets.size());
    } else {
        Core::Log::Warning("Failed to create asset manifest file");
    }
    
    // Build AssetBundles (always build if compression is enabled or if explicitly requested)
    // For release builds, always create bundles for better loading performance
    bool shouldBuildBundles = (options.compression != CompressionType::None) || !options.developmentBuild;
    
    if (shouldBuildBundles) {
        fs::path bundlesDir = fs::path(m_buildTempPath) / "AssetBundles";
        if (!fs::exists(bundlesDir)) {
            fs::create_directories(bundlesDir);
        }
        
        std::string bundlesOutputPath = bundlesDir.string();
        if (!AssetBundler::BuildBundles(options, assetsDir.string(), bundlesOutputPath)) {
            Core::Log::Warning("Failed to build AssetBundles");
            // Don't fail the build, just warn
        } else {
            Core::Log::Info("AssetBundles built successfully");
        }
    }
    
    return true;
}

bool BuildPipeline::BuildScripts(const BuildOptions& options) {
    namespace fs = std::filesystem;
    
    fs::path scriptsDir = fs::path(m_buildTempPath) / "Scripts";
    fs::create_directories(scriptsDir);
    
    // Get project path
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    std::string projectPath = projectSettings.projectPath;
    if (projectPath.empty()) {
        projectPath = fs::current_path().string();
    }
    
    // Find C# project path
    fs::path csProjectPath = fs::path(projectPath) / "Scripts" / "Engine" / "Engine.csproj";
    if (!fs::exists(csProjectPath)) {
        // Try alternative location
        csProjectPath = fs::path(projectPath) / "Scripts" / "Engine.csproj";
    }
    
    std::string sourcePath;
    if (fs::exists(csProjectPath)) {
        sourcePath = csProjectPath.string();
    } else {
        // Fallback to Scripts directory
        sourcePath = (fs::path(projectPath) / "Scripts").string();
    }
    
    // Compile scripts
    std::string outputPath = scriptsDir.string();
    if (!ScriptCompiler::CompileScripts(options, sourcePath, outputPath)) {
        Core::Log::Error("BuildPipeline::BuildScripts: Failed to compile scripts");
        
        // Log compilation errors
        const auto& errors = ScriptCompiler::GetLastErrors();
        for (const auto& error : errors) {
            Core::Log::ErrorFmt("Script compilation error: %s", error.c_str());
        }
        
        return false;
    }
    
    // Generate metadata
    fs::path assemblyPath = fs::path(outputPath) / "Engine.dll";
    if (fs::exists(assemblyPath)) {
        ScriptCompiler::GenerateMetadata(assemblyPath.string(), outputPath);
    }
    
    // Create script manifest
    fs::path manifestPath = scriptsDir / "manifest.json";
    std::ofstream manifest(manifestPath);
    if (manifest.is_open()) {
        manifest << "{\n";
        manifest << "  \"backend\": \"" << (options.scriptingBackend == ScriptingBackend::Mono ? "Mono" : "IL2CPP") << "\",\n";
        manifest << "  \"debugging\": " << (options.scriptDebugging ? "true" : "false") << ",\n";
        manifest << "  \"assembly\": \"Engine.dll\"\n";
        manifest << "}\n";
        manifest.close();
    }
    
    Core::Log::Info("BuildPipeline::BuildScripts: Successfully compiled scripts");
    return true;
}

bool BuildPipeline::PackageBuild(const BuildOptions& options) {
    namespace fs = std::filesystem;
    
    // 获取可执行文件路径
    // 优先从构建选项获取，否则尝试从常见位置查找
    std::string sourceExe;
    
    // 检查构建选项中是否有可执行文件路径
    if (!options.executablePath.empty() && fs::exists(options.executablePath)) {
        sourceExe = options.executablePath;
    } else {
        // 尝试从常见位置查找可执行文件
        fs::path currentPath = fs::current_path();
        std::string exeName = options.productName + m_platformBuilder->GetExecutableExtension();
        
        // 检查当前目录
        fs::path exePath = currentPath / exeName;
        if (fs::exists(exePath)) {
            sourceExe = exePath.string();
        } else {
            // 检查构建输出目录（如果存在）
            fs::path buildPath = currentPath / "Builds" / options.GetTargetName() / options.productName / exeName;
            if (fs::exists(buildPath)) {
                sourceExe = buildPath.string();
            } else {
                // 检查 CMake 构建目录（如果设置了）
                const char* cmakeBuildDir = std::getenv("CMAKE_BINARY_DIR");
                if (cmakeBuildDir) {
                    fs::path cmakeExePath = fs::path(cmakeBuildDir) / exeName;
                    if (fs::exists(cmakeExePath)) {
                        sourceExe = cmakeExePath.string();
                    }
                }
            }
        }
        
        // 如果仍然找不到，使用占位符（构建器会创建占位符）
        if (sourceExe.empty()) {
            Core::Log::WarningFmt("Executable not found, will create placeholder: %s", exeName.c_str());
            sourceExe = exeName;  // 构建器会处理占位符情况
        }
    }
    
    // 复制可执行文件
    if (!m_platformBuilder->CopyExecutable(options, sourceExe, m_buildOutputPath)) {
        return false;
    }
    
    // 复制依赖库
    if (!m_platformBuilder->CopyDependencies(options, m_buildOutputPath)) {
        return false;
    }
    
    // 复制资源文件
    fs::path resourcesSource = fs::path(m_buildTempPath) / "Assets";
    if (fs::exists(resourcesSource)) {
        if (!m_platformBuilder->CopyResources(options, resourcesSource.string(), m_buildOutputPath)) {
            return false;
        }
    }
    
    // 复制场景文件
    fs::path scenesSource = fs::path(m_buildTempPath) / "Scenes";
    if (fs::exists(scenesSource)) {
        fs::path scenesDest = fs::path(m_buildOutputPath) / "Scenes";
        try {
            fs::create_directories(scenesDest);
            fs::copy(scenesSource, scenesDest, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        } catch (const std::exception&) {
            return false;
        }
    }
    
    // 生成启动配置
    if (!m_platformBuilder->GenerateLaunchConfig(options, m_buildOutputPath)) {
        return false;
    }
    
    // 设置可执行文件权限（Linux/macOS）
    fs::path exePath = fs::path(m_buildOutputPath) / (options.productName + m_platformBuilder->GetExecutableExtension());
    if (fs::exists(exePath)) {
        m_platformBuilder->SetExecutablePermissions(exePath.string());
    }
    
    // 最终化构建
    return m_platformBuilder->Finalize(options, m_buildOutputPath);
}

void BuildPipeline::CleanupBuild() {
    namespace fs = std::filesystem;
    
    // 清理临时目录
    if (!m_buildTempPath.empty() && fs::exists(m_buildTempPath)) {
        try {
            fs::remove_all(m_buildTempPath);
        } catch (const std::exception&) {
            // 忽略清理错误
        }
    }
    
    m_buildTempPath.clear();
}

void BuildPipeline::ReportProgress(const std::string& step, float progress) {
    if (m_progressCallback) {
        m_progressCallback(step, progress);
    }
}

IPlatformBuilder* BuildPipeline::CreatePlatformBuilder(BuildTarget target) {
    switch (target) {
        case BuildTarget::Windows: {
            return new WindowsBuilder();
        }
        case BuildTarget::Linux: {
            return new LinuxBuilder();
        }
        case BuildTarget::macOS: {
            return new macOSBuilder();
        }
        default:
            return nullptr;
    }
}

} // namespace Engine::Build
