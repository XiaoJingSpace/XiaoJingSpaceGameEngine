#include "BuildOptions.h"
#include <algorithm>

namespace Engine::Build {

bool BuildOptions::Validate() const {
    // 验证输出路径
    if (outputPath.empty()) {
        return false;
    }
    
    // 验证场景列表
    if (scenes.empty() && !scriptsOnlyBuild) {
        return false;
    }
    
    // 验证产品名称
    if (productName.empty()) {
        return false;
    }
    
    return true;
}

std::string BuildOptions::GetTargetName() const {
    switch (target) {
        case BuildTarget::Windows: return "Windows";
        case BuildTarget::Linux: return "Linux";
        case BuildTarget::macOS: return "macOS";
        case BuildTarget::Android: return "Android";
        case BuildTarget::iOS: return "iOS";
        case BuildTarget::WebGL: return "WebGL";
        default: return "Unknown";
    }
}

std::string BuildOptions::GetArchitectureName() const {
    switch (architecture) {
        case BuildArchitecture::x86_64: return "x86_64";
        case BuildArchitecture::x86: return "x86";
        case BuildArchitecture::ARM64: return "ARM64";
        case BuildArchitecture::ARM: return "ARM";
        case BuildArchitecture::Universal: return "Universal";
        default: return "Unknown";
    }
}

} // namespace Engine::Build
