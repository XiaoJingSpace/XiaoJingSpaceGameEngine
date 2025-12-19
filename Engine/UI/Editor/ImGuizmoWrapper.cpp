#include "ImGuizmoWrapper.h"

// Try to include ImGuizmo if available
#ifdef IMGUIZMO_AVAILABLE
    #include <ImGuizmo.h>
    #define IMGUIZMO_ENABLED
#else
    // Check if ImGuizmo.h exists in include path
    #if __has_include(<ImGuizmo.h>)
        #include <ImGuizmo.h>
        #define IMGUIZMO_ENABLED
    #elif __has_include("ImGuizmo.h")
        #include "ImGuizmo.h"
        #define IMGUIZMO_ENABLED
    #endif
#endif

namespace Engine {
namespace UI {

ImGuizmoWrapper::ImGuizmoWrapper() {
#ifdef IMGUIZMO_ENABLED
    imguizmoAvailable_ = true;
#else
    imguizmoAvailable_ = false;
#endif
}

void ImGuizmoWrapper::BeginFrame() {
#ifdef IMGUIZMO_ENABLED
    ImGuizmo::BeginFrame();
#endif
}

void ImGuizmoWrapper::SetDrawList(ImDrawList* drawList) {
#ifdef IMGUIZMO_ENABLED
    ImGuizmo::SetDrawlist(drawList);
#endif
}

void ImGuizmoWrapper::SetRect(float x, float y, float width, float height) {
    rectX_ = x;
    rectY_ = y;
    rectWidth_ = width;
    rectHeight_ = height;
    
#ifdef IMGUIZMO_ENABLED
    ImGuizmo::SetRect(x, y, width, height);
#endif
}

bool ImGuizmoWrapper::Manipulate(double* transform, const double* viewMatrix, const double* projMatrix) {
    if (!enabled_ || !imguizmoAvailable_) {
        return false;
    }
    
#ifdef IMGUIZMO_ENABLED
    // Convert double matrices to float for ImGuizmo
    float transformF[16];
    float viewF[16];
    float projF[16];
    
    for (int i = 0; i < 16; ++i) {
        transformF[i] = static_cast<float>(transform[i]);
        viewF[i] = static_cast<float>(viewMatrix[i]);
        projF[i] = static_cast<float>(projMatrix[i]);
    }
    
    // Convert operation and mode
    ImGuizmo::OPERATION op = static_cast<ImGuizmo::OPERATION>(ToImGuizmoOperation(operation_));
    ImGuizmo::MODE mode = static_cast<ImGuizmo::MODE>(ToImGuizmoMode(mode_));
    
    // Manipulate
    bool result = ImGuizmo::Manipulate(viewF, projF, op, mode, transformF);
    
    // Convert back to double
    if (result) {
        for (int i = 0; i < 16; ++i) {
            transform[i] = static_cast<double>(transformF[i]);
        }
    }
    
    return result;
#else
    return false;
#endif
}

bool ImGuizmoWrapper::IsUsing() const {
#ifdef IMGUIZMO_ENABLED
    return ImGuizmo::IsUsing();
#else
    return false;
#endif
}

bool ImGuizmoWrapper::IsOver() const {
#ifdef IMGUIZMO_ENABLED
    return ImGuizmo::IsOver();
#else
    return false;
#endif
}

int ImGuizmoWrapper::ToImGuizmoOperation(Operation op) const {
#ifdef IMGUIZMO_ENABLED
    switch (op) {
        case Operation::Translate: return ImGuizmo::TRANSLATE;
        case Operation::Rotate: return ImGuizmo::ROTATE;
        case Operation::Scale: return ImGuizmo::SCALE;
        default: return ImGuizmo::TRANSLATE;
    }
#else
    return 0;
#endif
}

int ImGuizmoWrapper::ToImGuizmoMode(Mode mode) const {
#ifdef IMGUIZMO_ENABLED
    switch (mode) {
        case Mode::Local: return ImGuizmo::LOCAL;
        case Mode::World: return ImGuizmo::WORLD;
        default: return ImGuizmo::LOCAL;
    }
#else
    return 0;
#endif
}

} // namespace UI
} // namespace Engine
